# Installing CLAUDE OS

> **Current state (0.1.0):** no graphical installer yet. The `minimal` ISO is
> a console live system for validating the boot chain. The Calamares installer
> is Phase 7 of the [roadmap](ROADMAP.md). Until it is released and tested,
> **do not try to install CLAUDE OS on a physical PC.**

## Requirements (target for 1.0)

| | Minimum | Recommended |
|---|---|---|
| CPU | x86‑64 (x86‑64‑v2), 2 cores | 4+ cores |
| RAM | 4 GB | 8–16 GB (gaming) |
| Disk | 40 GB | 128 GB+ SSD |
| Firmware | UEFI (Secure Boot supported) or legacy BIOS | UEFI |
| GPU | Any with a kernel driver | AMD/Intel (Mesa) or NVIDIA (proprietary driver) |

## Trying the live ISO in a virtual machine

1. Get `claude-os-<version>-<profile>-amd64.iso` and check it:
   `sha256sum -c claude-os-<version>-<profile>-amd64.iso.sha256`.
2. Create a VM:
   * **virt-manager / QEMU:** firmware *UEFI* (OVMF), chipset Q35, 4 GB RAM,
     2+ vCPUs. Attach the ISO as a CD‑ROM.
   * **VirtualBox:** Type *Linux / Ubuntu (64‑bit)*, tick *Enable EFI*, 4 GB
     RAM. Attach the ISO to the optical drive.
   * **VMware:** Firmware *UEFI*. Attach the ISO.
3. Boot. The GRUB menu offers:
   * **Try or Install CLAUDE OS**: normal live boot.
   * **Safe graphics**: `nomodeset`, for GPUs without a working driver.
   * **Serial console / debug**: kernel and login on the first serial port.
   * **Load to RAM**: copies the system into memory so you can remove the medium.
4. The minimal image stops at a text login. User `claude`, empty password.

## Writing a USB stick (for later releases)

The ISO is a hybrid image. Write it to the **whole device**, not to a
partition:

```bash
lsblk -o NAME,SIZE,MODEL,TRAN     # identify the USB stick, e.g. /dev/sdX
sudo dd if=claude-os-….iso of=/dev/sdX bs=4M status=progress oflag=sync
```

`dd` overwrites the target without asking, so double‑check the device name.
On Windows or macOS, use a GUI writer such as balenaEtcher or Rufus (DD mode).

## Installing (Phase 7 — not yet available)

This section will describe the Calamares flow: language, location (time zone),
keyboard, partitioning (erase disk, alongside, manual, encrypted), user
creation, and a summary screen that names the target disk and requires
confirmation before anything is written. It will also cover post‑installation
steps and dual boot with Windows.
