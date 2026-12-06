"""CLAUDE Desktop checks shared by the live boot test and the installation test.

All checks run through the serial console as the logged-in desktop user; the
screenshots come from QMP. They verify real state (processes, sessions, the
user's Plasma configuration written at first login), not just installed files.
"""
from __future__ import annotations

import re
import threading
import time
from pathlib import Path

from qmp import QMP

APPLETSRC = "~/.config/plasma-org.kde.plasma.desktop-appletsrc"
# Environment to talk to the user's running Plasma session from the serial shell.
SESSION_ENV = ("export XDG_RUNTIME_DIR=/run/user/$(id -u) "
               "DBUS_SESSION_BUS_ADDRESS=unix:path=/run/user/$(id -u)/bus WAYLAND_DISPLAY=wayland-0; ")


def desktop_checks(user: str, live: bool) -> list[tuple[str, str, str]]:
    checks = [
        ("graphical session is Plasma on Wayland",
         "for s in $(loginctl list-sessions --no-legend | awk '{print $1}'); do "
         "loginctl show-session $s -p Type -p Desktop -p Name; done | tr '\\n' ' '",
         rf"(?=.*Type=wayland)(?=.*Desktop=KDE)(?=.*Name={user})"),
        ("KWin Wayland compositor running", "pgrep -x kwin_wayland >/dev/null && echo yes", r"^yes$"),
        ("Plasma shell running", f"pgrep -u {user} -x plasmashell >/dev/null && echo yes", r"^yes$"),
        ("CLAUDE global theme applied (kdedefaults)", "cat ~/.config/kdedefaults/kdeglobals", r"ColorScheme=ClaudeDark"),
        ("CLAUDE icon theme active", "cat ~/.config/kdedefaults/kdeglobals", r"Theme=ClaudeOS"),
        ("light/dark switch offers the CLAUDE themes",
         SESSION_CONFIG + "kreadconfig6 --file kdeglobals --group KDE --key DefaultLightLookAndFeel; " +
         SESSION_CONFIG + "kreadconfig6 --file kdeglobals --group KDE --key DefaultDarkLookAndFeel",
         r"^org\.claudeos\.desktop\.light\norg\.claudeos\.desktop$"),
        ("no crashed processes (segfaults) in the session", "journalctl -b --no-pager | grep -c 'plasmashell.*SEGV\\|segfault'; true",
         r"^0$"),
        ("Windows-style taskbar: Start, task bar, tray",
         f"grep -cE 'plugin=org.kde.plasma.(kickoff|icontasks|systemtray)$' {APPLETSRC}", r"^[3-9]$"),
        ("taskbar centred (two flexible spacers)",
         f"grep -c 'plugin=org.kde.plasma.panelspacer$' {APPLETSRC}", r"^[2-9]$"),
        ("panel at the bottom edge", f"grep -c '^location=4$' {APPLETSRC}", r"^[1-9]"),
        ("Start button uses the CLAUDE OS icon", f"grep -c 'icon=start-here-claude-os' {APPLETSRC}", r"^[1-9]"),
        ("CLAUDE wallpaper on the desktop", f"grep -c 'wallpapers/ClaudeOS/' {APPLETSRC}", r"^[1-9]"),
        ("notification service available (Plasma)",
         SESSION_ENV + "busctl --user list --no-legend | grep -c '^org.freedesktop.Notifications '", r"^1$"),
        ("PipeWire audio running", "systemctl --user is-active pipewire wireplumber | tr '\\n' ' '",
         r"^active active"),
        ("login screen uses CLAUDE theme", "grep -h '^Current=' /etc/sddm.conf.d/*.conf", r"^Current=claude-os$"),
        ("boot splash is CLAUDE OS", "readlink -f /etc/alternatives/default.plymouth", r"claude-os\.plymouth$"),
        ("sound theme installed", "ls /usr/share/sounds/claude-os/stereo | wc -l", r"^1[0-9]$"),
        ("no telemetry packages", "dpkg -l apport whoopsie popularity-contest 2>/dev/null | grep -c '^ii'; true", r"^0$"),
        ("Flathub configured", "flatpak remotes --system --columns=name", r"^flathub$"),
    ]
    if live:
        checks.append(("live session: no automatic screen lock",
                       "grep -A3 '^\\[Daemon\\]' /etc/xdg/kscreenlockerrc", r"Autolock=false"))
    else:
        checks.append(("installed system keeps normal screen locking",
                       "grep -c '^Autolock=false' /etc/xdg/kscreenlockerrc; "
                       "ls /usr/share/initramfs-tools/scripts/casper-bottom 2>/dev/null | wc -l", r"^0\n0$"))
    initrd = "/cdrom/casper/initrd" if live else "/boot/initrd.img"
    checks.append(("boot splash inside the initramfs",
                   f"lsinitramfs {initrd} 2>/dev/null | grep -c 'plymouth/themes/claude-os/'", r"^[1-9]"))
    return checks


