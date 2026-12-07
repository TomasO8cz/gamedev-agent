#!/usr/bin/env python3
"""Automated boot test for a CLAUDE OS live ISO.

Boots the ISO in QEMU (UEFI via OVMF, or legacy BIOS via SeaBIOS) with no
display, drives the GRUB menu and the live session over the first serial port
and runs a set of assertions inside the booted system.

Exit status 0 means every check passed. A JSON report and the full serial log
are written next to each other (see --report).

    tests/vm/boot_iso.py build/out/claude-os-0.1.0-minimal-amd64.iso --firmware uefi
"""
from __future__ import annotations

import argparse
import codecs
import json
import os
import re
import select
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

OVMF_CODE = "/usr/share/OVMF/OVMF_CODE_4M.fd"
OVMF_VARS = "/usr/share/OVMF/OVMF_VARS_4M.fd"
# Secure Boot: SMM-enabled firmware plus variables with Microsoft's keys enrolled,
# as on retail PCs; boots only through the signed shim -> GRUB -> kernel chain.
OVMF_CODE_SB = "/usr/share/OVMF/OVMF_CODE_4M.secboot.fd"
OVMF_VARS_SB = "/usr/share/OVMF/OVMF_VARS_4M.ms.fd"
EFI_SB_VAR = "/sys/firmware/efi/efivars/SecureBoot-8be4df61-93ca-11d2-aa0d-00e098032b8c"
LIVE_USER = "claude"

# (name, shell command, regex its output must match)
CHECKS = [
    ("os-release identifies CLAUDE OS", "cat /etc/os-release", r'^NAME="CLAUDE OS"'),
    ("based on Ubuntu 26.04", "cat /etc/os-release", r"^UBUNTU_CODENAME=resolute"),
    ("kernel is Ubuntu generic", "uname -r", r"-generic$"),
    ("booted via casper live medium", "cat /proc/cmdline", r"boot=casper"),
    ("root is the casper overlay", "findmnt -no FSTYPE /", r"^overlay$"),
    ("live medium mounted", "test -f /cdrom/casper/filesystem.squashfs && echo present", r"^present$"),
    ("hostname", "hostname", r"^claude-os$"),
    ("systemd reached a running state",
     "systemctl is-system-running --wait 2>/dev/null; true", r"^(running|degraded)$"),
    ("no failed units", "systemctl --failed --no-legend --plain | wc -l", r"^0$"),
    ("firewall policy active", "sudo -n ufw status verbose", r"Status: active"),
    ("firewall default deny incoming", "sudo -n ufw status verbose", r"deny \(incoming\)"),
    ("root account locked", "sudo -n passwd -S root", r"^root L "),
    ("APT sources point at official archive", "cat /etc/apt/sources.list.d/ubuntu.sources",
     r"URIs: http://security.ubuntu.com/ubuntu/"),
    ("login banner has no Ubuntu adverts", "run-parts --lsbsysinit /etc/update-motd.d 2>/dev/null | grep -c 'ubuntu.com'; true", r"^0$"),
    ("project docs installed", "ls /usr/share/doc/claude-os", r"KNOWN_ISSUES\.md"),
    ("network up (DHCP address)", "ip -color=never -4 -o addr show scope global", r"inet \d+\.\d+\.\d+\.\d+"),
    ("signed shim present for installs", "ls /usr/lib/shim/", r"shimx64\.efi\.signed"),
]


class Console:
    """Minimal expect-style driver over a subprocess's stdin/stdout."""

    def __init__(self, proc: subprocess.Popen, log_path: Path):
        self.proc = proc
        self.buf = ""
        self.log = open(log_path, "w", encoding="utf-8", errors="replace")
        os.set_blocking(proc.stdout.fileno(), False)

    def _pump(self, timeout: float) -> None:
        r, _, _ = select.select([self.proc.stdout], [], [], timeout)
        if r:
            data = self.proc.stdout.read()
            if data:
                # Incremental: a UTF-8 character split across two reads
                # (e.g. Czech "á") must not turn into two replacement marks.
                if not hasattr(self, "_dec"):
                    self._dec = codecs.getincrementaldecoder("utf-8")("replace")
                text = self._dec.decode(data)
                self.buf += text
                self.log.write(text)
                self.log.flush()
        if self.proc.poll() is not None and not r:
            raise RuntimeError(f"QEMU exited with status {self.proc.returncode}")

    def expect(self, patterns: list[str], timeout: float) -> tuple[int, re.Match]:
        deadline = time.monotonic() + timeout
        compiled = [re.compile(p, re.M) for p in patterns]
        while True:
            for i, rx in enumerate(compiled):
                m = rx.search(self.buf)
                if m:
                    self.buf = self.buf[m.end():]
                    return i, m
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                tail = self.buf[-800:]
                raise TimeoutError(f"timed out waiting for {patterns!r}; last output:\n{tail}")
            self._pump(min(remaining, 1.0))

    def send(self, text: str) -> None:
        self.proc.stdin.write(text.encode())
        self.proc.stdin.flush()

    def run(self, cmd: str, timeout: float = 120) -> str:
        """Run a shell command and return its output (markers avoid echo matches)."""
        tag = f"{time.monotonic_ns()}"
        self.send(f"echo '<<B'{tag}'>>'; {cmd}; echo '<<E'{tag}'>>'\r")
        _, m = self.expect([rf"(?s)<<B{tag}>>\r?\n(.*?)<<E{tag}>>"], timeout)
        return m.group(1).replace("\r", "").strip()


