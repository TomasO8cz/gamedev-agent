#!/usr/bin/env bash
# CLAUDE OS - read-only inspection of the WSL2 (or any Linux) build environment.
# Changes nothing. Run inside WSL:  bash scripts/host/inspect-wsl.sh
set -uo pipefail
row() { printf '%-30s %s\n' "$1" "$2"; }
echo "== Linux build environment"
row "Kernel" "$(uname -r)"
row "Distribution" "$(. /etc/os-release; echo "$PRETTY_NAME")"
row "WSL" "$(grep -qi microsoft /proc/version && echo "yes ($(grep -o 'WSL2\?' /proc/version | head -1 || echo WSL))" || echo no)"
row "systemd as PID 1" "$([[ $(ps -p 1 -o comm=) == systemd ]] && echo yes || echo no)"
row "CPU" "$(grep -m1 'model name' /proc/cpuinfo | cut -d: -f2- | xargs)"
row "vCPUs" "$(nproc)"
row "x86-64 level" "$(/lib64/ld-linux-x86-64.so.2 --help 2>/dev/null | grep -oE 'x86-64-v[0-9] \(supported, searched\)' | head -1 | cut -d' ' -f1 || echo unknown)"
row "RAM" "$(free -h | awk '/^Mem:/{print $2" total, "$7" available"}')"
row "Swap" "$(free -h | awk '/^Swap:/{print $2}')"
row "Free disk in \$HOME" "$(df -h --output=avail "$HOME" | tail -1 | xargs)"
row "\$HOME on Windows drive?" "$([[ $(df --output=fstype "$HOME" | tail -1) == 9p || $HOME == /mnt/* ]] && echo 'YES - move the build to the Linux file system' || echo no)"
row "/dev/kvm (nested virt.)" "$([[ -e /dev/kvm ]] && echo present || echo 'absent (VM tests will use slow TCG)')"
row "Loop devices" "$(ls /dev/loop-control >/dev/null 2>&1 && echo available || echo missing)"
row "sudo" "$(sudo -n true 2>/dev/null && echo 'passwordless' || echo 'password required (fine)')"
echo
echo "== Build tools"
for t in mmdebstrap mksquashfs xorriso mkfs.vfat mcopy qemu-system-x86_64 shellcheck git; do
    row "$t" "$(command -v "$t" >/dev/null && echo ok || echo 'missing (scripts/setup-build-host.sh)')"
done
