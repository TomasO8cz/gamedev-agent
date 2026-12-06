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

> **Status: 0.3.0, Phase 3 (CLAUDE Desktop).** Two ISOs are built: `minimal`
> (console) and `desktop`, which is Plasma 6 on Wayland with the CLAUDE look,
> login, lock and boot screens. Both boot in UEFI VMs (with and without
> Secure Boot) and install onto a virtual disk with the scripted installer.
> The installed desktop logs in through the graphical login screen. So far
> this is tested only in QEMU VMs with software rendering. CLAUDE apps, gaming,
> NVIDIA, AI and the graphical installer are not built yet. See
> [ROADMAP.md](ROADMAP.md) and [TESTING.md](TESTING.md).

## Quick start (Ubuntu or WSL2 Ubuntu)

```bash
sudo scripts/setup-build-host.sh                 # once
sudo scripts/build-iso.sh --profile minimal      # -> build/out/claude-os-<ver>-minimal-amd64.iso
sudo scripts/build-iso.sh --profile desktop      # -> build/out/claude-os-<ver>-desktop-amd64.iso
tests/static/run.sh                              # fast checks
sudo tests/vm/boot_iso.py build/out/<iso> --firmware uefi-secureboot
sudo tests/vm/install_test.py build/out/<iso>    # full install into a throw-away 60 GB QCOW2
#   add --desktop for the desktop ISO (graphical login, screenshots)
```

Windows 11 + WSL2 setup: see [DEVELOPMENT.md](DEVELOPMENT.md#windows-11--wsl2).

## Repository layout

| Path | Contents |
|---|---|
| `core/` | Image definition: package lists, build profiles, chroot hooks, rootfs overlay, live boot menu |
| `desktop/` | CLAUDE Desktop: Plasma layout, themes, icons, SDDM, lock screen, Plymouth, sounds. See desktop/README.md. The package is in `packages/claude-desktop/` |
| `applications/` | CLAUDE Settings, Welcome, Update Manager, Gaming Center, System Monitor, AI Settings (Phase 4+) |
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
