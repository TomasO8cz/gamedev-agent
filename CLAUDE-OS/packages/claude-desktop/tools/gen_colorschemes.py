#!/usr/bin/env python3
"""Generate KDE colour schemes (ClaudeDark, ClaudeLight) from branding/palette.json.

Usage: gen_colorschemes.py PALETTE.json OUTDIR
"""
import json
import sys
from pathlib import Path


def rgb(h: str) -> str:
    h = h.lstrip("#")
    return ",".join(str(int(h[i:i + 2], 16)) for i in (0, 2, 4))


def mix(a: str, b: str, t: float) -> str:
    """Blend hex colour a toward b by t (0..1)."""
    a, b = a.lstrip("#"), b.lstrip("#")
    out = [round(int(a[i:i + 2], 16) * (1 - t) + int(b[i:i + 2], 16) * t) for i in (0, 2, 4)]
    return "#" + "".join(f"{v:02X}" for v in out)


def section(bg: str, bg_alt: str, fg: str, p: dict, fg_inactive: str | None = None) -> dict:
    return {
        "BackgroundNormal": rgb(bg), "BackgroundAlternate": rgb(bg_alt),
        "DecorationFocus": rgb(p["accent"]), "DecorationHover": rgb(p["accent_hover"]),
        "ForegroundNormal": rgb(fg), "ForegroundInactive": rgb(fg_inactive or p["text_muted"]),
        "ForegroundActive": rgb(p["accent_hover"]), "ForegroundLink": rgb(p["link"]),
        "ForegroundVisited": rgb(p["visited"]), "ForegroundNegative": rgb(p["negative"]),
        "ForegroundNeutral": rgb(p["neutral"]), "ForegroundPositive": rgb(p["positive"]),
    }


def scheme(name: str, ident: str, p: dict, dark: bool) -> str:
    view_bg = mix(p["background"], p["surface"], 0.45) if dark else p["surface"]
    s = {
        "Colors:Window": section(p["surface"], p["surface_alt"], p["text"], p),
        "Colors:View": section(view_bg, mix(view_bg, p["surface_alt"], 0.5), p["text"], p),
        "Colors:Button": section(p["surface_alt"], mix(p["surface_alt"], p["border"], 0.5), p["text"], p),
        "Colors:Selection": section(p["accent"], p["accent_hover"], "#FFFFFF", p, fg_inactive="#DBEAFE"),
        "Colors:Tooltip": section(p["surface_alt"], p["surface"], p["text"], p),
        "Colors:Complementary": section(p["background"], p["surface"], p["text"] if dark else "#E6EDF7", p),
        "Colors:Header": section(p["header"], p["surface"], p["text"], p),
        "Colors:Header][Inactive": section(p["surface"], p["header"], p["text"], p),
    }
    if not dark:  # light Complementary area (e.g. lock screen panels) stays dark
        s["Colors:Complementary"] = section("#121826", "#1A2232", "#E6EDF7", p)
    lines = []
    for eff, vals in {
        "ColorEffects:Disabled": dict(ChangeSelectionColor="", Color="56,56,56", ColorAmount="0", ColorEffect="0",
                                      ContrastAmount="0.65", ContrastEffect="1", Enable="", IntensityAmount="0.1",
                                      IntensityEffect="2"),
        "ColorEffects:Inactive": dict(ChangeSelectionColor="true", Color="112,111,110", ColorAmount="0.025",
                                      ColorEffect="2", ContrastAmount="0.1", ContrastEffect="2", Enable="false",
                                      IntensityAmount="0", IntensityEffect="0"),
    }.items():
        lines.append(f"[{eff}]")
        lines += [f"{k}={v}" for k, v in vals.items()]
        lines.append("")
    for sec, vals in s.items():
        lines.append(f"[{sec}]")
        lines += [f"{k}={v}" for k, v in vals.items()]
        lines.append("")
    lines += ["[General]", f"ColorScheme={ident}", f"Name={name}", "shadeSortColumn=true", "",
              "[KDE]", "contrast=4", "",
              "[WM]",
              f"activeBackground={rgb(p['header'])}", f"activeBlend={rgb(p['text'])}",
              f"activeForeground={rgb(p['text'])}", f"inactiveBackground={rgb(p['surface'])}",
              f"inactiveBlend={rgb(p['text_muted'])}", f"inactiveForeground={rgb(p['text_muted'])}", ""]
    return "\n".join(lines)


def main() -> None:
    palette = json.loads(Path(sys.argv[1]).read_text())
    out = Path(sys.argv[2])
    out.mkdir(parents=True, exist_ok=True)
    (out / "ClaudeDark.colors").write_text(scheme("CLAUDE Dark", "ClaudeDark", palette["dark"], True))
    (out / "ClaudeLight.colors").write_text(scheme("CLAUDE Light", "ClaudeLight", palette["light"], False))


if __name__ == "__main__":
    main()
