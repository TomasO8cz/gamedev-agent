#!/bin/bash
# Mozilla's APT repository for Firefox (profiles with the "browser" list).
# The signing key is committed in core/keys; build-iso.sh verifies its
# fingerprint on the build host before any hook runs. Firefox from this origin
# is pinned above Ubuntu's snap-transition package, which is blocked.
set -euo pipefail
case " ${CLAUDEOS_PACKAGE_LISTS:-} " in
    *" browser "*) ;;
    *) exit 0 ;;
esac
KEY=/etc/apt/keyrings/packages.mozilla.org.gpg
install -d -m 0755 /etc/apt/keyrings
install -m 0644 /tmp/claudeos-keys/packages.mozilla.org.gpg "$KEY"
cat > /etc/apt/sources.list.d/mozilla.sources <<SRC
Types: deb
URIs: https://packages.mozilla.org/apt
Suites: mozilla
Components: main
Signed-By: $KEY
SRC
cat > /etc/apt/preferences.d/mozilla-firefox <<'PREF'
# Firefox and its language packs come from Mozilla's repository (deb, not snap).
Package: firefox*
Pin: origin packages.mozilla.org
Pin-Priority: 1000

Package: firefox*
Pin: release o=Ubuntu
Pin-Priority: -1
PREF
# Browser security updates arrive with the daily automatic updates.
cat > /etc/apt/apt.conf.d/52claude-os-firefox <<'CONF'
Unattended-Upgrade::Origins-Pattern:: "site=packages.mozilla.org";
CONF
