"""Client side of the optional Claude AI service (package claude-ai).

The service runs as the system user `claude-ai`, holds the API key and is the
only part that talks to the network. Apps reach it over a UNIX socket. States:

* not installed: the claude-ai package is absent;
* blocked (default): service masked and an nftables rule rejects all traffic
  of the claude-ai user, so even a started copy could not reach the network;
* off: service stopped and disabled, not blocked;
* enabled: service running.

Switching state, storing or deleting the key goes through
/usr/lib/claude-ai/claude-ai-admin via pkexec (administrator password).
Each user must also give their own consent before their questions are sent;
the client refuses to send without it.
"""
from __future__ import annotations

import json
import socket
import subprocess
from pathlib import Path

from . import CONFIG_DIR, run

ADMIN = "/usr/lib/claude-ai/claude-ai-admin"
SOCKET = "/run/claude-ai/ai.sock"
ETC = Path("/etc/claude-os/ai")
CONSENT = CONFIG_DIR / "ai.json"
MAX_PROMPT = 20000


def installed() -> bool:
    return Path(ADMIN).exists()


def _config() -> dict:
    try:
        return json.loads((ETC / "config.json").read_text())
    except (OSError, ValueError):
        return {}


def _unit_state() -> str:
    p = subprocess.run(["systemctl", "is-enabled", "claude-ai.service"], capture_output=True, text=True)
    return p.stdout.strip() or "unknown"


def _consent() -> bool:
    try:
        return json.loads(CONSENT.read_text()).get("consent") is True
    except (OSError, ValueError):
        return False


def status() -> dict:
    if not installed():
        return {"installed": False, "state": "absent"}
    blocked = (ETC / "disabled").exists()
    unit = _unit_state()
    state = "blocked" if blocked else "enabled" if unit == "enabled" else "off"
    return {"installed": True, "state": state, "unit": unit, "has_key": (ETC / "api-key").exists(),
            "model": _config().get("model", ""), "consent": _consent(),
            "socket": Path(SOCKET).exists()}


def set_consent(consent: bool) -> dict:
    CONSENT.parent.mkdir(parents=True, exist_ok=True)
    CONSENT.write_text(json.dumps({"consent": bool(consent)}) + "\n")
    return status()


def admin(action: str, key: str | None = None) -> dict:
    if action not in ("enable", "disable", "set-key", "delete-key"):
        raise ValueError(f"unknown action {action!r}")
    if not installed():
        raise RuntimeError("the claude-ai package is not installed")
    # The key goes through stdin, never the command line (visible in ps).
    run(["pkexec", ADMIN, action], timeout=300, input=(key.strip() + "\n") if key else None)
    return status()


def ask(prompt: str, timeout: float = 300) -> dict:
    """Send one question to the local service and return {"text": ...}."""
    st = status()
    if st["state"] != "enabled":
        raise RuntimeError("Claude AI is turned off")
    if not st["consent"]:
        raise PermissionError("you have not allowed sending questions to Claude")
    prompt = prompt.strip()
    if not prompt:
        raise ValueError("empty question")
    if len(prompt) > MAX_PROMPT:
        raise ValueError(f"question too long (max {MAX_PROMPT} characters)")
    with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as s:
        s.settimeout(timeout)
        try:
            s.connect(SOCKET)
        except OSError as e:
            raise RuntimeError(f"the AI service is not running ({e.strerror})") from e
        s.sendall(json.dumps({"prompt": prompt}).encode() + b"\n")
        s.shutdown(socket.SHUT_WR)
        data = b""
        while chunk := s.recv(65536):
            data += chunk
    reply = json.loads(data or b"{}")
    if "error" in reply:
        raise RuntimeError(reply["error"])
    return {"text": reply.get("text", "")}
