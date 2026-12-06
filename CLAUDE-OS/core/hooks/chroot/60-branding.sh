#!/bin/bash
# Product identity: os-release, lsb-release, console banner.
# base-files owns these paths, so divert them: package upgrades then write the
# Ubuntu originals to *.ubuntu and our branding survives updates.
set -euo pipefail

divert() {
    dpkg-divert --quiet --local --rename --add --divert "$1.ubuntu" "$1"
}

divert /usr/lib/os-release
cat > /usr/lib/os-release <<OSR
PRETTY_NAME="CLAUDE OS ${CLAUDEOS_VERSION}"
NAME="CLAUDE OS"
VERSION_ID="${CLAUDEOS_VERSION}"
VERSION="${CLAUDEOS_VERSION} (based on Ubuntu ${UBUNTU_VERSION} LTS)"
VERSION_CODENAME=${UBUNTU_SUITE}
ID=claudeos
ID_LIKE="ubuntu debian"
UBUNTU_CODENAME=${UBUNTU_SUITE}
LOGO=claude-os
ANSI_COLOR="1;38;2;0;150;255"
OSR
ln -sf ../usr/lib/os-release /etc/os-release

divert /etc/lsb-release
cat > /etc/lsb-release <<LSB
DISTRIB_ID=ClaudeOS
DISTRIB_RELEASE=${CLAUDEOS_VERSION}
DISTRIB_CODENAME=${UBUNTU_SUITE}
DISTRIB_DESCRIPTION="CLAUDE OS ${CLAUDEOS_VERSION}"
LSB

divert /etc/issue
printf 'CLAUDE OS %s \\n \\l\n\n' "$CLAUDEOS_VERSION" > /etc/issue
divert /etc/issue.net
printf 'CLAUDE OS %s\n' "$CLAUDEOS_VERSION" > /etc/issue.net

mkdir -p /etc/claude-os
cat > /etc/claude-os/build-info <<INFO
CLAUDEOS_VERSION=${CLAUDEOS_VERSION}
CLAUDEOS_PROFILE=${CLAUDEOS_PROFILE}
UBUNTU_BASE=${UBUNTU_VERSION} (${UBUNTU_SUITE})
INFO

# Login messages: replace Ubuntu's help text, and switch off motd-news (fetches
# from motd.ubuntu.com) and Ubuntu Pro adverts. Diverted names contain a dot, so
# run-parts skips them.
for f in 10-help-text 50-motd-news 91-contract-ua-esm-status; do
    divert "/etc/update-motd.d/$f"
done
if [[ -f /etc/default/motd-news ]]; then
    sed -i 's/^ENABLED=.*/ENABLED=0/' /etc/default/motd-news
fi
cat > /etc/update-motd.d/10-claude-os <<'MOTD'
#!/bin/sh
printf '\n * Documentation: /usr/share/doc/claude-os (and the project README)\n'
printf ' * Updates:       sudo apt update && sudo apt full-upgrade\n\n'
MOTD
chmod 0755 /etc/update-motd.d/10-claude-os
