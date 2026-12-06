"""CLAUDE OS applications and system helpers.

Backend modules (sysinfo, monitor, updates, profiles, display, appearance,
drivers, gaming, ai) are plain Python without Qt so they can be unit-tested
and used from the command line. `claudeos.ui` puts the QML front ends on top.
"""
from __future__ import annotations

import json
import os
import shutil
import subprocess
from pathlib import Path

__version__ = "0.4.0"

STATE_DIR = Path(os.environ.get("XDG_STATE_HOME", Path.home() / ".local/state")) / "claude-os"
CONFIG_DIR = Path(os.environ.get("XDG_CONFIG_HOME", Path.home() / ".config")) / "claude-os"


class ToolMissing(RuntimeError):
    """A command-line tool the feature relies on is not installed."""


def run(cmd: list[str], timeout: float = 60, check: bool = True, env: dict | None = None,
        input: str | None = None) -> str:
    """Run a command and return stdout (C locale, so output can be parsed)."""
    if not cmd[0].startswith("/"):
        exe = which(cmd[0])
        if exe is None:
            raise ToolMissing(f"{cmd[0]} is not installed")
        cmd = [exe, *cmd[1:]]
    e = dict(os.environ, LC_ALL="C.UTF-8", LANG="C.UTF-8")
    if env:
        e.update(env)
    p = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout, env=e, input=input)
    if check and p.returncode != 0:
        raise RuntimeError(f"{' '.join(cmd)} failed ({p.returncode}): {(p.stderr or p.stdout).strip()[-500:]}")
    return p.stdout


def which(cmd: str) -> str | None:
    """Like shutil.which, also finding /usr/games (Steam, gamemoderun, gamescope)."""
    return shutil.which(cmd) or shutil.which(cmd, path="/usr/games")


def have(cmd: str) -> bool:
    return which(cmd) is not None


def read_kv(path: str | Path) -> dict[str, str]:
    """Parse KEY=value files such as os-release (quotes removed)."""
    out: dict[str, str] = {}
    try:
        for line in Path(path).read_text().splitlines():
            line = line.strip()
            if not line or line.startswith("#") or "=" not in line:
                continue
            k, v = line.split("=", 1)
            out[k.strip()] = v.strip().strip('"').strip("'")
    except OSError:
        pass
    return out


def dumps(obj) -> str:
    return json.dumps(obj, indent=2, ensure_ascii=False, default=str)
