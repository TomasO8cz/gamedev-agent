# BLACK FREQUENCY — Development Plan

Singleplayer first-person psychological horror. Unreal Engine 5 (5.8), C++ first with Blueprint
integration. Windows first; PlayStation 5 and Xbox Series X|S later.

## Contents

- [Current status](#current-status)
- [Environment audit (Prompt 0)](#environment-audit-prompt-0)
- [Milestones and gates](#milestones-and-gates)
- [Getting started on Windows](#getting-started-on-windows)
- [Running the prototype](#running-the-prototype)
- [Next actions](#next-actions)

## Current status

| Milestone | Scope | State |
|---|---|---|
| Prompt 0 | Project foundation, architecture, documentation | **Done** (source + docs; not yet opened in Unreal) |
| Prompt 1 | Player, interaction, test station, HUD, pause/settings | **Code written, not compiled or playtested.** Gate open — see below |
| Prompt 2 | Radio, inventory, flashlight, first save system | **Code written, not compiled or playtested.** Started before Gate 1 at the user's request — see below |
| Prompt 3 | THE LISTENER AI | Not started |
| Prompt 4 | World and Horror Director | Not started |
| Prompt 5 | Campaign, UI, saves | Not started |
| Prompt 6 | Performance, QA, release prep | Not started |

"Done" means the work exists and every check that can run here has run. It does not mean
compiled with Unreal: no Unreal Engine is available in the environment where this was written.

## Environment audit (Prompt 0)

Performed 2026-12-03 in the cloud development container that produced this code.

| Check | Result |
|---|---|
| Existing Unreal project in the workspace | None. The repository is the `awesome-gamedev-agent-skills` library; no `.uproject`, `Source/` or `Content/` existed. Nothing was overwritten. |
| Unreal Engine installations | **None found** (no `UnrealEditor`, `UnrealBuildTool` or `Engine/` directory anywhere on the machine). |
| Operating system | Linux container. Not the Windows primary platform. |
| Compilers / build tools | clang 18.1.3, gcc 13.3.0, CMake, Ninja, Python 3. No MSVC, no Visual Studio, no .NET SDK for UnrealBuildTool. |
| Consequence | Unreal C++ could not be compiled, the editor could not run, and no `.uasset`/`.umap` assets could be created. Engine-independent logic was compiled and unit-tested; Unreal code was statically checked. |

Requirements to continue (on the Windows development machine):

- Unreal Engine 5.8 (Epic Games Launcher or source build). Another 5.x version works after
  changing `EngineAssociation` in `BlackFrequency.uproject`; see KNOWN_LIMITATIONS.md.
- Visual Studio 2022 17.14+ or Visual Studio 2026 with "Game development with C++", MSVC
  14.38+ (14.50 recommended), Windows SDK 10.0.22621.0+.
- Git LFS (`git lfs install`) before committing any `Content/` asset (`.gitattributes` routes
  `.uasset`/`.umap` through LFS).
- Optional: an Xbox or DualSense controller for gamepad testing.

## Milestones and gates

Each milestone ends with a gate. **The next major system does not start until the previous
gate has passed on a real Unreal build**, as the brief requires.

### Prompt 0 — Foundation ✅

Delivered: `.uproject`, targets, `Build.cs`, config, folder architecture, the six documents,
`Tools/check_source.py`, `Tools/LogicTests`.

### Prompt 1 — Player and interaction prototype (code complete, gate open)

Delivered as source:

- `ABFPlayerCharacter`: first-person camera, WASD/stick movement, mouse/stick look, sprint
  (hold), crouch (hold or toggle) with smooth eye height, configurable speeds, head bob with
  adjustable intensity (0 = off), footstep audio slots and AI noise per gait.
- `ABFPlayerController`: Enhanced Input contexts, pause menu, input device tracking.
- Interaction framework: `IBFInteractable`, `UBFInteractionComponent` (line trace, configurable
  distance, prompt), `IBFInspectable` + `UBFInspectionComponent` (rotate, take, put back).
- Objects: `ABFDoor` (swings away from the user, lockable, key item support),
  `ABFLightSwitch`, `ABFPickup`, a radio placeholder (replaced by `ABFRadio` in Prompt 2),
  minimal `UBFInventoryComponent`.
- UI: canvas `ABFHUD` (crosshair, prompt, inspection overlay, messages) and a pause menu with
  settings (mouse and gamepad sensitivity, invert Y, head bob, FOV, crouch mode, display mode,
  VSync) usable by keyboard, mouse and gamepad.
- Test environment: `ABFTestStationBuilder` builds a graybox radio room + storage room with one
  door, one light switch, one pickup and the radio placeholder.

**Gate 1 (must pass before Prompt 2):**

1. Editor target compiles with zero errors and no warnings in project files.
2. `Automation RunTest BlackFrequency` passes (4 tests).
3. Manual checklist P1-01..P1-20 in TESTING_PLAN.md passes with keyboard/mouse **and** a
   gamepad, recorded in the results table there.
4. Known issues found during the gate are fixed or logged in KNOWN_LIMITATIONS.md.

### Prompt 2 — Radio and inventory (code complete, gate open)

**Started before Gate 1 passed, by explicit decision of the user** ("continue with Prompt 2").
Gate 1 remains open: Prompt 1 and Prompt 2 code has still never been compiled or played. The
two gates should be run together on the first Windows build; Prompt 3 must not start until
both have passed.

Delivered as source:

- Radio (`Radio/`): `UBFRadioSignalSubsystem` (signal registry from a data table set in Project
  Settings plus runtime registration, story conditions and variants, reception, discovery,
  responses, triangulation results, saved), `UBFRadioReceiverComponent` (dial, power, static and
  signal audio, discovery after 1.5 s locked, tape playback), `UBFRadioOperatorComponent`
  (handheld radio, operating the station set, tuning, responding, tape cycling, two-bearing
  triangulation), `ABFRadio` (station set with tape deck), `UBFSignalSourceComponent`,
  `UBFRadioInterferenceComponent`, `ABFFrequencyPuzzle` (hold frequencies in order → flag →
  unlock doors).
- Story flags (`Story/UBFStoryFlagSubsystem`): the one source of story state; radio variants and
  puzzles derive from it.
- Inventory: 8 slots with stacking, unlimited key/quest pouch, item categories (key, battery,
  medical, tool, quest), use through `IBFItemUser` components, inspection of carried items
  (`ABFItemInspectProxy`), inventory screen (Tab/I, Select).
- Flashlight (`UBFFlashlightComponent`): battery drain by brightness (3 levels), crank recharge
  (noisy), battery replacement, low-battery flicker. `UBFVitalsComponent` for medical items.
- Save system (`SaveSystem/`): versioned `UBFSaveGame` with per-participant records, save/load
  from the pause menu, taken pickups remembered by `UBFWorldStateSubsystem`.
- Test station: closet behind a puzzle-locked door, station radio, five signals, generator
  interference, an off-site transmitter to triangulate, seven pickups.
- Tests: 20 more engine-free logic tests (radio, battery, puzzle, inventory rules), 3 more
  automation tests (key pouch + inventory save, save records + flags, radio tuning/detection/
  discovery/save) and an extended input test.

**Gate 2 (with Gate 1, before Prompt 3):**

1. Editor target compiles with zero errors and no warnings in project files.
2. `Automation RunTest BlackFrequency` passes (7 tests).
3. Manual checklist P2-01..P2-24 in TESTING_PLAN.md passes with keyboard/mouse **and** a gamepad.
4. Save → quit to desktop → relaunch → load restores inventory, flashlight, radio discoveries,
   taken pickups and the solved puzzle (P2-20..P2-23).

### Prompt 3 — THE LISTENER

AI Perception (sight, hearing), Behavior Tree + Blackboard, navigation, three phases, player
countermeasures (crouch, hide, lights, throwables, hold breath, lock doors, slow movement),
non-omniscient detection, difficulty parameters, debug overlay, isolated test map. Gate: each
phase tested independently; detect → investigate → search → chase → lose → patrol verified.

### Prompt 4 — World and Horror Director

Four locations with streaming/World Partition, environment systems (keys, cards, elevators,
power, generators, weather, fog, lighting), Horror Director with weighted, conditioned,
cooldown-limited events. Gate: connected world traversal and director event tests.

### Prompt 5 — Campaign, UI, saves

Seven chapters, objectives, documents, recordings, choices, flags, dialogue, four endings,
full UMG/CommonUI menus, settings, manual slots and checkpoints. Gate: every chapter and ending
played through; save/load in each chapter; all input devices.

### Prompt 6 — Performance, QA, release

Profiling, scalability presets (Low/Medium/High/Ultra), device profiles, the four release
documents, a tested Windows release candidate and documented console port requirements.

## Getting started on Windows

1. Install the requirements above.
2. Clone the repository and run `git lfs install` once.
3. Right-click `BlackFrequency/BlackFrequency.uproject` → **Generate Visual Studio project
   files** (or run `UnrealBuildTool -projectfiles -project="<abs path>\BlackFrequency.uproject" -game -engine`).
4. Build the editor target from the command line with the editor closed:

   ```bat
   "<UE>\Engine\Build\BatchFiles\Build.bat" BlackFrequencyEditor Win64 Development -Project="<abs path>\BlackFrequency.uproject" -WaitMutex
   ```

5. Open `BlackFrequency.uproject`.
6. Run the automation tests:

   ```bat
   "<UE>\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "<abs path>\BlackFrequency.uproject" -ExecCmds="Automation RunTest BlackFrequency;Quit" -unattended -nullrhi -nosplash -ReportExportPath="<abs path>\Saved\TestReports"
   ```

## Running the prototype

No map assets exist yet, so the prototype is designed to run in an **empty level**:

1. **File → New Level → Empty Level**, save it as `Content/BlackFrequency/Maps/L_TestStation`.
2. Press **Play**. `ABFGameMode` (the project's global default game mode) finds no PlayerStart,
   spawns `ABFTestStationBuilder`, builds the graybox station and spawns the player inside the
   radio room, facing the storage-room door.
3. **Save the level before testing save/load.** Loading reopens the saved level; an unsaved
   level can only be restored in place (see KNOWN_LIMITATIONS.md).
4. Optional: set `L_TestStation` as the Editor Startup Map and Game Default Map in
   Project Settings → Maps & Modes.

In PIE, **Esc ends the play session** (editor default), so use **P** or the gamepad **Start**
button to open the pause menu.

## Next actions

1. On a Windows machine with UE 5.8: build, fix any compile errors, run the automation tests.
2. Play the test station and run checklists P1-01..P1-20 and P2-01..P2-24; tune
   `MouseLookScale`, speeds, head bob, flashlight intensity and radio strengths from feel;
   record results in TESTING_PLAN.md.
3. Author `DA_InputConfig` with `IA_`/`IMC_` assets (same names as the code defaults) so key
   remapping becomes possible, and `DT_RadioSignals` (see ASSET_REQUIREMENTS.md).
4. Only then start Prompt 3.
