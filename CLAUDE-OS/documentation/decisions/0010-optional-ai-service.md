# 0010 — Optional AI service: off and blocked by default

* Status: accepted (2026‑12‑06)

## Context
The specification asks for an optional Claude assistant with a full disable
switch. It must not send anything by default. API keys must never be in Git or
readable by applications, and switching it off must be verifiable.

## Decision
* **Separate package** `claude-ai`. Removing it removes the feature; nothing
  else depends on it.
* **System service** `claude-ai.service` running as the dedicated user
  `claude-ai`, heavily sandboxed (no capabilities, read‑only system, no home,
  system‑call filter, address families limited to UNIX/IPv4/IPv6). It listens
  on `/run/claude-ai/ai.sock`, accepts local users only (uid 0 or ≥ 1000), rate
  limits per user and logs only who asked and how long the question was.
* **API key** in `/etc/claude-os/ai/api-key`, root only (0600), handed to the
  service by systemd `LoadCredential`. It is written by the root helper
  `claude-ai-admin set-key`, which reads it from standard input (never from
  the command line).
* **Three switches.** (1) Administrator: `claude-ai-admin enable` / `disable`
  through polkit. (2) Off is "off and blocked": the unit is masked and
  `claude-ai-block.service` loads an nftables table that rejects every packet
  of the `claude-ai` user, so even a manually started copy cannot reach the
  network. (3) Each user must give their own consent before the client library
  sends anything.
* **Fresh installs start blocked.** No key, masked unit, block active.
* **API use.** The Ubuntu package `python3-anthropic`, non‑streaming Messages
  API, model from `/etc/claude-os/ai/config.json` (default `claude-opus-5-5`),
  effort `medium`, refusals and API errors turned into readable messages.

## Consequences
* Ubuntu's `python3-anthropic` 0.79 imports `jiter`, which Ubuntu does not
  package (KI‑18). The service carries a minimal stand‑in used only when the
  real module is missing; it covers the non‑streaming path the service uses.
* A real answer from the API needs a valid key and is not part of the
  automated tests; they cover the full path up to the API's rejection of a
  test key.
