# CLAUDE AI integration (Phase 7) — optional

Design summary (details in ARCHITECTURE.md §4):

* `claude-ai.service`: a separate system service running as its own unprivileged
  user with systemd sandboxing; **disabled by default**.
* D-Bus API `org.claudeos.AI1`; every capability is a polkit action, sensitive
  actions need explicit user confirmation.
* API key stored in the user's KWallet / Secret Service — never in files, never in Git.
* Master switch (CLAUDE AI Settings / CLAUDE Settings): stop + disable + mask the
  unit and enable an nftables rule dropping the service user's traffic.
* Connector abstraction so a future JARVIS-style project can plug in.
