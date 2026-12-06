#!/usr/bin/env python3
"""Compile a .po file to a GNU .mo catalogue (no gettext tools needed).

    tools/po2mo.py po/cs.po out/claude-os.mo

Supports what the CLAUDE apps use: msgid/msgstr with continuation lines and
the header entry. Empty and fuzzy translations are left out.
"""
import ast
import struct
import sys


def parse(text: str) -> dict[str, str]:
    entries: dict[str, str] = {}
    msgid = msgstr = None
    cur = None
    fuzzy = False

    def flush():
        nonlocal msgid, msgstr, fuzzy
        if msgid is not None and msgstr is not None and (msgstr or msgid == "") and not fuzzy:
            entries[msgid] = msgstr
        msgid = msgstr = None
        fuzzy = False

    for raw in text.splitlines():
        line = raw.strip()
        if line.startswith("#,") and "fuzzy" in line:
            flush()
            fuzzy = True
        elif line.startswith("#") or not line:
            if not line:
                continue
        elif line.startswith("msgid "):
            if msgid is not None:
                f = fuzzy
                flush()
                fuzzy = f
            msgid = ast.literal_eval(line[6:])
            cur = "id"
        elif line.startswith("msgstr "):
            msgstr = ast.literal_eval(line[7:])
            cur = "str"
        elif line.startswith('"'):
            s = ast.literal_eval(line)
            if cur == "id":
                msgid += s
            elif cur == "str":
                msgstr += s
    flush()
    return entries


def compile_mo(entries: dict[str, str]) -> bytes:
    keys = sorted(entries)
    ids = b"".join(k.encode() + b"\0" for k in keys)
    strs = b"".join(entries[k].encode() + b"\0" for k in keys)
    n = len(keys)
    header = 7 * 4
    koff = header
    voff = koff + n * 8
    ids_start = voff + n * 8
    strs_start = ids_start + len(ids)
    ktable, vtable = [], []
    o = 0
    for k in keys:
        b = k.encode()
        ktable.append((len(b), ids_start + o))
        o += len(b) + 1
    o = 0
    for k in keys:
        b = entries[k].encode()
        vtable.append((len(b), strs_start + o))
        o += len(b) + 1
    out = struct.pack("<7I", 0x950412DE, 0, n, koff, voff, 0, 0)
    out += b"".join(struct.pack("<2I", *x) for x in ktable)
    out += b"".join(struct.pack("<2I", *x) for x in vtable)
    return out + ids + strs


if __name__ == "__main__":
    src, dst = sys.argv[1:3]
    with open(src, encoding="utf-8") as f:
        entries = parse(f.read())
    with open(dst, "wb") as f:
        f.write(compile_mo(entries))
