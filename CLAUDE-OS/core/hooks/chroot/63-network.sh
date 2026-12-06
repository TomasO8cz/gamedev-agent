#!/bin/bash
# Let NetworkManager manage every network device (wired included).
# Ubuntu's NetworkManager package leaves ethernet unmanaged unless netplan
# selects NetworkManager as renderer — Ubuntu desktop installs ship exactly this
# file. Without it, wired PCs have no network (found by tests/vm/install_test.py).
set -euo pipefail
install -d -m 0755 /etc/netplan
cat > /etc/netplan/01-network-manager-all.yaml <<'YAML'
# Let NetworkManager manage all devices on this system
network:
  version: 2
  renderer: NetworkManager
YAML
chmod 0600 /etc/netplan/01-network-manager-all.yaml
