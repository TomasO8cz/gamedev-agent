# CLAUDE OS

CLAUDE OS is a Linux distribution that installs on desktop PCs and laptops. It is
built on **Kubuntu 26.04 LTS** with **KDE Plasma 6**, Qt 6/QML, Wayland,
PipeWire and systemd. The goal is a Windows 11–inspired desktop (dark theme,
electric‑blue accents) with first‑class gaming support (Steam, Proton,
GameMode, MangoHud, Gamescope), a graphical installer and a recovery
environment. The system also exposes an interface, off by default, for a
future, separate CLAUDE AI assistant.

The project produces a real bootable, installable **x86‑64 ISO image**. It is
not a theme, an app running inside another distribution, or a web mock‑up.

> **Status: early development (0.1.0, Phase 2).** The build pipeline produces a
> console‑only *minimal* live ISO that boots on UEFI and BIOS virtual
> machines. The desktop, system applications, installer and gaming stack are
> not built yet. See [ROADMAP.md](ROADMAP.md) and
> [documentation/KNOWN_ISSUES.md](documentation/KNOWN_ISSUES.md).

## Quick start

```bash
sudo scripts/setup-build-host.sh             # once, on an Ubuntu 24.04+ host
sudo scripts/build-iso.sh --profile minimal  # -> build/out/claude-os-<ver>-minimal-amd64.iso
tests/static/run.sh                          # fast checks (no root)
sudo tests/vm/boot_iso.py build/out/claude-os-*-minimal-amd64.iso --firmware uefi
```

## Repository layout

| Path | Contents |
|---|---|
| `core/` | Image definition: package lists, build profiles, chroot hooks, rootfs overlay, boot menu |
| `desktop/` | Plasma shell layout, taskbar/Start menu, themes, SDDM, Plymouth (Phase 3) |
| `applications/` | CLAUDE Settings, Store, Gaming Center, System Monitor, Update Manager, Welcome (Phase 4) |
| `integrations/` | Gaming stack (Phase 5) and the CLAUDE AI service interface (Phase 6) |
| `installer/` | Calamares configuration and branding (Phase 7) |
| `recovery/` | Recovery environment and tools (Phase 7) |
| `branding/` | Logos, wallpapers, sounds, colour palette |
| `scripts/` | Build pipeline and developer tools |
| `tests/` | Static checks and automated VM boot tests |
| `documentation/` | Decision records, known issues, extra guides |

## Documents

[ARCHITECTURE](ARCHITECTURE.md) · [BUILD](BUILD.md) · [DEVELOPMENT](DEVELOPMENT.md) ·
[INSTALLATION](INSTALLATION.md) · [SECURITY](SECURITY.md) · [ROADMAP](ROADMAP.md) ·
[CHANGELOG](CHANGELOG.md) · [Known issues](documentation/KNOWN_ISSUES.md)

## Naming

"Claude" is a trademark of Anthropic. CLAUDE OS is an independent project and is
not affiliated with or endorsed by Anthropic. Before any public distribution,
review the name and any branding (see KNOWN_ISSUES). The project uses no
Anthropic logos or artwork.
