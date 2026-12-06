#!/usr/bin/env bash
# Fast checks that need no root and no VM. Run before every commit / in CI.
set -Eeuo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
fail=0
step() { printf '\n== %s\n' "$1"; }

step "shellcheck"
mapfile -t scripts < <(find scripts core/hooks -name '*.sh' -type f | sort; echo installer/cli/claude-os-install
                       find packages/*/build.sh packages/*/debian/post* packages/*/debian/pre* \
                            packages/claude-system/files/usr/libexec/claude-os packages/claude-system/files/etc/grub.d -type f
                       echo packages/claude-ai/files/usr/lib/claude-ai/claude-ai-admin)
shellcheck -x "${scripts[@]}" || fail=1

step "hooks are executable and correctly named"
for h in core/hooks/chroot/*.sh; do
    [[ -x $h ]] || { echo "not executable: $h"; fail=1; }
    [[ $(basename "$h") =~ ^[0-9]{2}-[a-z0-9-]+\.sh$ ]] || { echo "bad hook name: $h"; fail=1; }
done

step "profiles reference existing package lists"
for p in core/profiles/*.profile; do
    # shellcheck source=/dev/null
    ( source "$p"; for l in "${PACKAGE_LISTS[@]}"; do
        [[ -f core/packages/$l.list ]] || { echo "$p: missing list $l"; exit 1; }; done ) || fail=1
done

step "python syntax"
python3 -m py_compile tests/vm/*.py packages/*/src/claudeos/*.py packages/claude-ai/files/usr/lib/claude-ai/compat/*.py || fail=1
python3 - packages/claude-ai/files/usr/lib/claude-ai/claude-ai-daemon <<'PY' || fail=1
import sys; compile(open(sys.argv[1]).read(), sys.argv[1], 'exec')
PY

step "claude-apps backend unit tests"
python3 -m unittest discover -s packages/claude-apps/tests || fail=1
python3 -m unittest discover -s packages/claude-ai/tests || fail=1

step "desktop entries"
if command -v desktop-file-validate >/dev/null; then
    find packages -name '*.desktop' -print0 | xargs -0 desktop-file-validate || fail=1
else echo "skipped (desktop-file-validate not installed)"; fi

step "package availability in the Ubuntu archive (network)"
if [[ ${SKIP_NETWORK:-0} == 1 ]]; then echo "skipped (SKIP_NETWORK=1)"; else scripts/check-packages.sh || fail=1; fi

((fail == 0)) && echo -e "\nALL STATIC CHECKS PASSED" || echo -e "\nSTATIC CHECKS FAILED"
exit "$fail"
