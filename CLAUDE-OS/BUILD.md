# Building CLAUDE OS

## Build host

* An x86‑64 machine running Ubuntu 24.04 LTS or newer, or Debian 13 or newer.
  A container also works if it is privileged enough to run `mount`, `chroot`
  and loop devices.
* Root access. The build uses chroot, bind mounts and loop devices.
* About 15 GB of free disk for the minimal profile and 20 GB for the desktop
  profile. A desktop build measured 5.4 GB of work directory plus a 1.8 GB
  ISO (0.3.0). The desktop install test needs another 7 GB for its
  virtual disk.
* Network access to `archive.ubuntu.com`, `security.ubuntu.com` (or the
  mirror you choose) and, from Phase 5, `repo.steampowered.com`.
* For VM tests, `/dev/kvm` strongly recommended. Without it QEMU falls back to
  software emulation (TCG), which works but is roughly 10–30× slower.

```bash
sudo scripts/setup-build-host.sh
```

### On Windows 11 (WSL2)

WSL2 Ubuntu meets these requirements. Keep the checkout on the WSL file
system and see [DEVELOPMENT.md](DEVELOPMENT.md#windows-11--wsl2) for memory
limits. Peak use: about 3 GB RAM for the minimal build and 6 GB for the desktop
build.

## Building an ISO

```bash
sudo scripts/build-iso.sh --profile minimal
```

Output goes to `build/out/`:

| File | Purpose |
|---|---|
| `claude-os-<version>-<profile>-amd64.iso` | Hybrid image: write to a USB stick or attach to a VM |
| `….iso.sha256` | Checksum |
| `….manifest` | Every package and version in the image |

### Options

| Option | Effect |
|---|---|
| `--profile NAME` | One of `core/profiles/*.profile` |
| `--stage NAME` | Re‑run a single stage (`bootstrap configure squashfs isotree bootloader iso`) |
| `--from NAME` | Re‑run from a stage onwards (e.g. `--from squashfs` after editing the boot menu) |
| `--clean` | Delete the profile's work directory first |
| `--mirror URL` | Use another Ubuntu mirror |
| `--snapshot STAMP` | Build against `snapshot.ubuntu.com` at a fixed point in time (e.g. `20261206T000000Z`) |
| `--workdir DIR` | Work directory (default `build/`) |

Stages are resumable. A stamp file in `build/<profile>/stamps/` marks each
completed stage, so a failed build continues from where it stopped.

### Reproducibility

* All inputs (package lists, hooks, overlay, boot config) are in Git.
* `SOURCE_DATE_EPOCH` defaults to the last Git commit time. It fixes the ISO
  timestamps, the squashfs timestamps and `.disk/info`.
* Use `--snapshot` to pin the package set. Without it the build uses the
  newest packages in the archive, which is what you want for a release that
  should ship current security fixes. The `.manifest` file records the exact
  versions either way.
* The shipped system's APT sources always point at the official archive,
  whatever mirror the build used (hook `90-apt-sources.sh`).
* Images are not yet bit‑for‑bit reproducible. Known causes include initramfs
  ordering and dpkg logs. Tracked in KNOWN_ISSUES.

## Testing

```bash
tests/static/run.sh                                          # lint + package availability
sudo tests/vm/boot_iso.py build/out/<iso> --firmware uefi     # UEFI (OVMF) boot test
sudo tests/vm/boot_iso.py build/out/<iso> --firmware uefi-secureboot  # Secure Boot enforced, Microsoft keys
sudo tests/vm/boot_iso.py build/out/<iso> --firmware bios     # legacy BIOS boot test
sudo tests/vm/install_test.py build/out/<iso>                 # install to a 60 GB QCOW2, boot it, check it
```

Test plans, checks and results are in [TESTING.md](TESTING.md).

The VM test boots the ISO headless, selects the *serial console* GRUB entry
with its hotkey and logs in as the live user. It then runs the checks listed in
`tests/vm/boot_iso.py` (`CHECKS`). It writes a JSON report and the full serial
log next to the ISO.

## Running the ISO by hand

```bash
qemu-system-x86_64 -machine q35 -accel kvm -m 4096 -smp 4 \
  -drive if=pflash,format=raw,readonly=on,file=/usr/share/OVMF/OVMF_CODE_4M.fd \
  -drive if=pflash,format=raw,file=$(cp /usr/share/OVMF/OVMF_VARS_4M.fd /tmp/vars.fd; echo /tmp/vars.fd) \
  -cdrom build/out/claude-os-0.1.0-minimal-amd64.iso
```

The VirtualBox, VMware and virt-manager steps are in [INSTALLATION.md](INSTALLATION.md).
