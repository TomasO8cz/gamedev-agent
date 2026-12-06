# 0002 — casper live boot with initramfs-tools

* Status: accepted (2026‑12‑06)

## Context
Ubuntu 26.04 defaults to dracut for initramfs generation. Ubuntu's live‑boot
system, casper (also used by Kubuntu and its Calamares configuration),
is implemented as initramfs-tools scripts.

## Decision
Install `initramfs-tools` explicitly in the base package list and use casper
for the live medium. The build always (re)creates the initrd after all
packages are installed.

## Consequences
* Live boot, `toram` and `iso-scan` (booting the ISO file from disk) work as on Kubuntu.
* The installed system also uses initramfs-tools, a supported configuration.
  Revisit if casper gains dracut support.
