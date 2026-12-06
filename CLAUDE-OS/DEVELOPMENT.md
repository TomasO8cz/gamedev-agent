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

## Where things go

| Change | Location |
|---|---|
| Add an Ubuntu package | `core/packages/<list>.list`, then run `scripts/check-packages.sh` |
| New build variant | `core/profiles/<name>.profile` |
| System configuration done by script | `core/hooks/chroot/NN-name.sh` (`00–49` before packages, `50–98` after, `99` cleanup) |
| Static files in the image | `core/overlay/rootfs/` (mirrors `/`) |
| Live‑only packages | `core/packages/live.list` (removed by the installer) |
| Live boot menu | `core/boot/grub.cfg` |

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
