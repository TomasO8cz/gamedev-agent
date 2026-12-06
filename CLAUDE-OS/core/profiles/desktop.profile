# shellcheck shell=bash
# Desktop profile: minimal base + CLAUDE Desktop (KDE Plasma 6 on Wayland).
PROFILE_DESCRIPTION="CLAUDE OS with CLAUDE Desktop"
PACKAGE_LISTS=(base live desktop)
# CLAUDE OS's own packages from packages/ (built by scripts/build-packages.sh).
LOCAL_PACKAGES=(claude-desktop claude-apps)
INSTALL_RECOMMENDS=0
SQUASHFS_COMP=(-comp xz -Xbcj x86 -b 1M)
