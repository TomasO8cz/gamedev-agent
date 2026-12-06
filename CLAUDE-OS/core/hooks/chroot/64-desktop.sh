#!/bin/bash
# Desktop-profile system configuration (no-op for profiles without Plasma).
set -euo pipefail
command -v plasmashell >/dev/null 2>&1 || exit 0

# Boot to the graphical login screen.
systemctl set-default graphical.target
systemctl enable sddm.service

# Flathub as the system-wide Flatpak source (apps install from Discover).
flatpak remote-add --system --if-not-exists flathub https://dl.flathub.org/repo/flathub.flatpakrepo

# Do not ship crash/telemetry reporters even if something pulls them in later.
cat > /etc/apt/preferences.d/claude-os-no-telemetry <<'PREF'
# CLAUDE OS ships no crash-report/telemetry uploaders (SECURITY.md).
Package: apport apport-kde whoopsie popularity-contest ubuntu-report
Pin: release *
Pin-Priority: -1
PREF