def qemu_cmd(iso: Path | None, firmware: str, workdir: Path, memory: int, smp: int,
             disk: Path | None = None, fresh_vars: bool = True,
             graphics: bool = False, qmp: Path | None = None) -> list[str]:
    """QEMU command line. The ISO and the virtual disk are both optional.
    UEFI variables live in workdir/OVMF_VARS.fd; with fresh_vars=False an
    existing file is reused (keeps boot entries written by an installer)."""
    machine = "q35,smm=on" if firmware == "uefi-secureboot" else "q35"
    cmd = [
        "qemu-system-x86_64", "-machine", machine, "-m", str(memory), "-smp", str(smp),
        "-display", "none", "-serial", "stdio", "-monitor", "none", "-no-reboot",
        "-netdev", "user,id=n0", "-device", "virtio-net-pci,netdev=n0",
    ]
    if graphics:  # virtio GPU with a 1920x1080 mode, as in the spec VM
        cmd += ["-vga", "none", "-device", "virtio-vga,xres=1920,yres=1080"]
    if qmp:
        cmd += ["-qmp", f"unix:{qmp},server=on,wait=off"]
    if iso:
        cmd += ["-drive", f"file={iso},media=cdrom,readonly=on,if=none,id=cd0",
                "-device", "virtio-scsi-pci", "-device", "scsi-cd,drive=cd0,bootindex=0"]
    if disk:
        cmd += ["-drive", f"file={disk},format=qcow2,if=none,id=hd0,discard=unmap",
                "-device", f"virtio-blk-pci,drive=hd0,bootindex={1 if iso else 0}"]
    if os.access("/dev/kvm", os.W_OK):
        cmd += ["-accel", "kvm", "-cpu", "host"]
    else:
        # Without KVM: emulated CPU. Mesa's llvmpipe (software OpenGL used by
        # KWin and Qt Quick in a VM without 3D) JIT-compiles AVX2 code, which
        # QEMU 8.2 TCG mis-executes (plasmashell crashes in vpgatherdd, the
        # screen stays black). Graphical tests therefore emulate a CPU without
        # AVX; llvmpipe then uses SSE4. Real hardware and KVM are not affected.
        cpu = "max,avx=off,avx2=off,fma=off,f16c=off" if graphics else "max"
        cmd += ["-accel", "tcg,thread=multi", "-cpu", cpu]
    if firmware.startswith("uefi"):
        sb = firmware == "uefi-secureboot"
        code, vars_src = (OVMF_CODE_SB, OVMF_VARS_SB) if sb else (OVMF_CODE, OVMF_VARS)
        vars_copy = workdir / "OVMF_VARS.fd"
        if fresh_vars or not vars_copy.exists():
            shutil.copy(vars_src, vars_copy)
        if sb:
            cmd += ["-global", "driver=cfi.pflash01,property=secure,value=on"]
        cmd += ["-drive", f"if=pflash,format=raw,unit=0,readonly=on,file={code}",
                "-drive", f"if=pflash,format=raw,unit=1,file={vars_copy}"]
    return cmd


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("iso", type=Path)
    ap.add_argument("--firmware", choices=["uefi", "uefi-secureboot", "bios"], default="uefi")
    ap.add_argument("--memory", type=int, default=4096, help="MiB")
    ap.add_argument("--smp", type=int, default=4)
    ap.add_argument("--boot-timeout", type=int, default=1800, help="seconds to reach a login prompt")
    ap.add_argument("--report", type=Path, help="JSON report path (default: next to the ISO)")
    ap.add_argument("--desktop", action="store_true",
                    help="desktop image: virtio GPU, wait for Plasma, desktop checks and screenshots")
    ap.add_argument("--full", action="store_true",
                    help="full image (implies --desktop): apps, profiles, gaming, drivers, AI and installer checks")
    args = ap.parse_args()
    args.desktop = args.desktop or args.full

    iso = args.iso.resolve()
    report_path = args.report or iso.with_name(f"{iso.stem}.boot-{args.firmware}.json")
    log_path = report_path.with_suffix(".serial.log")
    report: dict = {"iso": str(iso), "firmware": args.firmware, "stages": {}, "checks": [], "passed": False}
    t0 = time.monotonic()

    def mark(stage: str) -> None:
        report["stages"][stage] = round(time.monotonic() - t0, 1)
        print(f"[{report['stages'][stage]:7.1f}s] {stage}", flush=True)

    with tempfile.TemporaryDirectory() as tmp:
        qmp_path = Path(tmp) / "qmp.sock"
        cmd = qemu_cmd(iso, args.firmware, Path(tmp), args.memory, args.smp,
                       graphics=args.desktop, qmp=qmp_path if args.desktop else None)
        report["qemu"] = " ".join(cmd)
        proc = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        con = Console(proc, log_path)
        rec = None
        if args.desktop:
            from desktop import ScreenRecorder
            from qmp import QMP
            shots = report_path.with_suffix(".screens")
            shots.mkdir(exist_ok=True)
            rec = ScreenRecorder(QMP(qmp_path), shots)
            rec.start()
            report["screenshots"] = str(shots)
        try:
            con.expect([r"Try or Install CLAUDE OS"], 300)
            mark("grub menu shown")
            time.sleep(1)
            con.send("s")  # hotkey: serial console / debug entry
            con.expect([r"Linux version \S+"], 300)
            mark("kernel started")
            con.expect([r"claude-os login:"], args.boot_timeout)
            mark("login prompt")
            con.send(LIVE_USER + "\r")
            i, _ = con.expect([r"[Pp]assword:", r"\$ $"], 120)
            if i == 0:
                con.send("\r")  # casper live user has an empty password
                con.expect([r"\$ $"], 120)
            mark("logged in")
            con.run("export TERM=dumb PAGER=cat SYSTEMD_PAGER=cat; stty -echo cols 200")
            checks = list(CHECKS)
            if args.firmware == "uefi-secureboot":
                checks.append(("Secure Boot enforced by firmware",
                               f"od -An -tu1 {EFI_SB_VAR} | awk '{{print $NF}}'", r"^1$"))
            if args.desktop:
                from desktop import desktop_checks, wait_for_plasma
                ok = wait_for_plasma(con, LIVE_USER, args.boot_timeout)
                mark("Plasma desktop ready" if ok else "Plasma desktop NOT ready")
                report["checks"].append({"name": "live session autologin reaches Plasma desktop", "ok": ok, "output": ""})
                print(f"  {'PASS' if ok else 'FAIL'}  live session autologin reaches Plasma desktop", flush=True)
                checks += desktop_checks(LIVE_USER, live=True)
            for name, shell, rx in checks:
                out = con.run(shell, timeout=600)
                ok = re.search(rx, out, re.M) is not None
                report["checks"].append({"name": name, "ok": ok, "output": out[-500:]})
                print(f"  {'PASS' if ok else 'FAIL'}  {name}" + ("" if ok else f"\n        output: {out[-300:]!r}"), flush=True)
            if args.full:
                from full import full_checks, run_checks
                run_checks(con, report, full_checks(LIVE_USER, live=True))
            if rec:
                from desktop import visual_tour
                visual_tour(con, rec, report, light_theme=True)
                if args.full:
                    from full import apps_tour
                    apps_tour(con, rec, report, live=True)
                rec.stop()
            mark("checks done")
            con.send("sudo -n systemctl poweroff\r")
            try:
                # casper asks the user to remove the live medium before power-off.
                con.expect([r"remove the installation medium, then press ENTER"], 600)
                con.send("\r")
                proc.wait(timeout=300)
                mark("powered off")
                report["poweroff"] = "clean"
            except (TimeoutError, RuntimeError, subprocess.TimeoutExpired) as exc:
                if proc.poll() is not None:
                    mark("powered off")
                    report["poweroff"] = "clean"
                else:
                    report["poweroff"] = f"failed: {exc}"[:300]
                    report["checks"].append({"name": "clean power-off", "ok": False, "output": report["poweroff"]})
            report["passed"] = all(c["ok"] for c in report["checks"])
        except (TimeoutError, RuntimeError) as exc:
            report["error"] = str(exc)
            print(f"ERROR: {exc}", file=sys.stderr)
        finally:
            if proc.poll() is None:
                proc.kill()
            con.log.close()

    report["duration_s"] = round(time.monotonic() - t0, 1)
    report_path.write_text(json.dumps(report, indent=2))
    print(f"{'PASSED' if report['passed'] else 'FAILED'} — report: {report_path}  serial log: {log_path}")
    return 0 if report["passed"] else 1


if __name__ == "__main__":
    sys.exit(main())
