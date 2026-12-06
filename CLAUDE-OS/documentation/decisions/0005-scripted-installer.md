# 0005 — Scripted installer alongside Calamares

* Status: accepted (2026‑12‑06)

## Context
The specification requires the graphical Calamares installer, and it also
requires verifying installation in a VM from Phase 2 on. Calamares has no
unattended mode, so it can't be tested automatically in CI.

## Decision
`installer/cli/claude-os-install` implements the install steps (partitioning,
copying the squashfs, purging live packages, system configuration, user
creation, signed boot chain) as a small, auditable script. It is:
* the engine of the automated install test (`tests/vm/install_test.py`);
* a recovery and expert tool on the live medium (it deletes itself from the
  target).

Calamares (Phase 8) stays the user‑facing installer. Its configuration is
kept consistent with these steps: same partition layout, same
`filesystem.manifest-remove` handling, same bootloader options.

## Safety
The script refuses to run without an explicit confirmation of the named
disk, either typed or given with `--confirm-erase <same disk>`. It also
refuses the live medium, mounted disks, disks under 20 GB and non‑UEFI boots.
