#!/usr/bin/env bash
# Build the claude-ai .deb.  Usage: build.sh OUTDIR VERSION
set -Eeuo pipefail
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
OUT=$1 VERSION=$2
STAGE=$(mktemp -d)
trap 'rm -rf "$STAGE"' EXIT
R=$STAGE/root
cp -a "$HERE/files" "$R"
install -D -m 0644 "$HERE/README.md" "$R/usr/share/doc/claude-ai/README.md"
mkdir -p "$R/DEBIAN"
size=$(du -sk --exclude=DEBIAN "$R" | cut -f1)
sed -e "s/@VERSION@/$VERSION/" -e "s/@SIZE@/$size/" "$HERE/debian/control.in" > "$R/DEBIAN/control"
install -m 0755 "$HERE/debian/postinst" "$HERE/debian/prerm" "$HERE/debian/postrm" "$R/DEBIAN/"
find "$R" -path "$R/DEBIAN" -prune -o -type d -exec chmod 0755 {} + -o -type f -exec chmod 0644 {} +
chmod 0755 "$R/usr/lib/claude-ai/claude-ai-daemon" "$R/usr/lib/claude-ai/claude-ai-admin"
mkdir -p "$OUT"
dpkg-deb --root-owner-group -Zxz --build "$R" "$OUT/claude-ai_${VERSION}_all.deb" >/dev/null
echo "$OUT/claude-ai_${VERSION}_all.deb"
