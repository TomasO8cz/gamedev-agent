# shellcheck shell=bash
# Shared helpers for CLAUDE OS build scripts. Source, do not execute.

CLAUDEOS_ROOT=${CLAUDEOS_ROOT:-$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)}
CLAUDEOS_VERSION=$(tr -d '[:space:]' < "$CLAUDEOS_ROOT/VERSION")
export CLAUDEOS_ROOT CLAUDEOS_VERSION

# Ubuntu base this release tracks. Changing it is a release-level decision
# (see documentation/decisions/0001-base-distribution.md).
UBUNTU_SUITE=${UBUNTU_SUITE:-resolute}
UBUNTU_VERSION=${UBUNTU_VERSION:-26.04}
export ARCH=amd64

log()  { printf '\033[1;34m[claude-os]\033[0m %s\n' "$*" >&2; }
warn() { printf '\033[1;33m[claude-os] WARNING:\033[0m %s\n' "$*" >&2; }
die()  { printf '\033[1;31m[claude-os] ERROR:\033[0m %s\n' "$*" >&2; exit 1; }

require_root() {
    [[ $EUID -eq 0 ]] || die "this step must run as root (it uses chroot, mount and loop devices)"
}

require_cmds() {
    local missing=() c
    for c in "$@"; do command -v "$c" >/dev/null 2>&1 || missing+=("$c"); done
    ((${#missing[@]} == 0)) || die "missing host tools: ${missing[*]} (run scripts/setup-build-host.sh)"
}

# Print the packages in one or more list files: strips comments and blank lines.
read_package_list() {
    local f
    for f in "$@"; do
        [[ -f $f ]] || die "package list not found: $f"
        sed -e 's/#.*//' -e 's/[[:space:]]\+$//' -e '/^[[:space:]]*$/d' "$f"
    done
}

# --- chroot mount management -------------------------------------------------
_CHROOT_MOUNTS=()

mount_chroot() {
    local root=$1 m
    for m in proc sys dev dev/pts run; do
        mkdir -p "$root/$m"
        mountpoint -q "$root/$m" && continue
        case $m in
            proc)    mount -t proc proc "$root/proc" ;;
            sys)     mount -t sysfs sysfs "$root/sys" ;;
            dev)     mount --bind /dev "$root/dev" ;;
            dev/pts) mount -t devpts devpts "$root/dev/pts" -o newinstance,ptmxmode=0666 ;;
            run)     mount -t tmpfs tmpfs "$root/run" ;;
        esac
        _CHROOT_MOUNTS+=("$root/$m")
    done
}

umount_chroot() {
    local root=$1 m
    for m in run dev/pts dev sys proc; do
        if mountpoint -q "$root/$m"; then
            umount -l "$root/$m" || warn "could not unmount $root/$m"
        fi
    done
    _CHROOT_MOUNTS=()
}

chroot_run() {
    local root=$1; shift
    LC_ALL=C.UTF-8 DEBIAN_FRONTEND=noninteractive DEBCONF_NONINTERACTIVE_SEEN=true \
        chroot "$root" "$@"
}
