#!/usr/bin/env python3
"""End-to-end installation test for CLAUDE OS in a UEFI virtual machine.

1. Boot the live ISO with an empty 60 GB virtual disk attached.
2. Run claude-os-install on the virtual disk (explicit --confirm-erase).
3. Power off, remove the ISO, boot the installed system from the disk
   (UEFI boot entry written by the installer) and log in as the new user.
4. Run checks on the installed system and measure its size.
5. Boot once more with factory-fresh UEFI variables to prove the removable
   fallback path (EFI/BOOT/BOOTX64.EFI) works, as on VMs that lose NVRAM.

Only the throw-away QCOW2 image created by this script is ever written.

    tests/vm/install_test.py build/out/claude-os-0.2.0-minimal-amd64.iso --firmware uefi-secureboot
"""
from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from boot_iso import Console, qemu_cmd, EFI_SB_VAR  # noqa: E402

USER, PASSWORD, HOST = "tester", "Claude-Test-2026", "claude-test"
TZ, LOCALE, KEYMAP = "Europe/Prague", "cs_CZ.UTF-8", "cz"
SUDO = f"echo '{PASSWORD}' | sudo -S -p '' "


def installed_checks(secure_boot: bool) -> list[tuple[str, str, str]]:
    checks = [
        ("os-release identifies CLAUDE OS", "cat /etc/os-release", r'^NAME="CLAUDE OS"'),
        ("not running from live medium", "grep -c boot=casper /proc/cmdline; true", r"^0$"),
        ("live packages removed (casper)", "dpkg -s casper >/dev/null 2>&1 && echo present || echo absent", r"^absent$"),
        ("live installer removed", "test -e /usr/sbin/claude-os-install && echo present || echo absent", r"^absent$"),
        ("root is ext4 on the virtual disk", "findmnt -no SOURCE,FSTYPE /", r"^/dev/vda2\s+ext4$"),
        ("EFI system partition mounted", "findmnt -no SOURCE,FSTYPE /boot/efi", r"^/dev/vda1\s+vfat$"),
        ("signed shim + GRUB in EFI/ubuntu", SUDO + "ls /boot/efi/EFI/ubuntu", r"(?s)grub\.cfg.*grubx64\.efi.*shimx64\.efi"),
        ("removable fallback EFI/BOOT/BOOTX64.EFI", SUDO + "ls /boot/efi/EFI/BOOT", r"BOOTX64\.EFI"),
        ("GRUB menu branded CLAUDE OS", SUDO + "grep -m1 '^menuentry' /boot/grub/grub.cfg", r"CLAUDE OS"),
        # What a grub package upgrade does: grub-install with default options.
        ("GRUB update keeps EFI/ubuntu (Secure Boot path)",
         SUDO + "grub-install --target=x86_64-efi --efi-directory=/boot/efi >/dev/null 2>&1; "
         + SUDO + "ls /boot/efi/EFI | tr '\\n' ' '", r"^(?!.*claude).*ubuntu"),
        ("UEFI boot entry registered", SUDO + "efibootmgr", r"(?i)ubuntu|claude"),
        ("hostname", "hostname", rf"^{HOST}$"),
        ("time zone", "timedatectl show -p Timezone --value", rf"^{TZ}$"),
        ("locale", "cat /etc/default/locale", rf"LANG={re.escape(LOCALE)}"),
        ("keyboard layout", "grep XKBLAYOUT /etc/default/keyboard", rf'"{KEYMAP}"'),
        ("user is administrator (sudo group)", "id -nG", r"\bsudo\b"),
        ("sudo requires the password", "sudo -K; sudo -n true 2>/dev/null; echo rc=$?", r"^rc=1$"),
        ("sudo works with the password", SUDO + "id -u", r"^0$"),
        ("root account locked", SUDO + "passwd -S root", r"^root L "),
        ("unique machine-id generated", "cat /etc/machine-id", r"^[0-9a-f]{32}$"),
        ("swap file active", "swapon --show=NAME --noheadings", r"^/swapfile$"),
        ("firewall active, default deny incoming", SUDO + "ufw status verbose", r"(?s)Status: active.*deny \(incoming\)"),
        ("systemd reached a running state", "systemctl is-system-running --wait 2>/dev/null; true", r"^(running|degraded)$"),
        ("no failed units", "systemctl --failed --no-legend --plain | wc -l", r"^0$"),
        ("wired network up (DHCP address)", "ip -color=never -4 -o addr show scope global", r"inet \d+\.\d+\.\d+\.\d+"),
        ("password change policy works (cracklib dictionary)", "ls /var/cache/cracklib/", r"cracklib_dict\.pwd"),
        ("APT updates reach the Ubuntu archive",
         SUDO + "env LC_ALL=C apt-get update 2>&1 | grep -cE '^(W|E|Err):'; true", r"^0$"),
        ("package database consistent", "dpkg --audit | wc -l", r"^0$"),
    ]
    if secure_boot:
        checks.append(("Secure Boot enforced", f"od -An -tu1 {EFI_SB_VAR} | awk '{{print $NF}}'", r"^1$"))
    return checks


