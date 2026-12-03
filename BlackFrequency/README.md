# BLACK FREQUENCY

Singleplayer first-person psychological horror for Unreal Engine 5 (C++ with Blueprint
integration). Windows first; PlayStation 5 and Xbox Series X|S are future targets.

**Status:** the project foundation (Prompt 0) is done. The player/interaction prototype
(Prompt 1) and the radio, inventory, flashlight and save prototype (Prompt 2) are written but
**not yet compiled or playtested**: Unreal Engine was not available where this code was
written, and Prompt 2 was started before Prompt 1's test gate at the user's request. Start with
[Documentation/DEVELOPMENT_PLAN.md](Documentation/DEVELOPMENT_PLAN.md).

| Document | Purpose |
|---|---|
| [DEVELOPMENT_PLAN.md](Documentation/DEVELOPMENT_PLAN.md) | Status, environment audit, milestones and gates, how to build and run |
| [PROJECT_ARCHITECTURE.md](Documentation/PROJECT_ARCHITECTURE.md) | Folders, layering, naming, coding standards, input/save/platform architecture |
| [GAME_DESIGN_DOCUMENT.md](Documentation/GAME_DESIGN_DOCUMENT.md) | Game design (brief vs. draft proposals marked) |
| [ASSET_REQUIREMENTS.md](Documentation/ASSET_REQUIREMENTS.md) | Every asset needed, by milestone (none exist yet) |
| [TESTING_PLAN.md](Documentation/TESTING_PLAN.md) | Test layers, commands, results log, manual checklists |
| [KNOWN_LIMITATIONS.md](Documentation/KNOWN_LIMITATIONS.md) | What is missing or unverified |

Quick checks that run without Unreal:

```bash
python3 BlackFrequency/Tools/check_source.py
cmake -S BlackFrequency/Tools/LogicTests -B build/logic && cmake --build build/logic && ctest --test-dir build/logic
```
