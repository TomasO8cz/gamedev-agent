"""Language, formats, time zone and keyboard layouts.

Uses the same files and services as Plasma's own System Settings modules, so
both always show the same state:

* language and formats of the user: ~/.config/plasma-localerc, read by
  startplasma at login (a change needs a new login);
* language of the login screen and new users: /etc/locale.conf through
  systemd-localed (`localectl`, polkit asks for an administrator);
* time zone: systemd-timedated (`timedatectl`, polkit);
* keyboard layouts: ~/.config/kxkbrc, read by KWin; applied at once.
"""
from __future__ import annotations

import os
import re
from pathlib import Path

from . import have, run
from .i18n import _

# Languages offered for the desktop. Each needs its translations installed and
# its locale generated in the image (core/hooks/chroot/61-locale.sh).
LANGUAGES = {
    "en_US": {"name": "English", "locale": "en_US.UTF-8", "language": "en_US"},
    "cs_CZ": {"name": "Čeština", "locale": "cs_CZ.UTF-8", "language": "cs"},
}
# Regional formats (dates, numbers, currency, measurement units).
FORMATS = {
    "cs_CZ": "Czechia (24 h, 1 234,50 Kč, dd. mm. yyyy)",
    "en_US": "United States (12 h, $1,234.50, mm/dd/yyyy)",
    "en_GB": "United Kingdom (24 h, £1,234.50, dd/mm/yyyy)",
}
# A curated choice of layouts; System Settings offers all of them.
LAYOUTS = {
    "us": "English (US)",
    "cz": "Czech",
    "cz(qwerty)": "Czech (QWERTY)",
    "cz(winkeys)": "Czech (QWERTZ, Windows)",
    "cz(winkeys-qwerty)": "Czech (QWERTY, Windows)",
    "sk": "Slovak",
    "gb": "English (UK)",
    "de": "German",
}
SWITCH_KEYS = {
    "grp:alt_shift_toggle": "Alt+Shift",
    "grp:win_space_toggle": "Meta+Space",
    "grp:ctrl_shift_toggle": "Ctrl+Shift",
    "grp:shifts_toggle": "Both Shift keys",
    "": "No key (use the panel indicator)",
}
LOCALERC = "plasma-localerc"
KXKBRC = "kxkbrc"


def _read(file: str, group: str, key: str, default: str = "") -> str:
    return run(["kreadconfig6", "--file", file, "--group", group, "--key", key, "--default", default],
               timeout=10).strip()


def _write(file: str, group: str, key: str, value: str) -> None:
    run(["kwriteconfig6", "--notify", "--file", file, "--group", group, "--key", key, value], timeout=10)


def _system_locale() -> str:
    for f in ("/etc/locale.conf", "/etc/default/locale"):
        try:
            m = re.search(r'^LANG="?([^"\n]+)"?', Path(f).read_text(), re.M)
        except OSError:
            continue
        if m:
            return m.group(1)
    return "C.UTF-8"


def _locale_key(value: str) -> str:
    """'cs_CZ.UTF-8', 'cs', 'cs:en_US' -> 'cs_CZ'; unknown -> ''."""
    first = value.split(":")[0].split(".")[0]
    for key, lang in LANGUAGES.items():
        if first in (key, lang["language"]):
            return key
    return first if first in FORMATS else ""


def available_locales() -> set[str]:
    """Generated locales, normalised like 'cs_CZ.UTF-8'."""
    out = run(["locale", "-a"], timeout=10, check=False)
    norm = set()
    for line in out.split():
        m = re.match(r"^([a-z]{2,3}_[A-Z]{2})\.(utf8|UTF-8)$", line)
        if m:
            norm.add(m.group(1) + ".UTF-8")
    return norm


def timezone() -> str:
    if have("timedatectl"):
        tz = run(["timedatectl", "show", "--property=Timezone", "--value"], timeout=15, check=False).strip()
        if tz:
            return tz
    try:
        tz = os.readlink("/etc/localtime").split("zoneinfo/", 1)[1]
    except (OSError, IndexError):
        return "UTC"
    return "UTC" if tz in ("Etc/UTC", "UCT", "Zulu", "Etc/Zulu") else tz


def timezones() -> list[str]:
    """Time zones from tzdata (no running services needed), sorted, plus UTC."""
    zones = set()
    for tab in ("/usr/share/zoneinfo/tzdata.zi",):
        try:
            for line in Path(tab).read_text().splitlines():
                parts = line.split()
                if len(parts) >= 2 and parts[0] in ("Z", "L"):  # zone or link
                    name = parts[1] if parts[0] == "Z" else parts[2]
                    if "/" in name and not name.startswith(("Etc/", "SystemV/", "US/", "posix", "right")):
                        zones.add(name)
        except OSError:
            pass
    if not zones and have("timedatectl"):
        zones = {z for z in run(["timedatectl", "list-timezones"], timeout=15, check=False).split() if "/" in z}
    return sorted(zones) + ["UTC"]


def keyboard() -> dict:
    layouts = [x for x in _read(KXKBRC, "Layout", "LayoutList").split(",") if x]
    variants = _read(KXKBRC, "Layout", "VariantList").split(",")
    full = [f"{l}({variants[i]})" if i < len(variants) and variants[i] else l for i, l in enumerate(layouts)]
    options = [o for o in _read(KXKBRC, "Layout", "Options").split(",") if o]
    switch = next((o for o in options if o.startswith("grp:")), "")
    used = _read(KXKBRC, "Layout", "Use", "false") == "true"
    return {"layouts": full if used and full else ["us"], "configured": used and bool(full),
            "switch": switch, "choices": {k: _(v) for k, v in LAYOUTS.items()},
            "switch_choices": {k: _(v) for k, v in SWITCH_KEYS.items()}}


