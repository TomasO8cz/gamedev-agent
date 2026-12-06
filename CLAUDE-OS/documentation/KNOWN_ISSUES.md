# Known issues

| ID | Area | Issue | Status / workaround |
|---|---|---|---|
| KI-1 | Scope | All phases 1–8 are implemented as of 0.9.0, but tested only in virtual machines. 1.0 requires the physical hardware checklist (RTX 4070, high‑refresh/VRR displays, real Steam games) | Phase 9 hardware run on the development PC |
| KI-2 | Build | Images are not bit‑for‑bit reproducible (initramfs, dpkg logs). Package versions can be pinned with `--snapshot` | Open |
| KI-3 | Testing | The cloud build container has no KVM, so VM tests run under TCG emulation (install test ≈ 25 min) | Use KVM in WSL2 or the Windows host for interactive work |
| KI-4 | Testing | Only virtual hardware tested (QEMU q35; OVMF with and without enforced Secure Boot; SeaBIOS). No physical PC, VMware or VirtualBox yet | Phase 9 / manual checklist in TESTING.md |
| KI-5 | Branding | "Claude" is an Anthropic trademark. Clear the name before any public release | Owner decision |
| KI-6 | Compatibility | `DISTRIB_ID=ClaudeOS` / `ID=claudeos` may affect tools that check literally for Ubuntu | Watch. See decision 0003 |
| KI-7 | Live session | Live user has an empty password and passwordless sudo (casper default). Live medium only | By design |
| KI-8 | Testing | The live medium integrity check (`casper-md5check`) result is not yet asserted by the boot test | Open |
| KI-9 | Live session | Shutdown waits for "remove the installation medium, then press ENTER" (casper default) | By design |
| KI-10 | Installer | `claude-os-install` supports UEFI only, with a whole‑disk layout. The graphical installer (Calamares) adds manual partitioning and dual boot, but disk encryption (LUKS) and file systems other than ext4 are not offered yet (untested) | Open |
| KI-11 | Host | The Windows host inspection script (`inspect-windows.ps1`) has not been run yet, so the host's CPU model, cores and virtualisation support are unknown | Run on the development PC |
| KI-12 | Testing | The first install‑test attempt stalled silently: guest idle, no disk writes, with output piped through `tail`. A rerun streaming output completed normally. Root cause not identified | Watch in future runs |
| KI-13 | Testing | Under QEMU 8.2 TCG (no KVM), Mesa llvmpipe's AVX2 code is mis‑executed. `plasmashell` crashes and the screen stays black. Graphical tests therefore emulate a CPU without AVX/AVX2/FMA/F16C. Real hardware and KVM are not affected, but this has **not yet been confirmed** outside the cloud container | Workaround in `tests/vm/boot_iso.py`. Confirm on the Windows host (VMware/VirtualBox) |
| KI-14 | Desktop | Under emulation the Plasma splash times out (40 s systemd limit, `plasma-ksplash.service`) and the taskbar appears 1–3 minutes after login. Not expected on real hardware with GPU acceleration | Measure on the Windows host / physical PC (Phase 9) |
| KI-15 | Desktop | Graphics in the VM tests use software rendering (virtio‑gpu without 3D). GPU acceleration, VRR, high refresh rates and multi‑monitor are untested | Phase 6 (NVIDIA) and Phase 9 (display matrix) |
| KI-16 | Desktop | Not yet exercised by an automated test: quick‑settings pop‑ups in the system tray (no pointer input in the tests yet), sound playback (no audio device in the test VM) and the Plymouth splash on screen (the test boots with a serial console, which makes Plymouth use text mode). The packaging of each is checked | Manual checklist (TESTING.md). Automate in Phase 4 |
| KI-17 | Desktop | The SDDM login screen shows the session selector and the keyboard‑layout switch only when there is more than one session or layout (by design, as in the test VM). Neither has been exercised in a test yet | Test with two layouts in Phase 8 (Calamares) |
| KI-18 | AI | Ubuntu's `python3-anthropic` 0.79 imports `jiter`, which Ubuntu does not package, so `import anthropic` fails. The AI service carries a minimal stand‑in (`/usr/lib/claude-ai/compat/jiter.py`) used only when the real module is missing; it supports the non‑streaming requests the service makes | Drop when Ubuntu packages jiter. Report to Ubuntu |
| KI-19 | Gaming | Ubuntu ships no 32‑bit MangoHud, so the overlay does not appear in 32‑bit games | Open (upstream packaging) |
| KI-20 | Installer | A complete graphical installation with Calamares is not automated. The automated test checks that Calamares starts in the live session with all modules loaded and the CLAUDE branding; the same install steps are tested end to end through `claude-os-install` | Manual release checklist (TESTING.md) |
| KI-21 | Drivers | NVIDIA driver installation through CLAUDE Settings cannot be tested in a VM (no NVIDIA GPU). Only the refusal and recovery paths and the safe‑graphics boot entry are tested | Physical RTX 4070 run |
| KI-22 | Apps | The polkit password dialogs (pkexec from the apps) are not exercised by the automated tests, which call the same root helpers with sudo | Manual checklist |
| KI-23 | AI | A real answer from the Claude API needs a valid API key and is not part of the automated tests; they cover the path up to the API's rejection of a test key (or the missing network) | Manual check with a real key |
| KI-24 | Displays | Refresh‑rate, VRR and multi‑monitor changes are tested only against the single virtual display (scale changes and reading modes). The settings page offers VRR only when libkscreen reports the capability | Physical display matrix (Phase 9) |
