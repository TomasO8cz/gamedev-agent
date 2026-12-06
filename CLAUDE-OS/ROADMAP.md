# Roadmap

Status key: ✅ done and tested · 🟡 in progress · ⬜ not started.
A phase counts as done only when its milestone test has passed on a built image.

| Phase | Scope | Milestone test | Status |
|---|---|---|---|
| 1 | Environment inspection, repository, documentation, build infrastructure | Static checks pass. All package names verified in the 26.04 archive | ✅ |
| 2 | Minimal base image (console live ISO, UEFI + BIOS, Secure Boot chain, branding, security baseline) | `boot_iso.py` passes on UEFI, UEFI+Secure Boot and BIOS | ✅ |
| 3 | Desktop: Plasma 6 layout (centred taskbar, Start menu, tray, notifications, quick settings), dark/light themes, wallpapers, SDDM, lock screen, Plymouth, sounds | Live desktop session starts on Wayland in a VM. Screenshot tests of every surface | ⬜ |
| 4 | CLAUDE Settings, Store, Gaming Center, System Monitor, Update Manager, Welcome. File manager (Dolphin) | Per‑app functional tests in the live VM | ⬜ |
| 5 | Steam, Proton/Proton Experimental, GameMode, MangoHud, Gamescope, controllers, power profiles, hardware monitoring | Steam bootstrap runs. Profile switching changes the governor and power profile | ⬜ |
| 6 | CLAUDE AI service interface: systemd unit, D‑Bus API, master switch, permissions, connector abstraction, monitoring, logging, network block when off | Enable/disable tests: unit state, D‑Bus, nftables block | ⬜ |
| 7 | Calamares installer (UEFI/BIOS, auto and manual partitioning, encryption, users, locale), recovery environment, backup/restore | Automated install to a virtual disk | ⬜ |
| 8 | Release ISO (desktop + gaming + installer + recovery) | ISO builds reproducibly from a snapshot | ⬜ |
| 9 | Clean installation test in a VM: install, reboot, first‑boot, updates | Installed system boots independently, updates apply | ⬜ |
| 10 | Hardware validation (AMD/Intel/NVIDIA, Wi‑Fi, Bluetooth, audio, controllers) and release | Hardware test matrix, release notes | ⬜ |

## Next steps (Phase 3)

1. `desktop` profile: `kubuntu-desktop` package set, Wayland session as
   default, Flatpak + Flathub, PipeWire.
2. Look‑and‑Feel package `org.claudeos.desktop` (panel layout, colour schemes,
   wallpaper, splash) shipped as a CLAUDE OS `.deb` built in this repository.
3. SDDM and Plymouth themes. GRUB theme.
4. Extend `boot_iso.py` with a graphical check: SDDM/autologin reaches a
   Plasma Wayland session, then QEMU screendump comparison.
