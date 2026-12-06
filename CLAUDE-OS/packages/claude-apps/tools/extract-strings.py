#!/usr/bin/env python3
"""Collect translatable strings: qsTr("...") in QML, _("...") in Python and
the app titles and region labels. Writes po/claude-os.pot (sorted, unique).

    tools/extract-strings.py            # write the template
    tools/extract-strings.py --check po/cs.po   # list untranslated strings, exit 1
"""
import ast
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
QSTR = re.compile(r'qsTr\(\s*"((?:[^"\\]|\\.)*)"\s*\)')


def unquote(s: str) -> str:
    return ast.literal_eval('"' + s + '"')


def strings() -> list[str]:
    found: dict[str, str] = {}
    for qml in sorted((ROOT / "qml").rglob("*.qml")):
        for m in QSTR.finditer(qml.read_text()):
            found.setdefault(unquote(m.group(1)), str(qml.relative_to(ROOT)))
    for py in sorted((ROOT / "src").rglob("*.py")):
        tree = ast.parse(py.read_text())
        for node in ast.walk(tree):
            if isinstance(node, ast.Call) and getattr(node.func, "id", "") == "_" and node.args \
                    and isinstance(node.args[0], ast.Constant) and isinstance(node.args[0].value, str):
                found.setdefault(node.args[0].value, str(py.relative_to(ROOT)))
    sys.path.insert(0, str(ROOT / "src"))
    from claudeos import region  # noqa: E402
    # App titles: the APPS table in ui.py (read without importing Qt).
    for node in ast.walk(ast.parse((ROOT / "src/claudeos/ui.py").read_text())):
        if isinstance(node, ast.Assign) and getattr(node.targets[0], "id", "") == "APPS":
            for title, _id in ast.literal_eval(node.value).values():
                found.setdefault(title, "src/claudeos/ui.py")
    for table in (region.LAYOUTS, region.SWITCH_KEYS, region.FORMATS):
        for v in table.values():
            found.setdefault(v, "src/claudeos/region.py")
    return sorted(found)


def po_escape(s: str) -> str:
    return s.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n")


def read_po(path: Path) -> dict[str, str]:
    import sys as _s
    _s.path.insert(0, str(ROOT / "tools"))
    from po2mo import parse  # noqa: E402
    return parse(path.read_text())


if __name__ == "__main__":
    all_strings = strings()
    if len(sys.argv) == 3 and sys.argv[1] == "--check":
        tr = read_po(Path(sys.argv[2]))
        missing = [s for s in all_strings if not tr.get(s)]
        unused = [s for s in tr if s and s not in all_strings]
        for s in missing:
            print("untranslated:", s)
        for s in unused:
            print("unused:", s)
        sys.exit(1 if missing else 0)
    out = ['msgid ""', 'msgstr ""', '"Content-Type: text/plain; charset=UTF-8\\n"', ""]
    for s in all_strings:
        out += [f'msgid "{po_escape(s)}"', 'msgstr ""', ""]
    (ROOT / "po" / "claude-os.pot").write_text("\n".join(out))
    print(len(all_strings), "strings")
