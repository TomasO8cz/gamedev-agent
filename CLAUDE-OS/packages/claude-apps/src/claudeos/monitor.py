"""Live resource sampling for CLAUDE System Monitor (psutil, nvidia-smi, sysfs)."""
from __future__ import annotations

import os
import signal
import time
from pathlib import Path

import psutil

from . import have, run


class Sampler:
    """Keeps the previous counters so that rates (disk, network) can be computed."""

    def __init__(self) -> None:
        self._t = time.monotonic()
        self._disk = psutil.disk_io_counters()
        self._net = psutil.net_io_counters()
        psutil.cpu_percent(percpu=True)  # prime the CPU counters

    def sample(self) -> dict:
        now = time.monotonic()
        dt = max(now - self._t, 1e-3)
        disk, net = psutil.disk_io_counters(), psutil.net_io_counters()
        rates = {
            "disk_read": (disk.read_bytes - self._disk.read_bytes) / dt if disk and self._disk else 0,
            "disk_write": (disk.write_bytes - self._disk.write_bytes) / dt if disk and self._disk else 0,
            "net_rx": (net.bytes_recv - self._net.bytes_recv) / dt,
            "net_tx": (net.bytes_sent - self._net.bytes_sent) / dt,
        }
        self._t, self._disk, self._net = now, disk, net
        per = psutil.cpu_percent(percpu=True)
        vm, sw = psutil.virtual_memory(), psutil.swap_memory()
        freq = psutil.cpu_freq()
        return {
            "cpu": sum(per) / len(per) if per else 0.0,
            "cpu_per_core": per,
            "cpu_freq_mhz": round(freq.current) if freq else None,
            "load": os.getloadavg(),
            "memory": {"total": vm.total, "used": vm.total - vm.available, "percent": vm.percent},
            "swap": {"total": sw.total, "used": sw.used, "percent": sw.percent},
            "disk_usage": psutil.disk_usage("/")._asdict(),
            "rates": rates,
            "temperatures": temperatures(),
            "gpus": gpu_usage(),
            "battery": _battery(),
        }


def temperatures() -> list[dict]:
    out = []
    try:
        temps = psutil.sensors_temperatures()
    except (AttributeError, OSError):
        return out
    for chip, entries in temps.items():
        for e in entries:
            if e.current and e.current > 0:
                out.append({"sensor": f"{chip} {e.label}".strip(), "celsius": e.current, "high": e.high})
    return out


def gpu_usage() -> list[dict]:
    """NVIDIA through nvidia-smi; AMD and Intel through sysfs where exposed."""
    out = []
    if have("nvidia-smi"):
        try:
            q = "name,utilization.gpu,memory.used,memory.total,temperature.gpu,power.draw,clocks.gr"
            for line in run(["nvidia-smi", f"--query-gpu={q}", "--format=csv,noheader,nounits"],
                            timeout=10).splitlines():
                f = [x.strip() for x in line.split(",")]
                out.append({"name": f[0], "busy": _num(f[1]), "vram_used_mib": _num(f[2]),
                            "vram_total_mib": _num(f[3]), "celsius": _num(f[4]), "watts": _num(f[5]),
                            "clock_mhz": _num(f[6]), "source": "nvidia-smi"})
        except Exception:
            pass
    for card in sorted(Path("/sys/class/drm").glob("card[0-9]")):
        busy = card / "device/gpu_busy_percent"
        if busy.exists():
            try:
                out.append({"name": card.name, "busy": int(busy.read_text()), "source": "sysfs"})
            except (OSError, ValueError):
                pass
    return out


def _num(s: str):
    try:
        return float(s)
    except ValueError:
        return None


def _battery():
    try:
        b = psutil.sensors_battery()
    except (AttributeError, OSError):
        return None
    return {"percent": b.percent, "plugged": b.power_plugged} if b else None


def processes(sort: str = "cpu", limit: int = 60) -> list[dict]:
    me = os.getuid()
    procs = []
    for p in psutil.process_iter(["pid", "name", "username", "cpu_percent", "memory_info", "uids", "cmdline"]):
        i = p.info
        procs.append({"pid": i["pid"], "name": i["name"] or "", "user": i["username"] or "",
                      "cpu": i["cpu_percent"] or 0.0, "rss": i["memory_info"].rss if i["memory_info"] else 0,
                      "own": bool(i["uids"] and i["uids"].real == me),
                      "command": " ".join(i["cmdline"] or [])[:200]})
    key = {"cpu": lambda x: x["cpu"], "memory": lambda x: x["rss"], "name": lambda x: x["name"].lower()}[sort]
    procs.sort(key=key, reverse=sort != "name")
    return procs[:limit]


def end_process(pid: int, force: bool = False) -> dict:
    """Ask a process to quit (SIGTERM) or kill it (SIGKILL). Only the user's own processes."""
    p = psutil.Process(pid)
    if p.uids().real != os.getuid():
        raise PermissionError("only your own processes can be ended here")
    p.send_signal(signal.SIGKILL if force else signal.SIGTERM)
    return {"pid": pid, "signal": "KILL" if force else "TERM"}
