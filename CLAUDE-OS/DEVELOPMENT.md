# Development guide

## Principles

1. **Real features only.** Every visible control performs a real action. A
   feature is "done" only after a test exercised it on a booted image.
2. **Integrate, do not fork.** Use Ubuntu and KDE packages. CLAUDE OS ships
   configuration, branding and its own applications, never patched copies of
   upstream components unless a decision record justifies it.
3. **Updateable.** Never edit files owned by a package in place. Use
   `/etc/xdg`, `/etc/*.d/` drop‑ins, dpkg diversions or CLAUDE OS packages.
4. **Least privilege.** GUIs never run as root. Privileged operations go
   through polkit‑authorised D‑Bus helpers or PackageKit.
5. **Reproducible.** Everything that ends up in the image comes from this
   repository plus the Ubuntu archive (and, later, a signed CLAUDE OS APT
   repository).

## Windows 11 + WSL2

The development PC runs Windows 11. All build and test commands run in
**WSL2 Ubuntu 24.04 or newer**. The Windows installation itself is never
modified by project scripts.

1. Inspect the host. Both scripts are read‑only:
   `powershell -ExecutionPolicy Bypass -File scripts\host\inspect-windows.ps1`
   on Windows, then `bash scripts/host/inspect-wsl.sh` inside WSL.
2. Keep the repository and `build/` on the **WSL file system** (`~/src/...`),
   not under `/mnt/c`. NTFS mounts break the permissions, symlinks and device
   nodes the build depends on, and they are slow.
3. Limit WSL's memory so Windows and a test VM stay responsive. In
   `%UserProfile%\.wslconfig` set:
   ```ini
   [wsl2]
   memory=10GB
   swap=8GB
   ```
   The host has 16 GB RAM. **Never run an ISO build and the 8 GB test VM at
   the same time.**
4. Copy finished ISOs to Windows for VMware or VirtualBox:
   `cp build/out/*.iso /mnt/c/Users/<you>/CLAUDE-OS-ISO/`.
5. Plan for 100–150 GB free on the host: build trees (~15–40 GB per profile),
   ISOs, VM disks and snapshots.

### Test VM (VMware Workstation or VirtualBox)
4 vCPU, 8 GB RAM, 60 GB dynamically allocated disk, **UEFI firmware**
(VirtualBox: *Enable EFI*; VMware: *UEFI*, optionally *Secure Boot*),
1920×1080 display, 3D acceleration where available, NAT networking. Take a
snapshot of the empty VM before every installation test, and another after a
successful install, before any risky change.

Automated tests (`tests/vm/*.py`) run headless QEMU inside WSL. They use KVM
when `/dev/kvm` exists (nested virtualisation) and software emulation
otherwise.

## Where things go

| Change | Location |
|---|---|
| Add an Ubuntu package | `core/packages/<list>.list`, then run `scripts/check-packages.sh` |
| New build variant | `core/profiles/<name>.profile` |
| System configuration done by script | `core/hooks/chroot/NN-name.sh` (`00–49` before packages, `50–98` after, `99` cleanup) |
| Static files in the image | `core/overlay/rootfs/` (mirrors `/`) |
| Live‑only packages | `core/packages/live.list` (removed by the installer) |
| Live boot menu | `core/boot/grub.cfg` |
| Install logic | `installer/cli/claude-os-install` (and Calamares config, Phase 8) |
| Own Debian packages | `packages/` |
| Optional components | `integrations/steam`, `integrations/claude-ai` |

## Workflow

```bash
git switch -c feature/my-change
$EDITOR core/...
tests/static/run.sh
sudo scripts/build-iso.sh --profile minimal --from configure   # or --from squashfs, ...
sudo tests/vm/boot_iso.py build/out/<iso> --firmware uefi
```

Before risky VM operations (installer and partitioning tests), use QCOW2
overlays or snapshots so you can roll back. Never point tests at physical
disks.

## Conventions

* Shell: `bash`, `set -Eeuo pipefail`, must pass `shellcheck` (config in
  `.shellcheckrc`).
* Python: 3.12+, standard library only for build and test tooling.
* Qt/QML apps (Phase 4+): C++20, CMake, KF6 and Qt 6.10 from the archive.
* Commits: imperative subject. Record user‑visible changes in `CHANGELOG.md`.
  Record major decisions as `documentation/decisions/NNNN-title.md`.
* Every release updates `documentation/KNOWN_ISSUES.md`.
