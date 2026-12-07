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
TZ, LOCALE = "Europe/Prague", "cs_CZ.UTF-8"
LOGIN_PROMPTS: list[str] = []  # password prompts seen at console logins
SUDO = f"echo '{PASSWORD}' | sudo -S -p '' "


def installed_checks(secure_boot: bool, keymap: str) -> list[tuple[str, str, str]]:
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
        ("system messages in the install language (Czech)",
         "env -i $(grep -E '^(LANG|LANGUAGE)=' /etc/default/locale | tr -d '\"') grep x /nonexistent 2>&1",
         r"neexistuje"),
        ("keyboard layout", "grep XKBLAYOUT /etc/default/keyboard", rf'"{keymap}"'),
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
         # Only the Ubuntu archive: the test network intercepts HTTPS with its
         # own CA, which the VM rightly does not trust, so Mozilla's HTTPS
         # repository cannot be verified here (see the 0.9.0 test report).
         SUDO + "env LC_ALL=C apt-get update 2>&1 | grep -E '^(W|E|Err):' | grep -v -e packages.mozilla.org -e 'Some index files failed' | grep -c .; true",
         r"^0$"),
        ("package database consistent", "dpkg --audit | wc -l", r"^0$"),
    ]
    if secure_boot:
        checks.append(("Secure Boot enforced", f"od -An -tu1 {EFI_SB_VAR} | awk '{{print $NF}}'", r"^1$"))
    return checks


