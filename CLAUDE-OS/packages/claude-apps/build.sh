#!/usr/bin/env bash
# Build the claude-apps .deb.  Usage: build.sh OUTDIR VERSION
set -Eeuo pipefail
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
OUT=$1 VERSION=$2
STAGE=$(mktemp -d)
trap 'rm -rf "$STAGE"' EXIT
R=$STAGE/root

cp -a "$HERE/files" "$R"
mkdir -p "$R/usr/lib/python3/dist-packages" "$R/usr/share/claude-os"
cp -a "$HERE/src/claudeos" "$R/usr/lib/python3/dist-packages/"
find "$R/usr/lib/python3/dist-packages" -name __pycache__ -prune -exec rm -rf {} +
sed -i "s/^__version__ = .*/__version__ = \"$VERSION\"/" "$R/usr/lib/python3/dist-packages/claudeos/__init__.py"
cp -a "$HERE/qml" "$R/usr/share/claude-os/qml"
for po in "$HERE"/po/*.po; do
    lang=$(basename "$po" .po)
    mkdir -p "$R/usr/share/locale/$lang/LC_MESSAGES"
    python3 "$HERE/tools/po2mo.py" "$po" "$R/usr/share/locale/$lang/LC_MESSAGES/claude-os.mo"
done
install -D -m 0644 "$HERE/README.md" "$R/usr/share/doc/claude-apps/README.md"

mkdir -p "$R/DEBIAN"
size=$(du -sk --exclude=DEBIAN "$R" | cut -f1)
sed -e "s/@VERSION@/$VERSION/" -e "s/@SIZE@/$size/" "$HERE/debian/control.in" > "$R/DEBIAN/control"
install -m 0755 "$HERE/debian/postinst" "$HERE/debian/prerm" "$R/DEBIAN/"
find "$R" -path "$R/DEBIAN" -prune -o -type d -exec chmod 0755 {} + -o -type f -exec chmod 0644 {} +
chmod 0755 "$R"/usr/bin/*
mkdir -p "$OUT"
dpkg-deb --root-owner-group -Zxz --build "$R" "$OUT/claude-apps_${VERSION}_all.deb" >/dev/null
echo "$OUT/claude-apps_${VERSION}_all.deb"
