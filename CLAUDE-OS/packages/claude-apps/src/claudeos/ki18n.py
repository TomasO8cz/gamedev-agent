"""The KI18n functions (i18n, i18nc, i18np, i18nd, ...) for QML under PySide.

KDE's QML components (Kirigami Addons FormCard, ...) call them as globals; in
C++ apps KLocalizedContext provides them. This object does the same with
gettext, so KDE's own translations from /usr/share/locale are used.
"""
from __future__ import annotations

import gettext
import re

from PySide6.QtCore import QObject, Slot

_ARG = re.compile(r"%(\d+)")
_N = 6  # substitution arguments accepted after the text


def _subst(text: str, args: tuple) -> str:
    vals = [str(a) if not isinstance(a, float) or not a.is_integer() else str(int(a)) for a in args]
    return _ARG.sub(lambda m: vals[int(m.group(1)) - 1] if 0 < int(m.group(1)) <= len(vals) else m.group(0), text)


def _tr(domain: str | None, ctx: str | None, text: str) -> str:
    key = f"{ctx}\x04{text}" if ctx else text
    out = gettext.dgettext(domain, key) if domain else gettext.gettext(key)
    return text if out == key else out


def _trp(domain: str | None, ctx: str | None, sing: str, plur: str, n) -> str:
    n = int(n) if n is not None else 0
    k1, k2 = (f"{ctx}\x04{sing}", f"{ctx}\x04{plur}") if ctx else (sing, plur)
    out = gettext.dngettext(domain, k1, k2, n) if domain else gettext.ngettext(k1, k2, n)
    if out in (k1, k2):
        out = sing if n == 1 else plur
    return out


def _slots(name: str, fixed: int):
    """Slot overloads for `fixed` leading string arguments plus 0.._N values."""
    def deco(fn):
        for extra in range(_N + 1):
            fn = Slot(*([str] * fixed), *(["QVariant"] * extra), result=str, name=name)(fn)
        return fn
    return deco


class KI18nContext(QObject):
    @_slots("i18n", 1)
    def i18n(self, text, *a):
        return _subst(_tr(None, None, text), a)

    @_slots("i18nc", 2)
    def i18nc(self, ctx, text, *a):
        return _subst(_tr(None, ctx, text), a)

    @_slots("i18nd", 2)
    def i18nd(self, dom, text, *a):
        return _subst(_tr(dom, None, text), a)

    @_slots("i18ndc", 3)
    def i18ndc(self, dom, ctx, text, *a):
        return _subst(_tr(dom, ctx, text), a)

    @_slots("i18np", 2)
    def i18np(self, sing, plur, *a):
        n = a[0] if a else 0
        return _subst(_trp(None, None, sing, plur, n), a)

    @_slots("i18ncp", 3)
    def i18ncp(self, ctx, sing, plur, *a):
        n = a[0] if a else 0
        return _subst(_trp(None, ctx, sing, plur, n), a)

    @_slots("i18ndp", 3)
    def i18ndp(self, dom, sing, plur, *a):
        n = a[0] if a else 0
        return _subst(_trp(dom, None, sing, plur, n), a)

    @_slots("i18ndcp", 4)
    def i18ndcp(self, dom, ctx, sing, plur, *a):
        n = a[0] if a else 0
        return _subst(_trp(dom, ctx, sing, plur, n), a)
