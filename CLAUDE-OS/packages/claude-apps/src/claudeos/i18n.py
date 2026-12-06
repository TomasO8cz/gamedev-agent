"""Translations of the CLAUDE apps (gettext domain "claude-os").

The catalogue comes from po/<lang>.po, compiled to
/usr/share/locale/<lang>/LC_MESSAGES/claude-os.mo by build.sh. The language
follows LANGUAGE / LC_ALL / LC_MESSAGES / LANG like every gettext program, so
the Plasma language setting applies. Untranslated text stays English.
"""
from __future__ import annotations

import gettext
import os

DOMAIN = "claude-os"
LOCALEDIR = os.environ.get("CLAUDEOS_LOCALEDIR", "/usr/share/locale")
_catalog: gettext.NullTranslations | None = None


def catalog() -> gettext.NullTranslations:
    global _catalog
    if _catalog is None:
        _catalog = gettext.translation(DOMAIN, LOCALEDIR, fallback=True)
    return _catalog


def reset() -> None:
    """Forget the loaded catalogue (tests change the environment)."""
    global _catalog
    _catalog = None


def _(text: str) -> str:
    return catalog().gettext(text)
