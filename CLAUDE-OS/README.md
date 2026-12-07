# CLAUDE OS

CLAUDE OS is a compact, balanced desktop Linux distribution for PCs and
laptops. It is built on **Ubuntu 26.04 LTS** with Kubuntu's **KDE Plasma 6**,
Qt 6/QML, Wayland, PipeWire and systemd. Version 1.0 has these goals:

* **CLAUDE Desktop**: Windows 11–style usability with a dark navy/graphite
  look and subtle blue accents.
* **Gaming**: Steam, Proton, GameMode, MangoHud and Vulkan, with first‑class
  **NVIDIA** support (primary target: RTX 4070).
* **High‑resolution, high‑refresh displays**: 1080p, 1440p and 4K at 60–160 Hz
  or more, with VRR where the hardware supports it.
* **Compact install**: about **20 GB** for the complete base system.
* **Optional Claude AI**: a separate service, disabled by default and fully
  switch‑offable.

The governing specification is *CLAUDE OS Compact 1.0*; its requirements are
traced in [documentation/REQUIREMENTS.md](documentation/REQUIREMENTS.md).
The project produces a real bootable, installable **x86‑64 ISO image**. It is
not a theme, an app running inside another distribution, or a mock‑up.

> **Status: 0.9.0, release candidate (Phases 4–9).** The `full` ISO
> (2.1 GB) adds the CLAUDE apps (Settings, Welcome, Update Manager, System
> Monitor, Gaming Center, AI Settings), gaming (Steam, GameMode, MangoHud,
> gamescope, four performance profiles), NVIDIA driver management with
> recovery, the optional Claude AI service (off and firewalled by default),
> the Calamares installer with dual boot next to Windows, and English and
> Czech. **Tested only in QEMU VMs with software rendering**; not yet on
> physical hardware, with an NVIDIA GPU, next to a real Windows, or in
> VirtualBox. Install guide (Czech): [INSTALACE.md](INSTALACE.md). Results:
> [the 0.9.0 test report](documentation/test-reports/2026-12-07-0.9.0.md),
> [ROADMAP.md](ROADMAP.md), [KNOWN_ISSUES](documentation/KNOWN_ISSUES.md).

## Quick start (Ubuntu or WSL2 Ubuntu)

```bash
sudo scripts/setup-build-host.sh                 # once
sudo scripts/build-iso.sh --profile minimal      # -> build/out/claude-os-<ver>-minimal-amd64.iso
sudo scripts/build-iso.sh --profile desktop      # -> build/out/claude-os-<ver>-desktop-amd64.iso
sudo scripts/build-iso.sh --profile full         # -> build/out/claude-os-<ver>-full-amd64.iso (everything)
tests/static/run.sh                              # fast checks
sudo tests/vm/boot_iso.py build/out/<iso> --firmware uefi-secureboot
sudo tests/vm/install_test.py build/out/<iso>    # full install into a throw-away 60 GB QCOW2
#   add --desktop for the desktop ISO (graphical login, screenshots), --full for the full ISO
```

Windows 11 + WSL2 setup: see [DEVELOPMENT.md](DEVELOPMENT.md#windows-11--wsl2).

## Repository layout

| Path | Contents |
|---|---|
| `core/` | Image definition: package lists, build profiles, chroot hooks, rootfs overlay, live boot menu |
| `desktop/` | CLAUDE Desktop: Plasma layout, themes, icons, SDDM, lock screen, Plymouth, sounds. See desktop/README.md. The package is in `packages/claude-desktop/` |
| `applications/` | Settings, Welcome, Update Manager, Gaming Center, System Monitor, AI Settings (Phase 4+) |
| `integrations/steam/` | Gaming stack and performance profiles (Phase 5) |
| `integrations/claude-ai/` | Optional Claude AI service (Phase 7) |
| `installer/` | `cli/claude-os-install` (scripted installer, used by tests) and Calamares configuration (Phase 8) |
| `packages/` | CLAUDE OS's own Debian packages |
| `recovery/` | Recovery tools and procedures |
| `branding/` | Logos, wallpapers, palette (original artwork only) |
| `scripts/` | Build pipeline, size report, host inspection |
| `tests/` | Static checks and automated VM tests |
| `documentation/` | Requirements trace, decision records, known issues, test reports |
| `build/` | Build output (not in Git) |

## Documents

[ARCHITECTURE](ARCHITECTURE.md) · [BUILD](BUILD.md) · [DEVELOPMENT](DEVELOPMENT.md) ·
[INSTALLATION](INSTALLATION.md) · [SECURITY](SECURITY.md) · [TESTING](TESTING.md) ·
[HARDWARE-COMPATIBILITY](HARDWARE-COMPATIBILITY.md) · [ROADMAP](ROADMAP.md) ·
[CHANGELOG](CHANGELOG.md) · [Known issues](documentation/KNOWN_ISSUES.md)

## Naming

"Claude" is a trademark of Anthropic. CLAUDE OS is an independent project and is
not affiliated with or endorsed by Anthropic. Before any public distribution,
review the name and any branding (see KNOWN_ISSUES). The project uses no
Anthropic logos or artwork.
