"""Minimal QEMU Machine Protocol (QMP) client: screenshots and keyboard input.

Used by the VM tests to capture what is on the virtual screen (PNG) and to type
into graphical programs such as the SDDM login screen.
"""
from __future__ import annotations

import json
import socket
import time
from pathlib import Path

# US layout: character -> (qcode, shift)
_KEYS: dict[str, tuple[str, bool]] = {}
for c in "abcdefghijklmnopqrstuvwxyz":
    _KEYS[c] = (c, False)
    _KEYS[c.upper()] = (c, True)
for c in "0123456789":
    _KEYS[c] = (c, False)
_KEYS.update({
    " ": ("spc", False), "-": ("minus", False), "_": ("minus", True), "=": ("equal", False),
    "+": ("equal", True), ".": ("dot", False), ",": ("comma", False), "/": ("slash", False),
    "!": ("1", True), "@": ("2", True), "#": ("3", True), "\n": ("ret", False),
})


class QMP:
    def __init__(self, path: Path, timeout: float = 60):
        deadline = time.monotonic() + timeout
        while True:
            try:
                self.sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
                self.sock.connect(str(path))
                break
            except OSError:
                if time.monotonic() > deadline:
                    raise
                time.sleep(0.5)
        self.sock.settimeout(120)
        self.file = self.sock.makefile("rw", encoding="utf-8")
        json.loads(self.file.readline())  # greeting
        self.execute("qmp_capabilities")

    def execute(self, cmd: str, **args) -> dict:
        self.file.write(json.dumps({"execute": cmd, "arguments": args} if args else {"execute": cmd}) + "\n")
        self.file.flush()
        while True:
            msg = json.loads(self.file.readline())
            if "return" in msg:
                return msg["return"]
            if "error" in msg:
                raise RuntimeError(f"QMP {cmd}: {msg['error']}")
            # asynchronous events are ignored

    def screenshot(self, path: Path) -> Path:
        self.execute("screendump", filename=str(path), format="png")
        return path

    def key(self, qcode: str, shift: bool = False) -> None:
        keys = [{"type": "qcode", "data": "shift"}] if shift else []
        keys.append({"type": "qcode", "data": qcode})
        self.execute("send-key", keys=keys, **{"hold-time": 60})
        time.sleep(0.12)

    def type(self, text: str) -> None:
        for ch in text:
            qcode, shift = _KEYS[ch]
            self.key(qcode, shift)

    def close(self) -> None:
        for f in (self.file, self.sock):  # the VM may already be gone
            try:
                f.close()
            except OSError:
                pass
