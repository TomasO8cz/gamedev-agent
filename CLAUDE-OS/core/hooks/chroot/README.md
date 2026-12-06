# Chroot hooks

Executable `NN-name.sh` scripts run inside the target root filesystem by
`scripts/build-iso.sh`, in lexical order.

* `00`–`49` run **before** the profile's package lists are installed.
* `50`–`99` run **after** package installation.

Environment available to every hook: `CLAUDEOS_VERSION`, `CLAUDEOS_PROFILE`,
`UBUNTU_SUITE`, `UBUNTU_VERSION`. Hooks must be idempotent and must not
depend on the build host. `set -euo pipefail` is expected.
