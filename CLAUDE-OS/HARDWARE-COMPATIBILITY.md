# Hardware compatibility

Status key: ✅ verified by a test · 🟡 expected to work (upstream support),
not yet verified · ❌ not supported · — not applicable yet.
Nothing in this file has been verified on **physical** hardware yet (KI-4).

## Development and primary target PC

| Component | Specified | Detected | Notes |
|---|---|---|---|
| OS (host) | Windows 11 | pending | Run `scripts/host/inspect-windows.ps1` |
| CPU | AMD Ryzen 5 (model unknown) | pending | No CPU‑specific optimisation until the model is detected. Images target generic x86‑64‑v2 |
| RAM | 16 GB DDR4 | pending | |
| GPU | NVIDIA GeForce RTX 4070 | pending | Ada Lovelace. Needs the proprietary driver (Phase 6) |
| Virtualisation, WSL2 | required | pending | `scripts/host/inspect-wsl.sh` |

## Virtual machines

| Platform | Firmware | Status | Evidence |
|---|---|---|---|
| QEMU q35 (TCG) | OVMF UEFI | ✅ live boot + install + boot from disk | TESTING.md, test reports |
| QEMU q35 (TCG) | OVMF UEFI, Secure Boot enforced, MS keys | ✅ live boot + install + boot from disk | same |
| QEMU q35 (TCG) | SeaBIOS (legacy) | ✅ live boot only. Installing in BIOS mode is not supported | same |
| VMware Workstation 17 | UEFI | 🟡 | manual test planned |
| VirtualBox 7 | UEFI | 🟡 | manual test planned. EFI/BOOT fallback (verified in QEMU) covers VirtualBox losing NVRAM entries |

## Components (target state for 1.0)

| Area | Support | Status |
|---|---|---|
| AMD/Intel CPUs | Ubuntu generic kernel 7.0, `amd64-microcode`, `intel-microcode` | 🟡 |
| NVIDIA RTX 20/30/40/50 | Proprietary driver through `ubuntu-drivers` (signed modules). Vulkan, OpenGL, CUDA, NVENC/NVDEC, NVML monitoring | — Phase 6 |
| AMD Radeon / Intel graphics | Mesa (RADV/ANV Vulkan), in the archive | 🟡 |
| Displays | 1080p/1440p/4K, 60–165 Hz+, fractional scaling, VRR, multi‑monitor through KWin Wayland | — Phase 3/9 |
| Wi‑Fi / Bluetooth | `linux-firmware`, NetworkManager, BlueZ | 🟡 Wi‑Fi firmware present in the image. Bluetooth from Phase 3 |
| Audio | PipeWire + WirePlumber, SOF firmware | — Phase 3 |
| Game controllers | `steam-devices` udev rules, xpad (in kernel) | — Phase 5 |
| Wired network | NetworkManager (all devices managed) | ✅ in VM (virtio‑net) |
| Storage | NVMe, SATA, virtio. ext4 root. LUKS planned for Calamares | ✅ virtio‑blk |

## Gaming compatibility limits (to be documented in detail in Phase 5)

* Windows games run through **Proton**. Compatibility varies per game; see
  ProtonDB. CLAUDE OS does not guarantee that a given title runs.
* Games whose **anti‑cheat** does not enable Linux/Proton support (for
  example some kernel‑level anti‑cheat systems) won't run. CLAUDE OS never
  modifies game files or anti‑cheat configuration.
* Frame rate depends on GPU, CPU, game, driver, settings and monitor. The OS
  sets no frame limit of its own. The desktop runs at the monitor's refresh
  rate (e.g. 2560×1440 at 160 Hz on capable hardware).
