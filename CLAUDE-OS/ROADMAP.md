# Roadmap to CLAUDE OS 1.0

Status key: ✅ done and tested · 🟡 in progress · ⬜ not started.
A milestone counts as done only when its test has passed on a built image
(see [TESTING.md](TESTING.md)).

| Phase | Scope | Milestone test | Status |
|---|---|---|---|
| 1 | Environment inspection, base selection, repository, documentation | Static checks. Every package verified in the 26.04 archive. Host report from the Windows PC | 🟡 container inspected. **Windows host report pending** (`scripts/host/inspect-windows.ps1`) |
| 2 | Bootable Linux foundation: minimal base, live environment, installation in a VM | `boot_iso.py` (UEFI, Secure Boot, BIOS) and `install_test.py` pass | ✅ (see test report) |
| 3 | CLAUDE Desktop: visual identity, taskbar, Start menu, notifications, quick settings, themes, login/lock screen, icons, sounds | Plasma Wayland session starts in the VM. Screenshot checks. Size measured | ✅ in the VM (0.3.0 test report). 🟡 not yet on the Windows host / physical hardware (KI‑13 to KI‑16) |
| 4 | Essential apps: Settings, Welcome, Update Manager, System Monitor | Functional tests per app in the VM | ✅ in the VM (0.9.0 test report) |
| 5 | Gaming: Steam/Proton, GameMode, MangoHud, Vulkan tools, controllers, Gaming Center, 4 performance profiles | Steam installs and launches. Profile switching verified. `vulkaninfo` on the VM GPU | ✅ in the VM (0.9.0). Steam client download and games not run (no 3D in the VM) |
| 6 | NVIDIA: driver installation (`ubuntu-drivers`), Secure Boot MOK handling, driver recovery | Install and recovery tested in a VM. **RTX 4060 validated on physical hardware** | 🟡 helper, refusals and recovery tested in the VM. **No NVIDIA GPU tested yet** (KI‑21) |
| 7 | Optional Claude AI service + AI Settings + global disable switch | Disable test: unit masked, network blocked, OS unaffected | ✅ in the VM (0.9.0), with a fake key. Real API key not tested |
| 8 | Calamares installer, final ISO, first boot, recovery | Graphical install to a virtual disk. First boot. Recovery procedure | ✅ scripted install in the VM, 102/102 (0.9.0), installed in Czech, graphical login, EFI fallback boot. 🟡 Calamares starts and loads all modules. Dual boot next to Windows prepared, not tested on hardware (KI‑25) |
| 9 | Optimisation and release: size (~20 GB), resource use, displays, security review, release docs | Size and performance reports. Display matrix. Release checklist | 🟡 sizes measured, release docs and test report written. Display matrix needs real monitors |

## Size budget (installed, without swap or user data)

Measured after every release build with `/usr/libexec/claude-os/size-report`. Component sizes for 0.9.0 are the installed sizes of the packages each component adds to the 0.3.0 desktop image (without Recommends).

| Component | Budget | Measured |
|---|---|---|
| Base system (kernel, firmware, tools) | 2.5 GB | **2.0 GB** (0.2.0, minimal profile, after `apt-get update`) |
| Desktop environment (Plasma 6, Wayland, Qt 6) | 5 GB | **2.3 GB** (0.3.0: desktop image 4.29 GB minus base 2.01 GB) |
| Essential applications (incl. browser, CLAUDE apps) | 3 GB | **0.55 GB** (0.9.0: Firefox 329 MiB, CLAUDE apps with PySide6 214 MiB) |
| Gaming components (Steam runtime bootstrap, 32‑bit libs, Vulkan) | 4 GB | **0.56 GB** in the image (0.9.0: 377 MiB of it 32‑bit). Steam adds ≈ 0.5 GB per user at first start, Proton ≈ 1 GB more |
| NVIDIA driver (only when an NVIDIA GPU is present) | 1.5 GB | not measured (no NVIDIA GPU in the VM, KI‑21) |
| Optional AI components | 0.2 GB | **0.02 GB** (0.9.0: SDK and its Python dependencies) |
| Headroom (updates, logs, caches) | 3.8 GB | — |
| **Total** | **≈ 20 GB** | **5.58 GB** installed (0.9.0 full image, install test, without swap). Steam and Proton add ≈ 1.5 GB at first use |

## Implementation plan for the next milestones

1. **Phase 1 completion.** Run `scripts/host/inspect-windows.ps1` and
   `scripts/host/inspect-wsl.sh` on the development PC. Record the results in
   HARDWARE-COMPATIBILITY.md and pick VM settings and build parallelism to
   match.
2. **Phase 3 follow‑up.** Run the desktop ISO on the Windows host
   (VMware/VirtualBox, with 3D acceleration) to confirm KI‑13 and KI‑14, and
   go through the manual desktop checklist in TESTING.md.
3. **Phases 4–7.** Each component is packaged separately so optional parts
   (gaming, AI) stay removable.
4. **Phase 8.** Calamares reuses exactly the install steps that
   `claude-os-install` already proves in CI (decision 0005).

## Technical risks

| Risk | Impact | Mitigation |
|---|---|---|
| No KVM in the cloud build container. VM tests run under emulation (10–30× slower) and graphical tests will be slow | Longer test cycles | Run interactive and graphical testing on the Windows PC (VMware/VirtualBox, or KVM in WSL2 if nested virtualisation is enabled) |
| Calamares cannot run unattended | Graphical installer tests are partly manual | The CLI installer covers the same install logic automatically. Calamares is tested manually per release with a checklist |
| NVIDIA proprietary driver and Secure Boot (MOK enrolment), kernel/driver mismatches | Black screen after an update | `ubuntu-drivers` (Ubuntu‑signed modules), DKMS avoided where possible, documented recovery (Phase 6) |
| NVIDIA cannot be validated in a VM (no GPU passthrough) | Late discovery of driver issues | Physical validation in Phase 6/9. Until then, document it as unverified |
| 20 GB target versus Steam's 32‑bit stack and firmware | Size overrun | Curated package set without recommends where safe. Measure per component. Never drop essentials to hit the number |
| Anti‑cheat / Proton compatibility | Some Windows games won't run | Documented clearly in HARDWARE-COMPATIBILITY.md. No game‑file modification |
| Ubuntu derivative branding (`ID=claudeos`, GRUB, lsb-release) can confuse tools | Subtle breakages | Diversions and drop‑ins (decisions 0003, 0004), with tests for upgrade paths |
| 16 GB RAM on the host | Builds and VMs compete for memory | Never build and run the 8 GB VM at the same time. Limit WSL2 memory in `.wslconfig` |
| "Claude" trademark | Public release blocked | Owner decision before any public release |