def state() -> dict:
    lang_env = _read(LOCALERC, "Translations", "LANGUAGE") or os.environ.get("LANGUAGE", "") \
        or os.environ.get("LANG", "")
    formats_env = _read(LOCALERC, "Formats", "LANG") or os.environ.get("LANG", "")
    system = _system_locale()
    return {
        "language": _locale_key(lang_env) or "en_US",
        "formats": _locale_key(formats_env) or "en_US",
        "running_language": _locale_key(os.environ.get("LANGUAGE", "") or os.environ.get("LANG", "")) or "en_US",
        "system_language": _locale_key(system) or "en_US",
        "languages": {k: v["name"] for k, v in LANGUAGES.items()},
        "formats_choices": {k: _(v) for k, v in FORMATS.items()},
        "missing_locales": sorted({v["locale"] for v in LANGUAGES.values()} - available_locales()),
        "timezone": timezone(),
        "keyboard": keyboard(),
    }


def set_language(lang: str, formats: str | None = None) -> dict:
    """The user's desktop language (and, if given, formats). Applies at the next login."""
    if lang not in LANGUAGES:
        raise ValueError(f"unknown language {lang!r}; choose from {', '.join(LANGUAGES)}")
    L = LANGUAGES[lang]
    # English stays the fallback for anything not translated.
    _write(LOCALERC, "Translations", "LANGUAGE", L["language"] if lang == "en_US" else f"{L['language']}:en_US")
    if formats is not None:
        set_formats(formats)
    res = state()
    res["relogin_needed"] = res["language"] != res["running_language"]
    return res


def set_formats(fmt: str) -> dict:
    if fmt not in FORMATS:
        raise ValueError(f"unknown formats {fmt!r}; choose from {', '.join(FORMATS)}")
    _write(LOCALERC, "Formats", "LANG", f"{fmt}.UTF-8")
    res = state()
    res["relogin_needed"] = True
    return res


def set_system_language(lang: str) -> dict:
    """Login screen and new users (systemd-localed asks for an administrator)."""
    if lang not in LANGUAGES:
        raise ValueError(f"unknown language {lang!r}")
    L = LANGUAGES[lang]
    args = [f"LANG={L['locale']}"]
    if lang != "en_US":
        args.append(f"LANGUAGE={L['language']}:en_US")
    run(["localectl", "set-locale", *args], timeout=120)
    return state()


def set_timezone(tz: str) -> dict:
    if not re.fullmatch(r"[A-Za-z0-9_+\-]+(/[A-Za-z0-9_+\-]+)*", tz) or tz not in timezones():
        raise ValueError(f"unknown time zone {tz!r}")
    run(["timedatectl", "set-timezone", tz], timeout=120)
    return state()


def _split(layout: str) -> tuple[str, str]:
    m = re.fullmatch(r"([a-z]{2,3})(?:\(([A-Za-z0-9_-]+)\))?", layout)
    if not m:
        raise ValueError(f"bad layout {layout!r}")
    return m.group(1), m.group(2) or ""


def set_keyboard(layouts: list[str], switch: str = "grp:alt_shift_toggle") -> dict:
    """Keyboard layouts in order (the first is the default) and the switching key."""
    layouts = list(dict.fromkeys(layouts))  # unique, keep order
    if not 1 <= len(layouts) <= 4:
        raise ValueError("choose one to four layouts")
    for l in layouts:
        if l not in LAYOUTS:
            raise ValueError(f"unknown layout {l!r}")
    if switch not in SWITCH_KEYS:
        raise ValueError(f"unknown switching key {switch!r}")
    parts = [_split(l) for l in layouts]
    # Keep options that are not about switching (e.g. Caps Lock behaviour).
    other = [o for o in _read(KXKBRC, "Layout", "Options").split(",") if o and not o.startswith("grp:")]
    options = other + ([switch] if switch and len(layouts) > 1 else [])
    _write(KXKBRC, "Layout", "Use", "true")
    _write(KXKBRC, "Layout", "LayoutList", ",".join(p[0] for p in parts))
    _write(KXKBRC, "Layout", "VariantList", ",".join(p[1] for p in parts))
    _write(KXKBRC, "Layout", "DisplayNames", ",".join("" for _ in parts))
    _write(KXKBRC, "Layout", "ResetOldOptions", "true")
    _write(KXKBRC, "Layout", "Options", ",".join(options))
    _reload_keyboard()
    return state()


def _reload_keyboard() -> None:
    """Tell KWin to re-read kxkbrc (the signal System Settings sends)."""
    if have("dbus-send"):
        run(["dbus-send", "--session", "--type=signal", "/Layouts", "org.kde.keyboard.reloadConfig"],
            timeout=10, check=False)


def active_layouts() -> list[str]:
    """Layouts KWin is using right now (for tests and the status line)."""
    if not have("qdbus6"):
        return []
    out = run(["qdbus6", "--literal", "org.kde.keyboard", "/Layouts", "org.kde.KeyboardLayouts.getLayoutsList"],
              timeout=10, check=False)
    # [Argument: a(sss) {[Argument: (sss) "us", "", "English (US)"], ...}]: the short names
    return re.findall(r'\(sss\) "([a-z]{2,3})"', out)
