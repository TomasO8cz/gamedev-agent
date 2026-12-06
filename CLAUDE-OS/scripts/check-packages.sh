#!/usr/bin/env bash
# Verify that every package named in core/packages/*.list exists in the Ubuntu
# archive for the configured suite. Exit status 1 if any package is missing.
# Usage: scripts/check-packages.sh [list-file ...]
set -Eeuo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/lib/common.sh"
require_cmds curl xz awk

MIRROR=${MIRROR:-http://archive.ubuntu.com/ubuntu}
CACHE=${CACHE:-${XDG_CACHE_HOME:-$HOME/.cache}/claude-os/indexes/$UBUNTU_SUITE}
mkdir -p "$CACHE"

lists=("$@")
((${#lists[@]})) || lists=("$CLAUDEOS_ROOT"/core/packages/*.list)

names="$CACHE/names"
if [[ ! -s $names || -n $(find "$names" -mmin +720 2>/dev/null) ]]; then
    log "downloading package indexes for $UBUNTU_SUITE"
    : > "$names.tmp"
    for pocket in "$UBUNTU_SUITE" "$UBUNTU_SUITE-updates"; do
        for comp in main restricted universe multiverse; do
            curl -fsSL --retry 3 "$MIRROR/dists/$pocket/$comp/binary-$ARCH/Packages.xz" \
                | xz -dc | awk '/^(Package|Provides):/{sub(/^[^:]+: */,""); gsub(/ \([^)]*\)/,""); n=split($0,a,/, */); for(i=1;i<=n;i++) print a[i]}' >> "$names.tmp"
        done
    done
    sort -u "$names.tmp" > "$names" && rm -f "$names.tmp"
fi

rc=0
for f in "${lists[@]}"; do
    while read -r pkg; do
        pkg=${pkg%:i386}   # i386 builds are checked by name (same source package)
        case $pkg in firefox-l10n-*) continue ;; esac   # Mozilla's repository (hook 30)
        if ! grep -qxF "$pkg" "$names"; then
            echo "MISSING: $pkg (in ${f#"$CLAUDEOS_ROOT"/})"; rc=1
        fi
    done < <(read_package_list "$f")
done
((rc == 0)) && log "all packages found in $UBUNTU_SUITE" 
exit "$rc"
