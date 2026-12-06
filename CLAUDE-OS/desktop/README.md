# CLAUDE Desktop (Phase 3)

CLAUDE Desktop is KDE Plasma 6 on Wayland with CLAUDE OS configuration and
artwork. It doesn't patch Plasma (decision 0007). The sources are in:

| What | Where |
|---|---|
| Plasma package selection (no recommends) | `core/packages/desktop.list`, profile `core/profiles/desktop.profile` |
| System integration (graphical target, SDDM, Flathub, no telemetry) | `core/hooks/chroot/64-desktop.sh` |
| Live-session-only settings (no auto-lock, no indexing) | `core/overlay/rootfs/usr/share/initramfs-tools/scripts/casper-bottom/35claude_live_settings` |
| Colour palette, the single source for all colours | `branding/palette.json` |
| Logo and wallpapers (SVG sources) | `branding/logo/`, `branding/wallpaper/` |
| Everything installed on the system | package `packages/claude-desktop/` |

## What `claude-desktop` installs

* **Global themes** `org.claudeos.desktop` (CLAUDE Dark, default) and
  `org.claudeos.desktop.light` (CLAUDE Light). Both appear in System
  Settings › Quick Settings as the light/dark/automatic switch.
* **Panel layout.** A bottom bar holding a centred Start menu (Kickoff with
  the CLAUDE OS icon) and a task manager with pinned Files, Terminal, Discover
  and Settings. On the right: the system tray (network, audio, Bluetooth,
  battery and brightness quick settings, notifications), the clock with the
  date, and Show desktop.
* **Colour schemes** `ClaudeDark` / `ClaudeLight`, generated from the palette
  by `tools/gen_colorschemes.py`.
* **Wallpapers** `ClaudeOS` / `ClaudeOS-Light` (3840, 2560 and 1920 px), also
  used on the lock screen.
* **Login screen.** SDDM theme `claude-os` (Qt 6, Wayland greeter): clock,
  user selection, password, Caps Lock warning, session selection, and
  sleep, restart and shut down buttons.
* **Boot splash.** Plymouth theme `claude-os` (logo, progress dots, disk
  password prompt) and a Plasma splash.
* **Icons.** `ClaudeOS` / `ClaudeOS-Light` inherit Breeze and add the
  distribution logo (`start-here-claude-os`).
* **Sounds.** The `claude-os` sound theme: 15 short, quiet sounds synthesised
  by `tools/gen_sounds.py`.
* **Defaults** in `/etc/xdg` (Inter fonts, short animations, window buttons)
  and `/etc/sddm.conf.d`. Users' own settings always take precedence.

## Build and test
```bash
sudo scripts/build-iso.sh --profile desktop                 # builds claude-desktop too
sudo tests/vm/boot_iso.py build/out/claude-os-*-desktop-amd64.iso --desktop --firmware uefi-secureboot
sudo tests/vm/install_test.py build/out/claude-os-*-desktop-amd64.iso --desktop
```
The tests save screenshots next to the report (`*.screens/`).
