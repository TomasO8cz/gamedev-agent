# Development Plan

## Platform decision

The original prompts target Unreal Engine 5 (C++) on Windows with future PS5 / Xbox Series ports.
The request for this build was different: **a version the owner can download to a phone and play
today**, written in English so it can later be released.

Workspace inspection (Prompt 0, steps 1-4) found:

| Check | Result |
|---|---|
| Unreal Engine installed | **No.** No `UnrealEditor`, no Epic launcher, no `.uproject` anywhere in the workspace. |
| Compilers / build tools | Linux container: Node.js 22, npm, Python 3, Chromium + Playwright. No MSVC, no Android SDK, no Xcode. |
| Existing Unreal project | None. The repository is a library of game-dev agent skills; nothing was overwritten. |

An Unreal mobile build cannot be produced or tested here, so the game is implemented as a
**three.js (r187) web game** that runs in any modern phone browser, installs to the home screen
as a PWA, and also works with keyboard + mouse and gamepads. Every system the seven prompts ask
for is implemented with the same architecture they describe, so the design carries over to an
Unreal port (see `KNOWN_LIMITATIONS.md` → *Unreal port*).

## Milestones (mapping to the prompts)

| Prompt | Deliverable in this build | Status |
|---|---|---|
| 0 Initialization | Modular source tree, docs, coding standards, save/input/platform architecture | Done |
| 1 Player & interaction | First-person controller, touch/kbm/gamepad, head bob, sprint/crouch, interaction framework (doors, switches, pickups, inspection), pause, settings | Done |
| 2 Radio & inventory | Data-driven signals, tuning, strength, interference, recordings, puzzles, triangulation; slot inventory; flashlight battery/crank/flicker | Done |
| 3 The Listener | Three-phase hybrid AI with sight/hearing perception, A* navigation, FSM, countermeasures, difficulty, debug overlay, isolated AI tests | Done |
| 4 World & Horror Director | 4 streamed zones, doors/keys/cards/elevator/generators/breakers, rain/fog/lightning, weighted director with cooldowns | Done |
| 5 Campaign & UI | 7 chapters, objectives, documents, recordings, choices, 4 endings, menus, save slots + checkpoints | Done |
| 6 QA & release prep | Unit tests, browser smoke test, full campaign test, reports, build instructions | Done (device QA pending, see `RELEASE_CHECKLIST.md`) |

## Next steps toward an official release

1. Playtest on 3+ real phones (low/mid/high tier) and fill in `PERFORMANCE_REPORT.md` device rows.
2. Replace synthesized voices with recorded voice acting (the subtitle/line system already supports it).
3. Store packaging: wrap `dist/pwa/` with Capacitor (Android/iOS) or publish on itch.io as an HTML5 game.
4. Optional: Unreal Engine 5 port for PC/console using this codebase as the gameplay spec.
