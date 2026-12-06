# 0009 — NVIDIA drivers: Ubuntu's signed modules, root helper, recovery

* Status: accepted (2026‑12‑06)

## Context
The target PC has an RTX 4070. The proprietary driver is needed for full
gaming performance, but driver changes are the most common cause of a black
screen, and Secure Boot rejects unsigned kernel modules.

## Decision
* **Source.** Only drivers that `ubuntu-drivers` offers for the hardware.
  With them, Ubuntu's pre‑built and signed `linux-modules-nvidia-<ver>-<flavour>`
  packages, so the module loads with Secure Boot enabled and follows kernel
  updates without DKMS and without MOK enrolment. DKMS is the fallback only
  when no pre‑built package exists, and the helper says so.
* **32‑bit.** With the i386 architecture enabled (Steam), the helper also
  installs `libnvidia-gl-<ver>:i386`; without it 32‑bit games fall back to
  software rendering.
* **Root helper.** `/usr/libexec/claude-os/driver-helper` (package
  `claude-system`), run through `pkexec` (polkit action
  `org.claudeos.driver-helper`, administrator password). It accepts only
  `install [nvidia-driver-NNN[-server][-open]]` and `recover`, validates the
  name, checks that `ubuntu-drivers` offers it, and logs to
  `/var/log/claude-os/driver-helper.log`.
* **Recovery.** `recover` purges every NVIDIA package and rebuilds the
  initramfs; the open‑source driver is used after a restart. A GRUB entry
  "CLAUDE OS (safe graphics)" (`nomodeset`, NVIDIA modules blocked) is always
  in the boot menu so the desktop can be reached to run it.

## Consequences
* Installation itself cannot be tested without NVIDIA hardware. The VM tests
  cover the refusal paths, recovery without NVIDIA packages and the GRUB entry.
  The RTX 4070 run is part of the physical hardware checklist.
