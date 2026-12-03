# BLACK FREQUENCY — Project Architecture

Status: **established in Prompt 0**, applied by the Prompt 1 and Prompt 2 prototype code. Engine target: Unreal
Engine 5.8 (`EngineAssociation` in `BlackFrequency.uproject`). Nothing here has been compiled
with Unreal yet: see [KNOWN_LIMITATIONS.md](KNOWN_LIMITATIONS.md).

## Contents

- [Project layout](#project-layout)
- [Module and folder structure](#module-and-folder-structure)
- [Module dependencies and layering](#module-dependencies-and-layering)
- [Naming conventions](#naming-conventions)
- [Coding standards](#coding-standards)
- [Input architecture](#input-architecture)
- [Interaction architecture](#interaction-architecture)
- [Settings](#settings)
- [Save architecture](#save-architecture)
- [Radio architecture](#radio-architecture)
- [Platform abstraction](#platform-abstraction)
- [Testing strategy](#testing-strategy)

## Project layout

```text
BlackFrequency/
├── BlackFrequency.uproject        project descriptor (UE 5.8, Windows target)
├── Config/                        DefaultEngine/Game/Input.ini
├── Content/                       (does not exist yet; no assets have been authored)
├── Documentation/                 this folder
├── Source/
│   ├── BlackFrequency.Target.cs        game target
│   ├── BlackFrequencyEditor.Target.cs  editor target
│   └── BlackFrequency/            the game module
│       ├── BlackFrequency.Build.cs
│       ├── Public/<Folder>/*.h    all headers (single include root)
│       └── Private/<Folder>/*.cpp implementation + Private/Tests
└── Tools/
    ├── check_source.py            static convention + layering checker (no UE needed)
    └── LogicTests/                CMake unit tests for Public/Logic (no UE needed)
```

The project lives in its own folder inside the `gamedev-agent` repository so it does not mix
with the skills library at the repository root.

## Module and folder structure

One runtime module, `BlackFrequency`, split into folders with enforced layering. A single module
keeps build times and boilerplate low while the game is small. When a folder grows past
roughly 40 files, or needs a dependency that the rest of the game must not see (e.g. editor-only
tooling), promote it to its own module. The folder rules below already match module boundaries,
so promotion is a move, not a rewrite.

| Folder | Owns | Status |
|---|---|---|
| `Logic/` | Engine-independent rules (gait, head bob, footsteps, doors, setting ranges, radio reception, triangulation, frequency puzzle, battery, inventory capacity, flag comparison). Plain C++17, unit-tested outside Unreal. | Prompts 1–2 |
| `Core/` | Module log categories, collision channels, game mode, user settings, message channel. | Prompt 1 |
| `Player/` | Character, controller (UI modes, cheats), input config, head bob, footsteps, flashlight, vitals. | Prompts 1–2 |
| `Interaction/` | `IBFInteractable`, `IBFInspectable`, trace + inspection components, door, switch, pickup, inventory inspection proxy. | Prompts 1–2 |
| `Inventory/` | Item data, inventory component (slots + key pouch), `IBFItemUser`. | Prompt 2 |
| `Radio/` | Signal subsystem, receiver, operator, station radio, sources, interference, frequency puzzle. | Prompt 2 |
| `EnemyAI/` | THE LISTENER: controller, BT/blackboard, perception, phases, debug. | Prompt 3 |
| `HorrorDirector/` | Context-aware event scheduler. | Prompt 4 |
| `World/` | Environment systems (power, elevators, weather) and, for now, the graybox test station and its prototype item/signal definitions. | Prompts 1–2 (test station), Prompt 4 |
| `Story/` | Story flags (Prompt 2); chapters, objectives, documents, choices, endings. | Prompt 2/5 |
| `SaveSystem/` | Save game object, save/load, world state; slots and checkpoints later. | Prompt 2/5 |
| `Audio/` | Mixes, sound classes, ambience, radio audio. | Prompts 2–4 |
| `UI/` | HUD and menus. Canvas prototype now, UMG/CommonUI in Prompt 5. | Prompt 1 (prototype) |

Folders for systems that are not implemented yet contain only a `README.md` stating their
contract. No placeholder classes are created before they are needed.

## Module dependencies and layering

Engine modules (`BlackFrequency.Build.cs`): `Core`, `CoreUObject`, `Engine`, `InputCore`,
`EnhancedInput`, `DeveloperSettings` (Prompt 2, for `UBFRadioSettings`). Later milestones add `AIModule`, `NavigationSystem`, `GameplayTasks`
(Prompt 3) and `UMG`, `Slate`, `SlateCore`, `CommonUI` (Prompt 5). Add a module only in the
milestone that needs it.

Folder layering (a folder may include itself plus the folders listed). `Tools/check_source.py`
enforces this table; change both together.

| Folder | May include |
|---|---|
| Logic | nothing (standard library only) |
| Core | Logic |
| Audio, SaveSystem | Core, Logic |
| Inventory | Core, Logic, SaveSystem |
| Story | Core, Logic, Inventory, SaveSystem |
| Interaction | Core, Logic, Inventory, Audio, SaveSystem |
| Radio | Core, Logic, Interaction, Inventory, Audio, SaveSystem, Story |
| EnemyAI | Core, Logic, Interaction, Audio |
| HorrorDirector | Core, Logic, Story, EnemyAI, Radio, Audio, Interaction |
| Player | Core, Logic, Interaction, Inventory, Audio, Radio, SaveSystem, Story |
| World | Core, Logic, Interaction, Inventory, Radio, Audio |
| UI | Core, Logic, Player, Interaction, Inventory, Radio, Story, SaveSystem |
| Tests | anything |

Rules behind the table:

- **Gameplay never includes UI.** Gameplay posts to `UBFMessageSubsystem` or fires delegates;
  UI listens. Example: `ABFPlayerController` broadcasts `OnMenuCommand`/`OnPauseMenuChanged`
  and `ABFHUD` subscribes.
- **World objects never include Player.** They see a generic `APawn*` and look up components
  (`FindComponentByClass<UBFInventoryComponent>()`), so the enemy or a scripted pawn can use
  the same door.
- **`Core/BFGameMode` is the composition root** and may include any folder: it chooses the
  concrete pawn, controller and HUD classes.
- **Logic stays engine-free** so its rules are unit-testable on any machine and CI.
- **Story sits below Radio** (Prompt 2 change): story flags are the base state that radio
  signals, puzzles and later the Horror Director read. Nothing in Story includes Radio.
- **Item effects live with their owners.** The inventory never knows what a battery does: it
  asks `IBFItemUser` components on its owner (`UBFFlashlightComponent`, `UBFVitalsComponent`,
  `UBFRadioOperatorComponent`). A new kind of item adds a component, not an inventory branch.

## Naming conventions

C++ follows the [Epic C++ coding standard](https://dev.epicgames.com/documentation/en-us/unreal-engine/epic-cplusplus-coding-standard-for-unreal-engine)
with a project prefix `BF` after the type prefix:

| Kind | Pattern | Example |
|---|---|---|
| Actor | `ABF<Name>` | `ABFDoor` |
| UObject / component | `UBF<Name>` | `UBFInteractionComponent` |
| Interface | `UBF<Name>` + `IBF<Name>` | `UBFInteractable` / `IBFInteractable` |
| Struct | `FBF<Name>` | `FBFItemData` |
| Enum | `EBF<Name>` | `EBFItemCategory` |
| Delegate type | `FBFOn<Event>` | `FBFOnDoorStateChanged` |
| Logic namespace | `BFLogic::` | `BFLogic::SelectGait` |
| Booleans | `b` prefix | `bLocked` |
| Files | class name without type prefix | `BFDoor.h` |
| Item / signal IDs | `Category_Name_Variant` FName | `Item_CassetteTape_01` |

Assets (once they exist), under `Content/BlackFrequency/<Area>/`:

| Prefix | Asset | Prefix | Asset |
|---|---|---|---|
| `L_` | Level / map | `BP_` | Blueprint class |
| `WBP_` | Widget Blueprint | `DA_` / `DT_` | Data Asset / Data Table |
| `IA_` / `IMC_` | Input Action / Mapping Context | `BT_` / `BB_` | Behavior Tree / Blackboard |
| `SM_` / `SK_` | Static / Skeletal Mesh | `M_` / `MI_` / `MF_` | Material / Instance / Function |
| `T_` | Texture (suffix `_D`, `_N`, `_ORM`) | `NS_` | Niagara System |
| `SW_` / `SC_` / `MS_` | Sound Wave / Cue / MetaSound | `SCL_` / `SMX_` | Sound Class / Sound Mix |
| `ABP_` | Animation Blueprint | `AM_` / `AS_` | Montage / Sequence |

Content folders: `Characters/`, `Environment/<Location>/`, `Props/`, `Audio/<Category>/`,
`UI/`, `Input/`, `AI/`, `Data/`, `Maps/`, `Materials/`, `VFX/`, `Developers/<Name>/` (personal
scratch, never referenced by shipping content).

## Coding standards

1. **Reflection hygiene.** `GENERATED_BODY()` first in the body; `<File>.generated.h` is the
   last include; exported types carry `BLACKFREQUENCY_API`.
2. **GC safety.** Every `UObject` pointer member is a `UPROPERTY` `TObjectPtr<T>`; non-owning
   references are `TWeakObjectPtr<T>`. No raw `UObject*` members.
3. **No hardcoded object knowledge in the player.** The character binds verbs; objects
   implement interfaces. A new interactive object must not require editing `Player/`.
4. **Rules in `Logic/`, glue in classes.** Any rule with numbers or branching that can be
   expressed without the engine goes into `Logic/` with unit tests.
5. **Everything tunable is a `UPROPERTY(EditAnywhere)`** with a category under
   `BlackFrequency|...` and a clamp where a bad value would break play.
6. **Assets are optional at runtime.** Sounds and meshes are null-checked; a missing asset
   degrades (silence, placeholder cube), never crashes.
7. **Text the player sees is `FText` with `LOCTEXT`** (localisation-ready). Debug strings may
   be `FString`.
8. **Log categories:** `LogBlackFrequency` (general), `LogBFInteraction`. Add one per system
   (`LogBFAI`, `LogBFRadio`, ...) in `BlackFrequency.h` when the system lands.
9. **Includes:** a `.cpp` includes its own header first; headers forward-declare where
   possible; project includes are written from the `Public/` root (`"Interaction/BFDoor.h"`).
10. **Formatting:** tabs, Allman braces, one class per header (small helper structs excepted).
11. **Never name UFUNCTION parameters** `Instigator`, `Owner`, `World`, `Tags` or `Role`
    (they shadow actor members and UHT rejects them).

`Tools/check_source.py` enforces rules 1, 2, 9, 11, the layering table and `Logic/` purity.

## Input architecture

- **Enhanced Input only** (`DefaultInput.ini` sets the Enhanced player input and input
  component classes). No legacy axis/action mappings.
- **`UBFInputConfig`** (a `UDataAsset`) holds every Input Action and Mapping Context. It is
  either authored as `DA_InputConfig` and assigned on the controller, or built in code by
  `UBFInputConfig::CreateDefaultConfig()` (what the prototype uses, because no input assets
  exist yet). Both paths produce identical action names (`IA_Move`, `IMC_Gameplay`, ...).
- **Three contexts, one active at a time:** `IMC_Gameplay`, `IMC_Menu` (pause menu; the game is
  paused) and `IMC_Inventory` (menu navigation + `IA_MenuInspect` + `IA_Inventory`; the world
  keeps running). The controller's `EBFUIMode` selects one (`RefreshInputContexts`) and
  broadcasts `OnUIModeChanged`. Menu actions and `IA_Pause` set `bTriggerWhenPaused`.
- **Ownership:** the controller binds pause and menu actions and broadcasts menu commands; the
  character binds gameplay verbs. Contexts are (re)applied in `PawnClientRestart`, so they
  survive respawn and possession changes.
- **Look:** separate `IA_LookMouse` (per-frame delta) and `IA_LookGamepad` (stick deflection
  scaled by delta time), each with its own sensitivity setting. Mouse Y is negated in the
  mapping so positive = up; "Invert Look Y" flips it in code.
- **Device detection** for prompt glyphs is currently inferred from which look action fired.
  CommonUI's input-type tracking replaces this in Prompt 5.
- **Default bindings** (keyboard / gamepad):

  | Action | Keyboard / mouse | Gamepad |
  |---|---|---|
  | Move / look | WASD + arrows / mouse | Left / right stick |
  | Sprint (hold) / crouch | Left Shift / Left Ctrl or C | L3 / R3 |
  | Interact, take, step away from a radio | E | A |
  | Put back, step away from a radio | RMB or Q | B |
  | Flashlight / brightness / crank (hold) | F / V / H | D-pad up / D-pad down / LB |
  | Radio power | R | Y |
  | Tune (`IA_RadioTune`, Axis1D; held keys repeat via a Pulse trigger) | Mouse wheel, `[` `]` | D-pad left / right |
  | Mark bearing / respond / tape | G / T / X | X / RB / RT |
  | Inventory | Tab or I | Select (View) |
  | Inventory: use / inspect / close | E or Enter / F / Q, Tab | A / Y / B, Select |
  | Pause | Esc or P | Start (Menu) |
- **Remapping** (Prompt 5) uses Enhanced Input User Settings with Player Mappable Key Settings
  on the authored `IA_` assets. Never edit the `IMC_` asset at runtime.

## Interaction architecture

```text
UBFInteractionComponent (on the player)
  └─ line trace from the controller view point on ECC_GameTraceChannel1 "Interaction"
       └─ first blocking hit; if it implements IBFInteractable and CanInteract() → focus
            ├─ SetInteractionFocus(true/false)    (highlight via custom depth stencil)
            ├─ GetInteractionPrompt()             (HUD shows "[E] Open")
            └─ Interact(Pawn) on the Interact action (re-traced first; never stale)
```

- The Interaction channel **blocks by default**, so walls stop the trace: nothing can be used
  through geometry.
- `ABFInteractableActor` is a convenience base (mesh, prompt, enabled flag, `OnInteracted`
  event). Blueprint-only interactables can implement `IBFInteractable` directly.
- Inspection is a separate interface (`IBFInspectable`) and component, so documents (look
  only) and pickups (take) share one viewer.

## Settings

`UBFGameUserSettings` (subclass of `UGameUserSettings`, set in `DefaultEngine.ini`) stores user
options in `GameUserSettings.ini`: mouse/gamepad sensitivity, invert Y, head bob intensity,
FOV, crouch mode, plus the inherited video settings. Ranges come from `BFLogic::Settings`. It
broadcasts `OnSettingsChanged`; the character re-applies settings live.

## Save architecture

Implemented in Prompt 2 for one manual slot; Prompt 5 adds slots, checkpoints, autosave and
async writes on top of the same design.

- **Two kinds of persistence:** user settings → `UBFGameUserSettings` (per machine, never in a
  save slot); game progress → `UBFSaveGame` (per slot, `UGameplayStatics` save APIs only).
- **Participants, not a central schema.** Anything with saved state implements
  `IBFSaveParticipant` (`GetLoadOrder`, `WriteSaveData`, `ReadSaveData`) and writes its own
  `USTRUCT` into `UBFSaveGame::Records` under a stable key. Records are serialized as tagged
  properties (`FObjectAndNameAsStringProxyArchive`), so adding or removing a field does not
  break old saves, and SaveSystem never includes the systems it saves (no folder cycles).
  `UBFSaveGame::SaveVersion` plus `UBFSaveSubsystem::MigrateToCurrent` handle real format
  changes.
- **Participants today** (load order in brackets): `UBFStoryFlagSubsystem` (0),
  `UBFWorldStateSubsystem` (10, taken pickups by `PickupSaveId`), `UBFRadioSignalSubsystem` (20,
  discovered / located / answered signals), `UBFInventoryComponent` (30),
  `UBFFlashlightComponent`, `UBFVitalsComponent`, `UBFRadioOperatorComponent` (40), and the
  player transform written by the subsystem itself. Item definitions are saved inline in the
  inventory record until item data tables exist (KNOWN_LIMITATIONS.md).
- **Derived state is not saved twice.** A frequency puzzle stores nothing: it reads its
  `SolvedFlag` on BeginPlay and on `OnFlagsRestored` and (re)locks or unlocks its doors. Radio
  variants likewise follow the flags.
- **Load sequence** (`UBFSaveSubsystem::LoadGame`): read and migrate the slot → restore the
  game-instance participants (they survive the level change) → `OpenLevel` the saved map →
  `ABFGameMode::StartPlay` calls `ApplyPendingLoad` on the next tick, which restores the
  pawn's components in load order and places the player. A level that does not exist as a
  package (an unsaved editor level) is restored in place instead; pickups are hidden rather
  than destroyed when taken so that an in-place load can bring them back.
- **Platform:** all I/O goes through `UGameplayStatics` save APIs, which map to the platform's
  save service on consoles. No direct file I/O anywhere in gameplay code.

## Radio architecture

```text
UBFRadioSignalSubsystem (GameInstance)          what exists and what has been found
  ├─ signals: DT_RadioSignals (Project Settings → Game → BLACK FREQUENCY Radio) + RegisterSignal
  ├─ sources:  UBFSignalSourceComponent       (ranged signals need one in the level)
  ├─ emitters: UBFRadioInterferenceComponent  (generators; THE LISTENER in Prompt 3)
  └─ Evaluate(location, facing, frequency, sensitivity, directivity) → FBFRadioReception
UBFRadioReceiverComponent                        a dial + speaker: handheld (on the camera) or station
UBFRadioOperatorComponent (player)               verbs: power, tune, respond, tape, bearings
ABFRadio / ABFFrequencyPuzzle                    world objects built on the above
```

- **Data-driven signals:** `FBFRadioSignalDefinition` (a table row) has ID, type, frequency,
  bandwidth, strength, range, audio, subtitle, availability conditions, story variants, an
  optional response, a discovered-flag and replayability. All reception math is in
  `Logic/BFRadioMath.h` and unit-tested.
- **Story changes transmissions without code:** the first variant whose flag conditions pass
  replaces the audio/subtitle/strength or moves the frequency.
- **Discovery:** staying locked on a signal for 1.5 s logs it (saved, sets `DiscoveredFlag`,
  reveals the display name, makes recordings replayable on the tape deck).
- **Triangulation:** the handheld is directional. Two locked bearings from places at least 15°
  apart are intersected in 2D; an estimate within 400 cm of the source marks it located.

## Platform abstraction

Windows is the only platform that can be built and tested now. PS5 and Xbox Series X|S require
licensed SDKs, NDA platform plugins and dev kits that this project does not have; console
support must not be claimed until an authorized build has run on hardware.

What the code does today to keep porting cheap:

- No platform `#ifdef`s in gameplay code. Where platform behavior must differ, a
  `UBFPlatformSubsystem` (to be added when the first such need appears) wraps it.
- Controller-first input: every action has a gamepad binding; the menu works without a mouse.
- Saves only through `USaveGame`/`UGameplayStatics` (see above).
- User-visible text is `FText` (certification requires localisation and specific terminology).
- Scalability through Unreal's scalability groups and `Config/<Platform>/` device profiles
  (Prompt 6), not hardcoded quality switches.
- Quit is routed through `UKismetSystemLibrary::QuitGame`; consoles forbid quitting to desktop,
  so the menu must hide that item there (Prompt 5/6 TODO, tracked in KNOWN_LIMITATIONS.md).

## Testing strategy

Summary (details and the per-milestone test matrix are in [TESTING_PLAN.md](TESTING_PLAN.md)):

1. **Logic unit tests** (`Tools/LogicTests`, CMake, no Unreal) for every `Logic/` rule. Run on
   any machine and in CI.
2. **Static checks** (`Tools/check_source.py`) for conventions and layering.
3. **Unreal automation tests** (`Private/Tests`, `BlackFrequency.*`) for components and models
   that need `UObject`s; run headless with `UnrealEditor-Cmd`.
4. **Functional tests in test maps** for behavior that needs a world (doors, AI); from
   Prompt 3 on, each system gets an isolated test map.
5. **Manual playtest checklists** for feel (movement, camera, horror pacing), recorded with
   date, build and tester. A test only counts as passed when it was actually run.
