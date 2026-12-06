# 0011 — Calamares as the graphical installer, mirroring claude-os-install

* Status: accepted (2026‑12‑06)

## Context
Phase 8 needs a graphical installer. Calamares is what Kubuntu uses and is in
the archive. The scripted installer `claude-os-install` (decision 0005)
already defines and tests the install steps.

## Decision
* Package `claude-installer`: Calamares settings and branding only, no
  dependency on Kubuntu's settings packages.
* The job sequence mirrors `claude-os-install`: GPT, 512 MiB EFI system
  partition, ext4 root, swap file, purge of the packages in
  `casper/filesystem.manifest-remove` (live tools and both installers),
  initramfs regenerated, then Ubuntu's signed shim + GRUB with boot loader id
  `ubuntu` (through `grub-install-sb`, which adds `--uefi-secure-boot`) and a
  shim‑based removable fallback.
* Offline and private: no GeoIP lookup, no internet check, no telemetry.
* Not yet offered: disk encryption (LUKS) and file systems other than ext4,
  because they are untested.
* Module configuration is validated against the schemas shipped with the
  installed Calamares version.

## Consequences
* The install logic is exercised end to end by the automated install test
  through `claude-os-install`. Calamares itself is tested for start‑up and
  configuration in the live session; a full graphical installation is on the
  manual release checklist until it can be driven automatically.
