# Testing Plan

## Automated (run in this workspace, 2026-12-03)

| Suite | Command | What it covers | Last result |
|---|---|---|---|
| Unit | `npm test` | 21 `node:test` cases: grid collision/LOS, zone data validity (every zone reachable, objects on walkable cells), A* paths, perception (sight cone, walls, crouch, hearing muffling), Listener phases, locker rule (found only if seen entering), door breaking, difficulty, inventory stacking/capacity, flashlight drain/crank/flicker, radio tuning/discovery/triangulation/interference, director cooldowns/no-repeat/chase block, story progression + all ending predicates, save round trip, corrupt-save fallback to `.bak`, version migration, refusal of newer saves | **21/21 pass** |
| Build | `npm run build` | esbuild bundle, single-file HTML + PWA folder | **OK**, 751 194 bytes (200 293 gzip) |
| Smoke | `npm run smoke` | Headless Chromium emulating a Pixel 7 in landscape: boot, start game, move with the touch stick, render stats, WebGL context loss and restore, zero page errors | **PASS** (moved 4.97 m, 24 draw calls, 0 errors) |
| Campaign | `npm run campaign` | Two scripted playthroughs through all 7 chapters using real interactions (fuse, generator, console, signals, keypad, tape, gate, triangulation, antenna, hatch, breakers, booth, keycard, generator restart, fragments, elevator); checks objectives, saves/loads, locked endings with explanations, and all 4 endings | **PASS** (55 checks, 0 page errors) |

The smoke and campaign tests drive the game through a debug API (`window.BF`) to teleport and interact; they do **not** prove the game is fun,
readable or fair — that needs human playtesting.

## Manual test checklist (not yet executed on real devices)

* Phones: one low-end Android (≤ 3 GB RAM), one mid-range Android, one recent iPhone (Safari).
* Touch: stick dead zone, look sensitivity, accidental button presses, left-handed layout,
  notch / safe-area, rotation lock, phone call / app switch (auto-pause), screen lock.
* Audio: first-tap unlock, mute switch on iOS, headphones, volume sliders.
* Gamepad over Bluetooth on Android Chrome; keyboard + mouse on desktop.
* Readability at 0 brightness / max brightness; subtitle sizes.
* Each ending reached by a human without debug tools; difficulty fairness on Easy/Hard.
* Thermal: 30 minutes of play, note FPS drop and battery percentage.
* Save: kill the browser mid-chapter, reopen, continue.
