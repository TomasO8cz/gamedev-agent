# 0007 — CLAUDE Desktop as a curated Plasma set plus one branding package

* Status: accepted (2026‑12‑06)

## Context
Phase 3 needs a recognisable CLAUDE OS desktop (taskbar, Start menu, themes,
login, lock and boot screens, icons, sounds) within the ~20 GB installed
budget. `kubuntu-desktop` pulls in a full application suite and all
recommends, which costs several gigabytes the spec does not ask for.
Patching Plasma itself would make every Plasma update a merge job.

## Decision
* **Package set.** `core/packages/desktop.list` lists Plasma 6 on Wayland
  package by package, installed without recommends. It is checked against the
  archive by `scripts/check-packages.sh`.
* **Branding package.** All CLAUDE Desktop customisation lives in one
  architecture‑independent package, `claude-desktop`
  (`packages/claude-desktop/`), built by `scripts/build-packages.sh` during the
  image build. It is ordinary Plasma configuration, not patches:
  * Look‑and‑feel packages `org.claudeos.desktop` (CLAUDE Dark, default) and
    `org.claudeos.desktop.light` (CLAUDE Light). Each provides a panel layout
    script (bottom panel, centred task bar, Start menu with the CLAUDE OS
    icon, system tray with quick settings and notifications, clock) and a
    splash screen.
  * Colour schemes generated from `branding/palette.json`, the single source
    of truth for colours.
  * Wallpapers rendered from SVG at build time (3840, 2560 and 1920 px).
  * An SDDM theme (Qt 6), a Plymouth theme and a freedesktop sound theme.
    The sounds are synthesised by a script in the repository, so there are no
    third‑party audio assets.
  * Icon themes `ClaudeOS` and `ClaudeOS-Light`, which inherit Breeze and add
    only the distribution logo.
  * System‑wide defaults in `/etc/xdg` and `/etc/sddm.conf.d`, marked as
    conffiles so administrator changes survive upgrades.
* **Login.** SDDM runs its greeter on Wayland under KWin. No X server is
  installed; XWayland covers X11 applications.

## Consequences
* Users can change everything through System Settings. Removing
  `claude-desktop` leaves a working stock Plasma.
* All artwork (logo, wallpapers, sounds) is original and generated from
  files in the repository.
* Animations are kept short (`AnimationDurationFactor=0.75`). The desktop
  doesn't depend on blur or transparency to stay readable.
