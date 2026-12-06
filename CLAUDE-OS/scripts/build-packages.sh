#!/usr/bin/env bash
# Build CLAUDE OS's own Debian packages from packages/*/build.sh into build/debs.
# Usage: scripts/build-packages.sh [package ...]   (default: all)
set -Eeuo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/lib/common.sh"
require_cmds dpkg-deb rsvg-convert python3
OUT=${DEBS_DIR:-$CLAUDEOS_ROOT/build/debs}
export SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH:-$(git -C "$CLAUDEOS_ROOT" log -1 --format=%ct 2>/dev/null || date +%s)}
pkgs=("$@")
if ((${#pkgs[@]} == 0)); then
    for d in "$CLAUDEOS_ROOT"/packages/*/build.sh; do pkgs+=("$(basename "$(dirname "$d")")"); done
fi
for p in "${pkgs[@]}"; do
    [[ -x $CLAUDEOS_ROOT/packages/$p/build.sh ]] || die "no build script for package $p"
    log "building package $p $CLAUDEOS_VERSION"
    "$CLAUDEOS_ROOT/packages/$p/build.sh" "$OUT" "$CLAUDEOS_VERSION"
done
