"""System updates for CLAUDE Update Manager.

* Ubuntu packages through PackageKit (the same service Discover uses).
  Authorisation goes through polkit, so administrators confirm with their
  password and nothing runs as root inside this process.
* Flatpak applications through the flatpak CLI.
* Firmware through fwupd (read-only here; installed from Discover).
"""
from __future__ import annotations

import json
import re
import subprocess
from pathlib import Path

from . import have, read_kv, run

_PK = None


def _pk():
    global _PK
    if _PK is None:
        import gi
        gi.require_version("PackageKitGlib", "1.0")
        from gi.repository import PackageKitGlib
        _PK = PackageKitGlib
    return _PK


def _progress_cb(report):
    def cb(progress, ptype, _data=None):
        if report is None:
            return
        try:
            pct = progress.props.percentage
            status = _pk().status_enum_to_string(progress.props.status)
            pkg = progress.props.package_id or ""
            report(pct if 0 <= pct <= 100 else -1, status + (f" {pkg.split(';')[0]}" if pkg else ""))
        except Exception:
            pass
    return cb


def _call(what: str, fn):
    """Run a PackageKit call; turn GLib errors into readable messages."""
    try:
        return fn()
    except Exception as e:
        msg = getattr(e, "message", None) or str(e)
        if "Could not connect" in msg or "ServiceUnknown" in msg:
            raise RuntimeError("the PackageKit service is not available") from e
        raise RuntimeError(f"{what} failed: {msg}") from e


def refresh(report=None) -> dict:
    pk = _pk()
    _call("refreshing package lists", lambda: pk.Client().refresh_cache(False, None, _progress_cb(report), None))
    return {"refreshed": True}


SEVERITY = {"security": 0, "important": 1, "bugfix": 2, "enhancement": 3, "normal": 4, "low": 5}


def list_updates(report=None) -> dict:
    pk = _pk()
    res = _call("listing updates", lambda: pk.Client().get_updates(
        pk.filter_bitfield_from_string("none"), None, _progress_cb(report), None))
    pkgs = []
    for p in res.get_package_array():
        info = pk.info_enum_to_string(p.get_info())
        pkgs.append({"id": p.get_id(), "name": p.get_name(), "version": p.get_version(),
                     "arch": p.get_arch(), "summary": p.get_summary(), "kind": info})
    pkgs.sort(key=lambda x: (SEVERITY.get(x["kind"], 9), x["name"]))
    return {"packages": pkgs, "security": sum(1 for p in pkgs if p["kind"] == "security")}


def install_updates(ids: list[str], report=None) -> dict:
    """Install the given PackageKit package ids (all listed updates when empty)."""
    pk = _pk()
    if not ids:
        ids = [p["id"] for p in list_updates()["packages"]]
    if not ids:
        return {"installed": 0}
    flags = pk.transaction_flag_bitfield_from_string("only-trusted")
    res = _call("installing updates", lambda: pk.Client().update_packages(flags, ids, None, _progress_cb(report), None))
    err = res.get_error_code()
    if err is not None:
        raise RuntimeError(err.get_details())
    return {"installed": len(ids), "reboot_required": reboot_required()["required"]}


def flatpak_updates() -> dict:
    if not have("flatpak"):
        return {"available": False, "apps": []}
    out = run(["flatpak", "remote-ls", "--updates", "--columns=application,version,origin"], check=False)
    apps = []
    for line in out.splitlines():
        f = line.split("\t")
        if f and f[0] and f[0] != "Application ID":
            apps.append({"id": f[0], "version": f[1] if len(f) > 1 else "", "origin": f[2] if len(f) > 2 else ""})
    return {"available": True, "apps": apps}


def flatpak_update(report=None) -> dict:
    p = subprocess.Popen(["flatpak", "update", "-y", "--noninteractive"], stdout=subprocess.PIPE,
                         stderr=subprocess.STDOUT, text=True, env={"LC_ALL": "C.UTF-8", "PATH": "/usr/bin:/bin"})
    tail = []
    for line in p.stdout:
        tail = (tail + [line.rstrip()])[-20:]
        m = re.search(r"(\d+)%", line)
        if report:
            report(int(m.group(1)) if m else -1, line.strip()[:120])
    if p.wait() != 0:
        raise RuntimeError("flatpak update failed: " + " ".join(tail[-3:]))
    return {"ok": True}


def firmware_updates() -> dict:
    if not have("fwupdmgr"):
        return {"available": False, "devices": []}
    p = subprocess.run(["fwupdmgr", "get-updates", "--json"], capture_output=True, text=True, timeout=120,
                       env={"LC_ALL": "C.UTF-8", "PATH": "/usr/bin:/bin"})
    devices = []
    try:
        for d in json.loads(p.stdout or "{}").get("Devices", []):
            rel = (d.get("Releases") or [{}])[0]
            devices.append({"name": d.get("Name"), "current": d.get("Version"), "new": rel.get("Version")})
    except json.JSONDecodeError:
        pass
    return {"available": True, "devices": devices}


def auto_updates() -> dict:
    """State of unattended security upgrades (APT::Periodic)."""
    conf = {}
    for f in sorted(Path("/etc/apt/apt.conf.d").glob("*")):
        try:
            for m in re.finditer(r'APT::Periodic::([\w-]+)\s+"([^"]*)"', f.read_text()):
                conf[m.group(1)] = m.group(2)
        except OSError:
            pass
    return {"security_updates_automatic": conf.get("Unattended-Upgrade", "0") not in ("0", ""),
            "update_lists_daily": conf.get("Update-Package-Lists", "0") not in ("0", "")}


def reboot_required() -> dict:
    f = Path("/run/reboot-required")
    pk = Path("/run/reboot-required.pkgs")
    return {"required": f.exists(),
            "packages": sorted(set(pk.read_text().split())) if pk.exists() else []}


def overview(report=None) -> dict:
    """Everything the Update Manager shows; refreshes the package lists first."""
    refresh(report)
    return {"system": list_updates(), "flatpak": flatpak_updates(), "auto": auto_updates(),
            "reboot": reboot_required(), "release": read_kv("/etc/os-release").get("PRETTY_NAME", "")}
