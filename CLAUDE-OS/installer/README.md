# Installer

* `cli/claude-os-install`: scripted UEFI installer shipped on the live medium.
  The automated install test and recovery or expert installs use it. It
  always requires an explicit erase confirmation. See decision 0005 and
  INSTALLATION.md.
* `calamares/` (Phase 8): configuration and branding of the graphical
  Calamares installer, based on Kubuntu's `calamares-settings-ubuntu-common`
  (verified in 26.04). It follows the same install steps as the CLI installer.
