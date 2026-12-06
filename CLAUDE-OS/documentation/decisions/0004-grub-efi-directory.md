# 0004 — GRUB EFI directory stays `ubuntu`, menus say "CLAUDE OS"

* Status: accepted (2026‑12‑06)

## Context
Ubuntu's Secure Boot‑signed GRUB (`grubx64.efi.signed`) has its prefix fixed
to `ESP:/EFI/ubuntu`. `grub-install` derives the EFI directory from
`GRUB_DISTRIBUTOR`, which Ubuntu takes from `NAME` in os-release. For us that
is "CLAUDE OS", which gives `EFI/claude`. The first grub package update after
installation would then put shim and GRUB into `EFI/claude`. That GRUB would
look for its configuration in `EFI/ubuntu` and boot would break.

## Decision
`/etc/default/grub.d/50-claude-os.cfg` (hook `62-bootloader.sh`) sets
`GRUB_DISTRIBUTOR="CLAUDE OS"` only when sourced by `grub-mkconfig`, which
defines `$grub_mkconfig_dir`. Otherwise it sets `"ubuntu"`, which is the
value `grub-install` sees.

## Verification
`tests/vm/install_test.py` checks, with Secure Boot enforced, that:
* the installed boot chain is in `EFI/ubuntu`;
* the menu reads "CLAUDE OS";
* after a plain `grub-install` (what the package's postinst does), no
  `EFI/claude` appears.

## Alternatives rejected
* Patching or forking grub2: this breaks Secure Boot signing and updates.
* `GRUB_DISTRIBUTOR=Ubuntu` everywhere: the boot and recovery menus would
  show "Ubuntu".
