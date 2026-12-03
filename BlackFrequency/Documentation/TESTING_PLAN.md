# BLACK FREQUENCY — Testing Plan

**Rule: a test is "passed" only when it was actually executed and its result recorded below with
the date, build and person/agent who ran it.** Planned tests are listed as *not run*.

## Contents

- [Test layers](#test-layers)
- [Results log](#results-log)
- [Prompt 1 manual checklist](#prompt-1-manual-checklist)
- [Later milestones](#later-milestones)

## Test layers

| Layer | What | Where | Needs Unreal |
|---|---|---|---|
| L1 Logic unit tests | Gait, head bob, footstep cadence, door rules, setting ranges, menu wrap | `Tools/LogicTests` (CMake) | No |
| L2 Static checks | Reflection hygiene, GC-safe pointers, include resolution, layering, Logic purity | `Tools/check_source.py` | No |
| L3 Automation tests | Inventory capacity/stacking, default input config, pause menu model, Logic in-engine | `Source/BlackFrequency/Private/Tests` (`BlackFrequency.*`) | Yes (headless) |
| L4 Functional tests | Behaviour needing a world: doors, interaction range, AI | Test maps (from Prompt 3: `L_Test_AI`) | Yes |
| L5 Manual playtests | Feel, readability, horror pacing, input devices | Checklists below | Yes (with a person) |

### Commands

```bash
# L1 — any OS with CMake and a C++17 compiler
cmake -S BlackFrequency/Tools/LogicTests -B build/logic
cmake --build build/logic
ctest --test-dir build/logic --output-on-failure

# L2 — any OS with Python 3.10+
python3 BlackFrequency/Tools/check_source.py
```

```bat
:: L3 — Windows, editor closed, after building the editor target
"<UE>\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "<abs>\BlackFrequency.uproject" ^
  -ExecCmds="Automation RunTest BlackFrequency;Quit" -unattended -nullrhi -nosplash ^
  -ReportExportPath="<abs>\Saved\TestReports"
```

Check that the report lists **4** tests (`BlackFrequency.Logic.Smoke`,
`BlackFrequency.Inventory.CapacityAndStacking`, `BlackFrequency.Input.DefaultConfigComplete`,
`BlackFrequency.UI.PauseMenuNavigation`). A wrong filter runs zero tests and still looks clean.

## Results log

| Date | Layer | Build / commit | Environment | Result | Run by |
|---|---|---|---|---|---|
| 2026-12-03 | L1 | Prompt 0/1 branch | Linux, gcc 13.3 `-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror` | **20/20 tests, 74 checks passed** | Claude (agent) |
| 2026-12-03 | L1 | Prompt 0/1 branch | Linux, clang 18.1 same flags | **20/20 tests, 74 checks passed** | Claude (agent) |
| 2026-12-03 | L2 | Prompt 0/1 branch | Linux, Python 3 | **0 errors** in 49 files. The checker was also run against a copy with 7 seeded mistakes and reported all of them. | Claude (agent) |
| — | L3 | — | Windows + UE 5.8 | **Not run** — no Unreal Engine available | — |
| — | L4 | — | — | **Not run** — no test maps exist yet | — |
| — | L5 | — | — | **Not run** — requires a person in PIE | — |

What L1/L2 do **not** prove: that the Unreal C++ compiles, that UHT accepts every macro, or
that anything behaves correctly at runtime. Those need L3–L5.

## Prompt 1 manual checklist

Run in `L_TestStation` (empty level + auto-built station, see DEVELOPMENT_PLAN.md). Do every
item once with keyboard/mouse and once with a gamepad. Record pass/fail and notes.

| ID | Area | Steps | Expected |
|---|---|---|---|
| P1-01 | Spawn | Press Play in an empty level | Station builds; player stands in the radio room facing the doorway; no errors in Output Log |
| P1-02 | Move | WASD / left stick in all directions | Moves relative to view; stops quickly; no sliding |
| P1-03 | Look | Mouse / right stick | Smooth, no jitter; pitch stops at about ±80° |
| P1-04 | Sensitivity | Change mouse and gamepad sensitivity in the menu | Look speed changes immediately and persists after restart |
| P1-05 | Invert Y | Toggle Invert Look Y | Vertical look reverses for mouse and stick |
| P1-06 | Sprint | Hold Shift / L3 while moving forward | Faster (≈430 cm/s); not when walking backwards or strafing only |
| P1-07 | Crouch hold | Hold Ctrl / R3 | Camera eases down; slower; release stands up smoothly |
| P1-08 | Crouch toggle | Set Crouch = Toggle; press once, then again | Stays crouched until pressed again |
| P1-09 | Head bob | Walk with head bob at 0%, 50% and 100% | 0% = perfectly still camera; 100% = gentle, never nauseating; settles when stopping |
| P1-10 | Footsteps | With `LogBlackFrequency`/AI debug or assigned sounds, walk/sprint/crouch | Steps fire about twice per 1.5 m walking; quieter when crouched |
| P1-11 | FOV | Change FOV 70 → 110 | Applies live |
| P1-12 | Prompt | Look at the door from 1 m and from 3 m | Prompt "[E] Open" at 1 m; nothing at 3 m (range 2.2 m) |
| P1-13 | Through walls | Stand in the storage room, aim at the radio through a wall | No prompt |
| P1-14 | Door | Open from the radio room, close, open from the storage room | Always swings away from the player; can be closed mid-swing |
| P1-15 | Light switch | Use the switch on the north wall | Radio-room lamp turns off and on; prompt text follows state |
| P1-16 | Pickup | Examine the cassette in the storage room; rotate; put back (RMB/B) | Object returns to the exact spot; can be examined again |
| P1-17 | Take | Examine again and take (E/A) | Message "Picked up: Unlabelled Cassette"; object disappears |
| P1-18 | Radio | Use the radio | Toggles on/off; message explains it is a placeholder |
| P1-19 | Pause menu | P / Start; navigate with keys, mouse hover/click and D-pad; open Settings; Back; Resume | Game freezes while open; all three input methods work; Esc/Start closes |
| P1-20 | Quit | Pause → Quit to Desktop | PIE ends (editor) / game exits (packaged) |

### Prompt 1 results

| ID | KB/M | Gamepad | Date | Build | Tester | Notes |
|---|---|---|---|---|---|---|
| P1-01 … P1-20 | not run | not run | — | — | — | Awaiting a Windows UE build |

## Later milestones

Each milestone adds its own checklist here before its gate. Already required by the brief:

- **Prompt 2:** frequency tuning accuracy, signal detection at strength thresholds, inventory
  capacity, item usage, flashlight drain/recharge/flicker, save → quit → load persistence of
  inventory and discovered signals.
- **Prompt 3:** isolated AI test map; each phase independently; detect, investigate, search,
  chase, lose and return to patrol; no detection through walls or of hidden players; every
  countermeasure; debug overlay readings.
- **Prompt 4:** streaming between all four locations; Horror Director weighting, cooldowns,
  no repeats, no context-free events.
- **Prompt 5:** all seven chapters, all four endings, save/load in each chapter, checkpoints,
  every menu, keyboard/mouse and gamepad.
- **Prompt 6:** CPU/GPU/memory profiles, load times, scalability presets at 1080p60 and
  1440p60 targets, memory-leak soak test, release checklist.
