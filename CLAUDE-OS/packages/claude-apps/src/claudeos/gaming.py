"""Gaming status for Gaming Center: Steam, Proton, GameMode, MangoHud,
Vulkan and controllers. Nothing here modifies game files or bypasses
anti-cheat; launch options are only suggested to the user."""
from __future__ import annotations

import os
import re
import subprocess
from pathlib import Path

from . import have, run
from . import profiles

HOME = Path.home()
STEAM_ROOTS = [HOME / ".local/share/Steam", HOME / ".steam/steam",
               HOME / ".var/app/com.valvesoftware.Steam/.local/share/Steam"]
MANGOHUD_ENV = Path(os.environ.get("XDG_CONFIG_HOME", HOME / ".config")) / "environment.d/90-claude-mangohud.conf"
LAUNCH_OPTIONS = "gamemoderun mangohud %command%"


def steam() -> dict:
    root = next((r for r in STEAM_ROOTS if (r / "steamapps").exists() or (r / "ubuntu12_32").exists()), None)
    installed = have("steam") or Path("/usr/games/steam").exists()
    proton = []
    if root:
        for lib in _steam_libraries(root):
            for d in sorted((lib / "steamapps/common").glob("Proton*")):
                proton.append(d.name)
        for d in sorted((root / "compatibilitytools.d").glob("*")) if (root / "compatibilitytools.d").exists() else []:
            proton.append(d.name)
    running = subprocess.run(["pgrep", "-x", "steam"], capture_output=True).returncode == 0
    return {"installed": installed, "bootstrapped": root is not None, "root": str(root) if root else None,
            "running": running, "proton": sorted(set(proton)), "launch_options": LAUNCH_OPTIONS}


def _steam_libraries(root: Path) -> list[Path]:
    libs = [root]
    vdf = root / "steamapps/libraryfolders.vdf"
    if vdf.exists():
        libs += [Path(p) for p in re.findall(r'"path"\s+"([^"]+)"', vdf.read_text(errors="replace"))]
    return [lib for lib in dict.fromkeys(libs) if lib.exists()]


def launch_steam() -> dict:
    exe = "steam" if have("steam") else "/usr/games/steam"
    subprocess.Popen([exe], stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                     start_new_session=True)
    return {"started": True}


def parse_vulkaninfo(text: str) -> list[dict]:
    devs = []
    for block in re.split(r"\n(?=GPU\d+:)", text):
        name = re.search(r"deviceName\s*=\s*(.+)", block)
        if not name:
            continue
        get = lambda k: (re.search(rf"{k}\s*=\s*(.+)", block) or [None, None])[1]  # noqa: E731
        devs.append({"name": name.group(1).strip(), "type": (get("deviceType") or "").strip(),
                     "api": (get("apiVersion") or "").strip(), "driver": (get("driverName") or "").strip(),
                     "driver_info": (get("driverInfo") or "").strip()})
    return devs


def vulkan() -> dict:
    if not have("vulkaninfo"):
        return {"available": False, "devices": []}
    try:
        out = run(["vulkaninfo", "--summary"], timeout=60, check=False)
    except subprocess.TimeoutExpired:
        # A busy or software-rendered GPU can be slow to answer; the rest of
        # the overview must still load.
        return {"available": True, "devices": [], "error": "timeout"}
    return {"available": True, "devices": parse_vulkaninfo(out)}


def controllers() -> list[dict]:
    pads = []
    try:
        text = Path("/proc/bus/input/devices").read_text()
    except OSError:
        return pads
    for block in text.split("\n\n"):
        name = re.search(r'^N: Name="(.+)"', block, re.M)
        handlers = re.search(r"^H: Handlers=(.+)$", block, re.M)
        if name and handlers and re.search(r"\bjs\d+", handlers.group(1)):
            pads.append({"name": name.group(1), "handlers": handlers.group(1).split()})
    return pads


def mangohud_global() -> bool:
    return MANGOHUD_ENV.exists()


def set_mangohud_global(enabled: bool) -> dict:
    """Show the MangoHud overlay in every Vulkan/OpenGL game (from the next login)."""
    if enabled:
        MANGOHUD_ENV.parent.mkdir(parents=True, exist_ok=True)
        MANGOHUD_ENV.write_text("# Written by Gaming Center\nMANGOHUD=1\n")
    else:
        MANGOHUD_ENV.unlink(missing_ok=True)
    return {"mangohud_global": mangohud_global(), "applies": "next login"}


def overview() -> dict:
    return {"steam": steam(), "gamemode": profiles.gamemode_status(), "mangohud": have("mangohud"),
            "mangohud_global": mangohud_global(), "gamescope": have("gamescope"), "vulkan": vulkan(),
            "controllers": controllers(), "profile": profiles.current()}
