# shellcheck shell=bash
# Full profile: the CLAUDE OS 1.0 product. Desktop + CLAUDE apps + gaming
# stack + system tools (drivers, recovery) + optional AI component (off and
# blocked by default) + graphical installer.
PROFILE_DESCRIPTION="CLAUDE OS (desktop, apps, gaming, installer)"
PACKAGE_LISTS=(base live desktop browser gaming installer)
LOCAL_PACKAGES=(claude-desktop claude-apps claude-system claude-ai claude-installer)
# Live-session only: purged by both installers (filesystem.manifest-remove).
REMOVE_AFTER_INSTALL_LISTS=(live installer)
REMOVE_AFTER_INSTALL_PACKAGES=(claude-installer)
INSTALL_RECOMMENDS=0
SQUASHFS_COMP=(-comp xz -Xbcj x86 -b 1M)
