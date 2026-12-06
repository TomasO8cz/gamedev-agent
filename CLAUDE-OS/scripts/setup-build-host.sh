#!/usr/bin/env bash
# Install the host tools needed to build and test CLAUDE OS images.
# Supported build hosts: Ubuntu 24.04 LTS or newer, Debian 13 or newer (amd64).
set -Eeuo pipefail
[[ $EUID -eq 0 ]] || { echo "run as root (sudo $0)" >&2; exit 1; }

export DEBIAN_FRONTEND=noninteractive
apt-get update
apt-get install -y --no-install-recommends \
    mmdebstrap ubuntu-keyring squashfs-tools xorriso mtools dosfstools \
    grub-common qemu-system-x86 qemu-utils ovmf python3 shellcheck xz-utils curl ca-certificates \
    librsvg2-bin python3-pil dpkg-dev
echo "Build host ready."
