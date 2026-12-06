# Installing CLAUDE OS

> **Current state (0.2.0):** the `minimal` ISO is a console system. It can be
> installed into a **virtual machine** with the scripted installer
> `claude-os-install`, which is tested automatically. The graphical Calamares
> installer, the desktop and NVIDIA support follow in later phases. **Do not
> install on a physical PC yet**, and never on a disk that holds data you
> want to keep.

## Requirements (target for 1.0)

| | Minimum | Recommended |
|---|---|---|
| CPU | x86‑64‑v2, 2 cores | 4+ cores (e.g. AMD Ryzen 5) |
| RAM | 4 GB | 16 GB |
| Disk | 32 GB (installer refuses less than 20 GB) | 128 GB+ SSD (games need more) |
| Firmware | UEFI (Secure Boot supported) | UEFI |
| GPU | Any with a kernel driver | NVIDIA RTX (proprietary driver) or AMD/Intel (Mesa) |

## 1. Create the test VM

Check the image: `sha256sum -c claude-os-<version>-minimal-amd64.iso.sha256`.

| Setting | VMware Workstation | VirtualBox |
|---|---|---|
| Guest OS type | Ubuntu 64‑bit | Linux / Ubuntu (64‑bit) |
| Firmware | UEFI (Secure Boot optional) | System → *Enable EFI* |
| CPUs / RAM | 4 / 8 GB | 4 / 8192 MB |
| Disk | 60 GB, split, not pre‑allocated | 60 GB VDI, dynamically allocated |
| Display | 1920×1080, *Accelerate 3D graphics* | VMSVGA, *Enable 3D Acceleration* |
| Network | NAT | NAT |
| CD/DVD | the ISO | the ISO |

Take a snapshot ("empty") before installing.

## 2. Boot the live system

The GRUB menu offers:

* **Try or Install CLAUDE OS**: normal live boot.
* **Safe graphics**: `nomodeset`, for GPUs without a working driver.
* **Serial console / debug**: kernel and login on the first serial port.
* **Load to RAM**: copies the system into memory.

Log in as user `claude` with an empty password. This applies to the live
session only.

## 3. Install (scripted installer)

```bash
lsblk -o NAME,SIZE,TYPE,MODEL          # find the empty virtual disk, e.g. /dev/sda or /dev/vda
sudo claude-os-install --disk /dev/sda --username yourname --fullname "Your Name" \
     --timezone Europe/Prague --locale cs_CZ.UTF-8 --keymap cz --hostname my-pc
```

The installer:

1. Checks that it is running from the live medium in UEFI mode, that the
   disk is a whole, unmounted disk of at least 20 GB, and that it is not the
   live medium.
2. Shows the disk and **asks you to type its path** to confirm erasing it.
   Nothing is written before that.
3. Creates a GPT disk with a 512 MiB EFI partition and an ext4 root, copies
   the system and removes the live‑only packages. It then sets locale, time
   zone, keyboard and host name, creates your user (administrator through
   `sudo`) and a 2 GiB swap file, and installs the signed shim + GRUB.
4. Writes a log to `/var/log/claude-os-install.log`, which is also copied to
   the installed system.

Run `claude-os-install --help` for all options. When it reports
`INSTALLATION COMPLETE`, run `sudo poweroff`, remove the ISO from the VM and
start it again.

## 4. First boot

Log in with the user you created. The system:

* Generates a unique machine ID.
* Enables the firewall (incoming connections blocked).
* Gets its network address over DHCP through NetworkManager.
* Installs security updates automatically.

Update by hand with `sudo apt update && sudo apt full-upgrade`. The GRUB
menu is hidden; press **Esc** during start‑up to reach it (including
recovery mode).

## Writing a USB stick (for later releases)

The ISO is a hybrid image. Write it to the **whole device**:

```bash
lsblk -o NAME,SIZE,MODEL,TRAN     # identify the USB stick, e.g. /dev/sdX
sudo dd if=claude-os-….iso of=/dev/sdX bs=4M status=progress oflag=sync
```

On Windows, use Rufus (DD image mode) or balenaEtcher.

## Graphical installation (Phase 8)

The graphical Calamares installer will offer language, location, keyboard,
partitioning (erase disk, alongside Windows, manual) and user creation. Its
summary screen names the target disk and requires confirmation before
anything is written. It will also offer NVIDIA driver selection.
