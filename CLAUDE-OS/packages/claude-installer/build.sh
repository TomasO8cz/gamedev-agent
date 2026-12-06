#!/usr/bin/env bash
# Build the claude-installer .deb.  Usage: build.sh OUTDIR VERSION
set -Eeuo pipefail
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
BRANDING=$HERE/../../branding
OUT=$1 VERSION=$2
STAGE=$(mktemp -d)
trap 'rm -rf "$STAGE"' EXIT
R=$STAGE/root
cp -a "$HERE/files" "$R"
B=$R/etc/calamares/branding/claude-os
sed -i "s/@VERSION@/$VERSION/g" "$B/branding.desc"
rsvg-convert -w 256 -h 256 "$BRANDING/logo/claude-os-mark.svg" -o "$B/logo.png"
rsvg-convert -w 128 -h 128 "$BRANDING/logo/claude-os-icon.svg" -o "$B/icon.png"
rsvg-convert -w 480 -h 480 "$BRANDING/logo/claude-os-mark.svg" -o "$B/welcome.png"
mkdir -p "$R/DEBIAN"
size=$(du -sk --exclude=DEBIAN "$R" | cut -f1)
sed -e "s/@VERSION@/$VERSION/" -e "s/@SIZE@/$size/" "$HERE/debian/control.in" > "$R/DEBIAN/control"
find "$R" -path "$R/DEBIAN" -prune -o -type d -exec chmod 0755 {} + -o -type f -exec chmod 0644 {} +
chmod 0755 "$R/usr/bin/claude-installer" "$R/usr/libexec/claude-os/live-installer-icon"
mkdir -p "$OUT"
dpkg-deb --root-owner-group -Zxz --build "$R" "$OUT/claude-installer_${VERSION}_all.deb" >/dev/null
echo "$OUT/claude-installer_${VERSION}_all.deb"
