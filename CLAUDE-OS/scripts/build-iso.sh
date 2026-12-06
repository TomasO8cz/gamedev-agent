#!/usr/bin/env bash
# CLAUDE OS ISO build pipeline.
#
#   sudo scripts/build-iso.sh --profile minimal
#
# Stages (each is resumable; a stamp file marks completion):
#   bootstrap   mmdebstrap a minimal Ubuntu root filesystem
#   configure   overlay files, package lists, chroot hooks, initramfs
#   squashfs    kernel/initrd extraction, manifests, filesystem.squashfs
#   isotree     ISO directory layout, GRUB config, metadata
#   bootloader  signed shim+GRUB (UEFI) and GRUB El Torito image (BIOS)
#   iso         hybrid ISO (UEFI + BIOS, USB + optical) and checksums
#
# See BUILD.md for details.
set -Eeuo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/lib/common.sh"

PROFILE=minimal
WORKDIR=${WORKDIR:-$CLAUDEOS_ROOT/build}
MIRROR=${MIRROR:-http://archive.ubuntu.com/ubuntu}
SECURITY_MIRROR=${SECURITY_MIRROR:-http://security.ubuntu.com/ubuntu}
SNAPSHOT=${SNAPSHOT:-}          # e.g. 20261206T000000Z -> snapshot.ubuntu.com
ONLY_STAGE=""
FROM_STAGE=""
STAGES=(bootstrap configure squashfs isotree bootloader iso)

usage() {
    cat <<EOF
Usage: sudo $0 [options]
  --profile NAME     build profile from core/profiles (default: minimal)
  --workdir DIR      build directory (default: $CLAUDEOS_ROOT/build)
  --mirror URL       Ubuntu archive mirror (default: $MIRROR)
  --snapshot STAMP   build against snapshot.ubuntu.com at STAMP (reproducible)
  --stage NAME       run only this stage
  --from NAME        (re)run from this stage onwards
  --clean            delete the profile's work directory first
  -h, --help         this help
Stages: ${STAGES[*]}
EOF
}

CLEAN=0
while (($#)); do
    case $1 in
        --profile)  PROFILE=$2; shift 2 ;;
        --workdir)  WORKDIR=$2; shift 2 ;;
        --mirror)   MIRROR=$2; shift 2 ;;
        --snapshot) SNAPSHOT=$2; shift 2 ;;
        --stage)    ONLY_STAGE=$2; shift 2 ;;
        --from)     FROM_STAGE=$2; shift 2 ;;
        --clean)    CLEAN=1; shift ;;
        -h|--help)  usage; exit 0 ;;
        *) usage; die "unknown option: $1" ;;
    esac
done

LOCAL_PACKAGES=()
REMOVE_AFTER_INSTALL_LISTS=(live)
REMOVE_AFTER_INSTALL_PACKAGES=()
PROFILE_FILE=$CLAUDEOS_ROOT/core/profiles/$PROFILE.profile
[[ -f $PROFILE_FILE ]] || die "no such profile: $PROFILE"
# shellcheck source=/dev/null
source "$PROFILE_FILE"

if [[ -n $SNAPSHOT ]]; then
    MIRROR=https://snapshot.ubuntu.com/ubuntu/$SNAPSHOT
    SECURITY_MIRROR=$MIRROR
fi

W=$WORKDIR/$PROFILE
ROOTFS=$W/rootfs
ISOTREE=$W/iso
STAMPS=$W/stamps
OUT=$WORKDIR/out
ISO_NAME=claude-os-$CLAUDEOS_VERSION-$PROFILE-$ARCH.iso
VOLID="CLAUDE_OS_${CLAUDEOS_VERSION//./_}"

# Reproducibility: every timestamp derives from the last commit touching the tree.
if [[ -z ${SOURCE_DATE_EPOCH:-} ]]; then
    SOURCE_DATE_EPOCH=$(git -C "$CLAUDEOS_ROOT" log -1 --format=%ct 2>/dev/null || date +%s)
fi
export SOURCE_DATE_EPOCH

require_root
require_cmds mmdebstrap mksquashfs xorriso mkfs.vfat mcopy mmd chroot gpg

cleanup() {
    local rc=$?
    umount_chroot "$ROOTFS" 2>/dev/null || true
    ((rc == 0)) || warn "build failed (exit $rc); fix the problem and re-run — completed stages are skipped"
}
trap cleanup EXIT

((CLEAN)) && { log "cleaning $W"; umount_chroot "$ROOTFS" 2>/dev/null || true; rm -rf "$W"; }
mkdir -p "$STAMPS" "$OUT"

# ------------------------------------------------------------------ stages ---

