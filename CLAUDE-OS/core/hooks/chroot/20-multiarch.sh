#!/bin/bash
# Enable the i386 architecture for profiles with the gaming stack (Steam and
# 32-bit games need 32-bit graphics libraries). Runs before packages install.
set -euo pipefail
case " ${CLAUDEOS_PACKAGE_LISTS:-} " in
    *" gaming "*) ;;
    *) exit 0 ;;
esac
dpkg --add-architecture i386
# The Steam package shows a debconf note when the NVIDIA driver is loaded
# without its 32-bit libraries; it never is during the build. Keep apt quiet.
echo 'steam-installer steam/need-nvidia-i386 note' | debconf-set-selections
