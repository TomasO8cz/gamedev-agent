# Changelog

Format: [Keep a Changelog](https://keepachangelog.com/en/1.1.0/). Versioning: SemVer.

## [0.9.0] — 2026-12-06

Phases 4–9: the `full` profile, the first image with every component of the
Compact 1.0 specification (decisions 0008–0011).

### Added
- `claude-apps` (PySide6 + Kirigami): Settings (appearance, displays
  with resolution, refresh rate, scaling and VRR, performance profile,
  graphics drivers, updates, privacy, about), Welcome (first login), Update
  Manager (PackageKit + fwupd), System Monitor, Gaming Center and AI Settings.
  Command-line tools `claude-profile` and `claude-sysinfo`. The user guide is in
  `/usr/share/doc/claude-os/user-guide.html`.
- Four performance profiles: Balanced, Performance, Gaming and Power Saving
  (power-profiles-daemon, GameMode, indexing). The choice is restored at login.
- Gaming: Steam (`steam-installer`, i386 multiarch), GameMode, MangoHud,
  gamescope, 64- and 32-bit Mesa Vulkan drivers, `vulkan-tools`, VA-API.
- `claude-system`: NVIDIA driver helper with Ubuntu-signed prebuilt modules,
  32-bit GL libraries and a recovery command; polkit actions; the "CLAUDE OS
  (safe graphics)" boot entry; GRUB installed with `--uefi-secure-boot`.
  Recovery guide: `recovery/README.md`.
- `claude-ai`: optional Claude assistant service. It is off, masked and
  blocked by an nftables rule after installation. The API key is stored for
  root only and passed in through a systemd credential. Each user gives
  consent. Logs never contain questions.
- `claude-installer`: Calamares 3.3 with CLAUDE OS branding, module configs
  validated against the schemas, live-only packages removed on the target,
  EFI fallback path. The live desktop has an install icon.
- Firefox as a deb from packages.mozilla.org, with a verified key fingerprint
  and an APT pin. It is covered by unattended upgrades. There is no snapd.
- Full-image VM checks (`--full` for `boot_iso.py` and `install_test.py`).

### Changed
- The taskbar launchers are Firefox, Files, Konsole, Discover, Gaming Center
  and Settings.

### Fixed (found by the 0.9.0 VM tests)
- Gaming and Performance profiles: a refused power-profile switch (polkit,
  outside the active session) no longer stops GameMode and indexing.
- AI service: the SDK loads on the first question, so the socket appears at
  once; a failed load is retried.
- Gaming Center: a slow `vulkaninfo` no longer breaks the overview.
- Image: only the newest kernel is kept (`95-old-kernels.sh`).

### Tested
- Live (UEFI + Secure Boot): 87/87. Install: 102/102, 5.59 GB installed.
  Report: `documentation/test-reports/2026-12-07-0.9.0.md`. Not yet tested on
  physical hardware, with an NVIDIA GPU, next to Windows or in VirtualBox.

## [0.3.0] — 2026-12-06

Phase 3: CLAUDE Desktop (decision 0007).

### Added
- `desktop` profile: Plasma 6 on Wayland, chosen package by package and
  installed without recommends. It includes SDDM (Wayland greeter), PipeWire,
  NetworkManager, Bluetooth and power applets, Discover with Flatpak (Flathub)
  and fwupd, Dolphin, Konsole, KWrite, Ark and Spectacle.
- `claude-desktop` package, built from `packages/` during the image build:
  - CLAUDE Dark and CLAUDE Light global themes, wired to the light/dark/
    automatic switch;
  - a bottom panel with a centred Start menu and taskbar, the system tray,
    notifications and the clock;
  - colour schemes generated from `branding/palette.json`;
  - wallpapers, also used on the lock screen;
  - the SDDM login theme, Plymouth and Plasma splash screens, icon theme and
    sound theme;
  - system defaults in `/etc/xdg`.

  All artwork is original and generated from sources in the repository.
- Original logo and wallpapers (`branding/`).
- Telemetry packages (apport, whoopsie, popularity-contest, ubuntu-report)
  are pinned out.
- Live session only: no automatic screen lock and no file indexing.
- Desktop VM tests (`--desktop` for `boot_iso.py` and `install_test.py`):
  - QMP screenshots and keyboard input;
  - graphical login through SDDM;
  - checks for the lock screen, the panel layout and the visible taskbar;
  - the light/dark switch.
- `scripts/build-packages.sh`. Local packages are installed (or reinstalled)
  into the image.

### Fixed
- Graphical VM tests under emulation: QEMU 8.2 TCG mis‑executes llvmpipe's
  AVX2 code, which crashed `plasmashell` and left the screen black. The tests
  now emulate a CPU without AVX (KI‑13).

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
