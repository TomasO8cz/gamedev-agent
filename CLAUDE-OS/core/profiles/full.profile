# shellcheck shell=bash
# Full profile: the CLAUDE OS 1.0 product. Desktop + CLAUDE apps + gaming
# stack + system tools (drivers, recovery) + optional AI component (off and
# blocked by default) + graphical installer.
PROFILE_DESCRIPTION="CLAUDE OS (desktop, apps, gaming)"
PACKAGE_LISTS=(base live desktop gaming)
LOCAL_PACKAGES=(claude-desktop claude-apps claude-system claude-ai)
INSTALL_RECOMMENDS=0
SQUASHFS_COMP=(-comp xz -Xbcj x86 -b 1M)
