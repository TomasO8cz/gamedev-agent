"""Theme (dark / light / automatic), animations and transparency for the current user.

Uses Plasma's own tools and configuration keys, so System Settings shows the
same state and every change can be undone there.
"""
from __future__ import annotations

from pathlib import Path

from . import have, run

THEMES = {"dark": "org.claudeos.desktop", "light": "org.claudeos.desktop.light"}
WALLPAPERS = {"dark": "/usr/share/wallpapers/ClaudeOS", "light": "/usr/share/wallpapers/ClaudeOS-Light"}
APPLETSRC = Path.home() / ".config/plasma-org.kde.plasma.desktop-appletsrc"
DEFAULT_ANIMATION = 0.75


def _read(file: str, group: str, key: str, default: str = "") -> str:
    return run(["kreadconfig6", "--file", file, "--group", group, "--key", key, "--default", default],
               timeout=10).strip()


def _write(file: str, group: str, key: str, value: str | bool) -> None:
    """kwriteconfig6 with --notify, so running Plasma/KWin/apps pick the change up."""
    typed = ["--type", "bool", "true" if value else "false"] if isinstance(value, bool) else [str(value)]
    run(["kwriteconfig6", "--notify", "--file", file, "--group", group, "--key", key, *typed], timeout=10)


def _kwin_reconfigure() -> None:
    if have("qdbus6"):
        run(["qdbus6", "org.kde.KWin", "/KWin", "reconfigure"], check=False, timeout=15)


def state() -> dict:
    lnf = _read("kdeglobals", "KDE", "LookAndFeelPackage", THEMES["dark"])
    auto = _read("kdeglobals", "KDE", "AutomaticLookAndFeel", "false") == "true"
    factor = float(_read("kdeglobals", "KDE", "AnimationDurationFactor", str(DEFAULT_ANIMATION)) or 1)
    blur = _read("kwinrc", "Plugins", "blurEnabled", "true") == "true"
    theme = "auto" if auto else ("light" if lnf == THEMES["light"] else "dark" if lnf == THEMES["dark"] else "other")
    return {"theme": theme, "look_and_feel": lnf, "animations": factor > 0, "animation_factor": factor,
            "transparency": blur, "claude_wallpaper": _uses_claude_wallpaper()}


def _uses_claude_wallpaper() -> bool:
    try:
        text = APPLETSRC.read_text()
    except OSError:
        return True
    return "wallpapers/ClaudeOS" in text or "Image=" not in text


def set_theme(mode: str) -> dict:
    """mode: dark, light or auto (follows the time of day, Plasma's automatic switch)."""
    if mode not in ("dark", "light", "auto"):
        raise ValueError(f"unknown theme {mode!r}")
    _write("kdeglobals", "KDE", "DefaultDarkLookAndFeel", THEMES["dark"])
    _write("kdeglobals", "KDE", "DefaultLightLookAndFeel", THEMES["light"])
    if mode == "auto":
        _write("kdeglobals", "KDE", "AutomaticLookAndFeel", True)
        return state()
    _write("kdeglobals", "KDE", "AutomaticLookAndFeel", False)
    keep_wallpaper = not _uses_claude_wallpaper()
    run(["plasma-apply-lookandfeel", "--apply", THEMES[mode]], timeout=180, check=False)
    # The CLAUDE wallpaper follows the theme; a wallpaper the user picked stays.
    if not keep_wallpaper and have("plasma-apply-wallpaperimage"):
        run(["plasma-apply-wallpaperimage", WALLPAPERS[mode]], timeout=60, check=False)
    return state()


def set_animations(enabled: bool) -> dict:
    _write("kdeglobals", "KDE", "AnimationDurationFactor", str(DEFAULT_ANIMATION if enabled else 0))
    _kwin_reconfigure()
    return state()


def set_transparency(enabled: bool) -> dict:
    """Blur and translucency effects (KWin) plus the panel's opacity (Plasma)."""
    for effect in ("blur", "contrast"):
        _write("kwinrc", "Plugins", f"{effect}Enabled", bool(enabled))
    _kwin_reconfigure()
    _plasma_script("panels().forEach(function (p) { p.opacity = '%s'; });"
                   % ("adaptive" if enabled else "opaque"))
    return state()


def _plasma_script(js: str) -> None:
    try:
        import dbus
        obj = dbus.SessionBus().get_object("org.kde.plasmashell", "/PlasmaShell")
        obj.evaluateScript(js, dbus_interface="org.kde.PlasmaShell")
    except Exception:
        pass  # Plasma not running (e.g. tests without a session): the KWin part still applies
