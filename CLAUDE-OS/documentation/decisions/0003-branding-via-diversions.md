# 0003 — Product identity through dpkg diversions

* Status: accepted (2026‑12‑06)

## Decision
`/usr/lib/os-release`, `/etc/lsb-release`, `/etc/issue` and `/etc/issue.net`
are diverted (`dpkg-divert --local --rename`) and replaced with CLAUDE OS
versions. `ID=claudeos`, `ID_LIKE="ubuntu debian"`, and
`UBUNTU_CODENAME`/`VERSION_CODENAME=resolute` are kept.

## Rationale
Forking `base-files` would block Ubuntu updates to that package. Diversions
survive upgrades: dpkg writes the Ubuntu versions to `*.ubuntu`.

## Risks
Tools that test `ID=ubuntu` or `DISTRIB_ID=Ubuntu` literally may behave
differently. Track them in KNOWN_ISSUES as they are found. Later, the
diversions move into a `claude-os-base` package.
