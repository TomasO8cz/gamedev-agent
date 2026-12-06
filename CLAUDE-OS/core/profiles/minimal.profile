# shellcheck shell=bash
# Minimal profile: console-only live/base image used to validate the boot chain
# (UEFI + BIOS, casper live boot, kernel, initramfs, branding) quickly.
PROFILE_DESCRIPTION="CLAUDE OS minimal base (console)"
PACKAGE_LISTS=(base live)
INSTALL_RECOMMENDS=0
SQUASHFS_COMP=(-comp xz -Xbcj x86 -b 1M)
