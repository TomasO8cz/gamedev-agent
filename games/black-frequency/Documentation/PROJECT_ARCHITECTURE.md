# Project Architecture

```
games/black-frequency/
  index.html            page template (build inlines CSS + JS)
  src/
    main.js             bootstrap, WebGL check, on-screen error reporting
    game.js             orchestrator: loop, zone streaming, interaction framework, glue
    core/               util (damp, wrapAngle, weightedPick), rng (mulberry32), event bus
    world/              grid (collision, line of sight), levels (zone data), worldView (three.js
                        build: instancing + static merge), models (primitive props/items), textures
    player/             Player: movement, stamina, crouch, breath, head bob, noise emission
    input/              Input actions (kbm, gamepad, touch) + TouchControls
    interaction/        (implemented in game.js prompt()/act(): one handler per object type)
    inventory/          items (data), Inventory (slots/stacks), Flashlight (battery model)
    radio/              signals (data), RadioModel (tuning, reception, discovery, interference)
    enemy/              perception, pathfinding (A*), listenerBrain (FSM), difficulty, listenerView
    director/           directorEvents (data), HorrorDirector (weighted selection, cooldowns)
    story/              campaign (chapters, objectives, docs, endings), Story (flags/progression)
    save/               SaveSystem (versioned JSON, backup, migrations)
    config/             settings defaults, quality presets
    audio/              AudioEngine (procedural WebAudio, buses), Voice (speech synthesis)
    ui/                 UI (HUD, screen stack, menus, radio, inventory, journal, endings)
  tests/unit/           node:test suites for every pure module
  tests/smoke/          Playwright: smoke.mjs (boot/touch/render), campaign.mjs (full playthrough)
  tools/build.mjs       esbuild bundle -> dist/black-frequency.html and dist/pwa/
```

## Layering rules

* **Pure logic modules** (`world/grid`, `enemy/*Brain|perception|pathfinding`, `inventory/*`,
  `radio/*`, `director/*`, `story/*`, `save/*`, `config/*`, `player/player`) never import three.js
  or touch the DOM. They run headless in `node --test`.
* **View modules** (`world/worldView`, `world/models`, `enemy/listenerView`, `ui/ui`,
  `audio/audio`) only render state; they hold no gameplay rules.
* `game.js` is the only module that knows about everything. Objects talk to it through
  `prompt(rec)` / `act(rec, which)`; the player controller knows only the actions
  `interact` and `alt` (no object-specific logic in the player).

## Module dependencies

```
main -> game -> {world, player, input, inventory, radio, enemy, director, story, save, config, audio, ui}
enemy/listenerBrain -> enemy/perception, enemy/pathfinding, world/grid
radio/radioModel -> radio/signals, world/grid
story/story -> story/campaign
ui -> inventory/items, story/campaign, radio/signals, config/settings
```

## Input architecture (input-systems skill)

Gameplay reads named actions (`forward`, `sprint`, `interact`, `alt`, `flashlight`, `radio`,
`inventory`, `journal`, `breath`, `throw`, `crank`, `pause`). Bindings:

| Action | Keyboard / mouse | Gamepad (standard mapping) | Touch |
|---|---|---|---|
| Move | WASD / arrows | Left stick (radial deadzone 0.18) | Floating stick, left side |
| Look | Mouse (pointer lock) | Right stick (curve 1.6, scaled by dt) | Drag on right side |
| Interact / alt | E / X, left click | A / D-pad left | Use / secondary button |
| Sprint | Shift (hold) | LT hold, L3 toggle | Toggle button |
| Crouch | C / Ctrl (toggle) | B | Toggle button |
| Flashlight / brightness | F, right click / B | X / D-pad down | Button |
| Radio | R | Y | Button |
| Inventory / journal | Tab, I / J | Back / D-pad up | Bag button / pause menu |
| Hold breath | Q (hold) | LB (hold) | Hold button |
| Throw bottle | G | RB | Button (shown when holding bottles) |
| Pause | Esc / P | Start | II button |

Menus are a screen stack; arrow keys / D-pad / left stick move focus spatially, Enter / A accept,
Esc / B back. Every screen focuses a control when opened.

## Save architecture (save-systems skill)

* JSON in `localStorage`, keys `blackfrequency.save.{auto,slot1,slot2,slot3}`.
* Every save has an integer `version` (currently 2). `MIGRATIONS[v]` upgrades step by step;
  newer versions are refused with a message.
* Writes go to `.tmp`, the previous save is kept as `.bak`, then the primary is replaced. Loading
  falls back to `.bak` if the primary is corrupt and tells the player.
* Saved: chapter, zone, player position/rotation/health, inventory, flashlight, radio
  frequency + discovered signals, story flags, completed objectives, doors (open/bolted/sealed/
  broken), lights, picked objects, fired triggers, one-shot director events.
* Checkpoints: chapter start and every zone transition (not during a chase). Manual slots from
  the pause menu (blocked while hunted).
* A separate `blackfrequency.profile` stores discovered endings; settings in
  `blackfrequency.settings`.

## Platform abstraction

* Rendering: `WebGLRenderer`, pixel ratio = device ratio x quality preset x resolution scale.
* Input: three sources merged into one action layer; last-used device drives prompt glyphs and
  touch control visibility.
* Storage: `safeLocalStorage()` falls back to memory when storage is blocked (private mode).
* Audio: WebAudio context is unlocked on first touch (mobile autoplay policy).

## World representation

Each zone is an ASCII grid (`world/levels.js`, 2 m cells). The same grid drives collision
(circle vs. cells), line of sight (DDA), AI pathing (A*), and the renderer. Legend: `#` concrete,
`B` exterior wall, `F` boundary rock, `T` tree, `.` indoor floor, `,` outdoor ground, `:` path,
`D` door, `G` gate. Trees are scattered deterministically per zone seed, keeping paths and
objects clear.

## Naming conventions and coding standards

* ES modules, 2-space indent, `camelCase` functions/fields, `PascalCase` classes,
  `UPPER_SNAKE` data tables. Object ids are `snake_case` and unique per zone.
* Flags: `got_<item>`, `read_<docId>`, `sig_<signal>`; chapter objective ids `c<N>_<name>`.
* Frame-rate independence: `damp()` (`1 - exp(-rate*dt)`), never a constant lerp per frame.
* Perception and director run on timers, not every frame. Materials are cached and shared;
  per-zone geometry is disposed on zone change.
* Tunables live in data tables at the top of their module (`PLAYER`, `DIFFICULTY`, `QUALITY`,
  `SIGNALS`, `DIRECTOR_EVENTS`).

## Testing strategy

See `TESTING_PLAN.md`: pure-logic unit tests, a browser smoke test on an emulated phone, and a
scripted full-campaign playthrough that reaches all four endings.
