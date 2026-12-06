# Architecture

## 1. Layers

```
┌───────────────────────────────────────────────────────────────────────┐
│ CLAUDE apps (Qt 6/QML): Settings · Welcome · Update Manager ·         │  applications/
│ Gaming Center · System Monitor · AI Settings                          │
├───────────────────────────────────────────────────────────────────────┤
│ CLAUDE Desktop: Plasma 6 layout (centred taskbar, Start menu, tray,   │  desktop/
│ notification centre, quick settings), themes, icons, SDDM, lock       │
│ screen, Plymouth, sounds                                              │
├──────────────────────────────┬────────────────────────────────────────┤
│ Gaming (optional component)  │ Claude AI (optional, off by default)   │  integrations/
│ Steam · Proton · GameMode ·  │ claude-ai.service · D-Bus · polkit ·   │
│ MangoHud · Vulkan · profiles │ KWallet keys · nftables block when off │
├──────────────────────────────┴────────────────────────────────────────┤
│ KDE Plasma 6 · KWin (Wayland) · Qt 6 · PipeWire · NetworkManager ·    │  Ubuntu/Kubuntu
│ Flatpak · power-profiles-daemon · NVIDIA driver (if present)          │  26.04 packages
├───────────────────────────────────────────────────────────────────────┤
│ Ubuntu 26.04 LTS: Linux 7.0 generic · systemd · APT · AppArmor · ufw ·│  core/
│ unattended-upgrades · signed shim + GRUB (Secure Boot)                │
└───────────────────────────────────────────────────────────────────────┘
```

**The core rule: integrate, don't fork.** The kernel, desktop and libraries
come from the Ubuntu archive, so security updates flow through normal Ubuntu
channels. CLAUDE OS adds configuration, branding and its own applications,
moving into its own `.deb` packages (`packages/`) from Phase 3. Optional
components (gaming, AI) are separate packages and can be removed without
affecting the rest. Base selection is in decision 0001.

## 2. Image build pipeline

`scripts/build-iso.sh` is a staged, resumable pipeline that only uses tools
packaged in Ubuntu or Debian:

| Stage | What it does | Main tool |
|---|---|---|
| `bootstrap` | Minimal Ubuntu `resolute` root (`minbase` + apt) from the archive, `-updates` and `-security` | mmdebstrap |
| `configure` | Overlay `core/overlay/rootfs`, hooks `00–49`, the profile's package lists, hooks `50–98`, docs and tools, initramfs, manifest, cleanup hook `99` | apt in chroot |
| `squashfs` | Kernel and initrd, `filesystem.manifest(-remove)`, `filesystem.size`, compressed root | mksquashfs |
| `isotree` | `.disk/` metadata, GRUB `grub.cfg` and `loopback.cfg` | — |
| `bootloader` | UEFI: Microsoft‑signed **shim** → Canonical‑signed **GRUB** in an appended ESP. BIOS: El Torito GRUB built by the target's GRUB | mtools, grub-mkimage |
| `iso` | Hybrid ISO 9660 + GPT/MBR (DVD or USB, UEFI or BIOS), md5sum.txt, SHA‑256 | xorriso |

**Profiles** (`core/profiles/`) layer package lists: `minimal` (now), then
`desktop` (Phase 3), then `release` (desktop + gaming + installer, Phase 8).
Packages install without recommends where possible to meet the size target.

## 3. Live system and installation