def wait_for_plasma(con, user: str, timeout: int) -> bool:
    out = con.run(
        f"timeout {timeout} bash -c 'until pgrep -u {user} -x plasmashell >/dev/null && "
        f"[ -s {APPLETSRC} ] && grep -q icontasks {APPLETSRC}; do sleep 5; done' && echo READY || echo NOT-READY",
        timeout=timeout + 60)
    return out.strip().endswith("READY") and "NOT-READY" not in out


class ScreenRecorder(threading.Thread):
    """Takes a screenshot every `interval` seconds (boot splash, login, desktop)."""

    def __init__(self, qmp: QMP, outdir: Path, interval: float = 20):
        super().__init__(daemon=True)
        self.qmp, self.outdir, self.interval = qmp, outdir, interval
        self.stop_event = threading.Event()
        self.lock = threading.Lock()
        self.count = 0

    def shot(self, name: str) -> Path | None:
        with self.lock:
            try:
                return self.qmp.screenshot(self.outdir / f"{name}.png")
            except (OSError, RuntimeError, ValueError):
                return None

    def run(self) -> None:
        while not self.stop_event.wait(self.interval):
            self.count += 1
            self.shot(f"timeline-{self.count:03d}")

    def stop(self) -> None:
        self.stop_event.set()
        self.join(timeout=30)
        with self.lock:
            self.qmp.close()


# Same configuration lookup as inside the Plasma session (startplasma puts the
# applied global theme's kdedefaults first).
SESSION_CONFIG = "XDG_CONFIG_DIRS=$HOME/.config/kdedefaults:/etc/xdg "


def check(report: dict, name: str, ok: bool, output: str = "") -> None:
    report["checks"].append({"name": name, "ok": ok, "output": output[-500:]})
    print(f"  {'PASS' if ok else 'FAIL'}  {name}", flush=True)


def wake(rec: ScreenRecorder) -> None:
    """Wake the display if power management turned it off."""
    with rec.lock:
        rec.qmp.key("shift")
    time.sleep(5)


def taskbar_contrast(png: Path) -> int:
    """Brightness range in the middle of the bottom strip of a 1920x1080 screen.
    The centred taskbar icons give ~220; a bare wallpaper gives ~10."""
    from PIL import Image  # python3-pil, see scripts/setup-build-host.sh
    im = Image.open(png).convert("L")
    lo, hi = im.crop((760, 1036, 1160, 1080)).getextrema()
    return hi - lo


def wait_for_taskbar(rec: ScreenRecorder, report: dict, name: str, timeout: int = 900) -> bool:
    """Visual check: the taskbar is actually drawn on screen (not only configured)."""
    deadline = time.monotonic() + timeout
    score = 0
    while time.monotonic() < deadline:
        wake(rec)
        png = rec.shot(name)
        if png and png.exists():
            score = taskbar_contrast(png)
            if score > 100:
                break
        time.sleep(20)
    ok = score > 100
    check(report, "taskbar visible on screen (screenshot)", ok, f"contrast={score}")
    return ok


def visual_tour(con, rec: ScreenRecorder, report: dict, light_theme: bool) -> None:
    """Screenshots of the main surfaces; also proves the light theme switch works."""
    # Keep the screen on and unlocked for the duration of the tour.
    con.run(SESSION_ENV + "(setsid kde-inhibit --power --screenSaver sleep 3600 >/dev/null 2>&1 &)")
    wait_for_taskbar(rec, report, "desktop-dark")
    time.sleep(30)  # let the remaining tray icons settle
    rec.shot("desktop-dark")
    with rec.lock:
        rec.qmp.key("meta_l")                   # open the Start menu
    time.sleep(25)
    rec.shot("start-menu")
    with rec.lock:
        rec.qmp.key("esc")
    time.sleep(5)
    con.run(SESSION_ENV + "notify-send -t 60000 -i dialog-information -a 'CLAUDE OS' "
            "'Welcome to CLAUDE OS' 'Notifications work.'")
    time.sleep(15)
    rec.shot("notification")
    if light_theme:
        # --resetLayout also applies the theme's desktop layout (light wallpaper).
        out = con.run(SESSION_ENV + "plasma-apply-lookandfeel -a org.claudeos.desktop.light --resetLayout "
                      ">/dev/null 2>&1; sleep 60; " + SESSION_CONFIG +
                      "kreadconfig6 --file kdeglobals --group General --key ColorScheme; "
                      f"grep -c 'wallpapers/ClaudeOS-Light/' {APPLETSRC}", timeout=400)
        check(report, "light theme can be applied (CLAUDE Light colours and wallpaper)",
              re.search(r"ClaudeLight\n[1-9]", out) is not None, out)
        wake(rec)
        rec.shot("desktop-light")
        out = con.run(SESSION_ENV + "plasma-apply-lookandfeel -a org.claudeos.desktop --resetLayout "
                      ">/dev/null 2>&1; sleep 60; " + SESSION_CONFIG +
                      "kreadconfig6 --file kdeglobals --group General --key ColorScheme", timeout=400)
        check(report, "switching back to CLAUDE Dark", out.strip().endswith("ClaudeDark"), out)
