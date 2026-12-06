"""System information for "About this PC", Welcome and the support report."""
from __future__ import annotations

import json
import os
import platform
import re
from pathlib import Path

from . import have, read_kv, run

PCI_VENDORS = {"0x10de": "NVIDIA", "0x1002": "AMD", "0x8086": "Intel", "0x1af4": "Virtio (virtual)",
               "0x15ad": "VMware (virtual)", "0x80ee": "VirtualBox (virtual)", "0x1234": "QEMU (virtual)",
               "0x1b36": "QEMU (virtual)"}


def os_info() -> dict:
    osr = read_kv("/etc/os-release")
    build = read_kv("/etc/claude-os/build-info")
    return {
        "name": osr.get("PRETTY_NAME", "Linux"),
        "version": osr.get("VERSION_ID", ""),
        "base": osr.get("UBUNTU_CODENAME", osr.get("VERSION_CODENAME", "")),
        "kernel": platform.release(),
        "build": build,
        "session": os.environ.get("XDG_SESSION_TYPE", ""),
        "desktop": os.environ.get("XDG_CURRENT_DESKTOP", ""),
    }


def cpu_info(cpuinfo: str | None = None) -> dict:
    text = cpuinfo if cpuinfo is not None else Path("/proc/cpuinfo").read_text()
    model = re.search(r"^model name\s*:\s*(.+)$", text, re.M)
    flags = re.search(r"^flags\s*:\s*(.+)$", text, re.M)
    fl = set(flags.group(1).split()) if flags else set()
    threads = len(re.findall(r"^processor\s*:", text, re.M))
    cores = {(m.group(1), m.group(2)) for m in re.finditer(
        r"^physical id\s*:\s*(\d+).*?^core id\s*:\s*(\d+)", text, re.M | re.S)}
    # x86-64 micro-architecture level (psABI): informational only.
    level = 1
    if {"cx16", "lahf_lm", "popcnt", "sse4_1", "sse4_2", "ssse3"} <= fl:
        level = 2
        if {"avx", "avx2", "bmi1", "bmi2", "f16c", "fma", "movbe", "xsave"} <= fl:
            level = 3
            if {"avx512f", "avx512bw", "avx512cd", "avx512dq", "avx512vl"} <= fl:
                level = 4
    return {"model": model.group(1).strip() if model else platform.processor(),
            "threads": threads, "cores": len(cores) or threads, "x86_64_level": f"x86-64-v{level}",
            "virtualization": "vmx" in fl or "svm" in fl, "hypervisor": "hypervisor" in fl}


def memory_info() -> dict:
    mi = {}
    for line in Path("/proc/meminfo").read_text().splitlines():
        k, v = line.split(":", 1)
        mi[k] = int(v.split()[0]) * 1024
    return {"total": mi.get("MemTotal", 0), "available": mi.get("MemAvailable", 0),
            "swap_total": mi.get("SwapTotal", 0)}


def gpus(sysfs: str = "/sys/bus/pci/devices") -> list[dict]:
    """Display controllers from sysfs (PCI class 0x03xxxx), with the driver in use."""
    out = []
    for dev in sorted(Path(sysfs).glob("*")):
        try:
            cls = (dev / "class").read_text().strip()
        except OSError:
            continue
        if not cls.startswith("0x03"):
            continue
        vendor = (dev / "vendor").read_text().strip()
        device = (dev / "device").read_text().strip()
        drv = dev / "driver"
        out.append({"slot": dev.name, "vendor_id": vendor, "device_id": device,
                    "vendor": PCI_VENDORS.get(vendor, vendor),
                    "driver": os.path.basename(os.readlink(drv)) if drv.is_symlink() else None,
                    "name": _lspci_name(dev.name)})
    return out


def _lspci_name(slot: str) -> str:
    if not have("lspci"):
        return ""
    try:
        line = run(["lspci", "-s", slot], timeout=10).strip()
        return line.split(": ", 1)[1] if ": " in line else line
    except Exception:
        return ""


def secure_boot() -> str:
    """'enabled', 'disabled' or 'unsupported' (legacy BIOS)."""
    if not Path("/sys/firmware/efi").exists():
        return "unsupported"
    for f in Path("/sys/firmware/efi/efivars").glob("SecureBoot-*"):
        try:
            return "enabled" if f.read_bytes()[-1] == 1 else "disabled"
        except OSError:
            break
    return "disabled"


def disk_info() -> dict:
    st = os.statvfs("/")
    return {"total": st.f_blocks * st.f_frsize, "free": st.f_bavail * st.f_frsize}


def size_report() -> dict:
    """Quick size summary for the About page (the full per-directory report is
    /usr/libexec/claude-os/size-report, which needs root to read everything)."""
    st = os.statvfs("/")
    used = (st.f_blocks - st.f_bfree) * st.f_frsize
    try:
        swap = Path("/swapfile").stat().st_size
    except OSError:
        swap = 0
    out = run(["dpkg-query", "-W", "-f", "${db:Status-Abbrev}\\n"], check=False, timeout=60)
    return {"filesystem_used_bytes": used, "swapfile_bytes": swap, "system_without_swap_bytes": used - swap,
            "packages": sum(1 for ln in out.splitlines() if ln.startswith("ii"))}


def summary() -> dict:
    return {"os": os_info(), "cpu": cpu_info(), "memory": memory_info(), "gpus": gpus(),
            "disk": disk_info(), "firmware": "UEFI" if Path("/sys/firmware/efi").exists() else "BIOS",
            "secure_boot": secure_boot(), "hostname": platform.node(),
            "virtual_machine": _virt()}


def _virt() -> str:
    if have("systemd-detect-virt"):
        try:
            return run(["systemd-detect-virt"], check=False, timeout=10).strip() or "none"
        except Exception:
            pass
    return "unknown"
