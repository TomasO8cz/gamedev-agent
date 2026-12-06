# Architecture

## 1. Layers

```
┌───────────────────────────────────────────────────────────────────────┐
│ CLAUDE apps (Qt6/QML): Settings · Store · Gaming Center · Monitor ·   │  applications/
│ Update Manager · Welcome                                              │
├───────────────────────────────────────────────────────────────────────┤
│ CLAUDE desktop: Plasma 6 shell layout (centred taskbar, Start menu,   │  desktop/
│ tray, notifications), Look-and-Feel, colour scheme, SDDM, Plymouth    │
├──────────────────────────────┬────────────────────────────────────────┤
│ Gaming integration           │ CLAUDE AI integration (off by default) │  integrations/
│ Steam · Proton · GameMode ·  │ claude-ai.service · D-Bus API ·        │
│ MangoHud · Gamescope ·       │ polkit permissions · nftables block    │
│ power profiles               │ when disabled                          │
├──────────────────────────────┴────────────────────────────────────────┤
│ KDE Plasma 6 · KWin (Wayland) · Qt 6 · PipeWire · NetworkManager ·    │  Kubuntu 26.04
│ Flatpak · Discover · Bluetooth · CUPS                                 │  packages
├───────────────────────────────────────────────────────────────────────┤
│ Ubuntu 26.04 LTS base: Linux 7.0 (generic) · systemd · APT · AppArmor │  core/
│ · ufw · unattended-upgrades · shim/GRUB (Secure Boot)                 │
└───────────────────────────────────────────────────────────────────────┘
```

The rule for every layer is to configure and integrate upstream components and
to fork nothing. Upstream Ubuntu packages remain the source of the kernel,
desktop and libraries, which keeps the system updateable through the normal
Ubuntu archive. CLAUDE OS adds configuration, branding and its own
applications on top. Later phases will ship these as `.deb` packages from a
CLAUDE OS APT repository.

## 2. Image build pipeline

`scripts/build-iso.sh` is a staged, resumable pipeline that only uses tools
packaged in Ubuntu or Debian:

| Stage | What it does | Main tool |
|---|---|---|
| `bootstrap` | Minimal Ubuntu `resolute` root filesystem (`minbase` + apt) from the archive, the `-updates` and `-security` pockets | mmdebstrap |
| `configure` | Copy `core/overlay/rootfs`, run hooks `00–49`, install the profile's package lists, run hooks `50–98`, rebuild initramfs, record the manifest, run cleanup hook `99` | apt in chroot |
| `squashfs` | Extract kernel and initrd, write `filesystem.manifest`, `filesystem.manifest-remove` and `filesystem.size`, compress the root | mksquashfs |
| `isotree` | `.disk/` metadata, GRUB `grub.cfg` and `loopback.cfg` | — |
| `bootloader` | UEFI: Microsoft‑signed **shim** → Canonical‑signed **GRUB** (`gcdx64.efi.signed`) in an appended EFI system partition. BIOS: GRUB El Torito image made by the target's own GRUB | mkfs.vfat, mtools, grub-mkimage |
| `iso` | Hybrid ISO 9660 + GPT/MBR image that boots as a DVD or as a USB stick on both UEFI and BIOS, plus `md5sum.txt` and SHA‑256 | xorriso |

A **profile** (`core/profiles/*.profile`) selects package lists, the
recommends policy and the compression. `minimal` validates the boot chain;
later profiles (`desktop`, then the release profile) add layers.

### Live boot and installation model

The live system uses **casper** (Ubuntu's live‑boot initramfs). The squashfs
file is mounted read‑only with a tmpfs overlay on top. In Phase 7 the installer
(**Calamares**, the installer Kubuntu itself uses) will copy the squashfs to
the target disk. It will then remove the packages in
`filesystem.manifest-remove` (casper, the installer) and install
`shim`/`grub` to the EFI system partition. The installed system therefore
contains exactly the package set that was tested live.

### Branding without forking base-files

`/usr/lib/os-release`, `/etc/lsb-release` and `/etc/issue*` are replaced
using **dpkg diversions** (`core/hooks/chroot/60-branding.sh`). When a
`base-files` update arrives, the Ubuntu copies go to `*.ubuntu` and the
CLAUDE OS identity stays in place. `ID=claudeos` and `ID_LIKE="ubuntu debian"`
let software that supports Ubuntu derivatives work as on Ubuntu.

## 3. Planned components (later phases)

* **Desktop (Phase 3).** A Plasma Look‑and‑Feel package (`org.claudeos.desktop`)
  with a centred icon‑only task manager, Kickoff‑based Start menu with search
  and pinning, system tray, notification centre and quick settings. It also
  includes a dark colour scheme with an electric‑blue accent (`#0096FF`) and a
  light variant, Kvantum‑free Breeze‑based styling, an SDDM theme, a Plymouth
  theme and a sound theme. Defaults ship in `/etc/xdg` so users can still
  override them.
* **System applications (Phase 4).** Qt 6/QML applications with C++ back ends.
  Privileged actions go through **polkit‑authorised D‑Bus helpers**, never
  through running the GUI as root. The Store and Update Manager use
  **PackageKit** for both APT and Flatpak.
* **Gaming (Phase 5).** Steam (`steam-installer` from multiverse), Proton via
  Steam, GameMode, MangoHud and Gamescope. `power-profiles-daemon` combined
  with a GameMode configuration provides the Balanced, Performance and Gaming
  profiles. `lm-sensors` and the GPU vendor tools supply hardware monitoring.
* **AI integration (Phase 6).** `claude-ai.service` runs as a dedicated
  unprivileged system user with a systemd sandbox. The `org.claudeos.AI1` D‑Bus
  interface uses polkit actions for each capability. A master switch disables
  and masks the unit and turns on an nftables rule that drops the service
  user's network traffic. API keys are stored in the user's KWallet and never
  in files. The assistant itself is out of scope.
* **Installer and recovery (Phase 7).** Calamares with CLAUDE OS branding and
  module configuration, plus a recovery boot entry and toolset (fsck, GRUB
  repair, Timeshift snapshots, diagnostics bundle).

Each major decision is recorded in `documentation/decisions/`.
