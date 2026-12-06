"""Tests for the claude-ai daemon's request handling (no network, no API key).

    python3 -m unittest discover -s packages/claude-ai/tests
"""
import importlib.machinery
import importlib.util
import json
import socket
import threading
import unittest
from pathlib import Path
from unittest import mock

SRC = Path(__file__).resolve().parents[1] / "files/usr/lib/claude-ai/claude-ai-daemon"
loader = importlib.machinery.SourceFileLoader("claude_ai_daemon", str(SRC))
spec = importlib.util.spec_from_loader("claude_ai_daemon", loader)
daemon = importlib.util.module_from_spec(spec)
loader.exec_module(daemon)


class FakeAssistant:
    def __init__(self):
        self.prompts = []

    def ask(self, prompt, cfg):
        self.prompts.append(prompt)
        return "answer: " + prompt


def roundtrip(payload: bytes, assistant, limiter, uid=1000) -> dict:
    a, b = socket.socketpair()
    with mock.patch.object(daemon, "peer_uid", return_value=uid), \
         mock.patch.object(daemon, "config", return_value=dict(daemon.DEFAULTS, requests_per_hour=2)):
        t = threading.Thread(target=daemon.handle, args=(b, assistant, limiter))
        t.start()
        a.sendall(payload)
        a.shutdown(socket.SHUT_WR)
        data = b""
        while chunk := a.recv(65536):
            data += chunk
        t.join(5)
    a.close()
    return json.loads(data)


class DaemonTest(unittest.TestCase):
    def test_answer(self):
        fa = FakeAssistant()
        r = roundtrip(json.dumps({"prompt": " hello "}).encode(), fa, daemon.Limiter())
        self.assertEqual(r, {"text": "answer: hello"})

    def test_bad_requests(self):
        lim = daemon.Limiter()
        self.assertEqual(roundtrip(b"not json", FakeAssistant(), lim), {"error": "bad request"})
        self.assertIn("empty", roundtrip(b'{"prompt": "  "}', FakeAssistant(), lim)["error"])
        long = json.dumps({"prompt": "x" * 30000}).encode()
        self.assertIn("too long", roundtrip(long, FakeAssistant(), lim)["error"])

    def test_system_users_refused(self):
        r = roundtrip(b'{"prompt": "hi"}', FakeAssistant(), daemon.Limiter(), uid=33)
        self.assertIn("local users", r["error"])

    def test_rate_limit_per_user(self):
        lim, fa = daemon.Limiter(), FakeAssistant()
        for _ in range(2):
            self.assertIn("text", roundtrip(b'{"prompt": "hi"}', fa, lim))
        self.assertIn("too many", roundtrip(b'{"prompt": "hi"}', fa, lim)["error"])
        self.assertIn("text", roundtrip(b'{"prompt": "hi"}', fa, lim, uid=1001))

    def test_no_key(self):
        self.assertEqual(roundtrip(b'{"prompt": "hi"}', None, daemon.Limiter()), {"error": "no API key configured"})
        with mock.patch.dict("os.environ", {}, clear=True):
            with self.assertRaises(RuntimeError):
                daemon.api_key()

    def test_config_ignores_unknown_keys(self):
        with mock.patch.object(daemon, "CONFIG") as cfg:
            cfg.read_text.return_value = '{"model": "m", "evil": 1}'
            c = daemon.config()
        self.assertEqual(c["model"], "m")
        self.assertNotIn("evil", c)


class LazyAssistantTest(unittest.TestCase):
    def test_load_failure_is_a_clean_error_and_retried(self):
        lazy = daemon.LazyAssistant()
        with mock.patch.object(daemon, "Assistant", side_effect=ImportError("no module")) as a:
            r = roundtrip(b'{"prompt": "hi"}', lazy, daemon.Limiter())
            self.assertIn("could not start", r["error"])
            roundtrip(b'{"prompt": "hi"}', lazy, daemon.Limiter())
            self.assertEqual(a.call_count, 2)

    def test_missing_key_message_passes_through(self):
        lazy = daemon.LazyAssistant()
        with mock.patch.object(daemon, "Assistant", side_effect=RuntimeError("no API key configured")):
            r = roundtrip(b'{"prompt": "hi"}', lazy, daemon.Limiter())
            self.assertEqual(r["error"], "no API key configured")


if __name__ == "__main__":
    unittest.main()
