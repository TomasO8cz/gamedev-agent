# 0001 — Base: Kubuntu/Ubuntu 26.04 LTS, built with mmdebstrap

* Status: accepted (2026‑12‑06)

## Context
The product spec requires Kubuntu 26.04 LTS, KDE Plasma 6, Qt 6 and a real
installable ISO. Ubuntu's official image tooling (livecd-rootfs + Launchpad
builders) is tied to Canonical's build infrastructure and is hard to run
locally. Debian's live-build does not handle Ubuntu's casper/shim conventions.

## Decision
* Track Ubuntu **26.04 LTS (`resolute`)**: main, restricted, universe and
  multiverse, with the -updates and -security pockets. Kubuntu's desktop is
  installed from the same archive (`kubuntu-desktop`, Plasma 6.6, Qt 6.10).
* Build the root filesystem with **mmdebstrap** and our own chroot stage, and
  assemble the ISO with **xorriso** using the same layout Ubuntu uses (casper,
  `.disk/`, shim + `gcdx64.efi.signed`, appended EFI partition).
* No forked kernel or base packages.

## Consequences
* We get the full LTS support window and Ubuntu's security updates.
* The ISO layout matches Kubuntu's, so Calamares' Ubuntu modules work unchanged.
* We maintain a ~300‑line build script instead of a large build framework.
