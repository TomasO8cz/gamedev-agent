"""The four CLAUDE OS performance profiles.

| Profile       | power-profiles-daemon | GameMode         | File indexing |
|---------------|-----------------------|------------------|---------------|
| Balanced      | balanced              | off              | on            |
| Performance   | performance           | off              | on            |
| Gaming        | performance           | held active      | paused        |
| Power Saving  | power-saver           | off              | paused        |

* power-profiles-daemon drives the CPU/platform power policy (Intel P-state,
  AMD P-state, ACPI platform profile). Some PCs and most VMs offer no
  "performance" profile; then the nearest available one is used and the
  result says so (`degraded`).
* GameMode (Feral) is held active in the Gaming profile by a background
  `gamemoded -r` client: CPU governor to performance, the game's I/O and
  scheduling priority raised, screensaver inhibited. Games started with
  `gamemoderun` get it per game in every profile.
* Nothing here overclocks or changes voltages. The NVIDIA power mode is left
  to the driver.

Runs as the desktop user; power-profiles-daemon authorises active local
sessions through polkit. The chosen profile is restored at login
(`claude-profile restore`, XDG autostart).
"""
from __future__ import annotations

import os
import re
import signal
import subprocess
from pathlib import Path

from . import STATE_DIR, have, run

PROFILES = {
    "balanced": {"label": "Balanced", "ppd": "balanced", "gamemode": False, "indexing": True},
    "performance": {"label": "Performance", "ppd": "performance", "gamemode": False, "indexing": True},
    "gaming": {"label": "Gaming", "ppd": "performance", "gamemode": True, "indexing": False},
    "power-saving": {"label": "Power Saving", "ppd": "power-saver", "gamemode": False, "indexing": False},
}
STATE_FILE = STATE_DIR / "profile"


def _runtime() -> Path:
    d = Path(os.environ.get("XDG_RUNTIME_DIR", f"/run/user/{os.getuid()}")) / "claude-os"
    d.mkdir(parents=True, exist_ok=True)
    return d


def ppd_profiles() -> list[str]:
    if not have("powerprofilesctl"):
        return []
    return parse_ppd_list(run(["powerprofilesctl", "list"], timeout=15, check=False))


def parse_ppd_list(text: str) -> list[str]:
    return re.findall(r"^\*?\s*(performance|balanced|power-saver):\s*$", text, re.M)


def ppd_current() -> str | None:
    if not have("powerprofilesctl"):
        return None
    return run(["powerprofilesctl", "get"], timeout=15, check=False).strip() or None


def _gamemode_pidfile() -> Path:
    return _runtime() / "gamemode-hold.pid"


def gamemode_held() -> bool:
    try:
        pid = int(_gamemode_pidfile().read_text())
        os.kill(pid, 0)
        return Path(f"/proc/{pid}/cmdline").read_bytes().startswith(b"gamemoded")
    except (OSError, ValueError):
        return False


def gamemode_status() -> str:
    """'active', 'inactive' or 'unavailable' as reported by the GameMode daemon."""
    if not have("gamemoded"):
        return "unavailable"
    out = run(["gamemoded", "-s"], timeout=15, check=False)
    return "active" if "is active" in out else "inactive"


def _set_gamemode(on: bool) -> None:
    if on and not gamemode_held() and have("gamemoded"):
        p = subprocess.Popen(["gamemoded", "-r"], stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                             stderr=subprocess.DEVNULL, start_new_session=True)
        _gamemode_pidfile().write_text(str(p.pid))
    elif not on and gamemode_held():
        try:
            os.kill(int(_gamemode_pidfile().read_text()), signal.SIGTERM)
        except (OSError, ValueError):
            pass
        _gamemode_pidfile().unlink(missing_ok=True)


def _set_indexing(on: bool) -> None:
    if have("balooctl6"):
        run(["balooctl6", "resume" if on else "suspend"], timeout=30, check=False)


def current() -> dict:
    name = STATE_FILE.read_text().strip() if STATE_FILE.exists() else "balanced"
    if name not in PROFILES:
        name = "balanced"
    return {"profile": name, "label": PROFILES[name]["label"], "ppd": ppd_current(),
            "ppd_available": ppd_profiles(), "gamemode": gamemode_status(), "gamemode_held": gamemode_held(),
            "profiles": [{"id": k, "label": v["label"]} for k, v in PROFILES.items()]}


def apply(name: str) -> dict:
    if name not in PROFILES:
        raise ValueError(f"unknown profile {name!r}; choose from {', '.join(PROFILES)}")
    p = PROFILES[name]
    notes = []
    avail = ppd_profiles()
    target = p["ppd"]
    if avail and target not in avail:
        notes.append(f"power profile '{target}' is not offered by this PC; using 'balanced'")
        target = "balanced"
    if avail:
        # power-profiles-daemon lets only the active desktop session switch
        # (polkit). A refusal must not stop GameMode and indexing below.
        try:
            run(["powerprofilesctl", "set", target], timeout=30)
        except (RuntimeError, OSError, subprocess.TimeoutExpired) as e:
            notes.append(f"could not set the power profile: {e}")
    else:
        notes.append("power-profiles-daemon is not available")
    if p["gamemode"] and not have("gamemoded"):
        notes.append("GameMode is not installed")
    _set_gamemode(p["gamemode"])
    _set_indexing(p["indexing"])
    STATE_FILE.parent.mkdir(parents=True, exist_ok=True)
    STATE_FILE.write_text(name + "\n")
    res = current()
    res.update({"degraded": bool(notes), "notes": notes})
    return res


def restore() -> dict:
    return apply(current()["profile"])
