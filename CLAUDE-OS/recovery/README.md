# CLAUDE OS recovery guide

What to do when the computer does not start normally. The steps go from the
least to the most invasive. None of them deletes personal files.

## 1. Open the boot menu

The GRUB menu is hidden for a fast start. To show it, press **Esc** (UEFI) or
hold **Shift** (legacy BIOS) right after the firmware logo. It offers:

| Entry | Use it when |
|---|---|
| **CLAUDE OS** | Normal start |
| **CLAUDE OS (safe graphics)** | Black screen or frozen desktop after a graphics driver change. Starts with kernel mode setting off and the NVIDIA modules blocked |
| **Advanced options → recovery mode** | The system does not reach the login screen at all. Gives a root shell menu (`fsck`, network, `root`) |
| **UEFI Firmware Settings** | Boot order, Secure Boot |

## 2. Graphics driver problems (black screen, crashes in games)

1. Start **CLAUDE OS (safe graphics)** and log in.
2. Open **CLAUDE Settings → Graphics drivers → Remove NVIDIA driver
   (recovery)** and confirm with your password, or in a terminal:
   `pkexec /usr/libexec/claude-os/driver-helper recover`
3. Restart. The open‑source driver is used. Install a different driver
   version from the same page later if needed.

The helper logs to `/var/log/claude-os/driver-helper.log`.

## 3. The desktop does not start, but the system does

* At the login screen press **Ctrl+Alt+F3** for a text console, log in, and
  check `journalctl -b -p err`.
* A broken user configuration can be tested with a new user:
  `sudo adduser test` and log in as `test`. If that works, rename
  `~/.config/plasma*` and `~/.config/kwin*` of the affected user.
* A failed update: `sudo apt --fix-broken install` then `sudo dpkg --configure -a`.

## 4. The system does not boot: repair from the USB stick

Boot the CLAUDE OS USB stick (**Try CLAUDE OS**), open Konsole, and mount the
installed system. Replace `nvme0n1` with your disk (`lsblk` shows it).

```sh
sudo mount /dev/nvme0n1p2 /mnt          # root partition
sudo mount /dev/nvme0n1p1 /mnt/boot/efi # EFI system partition
for d in dev proc sys run; do sudo mount --rbind /$d /mnt/$d; done
sudo chroot /mnt
```

Inside the chroot:

| Problem | Command |
|---|---|
| Boot loader missing or broken | `grub-install --target=x86_64-efi --efi-directory=/boot/efi --uefi-secure-boot && update-grub` |
| Kernel or initramfs broken | `update-initramfs -u -k all` |
| NVIDIA driver blocks boot | `/usr/libexec/claude-os/driver-helper recover` |
| File system errors | leave the chroot, unmount, then `sudo fsck -f /dev/nvme0n1p2` |
| Forgotten password | `passwd USERNAME` |

Leave with `exit`, then `sudo umount -R /mnt` and restart.

## 5. Save your files before reinstalling

From the USB stick, mount the root partition as above and copy `/mnt/home/<you>`
to an external disk with Dolphin. A reinstall with the installer erases the
whole disk.

## 6. Collect information for a bug report

```sh
claude-sysinfo --json > ~/claude-os-report.json
journalctl -b -p warning > ~/claude-os-journal.txt
sudo /usr/libexec/claude-os/size-report >> ~/claude-os-report.txt
```

The installation logs are in `/var/log/installer/`, and the build and install
information is in `/etc/claude-os/`.

## Not yet available

Automatic snapshots before updates (Timeshift / btrfs) and a one‑click
diagnostics bundle are not part of 0.9. See ROADMAP.md.