def login(con: Console, user: str, password: str | None, host: str, timeout: float) -> None:
    con.expect([rf"{host} login:"], timeout)
    con.send(user + "\r")
    # The installed system speaks its install language: with the Czech
    # language pack the prompt is "Heslo:".
    i, m = con.expect([r"[Pp]assword:|Heslo:", r"\$ $"], 120)
    if i == 0:
        LOGIN_PROMPTS.append(m.group(0))
        con.send((password or "") + "\r")
        con.expect([r"\$ $"], 120)
    # The checks parse English messages; Czech is checked explicitly
    # (LANGUAGE=cs:en_US), so the test shell itself uses English messages.
    con.run("export TERM=dumb PAGER=cat SYSTEMD_PAGER=cat LC_MESSAGES=en_US.UTF-8 LANGUAGE=en_US; stty -echo cols 250")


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
    ap.add_argument("--desktop", action="store_true",
                    help="desktop image: graphical login through SDDM, desktop and lock screen checks, screenshots")
    ap.add_argument("--full", action="store_true",
                    help="full image (implies --desktop): apps, profiles, gaming, drivers, AI and installer checks")
    ap.add_argument("--keymap", help="keyboard layout to install (default: cz; us with --desktop so that "
                                     "the test can type the password on the login screen)")
    args = ap.parse_args()
    args.desktop = args.desktop or args.full
    keymap = args.keymap or ("us" if args.desktop else "cz")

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

    shots = report_path.with_suffix(".screens")
    recorders = []

    def start(iso_arg, fresh_vars: bool, log_name: str):
        qmp_path = workdir / f"qmp-{log_name}.sock"
        qmp_path.unlink(missing_ok=True)
        cmd = qemu_cmd(iso_arg, args.firmware, workdir, args.memory, args.smp, disk=disk, fresh_vars=fresh_vars,
                       graphics=args.desktop, qmp=qmp_path if args.desktop else None)
        proc = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        con = Console(proc, report_path.with_name(f"{iso.stem}.install-{args.firmware}.{log_name}.serial.log"))
        if args.desktop:
            from desktop import ScreenRecorder
            from qmp import QMP
            d = shots / log_name
            d.mkdir(parents=True, exist_ok=True)
            rec = ScreenRecorder(QMP(qmp_path), d, interval=30)
            rec.start()
            recorders.append(rec)
            con.rec = rec
        return proc, con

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
            f"--timezone {TZ} --locale {LOCALE} --keymap {keymap} --serial-console 2>&1; "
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
        def run_checks(checks):
            for name, shell, rx in checks:
                out = con.run(shell, timeout=900)
                ok = re.search(rx, out, re.M) is not None
                report["checks"].append({"name": name, "ok": ok, "output": out[-500:]})
                print(f"  {'PASS' if ok else 'FAIL'}  {name}" + ("" if ok else f"\n        output: {out[-300:]!r}"),
                      flush=True)

        def check(name: str, ok: bool, output: str = "") -> None:
            report["checks"].append({"name": name, "ok": ok, "output": output[-500:]})
            print(f"  {'PASS' if ok else 'FAIL'}  {name}", flush=True)

        run_checks(installed_checks(sb, keymap))
        if args.desktop:
            from desktop import desktop_checks, wait_for_plasma
            rec = con.rec
            out = con.run("timeout 900 bash -c 'until pgrep -f sddm-greeter >/dev/null; do sleep 5; done'; "
                          "sleep 60; pgrep -af sddm-greeter", timeout=1100)
            check("graphical login screen (SDDM) shown with CLAUDE theme", "claude-os" in out, out)
            rec.shot("login-screen")
            qml_err = con.run(SUDO + "journalctl -b --no-pager | grep -ciE "
                              "'Main\\.qml:[0-9]|ReferenceError|TypeError|is not a type|module .* is not installed'; true")
            check("login screen QML loads without errors", qml_err.strip() == "0", qml_err)
            with rec.lock:
                rec.qmp.type(PASSWORD)
                rec.qmp.key("ret")
            mark("password typed on login screen")
            ok = wait_for_plasma(con, USER, 1500)
            check("login through SDDM reaches Plasma desktop", ok)
            mark("installed system: desktop ready")
            from desktop import SESSION_ENV, wait_for_taskbar, wake
            con.run(SESSION_ENV + "(setsid kde-inhibit --screenSaver sleep 1800 >/dev/null 2>&1 &)")
            wait_for_taskbar(rec, report, "installed-desktop")
            time.sleep(30)
            rec.shot("installed-desktop")
            run_checks(desktop_checks(USER, live=False))
            out = con.run(SUDO + "loginctl lock-sessions; sleep 40; pgrep -f kscreenlocker_greet >/dev/null && echo locked",
                          timeout=300)
            wake(rec)
            rec.shot("lock-screen")
            check("lock screen engages", out.strip().endswith("locked"), out)
            if args.full:
                from full import apps_tour, full_checks
                # Unlock again for the app screenshots (the session was locked above).
                con.run(SUDO + "loginctl unlock-sessions; true")
                # The checks call root helpers through sudo (and pipe a key into one):
                # passwordless sudo for the test user, only while they run.
                con.run(SUDO + f"sh -c 'echo \"{USER} ALL=(ALL) NOPASSWD:ALL\" > /etc/sudoers.d/90-vm-test'")
                run_checks(full_checks(USER, live=False))
                apps_tour(con, rec, report, live=False)
                con.run("sudo rm -f /etc/sudoers.d/90-vm-test")
                mark("installed system: full checks done")
        size = con.run(SUDO + "/usr/libexec/claude-os/size-report --json /", timeout=900)
        try:
            report["size"] = json.loads(size)
            gb = report["size"]["system_without_swap_bytes"] / 1e9
            print(f"  INFO  installed size without swap: {gb:.2f} GB", flush=True)
        except (json.JSONDecodeError, KeyError):
            report["size_raw"] = size[-1000:]
        # Security review inputs: what runs and what listens on a fresh installation.
        report["enabled_services"] = con.run("systemctl list-unit-files --state=enabled --no-legend --type=service "
                                             "| awk '{print $1}' | tr '\\n' ' '").strip()
        report["listening_sockets"] = con.run(SUDO + "ss -H -tulpn | awk '{print $1, $5, $7}'").strip()
        report["failed_units"] = con.run("systemctl --failed --no-legend | awk '{print $2}' | tr '\\n' ' '; true").strip()
        report["memory_after_login"] = con.run("free -m | awk '/^Mem:/ {print $3\" MiB used of \"$2}'").strip()
        print(f"  INFO  listening sockets: {report['listening_sockets']!r}", flush=True)
        print(f"  INFO  failed units: {report['failed_units']!r}", flush=True)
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
        for r in recorders:
            r.stop()
        if proc and proc.poll() is None:
            proc.kill()

    report["duration_s"] = round(time.monotonic() - t0, 1)
    report_path.write_text(json.dumps(report, indent=2))
    print(f"{'PASSED' if report['passed'] else 'FAILED'} — report: {report_path}")
    return 0 if report["passed"] else 1


if __name__ == "__main__":
    sys.exit(main())