* **Live boot.** casper (Ubuntu's live initramfs, decision 0002) mounts the
  read‑only squashfs with a tmpfs overlay.
* **Installation** copies that tested squashfs to disk, then purges the
  live‑only packages (`filesystem.manifest-remove`) and configures the system.
  Two front ends share these steps (decision 0005):
  * `installer/cli/claude-os-install`: a scripted UEFI installer, used by
    `tests/vm/install_test.py` and for recovery or expert installs. It refuses
    to run without an explicit erase confirmation of the named disk.
  * **Calamares** (Phase 8): the graphical installer, configured from Kubuntu's
    `calamares-settings-ubuntu-common`, with CLAUDE OS branding.
* **Disk layout** (automatic mode): GPT with a 512 MiB EFI system partition
  and an ext4 root, plus a swap file (2 GiB by default).
* **Boot chain on disk.** `grub-install --uefi-secure-boot` installs
  shim + signed GRUB in `EFI/ubuntu` plus the removable fallback `EFI/BOOT`.
  The signed GRUB's prefix is fixed to `/EFI/ubuntu`, so a drop‑in keeps
  `grub-install` on that directory while menus read "CLAUDE OS"
  (decision 0004).

## 4. Planned components

### CLAUDE Desktop (Phase 3, implemented in 0.3.0)
Plasma 6 on Wayland (KWin, SDDM on Wayland, PipeWire, XWayland for X11 apps).
A curated package set without recommends (`core/packages/desktop.list`) and
one branding package, `claude-desktop` (decision 0007, details in
`desktop/README.md`). Visual direction: dark navy/graphite surfaces
(`#0B0F17`, `#121826`), a subtle blue accent (`#3B82F6`), restrained
transparency and short animations (factor 0.75). All colours come from
`branding/palette.json`. It includes:
* the global themes CLAUDE Dark and CLAUDE Light, wired to Plasma's
  light/dark/automatic switch;
* a bottom panel with a centred Start menu and task manager, the system
  tray (quick settings, notifications), and the clock;
* the colour schemes, wallpapers (also on the lock screen), and the SDDM
  login theme;
* the Plymouth and Plasma splash screens, the icon theme (Breeze plus the
  CLAUDE OS logo) and the sound theme.

Defaults live in `/etc/xdg` and `/etc/sddm.conf.d`, so users can still change
everything. The desktop stays usable with animations and transparency turned
off.

### Displays and graphics
KWin on Wayland supports per‑monitor resolution and refresh rate (60, 120,
144, 160 Hz and others), fractional scaling, VRR/Adaptive Sync and HDR where
the driver supports them. All of this is exposed in CLAUDE Settings through
KScreen. CLAUDE OS sets no frame limit of its own.

### NVIDIA (Phase 6)
Detection and installation use `ubuntu-drivers` with Ubuntu's pre‑built,
signed kernel modules (`linux-modules-nvidia-*`). Those modules match the
running kernel and work with Secure Boot without MOK enrolment. CUDA, NVENC
and NVDEC come from the driver's libraries. Monitoring uses NVML
(`nvidia-smi`). Recovery: a "safe graphics" boot entry, then a documented
switch back to nouveau or Nova.

### Gaming and performance profiles (Phase 5)
Steam (`steam-installer`, multiverse) provides Proton and Proton Experimental.
GameMode, MangoHud, Gamescope, `vulkan-tools` and `steam-devices` (controller
udev rules) complete the stack. The profiles combine `power-profiles-daemon`
with GameMode and (Phase 9) scheduler and I/O settings:

| Profile | Power profile | Other |
|---|---|---|
| Balanced (default) | balanced | — |
| Performance | performance | — |
| Gaming | performance | GameMode on, notifications muted, compositor bypass for full‑screen windows |
| Power Saving | power-saver | reduced animations |

### System applications (Phases 4–7)
CLAUDE Settings, Welcome, Update Manager, Gaming Center, System Monitor and AI
Settings: Qt 6/QML front ends with C++ back ends sharing one QML style
module. Privileged work goes through **polkit‑authorised D‑Bus helpers** or
**PackageKit** (APT + Flatpak), never a root GUI. Each application wraps
reliable existing services (KScreen, NetworkManager, PackageKit, systemd) and
doesn't duplicate them.

### Claude AI (Phase 7, optional)
* `claude-ai.service` runs as a dedicated unprivileged user with full systemd
  sandboxing and is disabled by default.
* The D‑Bus API `org.claudeos.AI1` is a narrow set of capabilities, each gated
  by a polkit action. Sensitive actions always ask the user.
* A connector abstraction sits between the service and the model API (HTTPS),
  as an extension point for a future, separate JARVIS‑style project.
* The API key lives in the user's KWallet / Secret Service. It is never in a
  file, an environment variable or Git.
* **Master switch.** Turning AI off stops, disables and masks the unit and
  enables an nftables rule that drops all traffic of the AI service user.
  Turning it back on reverses these steps.

## 5. Performance principles
Balanced first: no unnecessary services enabled. Phase 9 audits this with
`systemd-analyze` and the boot time. There is no telemetry: Ubuntu's
motd‑news and Pro adverts are disabled. Wayland direct scanout and
compositor bypass for games. Measurements are recorded in TESTING.md, not
assumed.
