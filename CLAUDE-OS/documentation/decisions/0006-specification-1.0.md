# 0006 — Adoption of the "CLAUDE OS Compact 1.0" specification

* Status: accepted (2026‑12‑06)

The project owner replaced the original master prompt with the *CLAUDE OS
Compact 1.0* specification and asked to continue from the existing work
rather than restart. Consequences:

* The product, repository and identifiers stay **CLAUDE OS** /
  `claude-os` / `ID=claudeos`. The existing build pipeline, tests and
  decisions 0001–0003 remain valid.
* New requirements adopted:
  * a ~20 GB installed‑size target, measured per release (size budget in
    ROADMAP);
  * an NVIDIA phase;
  * four performance profiles;
  * the CLAUDE AI Settings app;
  * display support goals;
  * Windows 11 + WSL2 development;
  * spec VM settings for the tests (4 vCPU, 8 GB, 60 GB, UEFI);
  * HARDWARE-COMPATIBILITY.md and TESTING.md.
* The phases are renumbered to the nine phases of the new specification
  (ROADMAP). Installation in a VM moves into Phase 2 and is met with the
  scripted installer (decision 0005).
* The base is re‑verified as the spec requires (decision 0001): Ubuntu 26.04
  LTS "resolute" was released on 2026‑04‑23, Plasma 6.6.4, Qt 6.10 and
  Calamares 3.3.14 with `calamares-settings-kubuntu` are in the archive, and
  every listed package resolves (`scripts/check-packages.sh`).
* The requirement trace is in `documentation/REQUIREMENTS.md`.
