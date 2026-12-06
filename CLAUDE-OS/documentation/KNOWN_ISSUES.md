# Known issues

| ID | Area | Issue | Status / workaround |
|---|---|---|---|
| KI-1 | Scope | No desktop, system applications, installer, gaming stack or AI interface yet (phases 3–7) | Planned, see ROADMAP |
| KI-2 | Build | Images are not bit‑for‑bit reproducible (initramfs, dpkg logs, squashfs ordering). Package versions can be pinned with `--snapshot` | Open |
| KI-3 | Testing | The development container has no KVM. VM tests run under TCG emulation and take several minutes per boot | Use a KVM host for interactive work |
| KI-4 | Testing | Only virtual hardware tested so far (QEMU q35; OVMF with and without enforced Secure Boot; SeaBIOS). No physical hardware yet | Phase 10 |
| KI-8 | Testing | The live medium integrity check (`casper-md5check`) runs at boot but its result is not yet asserted by the boot test | Open |
| KI-9 | Live session | Shutdown waits for "remove the installation medium, then press ENTER" (casper default). Expected; documented for testers | By design |
| KI-5 | Branding | "Claude" is an Anthropic trademark. Clear the name before any public release | Owner decision |
| KI-6 | Compatibility | `DISTRIB_ID=ClaudeOS` / `ID=claudeos` may affect tools that check literally for Ubuntu | Watch. See decision 0003 |
| KI-7 | Live session | Live user has an empty password and passwordless sudo (casper default). Live medium only | By design |
