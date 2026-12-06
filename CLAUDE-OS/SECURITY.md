# Security

## Implemented (0.1.0, verified by `tests/vm/boot_iso.py`, including an enforced Secure Boot VM run)

| Control | Implementation |
|---|---|
| Secure Boot capable boot chain | Microsoft‑signed `shim` → Canonical‑signed GRUB → Canonical‑signed kernel, taken unmodified from Ubuntu |
| Package verification | APT verifies archive signatures. `99claude-os-security` forbids unauthenticated packages and insecure repositories |
| Security updates | `unattended-upgrades` enabled for the `-security` pocket (`20auto-upgrades`) |
| Firewall | `ufw` enabled at boot: inbound **deny**, forwarding **deny**, outbound allow |
| Root account | Locked. Administration goes through `sudo` (group `sudo`) |
| Mandatory access control | AppArmor (Ubuntu profiles) |
| Password quality | `libpam-pwquality` with the cracklib dictionary (`cracklib-runtime`) |
| Per‑install identity | `machine-id`, SSH host keys and random seed removed from the image and regenerated on first boot |

| Installer safety | `claude-os-install` refuses to write without an explicit confirmation of the named disk. It refuses the live medium, mounted disks and non‑UEFI boots |
| No telemetry or adverts | Ubuntu motd‑news (fetched from motd.ubuntu.com) and Ubuntu Pro login adverts disabled |

## Live session caveat

The live user `claude` has **no password and passwordless sudo**. This is
standard for Ubuntu live media (casper) and applies only to the live session.
The installed system's user is created in the installer with a password and
normal sudo authentication.

## Planned

* **Service isolation.** CLAUDE OS daemons run as dedicated users with
  systemd sandboxing (`ProtectSystem=strict`, `NoNewPrivileges`,
  `PrivateTmp`, `CapabilityBoundingSet=`, `RestrictAddressFamilies`).
* **Application permissions.** Flatpak portals and permission management in
  CLAUDE Settings. polkit actions gate every privileged D‑Bus method.
* **Credential storage.** KWallet (unlocked at login by `libpam-kwallet5`) and
  the Secret Service API. No credentials in plain files and none hard‑coded.
* **AI integration.** Disabled by default. When disabled, the unit is
  stopped and masked and an nftables rule drops the AI service user's traffic.
  When enabled, every capability needs an explicit grant. The AI never gets
  unrestricted system access.
* **Disk encryption.** LUKS2 option in the installer.
* **CLAUDE OS APT repository.** Signed with a dedicated key and referenced
  with `Signed-By` only for that repository.

## Reporting a vulnerability

Open a private security advisory on the project's repository. Do not file
public issues for unfixed vulnerabilities.
