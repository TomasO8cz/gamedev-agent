# Integrations

Optional components, kept separate from the system core so the OS works
without them.

| Directory | Phase | Contents |
|---|---|---|
| `steam/` | 5 | Steam, Proton, GameMode, MangoHud, Gamescope, Vulkan tools, controller rules, performance profiles |
| `claude-ai/` | 7 | Optional CLAUDE AI service: D-Bus interface `org.claudeos.AI1`, master switch, permission model, API connector abstraction, network block when disabled |
