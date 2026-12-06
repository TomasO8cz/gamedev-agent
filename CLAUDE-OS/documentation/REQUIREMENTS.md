# Requirements trace — CLAUDE OS Compact 1.0 specification

✅ implemented and tested · 🟡 partly / in progress · ⬜ not started.

| § | Requirement | Status | Where / evidence |
|---|---|---|---|
| 1 | Real bootable, installable OS, not a mock‑up | 🟡 | Minimal and desktop ISOs boot and install in a VM. The desktop image logs in graphically (TESTING.md) |
| 2 | Detect actual host hardware before CPU‑specific optimisation | 🟡 | `scripts/host/inspect-*.{ps1,sh}`. Windows report pending. No CPU‑specific flags used |
| 3 | ~20 GB installed size, measured per component per release | 🟡 | `size-report`. Budget in ROADMAP. Base 2.0 GB, desktop image 4.3 GB (0.3.0) |
| 4 | Supported Ubuntu LTS + Plasma 6, verified availability, documented choice | ✅ | Decisions 0001 and 0006, `check-packages.sh` |
| 4 | Distribution kernel, no custom kernel | ✅ | `linux-generic` 7.0 |
| 5 | CLAUDE Desktop (wallpaper, login, lock, taskbar, Start, notifications, quick settings, tray, themes, icons, sounds) | ✅ / 🟡 | 0.3.0. Wallpaper, SDDM login, lock screen, taskbar, Start menu, notifications and the light/dark themes are verified with screenshots in the VM tests. Quick‑settings pop‑ups, sound playback and the Plymouth splash on screen are not yet verified by a test (KI‑16) |
| 6 | Displays 1080p–4K, 60–160 Hz+, scaling, multi‑monitor, VRR, no artificial cap | ⬜ | Phase 3/9 (KWin Wayland, KScreen) |
| 7 | NVIDIA driver, Vulkan, OpenGL, CUDA, NVENC/NVDEC, monitoring, safe handling and recovery | ⬜ | Phase 6 |
| 8 | Steam, Proton, GameMode, MangoHud, Vulkan tools, controllers, Gaming Center, 4 profiles | ⬜ | Phase 5. All packages verified in the archive |
| 9 | Settings, Welcome, Update Manager, Gaming Center, System Monitor, AI Settings | ⬜ | Phases 4–7 |
| 10 | Optional AI service, secure keys, permissions, full disable incl. network block | ⬜ | Phase 7, design in ARCHITECTURE §4 |
| 11 | UEFI ISO, live environment | ✅ | `boot_iso.py` (UEFI, Secure Boot, BIOS) |
| 11 | Installation to a virtual disk, user creation, partitioning, bootloader | ✅ | `install_test.py` (scripted installer) |
| 11 | Graphical Calamares installer, NVIDIA handling, first boot config | ⬜ | Phase 8 |
| 11 | Never destructive without explicit authorisation | ✅ | Installer confirmation (decision 0005). Tests write only throw‑away QCOW2 files |
| 12 | Windows 11 + WSL2 workflow, spec VM, memory and storage guidance | ✅ docs / 🟡 untried on the real host | DEVELOPMENT.md |
| 13 | Modular structure (core, desktop, applications, integrations/claude-ai+steam, installer, branding, packages, recovery, scripts, tests, build, documentation) | ✅ | Repository layout |
| 14 | Balanced performance, minimal services, no telemetry | 🟡 | motd‑news/Pro adverts off. Service audit in Phase 9 |
| 15 | Secure packages, signed updates, permissions, firewall, no secrets in Git | ✅ base | SECURITY.md. Install test checks firewall, sudo, root lock, APT |
| 17 | README, ROADMAP, ARCHITECTURE, DEVELOPMENT, BUILD, INSTALLATION, SECURITY, CHANGELOG, HARDWARE-COMPATIBILITY, TESTING | ✅ | Repository root |
| 18 | System updates work | 🟡 | `apt-get update` from the installed system is tested. Full upgrade cycle in Phase 4 |
| 18 | Recovery instructions | ⬜ | Phase 8 |
