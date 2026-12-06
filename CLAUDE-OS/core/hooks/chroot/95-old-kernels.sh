#!/bin/bash
# Keep only the newest kernel. When the archive publishes a kernel update
# between builds, dist-upgrade installs it next to the old one; the image (and
# the ISO) would carry both, about 250 MB more. The live medium boots the
# newest one (build-iso.sh, isotree stage), so the others are never used.
set -euo pipefail
mapfile -t versions < <(find /boot -maxdepth 1 -name 'vmlinuz-*' -printf '%f\n' | sed 's/^vmlinuz-//' | sort -V)
((${#versions[@]} > 1)) || { echo "one kernel: ${versions[*]:-none}"; exit 0; }
newest=${versions[-1]}
old=()
for v in "${versions[@]:0:${#versions[@]}-1}"; do
    base=${v%-generic}   # 7.0.0-44-generic -> 7.0.0-44 (linux-headers-7.0.0-44)
    while read -r pkg; do
        [[ $pkg == *"$v"* || $pkg == "linux-headers-$base" ]] && old+=("$pkg")
    done < <(dpkg-query -W -f='${Package} ${db:Status-Abbrev}\n' | awk '$2 ~ /^ii/ {print $1}' | grep -F -- "$base")
done
echo "newest kernel $newest; removing: ${old[*]}"
((${#old[@]})) && DEBIAN_FRONTEND=noninteractive apt-get purge -y "${old[@]}"
rm -f /boot/initrd.img.old /boot/vmlinuz.old
ls /boot
