#!/bin/bash
# Default locale for the live session; the installer sets the user's choice.
set -euo pipefail
# Desktop languages offered by Settings (English, Czech) and the
# formats it offers (en_US, en_GB, cs_CZ). See claudeos/region.py.
for loc in en_US.UTF-8 en_GB.UTF-8 cs_CZ.UTF-8; do
    sed -i "s/^# *\(${loc} UTF-8\)/\1/" /etc/locale.gen 2>/dev/null || true
    grep -q "^${loc} UTF-8" /etc/locale.gen 2>/dev/null || echo "${loc} UTF-8" >> /etc/locale.gen
done
locale-gen
update-locale LANG=en_US.UTF-8