def login(con: Console, user: str, password: str | None, host: str, timeout: float) -> None:
    con.expect([rf"{host} login:"], timeout)
    con.send(user + "\r")
    i, _ = con.expect([r"[Pp]assword:", r"\$ $"], 120)
    if i == 0:
        con.send((password or "") + "\r")
        con.expect([r"\$ $"], 120)
    con.run("export TERM=dumb PAGER=cat SYSTEMD_PAGER=cat; stty -echo cols 250")


def poweroff(con: Console, proc: subprocess.Popen, live: bool) -> bool:
    con.send((SUDO if not live else "sudo -n ") + "systemctl poweroff\r")
    try:
        if live:
            con.expect([r"remove the installation medium, then press ENTER"], 600)
            con.send("\r")
        proc.wait(timeout=600)
    except (TimeoutError, RuntimeError, subprocess.TimeoutExpired):
        pass
    if proc.poll() is None:
        proc.kill()
        return False
    return True


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("iso", type=Path)
    ap.add_argument("--firmware", choices=["uefi", "uefi-secureboot"], default="uefi-secureboot")
    ap.add_argument("--memory", type=int, default=8192, help="MiB (spec VM: 8 GB)")
    ap.add_argument("--smp", type=int, default=4, help="vCPUs (spec VM: 4)")
    ap.add_argument("--disk-size", default="60G", help="virtual disk (spec VM: 60 GB, dynamically allocated)")
    ap.add_argument("--workdir", type=Path, help="where the QCOW2 disk and UEFI vars go (default: build/vm)")
    args = ap.parse_args()

    iso = args.iso.resolve()
    workdir = (args.workdir or iso.parent.parent / "vm").resolve()
    workdir.mkdir(parents=True, exist_ok=True)
    disk = workdir / "install-test.qcow2"
    disk.unlink(missing_ok=True)
    subprocess.run(["qemu-img", "create", "-q", "-f", "qcow2", str(disk), args.disk_size], check=True)

    report_path = iso.with_name(f"{iso.stem}.install-{args.firmware}.json")
    report: dict = {"iso": str(iso), "firmware": args.firmware, "vm": {"memory_mib": args.memory, "vcpus": args.smp,
                    "disk": args.disk_size}, "stages": {}, "checks": [], "passed": False}
    t0 = time.monotonic()
    sb = args.firmware == "uefi-secureboot"

    def mark(stage: str) -> None:
        report["stages"][stage] = round(time.monotonic() - t0, 1)
        print(f"[{report['stages'][stage]:7.1f}s] {stage}", flush=True)

    def start(iso_arg, fresh_vars: bool, log_name: str):
        cmd = qemu_cmd(iso_arg, args.firmware, workdir, args.memory, args.smp, disk=disk, fresh_vars=fresh_vars)
        proc = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        return proc, Console(proc, report_path.with_name(f"{iso.stem}.install-{args.firmware}.{log_name}.serial.log"))

    proc = None
    try:
        # ---- 1+2: live boot and install -------------------------------------
        proc, con = start(iso, True, "1-live")
        con.expect([r"Try or Install CLAUDE OS"], 300)
        time.sleep(1)
        con.send("s")
        login(con, "claude", "", "claude-os", 1800)
        mark("live session ready")
        con.run(f"echo '{PASSWORD}' > /tmp/pw")
        out = con.run(
            "sudo -n claude-os-install --disk /dev/vda --confirm-erase /dev/vda "
            f"--username {USER} --fullname 'Test User' --password-file /tmp/pw --hostname {HOST} "
            f"--timezone {TZ} --locale {LOCALE} --keymap {KEYMAP} --serial-console 2>&1; "
            "echo exit=$?", timeout=7200)
        report["installer_output"] = out[-3000:]
        ok = "INSTALLATION COMPLETE" in out and "exit=0" in out
        report["checks"].append({"name": "installer completed", "ok": ok, "output": out[-600:]})
        print(f"  {'PASS' if ok else 'FAIL'}  installer completed", flush=True)
        if not ok:
            raise RuntimeError("installer failed:\n" + out[-1500:])
        mark("installed")
        poweroff(con, proc, live=True)
        con.log.close()
        mark("live session powered off")

        # ---- 3+4: boot installed system via the installer's NVRAM entry -----
        proc, con = start(None, False, "2-installed")
        login(con, USER, PASSWORD, HOST, 1800)
        mark("installed system: logged in")
        for name, shell, rx in installed_checks(sb):
            out = con.run(shell, timeout=900)
            ok = re.search(rx, out, re.M) is not None
            report["checks"].append({"name": name, "ok": ok, "output": out[-500:]})
            print(f"  {'PASS' if ok else 'FAIL'}  {name}" + ("" if ok else f"\n        output: {out[-300:]!r}"), flush=True)
        size = con.run(SUDO + "/usr/libexec/claude-os/size-report --json /", timeout=900)
        try:
            report["size"] = json.loads(size)
            gb = report["size"]["system_without_swap_bytes"] / 1e9
            print(f"  INFO  installed size without swap: {gb:.2f} GB", flush=True)
        except (json.JSONDecodeError, KeyError):
            report["size_raw"] = size[-1000:]
        report["apt_upgradable"] = con.run("env LC_ALL=C apt list --upgradable 2>/dev/null | tail -n +2 | wc -l")
        mark("installed system: checks done")
        ok = poweroff(con, proc, live=False)
        report["checks"].append({"name": "installed system powers off cleanly", "ok": ok, "output": ""})
        con.log.close()

        # ---- 5: fresh NVRAM -> removable fallback path -----------------------
        proc, con = start(None, True, "3-fallback")
        con.expect([rf"{HOST} login:"], 1800)
        report["checks"].append({"name": "boots with fresh UEFI vars (EFI/BOOT fallback)", "ok": True, "output": ""})
        print("  PASS  boots with fresh UEFI vars (EFI/BOOT fallback)", flush=True)
        mark("fallback boot reached login")
        proc.kill()
        report["passed"] = all(c["ok"] for c in report["checks"])
    except (TimeoutError, RuntimeError) as exc:
        report["error"] = str(exc)[-3000:]
        print(f"ERROR: {exc}", file=sys.stderr)
    finally:
        if proc and proc.poll() is None:
            proc.kill()

    report["duration_s"] = round(time.monotonic() - t0, 1)
    report_path.write_text(json.dumps(report, indent=2))
    print(f"{'PASSED' if report['passed'] else 'FAILED'} — report: {report_path}")
    return 0 if report["passed"] else 1


if __name__ == "__main__":
    sys.exit(main())
