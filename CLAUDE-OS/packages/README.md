# CLAUDE OS packages

Source for CLAUDE OS's own Debian packages (built into a signed CLAUDE OS APT
repository from Phase 3 on), e.g. `claude-os-base` (branding diversions, defaults),
`claude-desktop` (Plasma look-and-feel, themes), and the system applications.

Until then, image configuration lives in `core/` (package lists, hooks, overlay).
Moving it into packages makes it updatable on installed systems — see ROADMAP.
