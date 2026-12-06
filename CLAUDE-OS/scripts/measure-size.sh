#!/usr/bin/env bash
# Report the installed size of a CLAUDE OS system (run ON the installed system,
# or pass the mount point of an installed root). Shipped in the image as
# /usr/libexec/claude-os/size-report. Output: human-readable text, or JSON
# with --json. Used by tests/vm/install_test.py and for release measurements.
set -Eeuo pipefail
JSON=0 ROOT=/
for a in "$@"; do case $a in --json) JSON=1 ;; *) ROOT=$a ;; esac; done

dir_bytes() { du -sxb "$ROOT/$1" 2>/dev/null | cut -f1 || echo 0; }
if mountpoint -q "$ROOT"; then
    used=$(df -B1 --output=used "$ROOT" | tail -n1 | tr -d ' ')
else    # a plain directory (e.g. a build rootfs): df would measure the host
    used=$(du -sxb "$ROOT" | cut -f1)
fi
swap=$(stat -c %s "$ROOT/swapfile" 2>/dev/null || echo 0)
pkgs=$(dpkg-query --admindir="$ROOT/var/lib/dpkg" -W -f='${db:Status-Abbrev}\n' | grep -c '^ii')
# dpkg's own estimate (Installed-Size is in KiB) of all installed packages.
pkg_kib=$(dpkg-query --admindir="$ROOT/var/lib/dpkg" -W -f='${db:Status-Abbrev} ${Installed-Size}\n' \
          | awk '$1=="ii"{s+=$2} END{print s+0}')
top=$(dpkg-query --admindir="$ROOT/var/lib/dpkg" -W -f='${db:Status-Abbrev} ${Installed-Size} ${Package}\n' \
      | awk '$1=="ii"{print $2, $3}' | sort -rn | head -n 15)

if ((JSON)); then
    printf '{"filesystem_used_bytes": %s, "swapfile_bytes": %s, "system_without_swap_bytes": %s, ' \
        "$used" "$swap" "$((used - swap))"
    printf '"packages": %s, "packages_installed_size_bytes": %s, "dirs": {' "$pkgs" "$((pkg_kib * 1024))"
    first=1
    for d in usr var boot opt home; do
        ((first)) || printf ', '; first=0
        printf '"/%s": %s' "$d" "$(dir_bytes "$d")"
    done
    printf '}, "top_packages_kib": {'
    echo "$top" | awk '{printf "%s\"%s\": %s", (NR>1?", ":""), $2, $1}'
    printf '}}\n'
else
    h() { numfmt --to=iec --suffix=B "$1"; }
    echo "CLAUDE OS installed size ($ROOT)"
    echo "  file system used:        $(h "$used")"
    echo "  swap file:               $(h "$swap")"
    echo "  system without swap:     $(h $((used - swap)))   (target for 1.0: ~20 GB incl. desktop + gaming)"
    echo "  installed packages:      $pkgs ($(h $((pkg_kib * 1024))) per dpkg)"
    for d in usr var boot opt home; do printf '  %-24s %s\n' "/$d:" "$(h "$(dir_bytes "$d")")"; done
    echo "  largest packages (KiB):"; while read -r l; do echo "    $l"; done <<< "$top"
fi
