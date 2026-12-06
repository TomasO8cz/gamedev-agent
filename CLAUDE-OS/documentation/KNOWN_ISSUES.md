# Known issues

| ID | Area | Issue | Status / workaround |
|---|---|---|---|
| KI-1 | Scope | No desktop, applications, gaming, NVIDIA, AI or graphical installer yet (phases 3–8) | Planned, see ROADMAP |
| KI-2 | Build | Images are not bit‑for‑bit reproducible (initramfs, dpkg logs). Package versions can be pinned with `--snapshot` | Open |
| KI-3 | Testing | The cloud build container has no KVM, so VM tests run under TCG emulation (install test ≈ 25 min) | Use KVM in WSL2 or the Windows host for interactive work |
| KI-4 | Testing | Only virtual hardware tested (QEMU q35; OVMF with and without enforced Secure Boot; SeaBIOS). No physical PC, VMware or VirtualBox yet | Phase 9 / manual checklist in TESTING.md |
| KI-5 | Branding | "Claude" is an Anthropic trademark. Clear the name before any public release | Owner decision |
| KI-6 | Compatibility | `DISTRIB_ID=ClaudeOS` / `ID=claudeos` may affect tools that check literally for Ubuntu | Watch. See decision 0003 |
| KI-7 | Live session | Live user has an empty password and passwordless sudo (casper default). Live medium only | By design |
| KI-8 | Testing | The live medium integrity check (`casper-md5check`) result is not yet asserted by the boot test | Open |
| KI-9 | Live session | Shutdown waits for "remove the installation medium, then press ENTER" (casper default) | By design |
| KI-10 | Installer | `claude-os-install` supports UEFI only, with a whole‑disk layout (no dual boot, LUKS or manual partitioning). Those come with Calamares | Phase 8 |
| KI-11 | Host | The Windows host inspection script (`inspect-windows.ps1`) has not been run yet, so the host's CPU model, cores and virtualisation support are unknown | Run on the development PC |
| KI-12 | Testing | The first install‑test attempt stalled silently: guest idle, no disk writes, with output piped through `tail`. A rerun streaming output completed normally. Root cause not identified | Watch in future runs |