stage_bootstrap() {
    rm -rf "$ROOTFS"
    local comps="main restricted universe multiverse"
    log "bootstrapping Ubuntu $UBUNTU_VERSION ($UBUNTU_SUITE) from $MIRROR"
    mmdebstrap --mode=root --variant=minbase --arch="$ARCH" \
        --keyring=/usr/share/keyrings/ubuntu-archive-keyring.gpg \
        --aptopt='Acquire::Retries "5"' \
        --include=apt,ca-certificates \
        "$UBUNTU_SUITE" "$ROOTFS" \
        "deb $MIRROR $UBUNTU_SUITE $comps" \
        "deb $MIRROR $UBUNTU_SUITE-updates $comps" \
        "deb $SECURITY_MIRROR $UBUNTU_SUITE-security $comps"
}

run_hooks() {   # run_hooks MIN MAX
    local h n
    for h in "$CLAUDEOS_ROOT"/core/hooks/chroot/[0-9][0-9]-*.sh; do
        n=$(basename "$h"); n=$((10#${n:0:2}))
        ((n >= $1 && n <= $2)) || continue
        log "hook $(basename "$h")"
        install -m 0755 "$h" "$ROOTFS/tmp/claudeos-hook"
        chroot_run "$ROOTFS" env CLAUDEOS_VERSION="$CLAUDEOS_VERSION" CLAUDEOS_PROFILE="$PROFILE" \
            CLAUDEOS_PACKAGE_LISTS="${PACKAGE_LISTS[*]}" UBUNTU_SUITE="$UBUNTU_SUITE" UBUNTU_VERSION="$UBUNTU_VERSION" /tmp/claudeos-hook
        rm -f "$ROOTFS/tmp/claudeos-hook"
    done
}

stage_configure() {
    mount_chroot "$ROOTFS"

    # Build-time only: no daemons start inside the chroot; use host DNS.
    printf '#!/bin/sh\nexit 101\n' > "$ROOTFS/usr/sbin/policy-rc.d"
    chmod 0755 "$ROOTFS/usr/sbin/policy-rc.d"
    rm -f "$ROOTFS/etc/resolv.conf"; cp -L /etc/resolv.conf "$ROOTFS/etc/resolv.conf"

    log "applying rootfs overlay"
    cp -rT --preserve=mode,timestamps "$CLAUDEOS_ROOT/core/overlay/rootfs" "$ROOTFS"
    install -d "$ROOTFS/usr/share/doc/claude-os"
    install -m 0644 "$CLAUDEOS_ROOT"/{README,INSTALLATION,SECURITY,CHANGELOG}.md \
        "$CLAUDEOS_ROOT/documentation/KNOWN_ISSUES.md" "$ROOTFS/usr/share/doc/claude-os/"
    # Scripted installer (live session only; it deletes itself from the target).
    install -m 0755 "$CLAUDEOS_ROOT/installer/cli/claude-os-install" "$ROOTFS/usr/sbin/claude-os-install"
    install -D -m 0755 "$CLAUDEOS_ROOT/scripts/measure-size.sh" "$ROOTFS/usr/libexec/claude-os/size-report"

    # Public signing keys of extra APT repositories, for the hooks (core/keys).
    # Each must match its committed fingerprint file.
    local key fpr
    for key in "$CLAUDEOS_ROOT"/core/keys/*.gpg; do
        fpr=$(gpg --show-keys --with-colons "$key" 2>/dev/null | awk -F: '/^fpr:/ {print $10; exit}')
        [[ $fpr == "$(tr -d '[:space:]' < "${key%.gpg}.fingerprint")" ]] || die "fingerprint mismatch: $key"
    done
    rm -rf "$ROOTFS/tmp/claudeos-keys"
    cp -r "$CLAUDEOS_ROOT/core/keys" "$ROOTFS/tmp/claudeos-keys"
    run_hooks 0 49
    rm -rf "$ROOTFS/tmp/claudeos-keys"

    local apt_opts=(-y -o Dpkg::Options::=--force-confdef -o Dpkg::Options::=--force-confold)
    ((INSTALL_RECOMMENDS)) || apt_opts+=(--no-install-recommends)
    chroot_run "$ROOTFS" apt-get update
    chroot_run "$ROOTFS" apt-get "${apt_opts[@]}" dist-upgrade
    local list pkgs
    for list in "${PACKAGE_LISTS[@]}"; do
        mapfile -t pkgs < <(read_package_list "$CLAUDEOS_ROOT/core/packages/$list.list")
        log "installing package list '$list' (${#pkgs[@]} packages)"
        chroot_run "$ROOTFS" apt-get "${apt_opts[@]}" install "${pkgs[@]}"
    done

    # CLAUDE OS's own packages (packages/*), built on the host from this tree.
    if ((${#LOCAL_PACKAGES[@]})); then
        DEBS_DIR=$W/debs "$CLAUDEOS_ROOT/scripts/build-packages.sh" "${LOCAL_PACKAGES[@]}"
        mkdir -p "$ROOTFS/tmp/claudeos-debs"
        cp "$W"/debs/*.deb "$ROOTFS/tmp/claudeos-debs/"
        local debs=()
        for p in "${LOCAL_PACKAGES[@]}"; do debs+=("/tmp/claudeos-debs/${p}_${CLAUDEOS_VERSION}_all.deb"); done
        log "installing CLAUDE OS packages: ${LOCAL_PACKAGES[*]}"
        chroot_run "$ROOTFS" apt-get "${apt_opts[@]}" install --reinstall "${debs[@]}"
        rm -rf "$ROOTFS/tmp/claudeos-debs"
    fi

    run_hooks 50 98

    # (Re)create every initrd: with --no-install-recommends none exists yet, and
    # casper's live-boot scripts must be included in any case.
    log "generating initramfs (casper live-boot scripts)"
    chroot_run "$ROOTFS" update-initramfs -d -k all 2>/dev/null || true
    chroot_run "$ROOTFS" update-initramfs -c -k all

    # Package manifests are recorded before the cleanup hook drops apt lists.
    chroot_run "$ROOTFS" dpkg-query -W --showformat='${Package}\t${Version}\n' > "$W/filesystem.manifest"

    run_hooks 99 99
    rm -f "$ROOTFS/usr/sbin/policy-rc.d"
    # Restore systemd-resolved's stub resolver for the shipped system.
    rm -f "$ROOTFS/etc/resolv.conf"
    ln -s ../run/systemd/resolve/stub-resolv.conf "$ROOTFS/etc/resolv.conf"
    umount_chroot "$ROOTFS"
}

stage_squashfs() {
    mkdir -p "$ISOTREE/casper"
    local kver
    kver=$(find "$ROOTFS/boot" -maxdepth 1 -name 'vmlinuz-*' -printf '%f\n' | sed 's/^vmlinuz-//' | sort -V | tail -n1)
    [[ -n $kver ]] || die "no kernel found in rootfs/boot"
    log "kernel $kver"
    cp "$ROOTFS/boot/vmlinuz-$kver" "$ISOTREE/casper/vmlinuz"
    cp "$ROOTFS/boot/initrd.img-$kver" "$ISOTREE/casper/initrd"

    cp "$W/filesystem.manifest" "$ISOTREE/casper/filesystem.manifest"
    local l
    { for l in "${REMOVE_AFTER_INSTALL_LISTS[@]}"; do read_package_list "$CLAUDEOS_ROOT/core/packages/$l.list"; done
      printf '%s\n' "${REMOVE_AFTER_INSTALL_PACKAGES[@]}"; } | sed '/^$/d' > "$ISOTREE/casper/filesystem.manifest-remove"
    du -sx --block-size=1 "$ROOTFS" | cut -f1 > "$ISOTREE/casper/filesystem.size"

    rm -f "$ISOTREE/casper/filesystem.squashfs"
    log "creating filesystem.squashfs (${SQUASHFS_COMP[*]})"
    mksquashfs "$ROOTFS" "$ISOTREE/casper/filesystem.squashfs" -noappend \
        "${SQUASHFS_COMP[@]}" -wildcards -e 'proc/*' 'sys/*' 'dev/*' 'run/*' 'tmp/*'
}

stage_isotree() {
    mkdir -p "$ISOTREE/.disk" "$ISOTREE/boot/grub"
    local date
    date=$(date -u -d "@$SOURCE_DATE_EPOCH" +%Y%m%d)
    printf 'CLAUDE OS %s "%s" - %s %s (%s)\n' "$CLAUDEOS_VERSION" "$PROFILE" "Release" "$ARCH" "$date" > "$ISOTREE/.disk/info"
    echo "full_cd/single" > "$ISOTREE/.disk/cd_type"
    : > "$ISOTREE/.disk/base_installable"
    cp "$CLAUDEOS_ROOT/core/boot/grub.cfg" "$ISOTREE/boot/grub/grub.cfg"
    # loopback.cfg lets GRUB on an installed system boot this ISO file directly.
    sed -e 's|boot=casper|boot=casper iso-scan/filename=${iso_path}|' \
        -e '/^if serial/,/^fi$/d' "$CLAUDEOS_ROOT/core/boot/grub.cfg" > "$ISOTREE/boot/grub/loopback.cfg"
    cat > "$ISOTREE/README.diskdefines" <<EOF
#define DISKNAME  CLAUDE OS $CLAUDEOS_VERSION $PROFILE $ARCH
#define TYPE  binary
#define ARCH  $ARCH
#define DISKNUM  1
#define TOTALNUM  0
EOF
}

stage_bootloader() {
    local efidir=$W/efi shim grub mm
    shim=$ROOTFS/usr/lib/shim/shimx64.efi.signed.latest
    [[ -f $shim ]] || shim=$ROOTFS/usr/lib/shim/shimx64.efi.signed
    mm=$ROOTFS/usr/lib/shim/mmx64.efi
    grub=$ROOTFS/usr/lib/grub/x86_64-efi-signed/gcdx64.efi.signed
    for f in "$shim" "$mm" "$grub"; do [[ -f $f ]] || die "missing boot file: $f"; done

    # --- UEFI: shim (Microsoft-signed) -> GRUB (Canonical-signed) -------------
    rm -rf "$efidir"; mkdir -p "$efidir/EFI/boot" "$ISOTREE/EFI/boot"
    cp "$shim" "$efidir/EFI/boot/bootx64.efi"
    cp "$mm"   "$efidir/EFI/boot/mmx64.efi"
    cp "$grub" "$efidir/EFI/boot/grubx64.efi"
    cp "$efidir"/EFI/boot/* "$ISOTREE/EFI/boot/"

    local img=$W/efiboot.img size
    size=$(( $(du -sk "$efidir" | cut -f1) + 2048 ))
    rm -f "$img"
    mkfs.vfat -C -n CLAUDE_EFI --invariant "$img" "$size" >/dev/null
    mmd -i "$img" ::/EFI ::/EFI/boot
    mcopy -i "$img" -m "$efidir"/EFI/boot/* ::/EFI/boot/

    # --- BIOS: GRUB El Torito image built with the target's own GRUB ---------
    local mods="biosdisk iso9660 part_msdos part_gpt fat ext2 normal search search_fs_file
                configfile linux echo test true loadenv serial terminal gfxterm all_video font
                ls cat help keystatus sleep halt reboot"
    mkdir -p "$ISOTREE/boot/grub/i386-pc"
    # shellcheck disable=SC2086
    chroot_run "$ROOTFS" grub-mkimage -O i386-pc-eltorito -p /boot/grub \
        -o /tmp/eltorito.img $mods
    mv "$ROOTFS/tmp/eltorito.img" "$ISOTREE/boot/grub/i386-pc/eltorito.img"
    cp "$ROOTFS"/usr/lib/grub/i386-pc/*.mod "$ROOTFS"/usr/lib/grub/i386-pc/*.lst "$ISOTREE/boot/grub/i386-pc/"
    cp "$ROOTFS/usr/lib/grub/i386-pc/boot_hybrid.img" "$W/boot_hybrid.img"
    mkdir -p "$ISOTREE/boot/grub/fonts"
    cp "$ROOTFS/usr/share/grub/unicode.pf2" "$ISOTREE/boot/grub/fonts/unicode.pf2"
}

stage_iso() {
    local iso=$OUT/$ISO_NAME
    ( cd "$ISOTREE" && find . -type f ! -name md5sum.txt ! -path './boot/grub/i386-pc/*' -print0 \
        | sort -z | xargs -0 md5sum > md5sum.txt )
    log "writing $iso"
    rm -f "$iso"
    xorriso -as mkisofs -r -J -joliet-long -l -iso-level 3 \
        -V "$VOLID" -o "$iso" \
        --modification-date="$(date -u -d "@$SOURCE_DATE_EPOCH" +%Y%m%d%H%M%S00)" \
        --grub2-mbr "$W/boot_hybrid.img" \
        -partition_offset 16 --mbr-force-bootable \
        -append_partition 2 28732ac11ff8d211ba4b00a0c93ec93b "$W/efiboot.img" \
        -appended_part_as_gpt \
        -iso_mbr_part_type a2a0d0ebe5b9334487c068b6b72699c7 \
        -c /boot.catalog \
        -b /boot/grub/i386-pc/eltorito.img -no-emul-boot -boot-load-size 4 -boot-info-table --grub2-boot-info \
        -eltorito-alt-boot -e '--interval:appended_partition_2:::' -no-emul-boot \
        "$ISOTREE"
    ( cd "$OUT" && sha256sum "$ISO_NAME" > "$ISO_NAME.sha256" )
    cp "$W/filesystem.manifest" "$OUT/${ISO_NAME%.iso}.manifest"
    log "done: $iso ($(du -h "$iso" | cut -f1))"
}

# ------------------------------------------------------------------ driver ---
started=0
for s in "${STAGES[@]}"; do
    if [[ -n $ONLY_STAGE ]]; then
        [[ $s == "$ONLY_STAGE" ]] || continue
        rm -f "$STAMPS/$s"
    elif [[ -n $FROM_STAGE ]]; then
        [[ $s == "$FROM_STAGE" ]] && started=1
        ((started)) && rm -f "$STAMPS/$s"
    fi
    if [[ -f $STAMPS/$s ]]; then log "stage $s: already done"; continue; fi
    log "==== stage $s ===="
    "stage_$s"
    touch "$STAMPS/$s"
done
