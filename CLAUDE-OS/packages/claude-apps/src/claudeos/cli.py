"""Command-line front ends to the same backend the apps use.

    claude-profile [list|get|set NAME|restore]
    claude-sysinfo [--json]
"""
from __future__ import annotations

import argparse
import sys

from . import dumps, profiles, sysinfo


def profile_main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(prog="claude-profile", description="CLAUDE OS performance profiles")
    sub = ap.add_subparsers(dest="cmd")
    sub.add_parser("list", help="list the profiles")
    sub.add_parser("get", help="show the active profile (default)")
    s = sub.add_parser("set", help="switch profile")
    s.add_argument("name", choices=list(profiles.PROFILES))
    sub.add_parser("restore", help="re-apply the saved profile (run at login)")
    ap.add_argument("--json", action="store_true")
    a = ap.parse_args(argv)
    if a.cmd == "list":
        cur = profiles.current()["profile"]
        for k, v in profiles.PROFILES.items():
            print(f"{'*' if k == cur else ' '} {k:13} {v['label']}")
        return 0
    if a.cmd == "set":
        res = profiles.apply(a.name)
    elif a.cmd == "restore":
        res = profiles.restore()
    else:
        res = profiles.current()
    if a.json:
        print(dumps(res))
    else:
        print(f"profile: {res['profile']}  power: {res.get('ppd') or 'n/a'}  gamemode: {res.get('gamemode')}")
        for n in res.get("notes", []):
            print(f"note: {n}", file=sys.stderr)
    return 0


def sysinfo_main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(prog="claude-sysinfo", description="CLAUDE OS system summary")
    ap.add_argument("--json", action="store_true")
    a = ap.parse_args(argv)
    s = sysinfo.summary()
    if a.json:
        print(dumps(s))
        return 0
    print(f"OS:        {s['os']['name']}  (kernel {s['os']['kernel']})")
    c = s["cpu"]
    print(f"CPU:       {c['model']}  {c['cores']} cores / {c['threads']} threads  {c.get('x86_64_level', '')}")
    print(f"Memory:    {s['memory']['total'] / 1e9:.1f} GB")
    for g in s["gpus"]:
        print(f"Graphics:  {g.get('name') or g['vendor']}  driver {g.get('driver') or 'none'}")
    print(f"Firmware:  {s['firmware']}  Secure Boot {s['secure_boot']}")
    d = s["disk"]
    print(f"Disk /:    {d['free'] / 1e9:.1f} GB free of {d['total'] / 1e9:.1f} GB")
    return 0
