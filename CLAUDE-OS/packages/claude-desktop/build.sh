#!/usr/bin/env bash
# Build the claude-desktop .deb.  Usage: build.sh OUTDIR VERSION
# Assets are generated from branding/ sources (SVG, palette.json) at build time.
set -Eeuo pipefail
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
BRANDING=$HERE/../../branding
OUT=$1 VERSION=$2
STAGE=$(mktemp -d)
trap 'rm -rf "$STAGE"' EXIT
R=$STAGE/root
LF=$R/usr/share/plasma/look-and-feel

cp -a "$HERE/files" "$R"

# Light global theme shares layout and splash with the dark one.
cp -a "$LF/org.claudeos.desktop/contents/splash" "$LF/org.claudeos.desktop.light/contents/"
mkdir -p "$LF/org.claudeos.desktop.light/contents/layouts"
sed 's|/usr/share/wallpapers/ClaudeOS/|/usr/share/wallpapers/ClaudeOS-Light/|' \
    "$LF/org.claudeos.desktop/contents/layouts/org.kde.plasma.desktop-layout.js" \
    > "$LF/org.claudeos.desktop.light/contents/layouts/org.kde.plasma.desktop-layout.js"

# Colour schemes and sounds.
python3 "$HERE/tools/gen_colorschemes.py" "$BRANDING/palette.json" "$R/usr/share/color-schemes"
python3 "$HERE/tools/gen_sounds.py" "$R/usr/share/sounds/claude-os"

# Wallpapers (JPEG, three sizes each) and theme previews.
python3 - "$BRANDING" "$R" <<'PY'
import subprocess, sys, io
from pathlib import Path
from PIL import Image, ImageDraw
branding, root = Path(sys.argv[1]), Path(sys.argv[2])
def render(svg, w, h):
    png = subprocess.run(["rsvg-convert", "-w", str(w), "-h", str(h), str(svg)], check=True, capture_output=True).stdout
    return Image.open(io.BytesIO(png)).convert("RGB")
for variant, wp, lf, panel in [("dark", "ClaudeOS", "org.claudeos.desktop", (18, 24, 38)),
                               ("light", "ClaudeOS-Light", "org.claudeos.desktop.light", (255, 255, 255))]:
    big = render(branding / f"wallpaper/claude-os-{variant}.svg", 3840, 2160)
    imgdir = root / f"usr/share/wallpapers/{wp}/contents/images"
    imgdir.mkdir(parents=True, exist_ok=True)
    for w, h in [(3840, 2160), (2560, 1440), (1920, 1080)]:
        big.resize((w, h), Image.LANCZOS).save(imgdir / f"{w}x{h}.jpg", quality=92, optimize=True)
    big.resize((400, 225), Image.LANCZOS).save(root / f"usr/share/wallpapers/{wp}/contents/screenshot.png")
    prev = big.resize((1920, 1080), Image.LANCZOS)
    d = ImageDraw.Draw(prev)
    d.rectangle([0, 1032, 1920, 1080], fill=panel)
    for i in range(5):
        x = 960 - 2 * 44 + i * 44
        d.rounded_rectangle([x - 14, 1042, x + 14, 1070], radius=6, fill=(59, 130, 246) if i == 0 else (120, 135, 160))
    pdir = root / f"usr/share/plasma/look-and-feel/{lf}/contents/previews"
    pdir.mkdir(parents=True, exist_ok=True)
    prev.resize((600, 338), Image.LANCZOS).save(pdir / "preview.png")
    prev.save(pdir / "fullscreenpreview.jpg", quality=88)
    if variant == "dark":
        prev.resize((960, 540), Image.LANCZOS).save(root / "usr/share/sddm/themes/claude-os/preview.png")
PY

# Logos and icons.
mark=$BRANDING/logo/claude-os-mark.svg icon=$BRANDING/logo/claude-os-icon.svg
rsvg-convert -w 224 -h 224 "$mark" -o "$LF/org.claudeos.desktop/contents/splash/images/logo.png"
mkdir -p "$LF/org.claudeos.desktop.light/contents/splash/images"
cp "$LF/org.claudeos.desktop/contents/splash/images/logo.png" "$LF/org.claudeos.desktop.light/contents/splash/images/"
rsvg-convert -w 160 -h 160 "$mark" -o "$R/usr/share/plymouth/themes/claude-os/logo.png"
python3 -c "
from PIL import Image, ImageDraw
im = Image.new('RGBA', (12, 12), (0, 0, 0, 0)); ImageDraw.Draw(im).ellipse([0, 0, 11, 11], fill=(96, 165, 250, 255))
im.save('$R/usr/share/plymouth/themes/claude-os/dot.png')"
for t in ClaudeOS ClaudeOS-Light; do
    install -D -m 0644 "$mark" "$R/usr/share/icons/$t/scalable/places/start-here.svg"
    for n in start-here-kde start-here-kde-plasma; do
        ln -sf start-here.svg "$R/usr/share/icons/$t/scalable/places/$n.svg"
    done
    install -D -m 0644 "$icon" "$R/usr/share/icons/$t/scalable/apps/distributor-logo.svg"
done
install -D -m 0644 "$mark" "$R/usr/share/icons/hicolor/scalable/apps/start-here-claude-os.svg"
install -D -m 0644 "$icon" "$R/usr/share/icons/hicolor/scalable/apps/claude-os.svg"
for s in 48 128 256; do
    mkdir -p "$R/usr/share/icons/hicolor/${s}x${s}/apps"
    rsvg-convert -w $s -h $s "$icon" -o "$R/usr/share/icons/hicolor/${s}x${s}/apps/claude-os.png"
done
install -D -m 0644 "$icon" "$R/usr/share/pixmaps/claude-os.svg"

# Package metadata.
mkdir -p "$R/DEBIAN"
size=$(du -sk --exclude=DEBIAN "$R" | cut -f1)
sed -e "s/@VERSION@/$VERSION/" -e "s/@SIZE@/$size/" "$HERE/debian/control.in" > "$R/DEBIAN/control"
install -m 0755 "$HERE/debian/postinst" "$HERE/debian/prerm" "$R/DEBIAN/"
install -m 0644 "$HERE/debian/conffiles" "$R/DEBIAN/"
find "$R" -path "$R/DEBIAN" -prune -o -type d -exec chmod 0755 {} + -o -type f -exec chmod 0644 {} +
mkdir -p "$OUT"
dpkg-deb --root-owner-group -Zxz --build "$R" "$OUT/claude-desktop_${VERSION}_all.deb" >/dev/null
echo "$OUT/claude-desktop_${VERSION}_all.deb"
