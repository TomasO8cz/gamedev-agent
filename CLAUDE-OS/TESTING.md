# Testing

A feature is reported as working only after a test exercised it on a built
image. Every test run that backs a milestone is recorded in
`documentation/test-reports/`.

## Test levels

| Level | Command | Needs | Runtime |
|---|---|---|---|
| Static | `tests/static/run.sh` | none (network for the package check) | < 1 min |
| Live boot | `sudo tests/vm/boot_iso.py <iso> --firmware {uefi,uefi-secureboot,bios}` | QEMU, OVMF | 1 min (KVM) / 5 min (TCG) |
| Installation | `sudo tests/vm/install_test.py <iso> [--firmware uefi\|uefi-secureboot]` | QEMU, OVMF, 3 GB disk space | 5 min (KVM) / 25 min (TCG) |
| Manual VM | VMware / VirtualBox checklist below | Windows host | 15 min |
| Physical | hardware matrix in HARDWARE-COMPATIBILITY.md | spare disk / PC | — (Phase 9) |

### Live boot checks (`boot_iso.py`)
GRUB menu is reachable on serial; the kernel boots. The live system has:

* CLAUDE OS identity on an Ubuntu 26.04 base, the generic kernel, and a
  casper overlay root with the medium mounted.
* Systemd running with no failed units.
* The firewall active with incoming connections denied, and root locked.
* Official APT sources, a branded login banner, and the docs installed.
* A network address, and the signed shim present.
* Secure Boot active (in `uefi-secureboot` mode).

Finally the system powers off cleanly.

### Installation checks (`install_test.py`)
The VM matches the spec VM: 4 vCPU, 8 GB RAM, 60 GB QCOW2 disk, UEFI. Secure
Boot is enforced by default. The test runs the installer with an explicit
erase confirmation, then boots the installed system through the UEFI entry the
installer wrote. On the installed system it checks:

* **Live parts gone:** not running from the live medium, casper removed,
  installer removed.
* **Disk layout:** ext4 root and an EFI system partition.
* **Boot chain:** shim + GRUB in `EFI/ubuntu` with the `EFI/BOOT` fallback,
  a GRUB menu branded CLAUDE OS, and `EFI/ubuntu` kept after a simulated GRUB
  package update. A UEFI boot entry exists.
* **Installer settings:** hostname, time zone, locale and keyboard as chosen.
* **User and admin:** the user is in the sudo group; sudo needs the password
  (after `sudo -K`) and works with it; root is locked; a unique machine ID
  exists.
* **System:** swap active, firewall on, systemd running with no failed
  units, a consistent dpkg database.
* **Network and updates:** wired network up over DHCP, a working cracklib
  dictionary, and `apt-get update` reaching the Ubuntu archive with no
  warnings.
* **Secure Boot** enforced.
* **Power and fallback:** clean power‑off, then a boot with factory‑fresh
  UEFI variables through the fallback path.

The test also records the installed size (`size-report --json`) and the
number of upgradable packages.

## Manual VM checklist (VMware / VirtualBox on Windows 11)
1. Create the VM as in INSTALLATION.md. Snapshot it as "empty".
2. Boot the ISO. The menu shows CLAUDE OS entries. Choose *Try or Install*.
   Wait for the text login.
3. Log in as `claude`. Check `ip a` (network) and `cat /etc/os-release`.
4. Run `sudo claude-os-install --disk /dev/sda --username <you>`. Check that
   it shows the disk and refuses a wrong confirmation. Then confirm.
5. Power off, detach the ISO, boot. Log in. Run `sudo apt update`.
6. Run `/usr/libexec/claude-os/size-report`. Record the results in a test
   report.

## Results

| Date | Version | Static | UEFI | UEFI+SB | BIOS | Install (UEFI+SB) | Installed size | Report |
|---|---|---|---|---|---|---|---|---|
| 2026‑12‑06 | 0.1.0 | ✅ | ✅ 16/16 | ✅ 17/17 | ✅ 16/16 | — | — | [phase‑1‑2](documentation/test-reports/2026-12-06-phase-1-2.md) |
| 2026‑12‑06 | 0.2.0 | ✅ | ✅ 17/17 | ✅ 18/18 | ✅ 17/17 | ✅ 31/31 | 2.01 GB (minimal) | [0.2.0](documentation/test-reports/2026-12-06-0.2.0.md) |
