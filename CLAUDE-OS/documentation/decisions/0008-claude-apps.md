# 0008 — CLAUDE apps in Python + Kirigami QML, one package

* Status: accepted (2026‑12‑06)

## Context
Phase 4 asks for CLAUDE Settings, Welcome, Update Manager and System Monitor,
and later phases add Gaming Center and AI Settings. They must look like the
rest of Plasma 6, stay small, never block the UI, and must not duplicate what
System Settings already does well.

## Decision
* **Stack.** Python 3 with PySide6 (Ubuntu packages) and Kirigami / Kirigami
  Addons FormCard in QML. No compiled code of our own, no extra runtime.
* **Backend first.** Each feature is a plain Python module without Qt
  (`claudeos.sysinfo`, `monitor`, `updates`, `appearance`, `display`,
  `profiles`, `drivers`, `gaming`, `ai`), unit‑tested on its own and also
  used by the command‑line tools (`claude-profile`, `claude-sysinfo`).
* **One bridge.** `claudeos.ui` exposes a single `backend.call(name, args)`
  to QML. Calls run on a thread pool and answer by signal, so the UI never
  waits on a subprocess. Only functions in an explicit registry can be
  called; launching apps and opening URLs is whitelisted.
* **KDE tools, not reimplementations.** Displays go through `kscreen-doctor`,
  theme changes through `plasma-apply-lookandfeel` and `kwriteconfig6
  --notify`, updates through PackageKit (the service Discover uses), power
  profiles through power-profiles-daemon. What System Settings already covers
  is linked, not copied.
* **No root in the apps.** Privileged actions go through polkit: PackageKit
  for updates, `pkexec` helpers for drivers (decision 0009) and AI (0010).
* **KI18n under PySide.** KDE's QML components call `i18n()` and friends; a
  small context object provides them with gettext, so KDE's translations work.
* **Firefox** comes as a deb from Mozilla's APT repository (key committed,
  fingerprint checked at build time, pinned), because Ubuntu's `firefox`
  package installs a snap and CLAUDE OS ships no snapd.

## Consequences
* Every app has a `--self-test` that loads the QML off‑screen and fails on
  QML warnings; the VM tests run it for all six apps.
* PySide6 and Kirigami add roughly 150 MB to the desktop. Accepted.
