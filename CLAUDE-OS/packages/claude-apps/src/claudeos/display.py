"""Displays: resolution, refresh rate (60–240 Hz and beyond), scaling and VRR.

Thin layer over `kscreen-doctor`, KDE's display tool. Changes go through
KScreen/KWin, which store them per monitor, exactly as System Settings does.
CLAUDE OS adds no frame or refresh-rate cap of its own.
"""
from __future__ import annotations

import json
import re

from . import run

VRR_POLICIES = ("never", "always", "automatic")
_VRR_FROM_INT = {0: "never", 1: "always", 2: "automatic"}


def outputs(raw: str | None = None) -> list[dict]:
    data = json.loads(raw if raw is not None else run(["kscreen-doctor", "--json"], timeout=30))
    result = []
    for o in data.get("outputs", []):
        if not o.get("connected", True):
            continue
        modes = []
        for m in o.get("modes", []):
            size = m.get("size", {})
            modes.append({"id": str(m.get("id")), "width": size.get("width"), "height": size.get("height"),
                          "refresh": round(float(m.get("refreshRate", 0)), 2), "name": m.get("name", "")})
        modes.sort(key=lambda m: (m["width"] or 0, m["height"] or 0, m["refresh"]), reverse=True)
        cur = str(o.get("currentModeId", ""))
        vrr = o.get("vrrPolicy")
        if isinstance(vrr, int):
            vrr = _VRR_FROM_INT.get(vrr, str(vrr))
        result.append({
            "name": o.get("name"), "enabled": o.get("enabled", True), "primary": o.get("priority", 0) == 1,
            "current_mode": cur, "current": next((m for m in modes if m["id"] == cur), None),
            "modes": modes, "scale": o.get("scale", 1.0), "vrr_policy": vrr,
            # libkscreen's serializer writes vrrPolicy only for outputs with the
            # Vrr capability (monitor and driver support adaptive sync).
            "vrr_capable": "vrrPolicy" in o,
            "max_refresh": max((m["refresh"] for m in modes), default=None),
        })
    return result


def _check_name(name: str) -> str:
    if not re.fullmatch(r"[A-Za-z0-9._-]+", name or ""):
        raise ValueError(f"invalid output name {name!r}")
    return name


def set_mode(output: str, mode_id: str) -> dict:
    if not re.fullmatch(r"[0-9A-Za-z]+", str(mode_id)):
        raise ValueError("invalid mode id")
    run(["kscreen-doctor", f"output.{_check_name(output)}.mode.{mode_id}"], timeout=60)
    return {"outputs": outputs()}


def set_scale(output: str, scale: float) -> dict:
    scale = float(scale)
    if not 0.5 <= scale <= 4:
        raise ValueError("scale must be between 0.5 and 4")
    run(["kscreen-doctor", f"output.{_check_name(output)}.scale.{scale:g}"], timeout=60)
    return {"outputs": outputs()}


def set_vrr(output: str, policy: str) -> dict:
    if policy not in VRR_POLICIES:
        raise ValueError(f"VRR policy must be one of {VRR_POLICIES}")
    run(["kscreen-doctor", f"output.{_check_name(output)}.vrrpolicy.{policy}"], timeout=60)
    return {"outputs": outputs()}
