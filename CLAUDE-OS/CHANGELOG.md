# Changelog

Format: [Keep a Changelog](https://keepachangelog.com/en/1.1.0/). Versioning: SemVer.

## [0.2.0] — 2026-12-06

Adopts the *CLAUDE OS Compact 1.0* specification on top of 0.1.0 (decision 0006).

### Added
- `claude-os-install`: scripted UEFI installer on the live medium (explicit
  erase confirmation, GPT + ESP + ext4, swap file, user, locale, time zone,
  keyboard, signed shim + GRUB with EFI/BOOT fallback). See decision 0005.
- `tests/vm/install_test.py`: installs into a 60 GB virtual disk in the spec VM
  (4 vCPU, 8 GB, UEFI + Secure Boot), boots the installed system, runs 30
  checks and measures its size.
- `size-report` (`/usr/libexec/claude-os/size-report`, `scripts/measure-size.sh`).
- Read‑only host inspection scripts for Windows 11 and WSL2 (`scripts/host/`).
- HARDWARE-COMPATIBILITY.md, TESTING.md, documentation/REQUIREMENTS.md,
  decisions 0004–0006. Structure: `integrations/{steam,claude-ai}`, `packages/`.

### Fixed
- Wired network did not come up: NetworkManager left ethernet unmanaged
  without a netplan renderer. Now `/etc/netplan/01-network-manager-all.yaml`.
- Password changes failed ("error loading dictionary"): added `cracklib-runtime`.
- GRUB updates would have moved the Secure Boot chain to `EFI/claude` and
  broken boot. Now pinned to `EFI/ubuntu`, with menus still branded (decision 0004).

## [0.1.0] — 2026-12-06

### Added
- Project structure, documentation set and decision records.
- Staged, resumable ISO build pipeline (`scripts/build-iso.sh`): mmdebstrap →
  chroot configuration → squashfs → hybrid UEFI/BIOS ISO with Secure Boot
  capable shim + signed GRUB.
- `minimal` profile: Ubuntu 26.04 base, Linux 7.0 generic kernel, firmware,
  microcode, casper live boot, storage tools, NetworkManager.
- Branding through dpkg diversions (`os-release`, `lsb-release`, `issue`).
- Security baseline: locked root, ufw default‑deny inbound, unattended
  security upgrades, strict APT authentication.
- `scripts/check-packages.sh`: verifies every listed package against the archive.
- Tests: `tests/static/run.sh` and the automated QEMU boot test `tests/vm/boot_iso.py`
  (UEFI, UEFI with enforced Secure Boot, legacy BIOS). All pass. See
  `documentation/test-reports/2026-12-06-phase-1-2.md`.
- Branded login banner. Ubuntu motd-news and Pro adverts disabled.
