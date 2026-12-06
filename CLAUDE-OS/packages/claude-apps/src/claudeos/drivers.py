"""Graphics drivers, NVIDIA in particular (RTX 40 series and others).

Policy (ARCHITECTURE.md, decision 0008):
* Only Ubuntu's packaged drivers (`ubuntu-drivers`). The kernel modules are
  Ubuntu's pre-built, signed `linux-modules-nvidia-*` packages, so they load
  with Secure Boot on and follow kernel updates; no DKMS build or MOK
  enrolment is needed.
* Installation and recovery run in a root helper
  (/usr/libexec/claude-os/driver-helper) through pkexec. The helper only
  accepts driver package names that `ubuntu-drivers` itself offers.
* Recovery removes all NVIDIA packages and returns to the open-source driver
  (nouveau / modesetting). A "safe graphics" boot entry (nomodeset) is always
  present in the GRUB menu.
"""
from __future__ import annotations

import re
from pathlib import Path

from . import have, run
from .sysinfo import gpus, secure_boot

HELPER = "/usr/libexec/claude-os/driver-helper"
NVIDIA = "0x10de"


def parse_ubuntu_drivers(text: str) -> list[dict]:
    """Parse `ubuntu-drivers devices` output."""
    drivers = []
    for m in re.finditer(r"^driver\s*:\s*(\S+)\s*-\s*(.+?)\s*$", text, re.M):
        tags = m.group(2)
        drivers.append({"package": m.group(1), "recommended": "recommended" in tags,
                        "free": "non-free" not in tags, "builtin": "builtin" in tags,
                        "open": m.group(1).endswith("-open"), "server": "-server" in m.group(1)})
    return drivers


def available() -> list[dict]:
    if not have("ubuntu-drivers"):
        return []
    return parse_ubuntu_drivers(run(["ubuntu-drivers", "devices"], timeout=180, check=False))


def installed_nvidia() -> list[str]:
    out = run(["dpkg-query", "-W", "-f", "${Package} ${db:Status-Abbrev}\\n", "nvidia-driver-*"],
              check=False, timeout=30)
    return [ln.split()[0] for ln in out.splitlines() if ln.split()[1:2] == ["ii"]]


def nvidia_loaded() -> bool:
    return Path("/sys/module/nvidia").exists()


def nvidia_smi() -> dict | None:
    if not have("nvidia-smi"):
        return None
    try:
        line = run(["nvidia-smi", "--query-gpu=name,driver_version,memory.total,pcie.link.gen.max",
                    "--format=csv,noheader"], timeout=20).splitlines()[0]
        name, ver, mem, gen = [x.strip() for x in line.split(",")]
        return {"name": name, "driver_version": ver, "memory": mem, "pcie_gen": gen}
    except Exception as e:  # driver installed but not loaded, e.g. before reboot
        return {"error": str(e)}


def status(check_available: bool = True) -> dict:
    cards = gpus()
    has_nvidia = any(g["vendor_id"] == NVIDIA for g in cards)
    inst = installed_nvidia()
    st = {"gpus": cards, "nvidia_present": has_nvidia, "installed": inst, "loaded": nvidia_loaded(),
          "nvidia_smi": nvidia_smi() if inst else None, "secure_boot": secure_boot(),
          "drivers": available() if (check_available and has_nvidia) else []}
    rec = next((d["package"] for d in st["drivers"] if d["recommended"]), None)
    st["recommended"] = rec
    if not has_nvidia:
        st["state"] = "no-nvidia"
    elif inst and st["loaded"]:
        st["state"] = "nvidia-active"
    elif inst:
        st["state"] = "reboot-needed"
    else:
        st["state"] = "open-driver"
    return st


def install(package: str | None = None, report=None) -> dict:
    """Install the recommended (or the named) NVIDIA driver. Asks for the admin password."""
    args = ["pkexec", HELPER, "install"] + ([package] if package else [])
    run(args, timeout=3600)
    return status(check_available=False)


def recover(report=None) -> dict:
    """Remove the proprietary driver and go back to the open-source driver."""
    run(["pkexec", HELPER, "recover"], timeout=3600)
    return status(check_available=False)
