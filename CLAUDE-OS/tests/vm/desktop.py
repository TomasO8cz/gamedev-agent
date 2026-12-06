"""CLAUDE Desktop checks shared by the live boot test and the installation test.

All checks run through the serial console as the logged-in desktop user; the
screenshots come from QMP. They verify real state (processes, sessions, the
user's Plasma configuration written at first login), not just installed files.
"""
from __future__ import annotations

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
            except (OSError, RuntimeError):
                return None

    def run(self) -> None:
        while not self.stop_event.wait(self.interval):
            self.count += 1
            self.shot(f"timeline-{self.count:03d}")

    def stop(self) -> None:
        self.stop_event.set()


def visual_tour(con, rec: ScreenRecorder, report: dict, light_theme: bool) -> None:
    """Screenshots of the main surfaces; also proves the light theme switch works."""
    time.sleep(45)  # let the desktop settle (software rendering)
    rec.shot("desktop-dark")
    with rec.lock:
        rec.qmp.key("meta_l")                   # open the Start menu
    time.sleep(25)
    rec.shot("start-menu")
    with rec.lock:
        rec.qmp.key("esc")
    time.sleep(5)
    con.run(SESSION_ENV + "notify-send -a 'CLAUDE OS' 'Welcome to CLAUDE OS' 'Notifications work.'")
    time.sleep(15)
    rec.shot("notification")
    if light_theme:
        out = con.run(SESSION_ENV + "plasma-apply-lookandfeel -a org.claudeos.desktop.light 2>&1; sleep 30; "
                      "kreadconfig6 --file kdeglobals --group General --key ColorScheme", timeout=300)
        report["checks"].append({"name": "light theme can be applied (CLAUDE Light)",
                                 "ok": out.strip().endswith("ClaudeLight"), "output": out[-300:]})
        print(f"  {'PASS' if out.strip().endswith('ClaudeLight') else 'FAIL'}  light theme can be applied", flush=True)
        rec.shot("desktop-light")
        con.run(SESSION_ENV + "plasma-apply-lookandfeel -a org.claudeos.desktop 2>&1; sleep 20", timeout=300)
