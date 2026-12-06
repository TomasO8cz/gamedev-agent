# Changelog

Format: [Keep a Changelog](https://keepachangelog.com/en/1.1.0/). Versioning: SemVer.

## [Unreleased]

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
