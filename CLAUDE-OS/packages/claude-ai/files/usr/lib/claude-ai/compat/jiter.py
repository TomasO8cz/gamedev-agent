"""Minimal stand-in for the `jiter` module (KNOWN_ISSUES KI-18).

Ubuntu's python3-anthropic 0.79 imports jiter, but Ubuntu does not package it.
The SDK uses it only to parse partial JSON of tool inputs while streaming;
claude-ai-daemon makes plain, non-streaming requests without tools. Loaded by
the daemon only when the real module is missing.
"""
import json

__version__ = "0+claude-os-compat"


def from_json(data, *, allow_inf_nan=True, cache_mode=True, partial_mode=False, catch_duplicate_keys=False,
              float_mode="float"):
    if partial_mode not in (False, None, "off"):
        raise NotImplementedError("partial JSON parsing is not available (jiter is not installed)")
    return json.loads(data)
