#!/bin/bash
# Security baseline. See SECURITY.md for the rationale of each item.
set -euo pipefail

# Root account stays locked; administration is via sudo (group "sudo").
passwd -l root >/dev/null

# Firewall: deny unsolicited inbound, allow outbound. ufw.service applies
# this at boot in both the live session and the installed system.
sed -i 's/^ENABLED=.*/ENABLED=yes/' /etc/ufw/ufw.conf
sed -i 's/^DEFAULT_INPUT_POLICY=.*/DEFAULT_INPUT_POLICY="DROP"/;
        s/^DEFAULT_OUTPUT_POLICY=.*/DEFAULT_OUTPUT_POLICY="ACCEPT"/;
        s/^DEFAULT_FORWARD_POLICY=.*/DEFAULT_FORWARD_POLICY="DROP"/' /etc/default/ufw

# Automatic security updates (unattended-upgrades only pulls -security by default).
cat > /etc/apt/apt.conf.d/20auto-upgrades <<'CFG'
APT::Periodic::Update-Package-Lists "1";
APT::Periodic::Unattended-Upgrade "1";
CFG

# Package signature verification is mandatory: refuse unauthenticated packages.
cat > /etc/apt/apt.conf.d/99claude-os-security <<'CFG'
APT::Get::AllowUnauthenticated "false";
Acquire::AllowInsecureRepositories "false";
Acquire::AllowDowngradeToInsecureRepositories "false";
CFG
