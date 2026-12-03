# BLACK FREQUENCY — Asset Requirements

**No project assets exist yet.** There is no `Content/` folder. The Prompt 1 and 2 prototypes run on
engine primitives (`/Engine/BasicShapes/Cube`, `BasicShapeMaterial`) and code-built input
actions, signals and items defined in code, and every sound slot is optional and currently
empty (the radio works visually without audio: the HUD panel shows strength and subtitles).

Naming and folders follow [PROJECT_ARCHITECTURE.md](PROJECT_ARCHITECTURE.md#naming-conventions).
All binary assets go through Git LFS (`.gitattributes`).

Status values: **Missing** (needed, not made), **Placeholder** (engine stand-in in use),
**Done**. Every entry below is currently Missing or Placeholder.

## Contents

- [Prompt 1 — needed to finish the prototype](#prompt-1--needed-to-finish-the-prototype)
- [Prompt 2 — radio and inventory](#prompt-2--radio-and-inventory)
- [Prompt 3 — THE LISTENER](#prompt-3--the-listener)
- [Prompt 4 — world](#prompt-4--world)
- [Prompt 5 — campaign and UI](#prompt-5--campaign-and-ui)
- [Technical budgets](#technical-budgets)
- [Sourcing and licensing](#sourcing-and-licensing)

## Prompt 1 — needed to finish the prototype

| Asset | Name | Used by | Status |
|---|---|---|---|
| Test level | `L_TestStation` | Empty level the station builds into | Missing (create in editor: New Level → Empty) |
| Input actions (14) | `IA_Move`, `IA_LookMouse`, `IA_LookGamepad`, `IA_Sprint`, `IA_Crouch`, `IA_Interact`, `IA_InspectBack`, `IA_Pause`, `IA_MenuUp/Down/Left/Right/Confirm/Back` | `UBFInputConfig` | Placeholder (built in code) |
| Mapping contexts | `IMC_Gameplay`, `IMC_Menu` | `UBFInputConfig` | Placeholder (built in code) |
| Input config | `DA_InputConfig` | `ABFPlayerController::InputConfigAsset` | Missing (enables remapping) |
| Door | `SM_Door_Interior_01` (98 × 8 × 210 cm, pivot at hinge edge or offset under `LeafPivot`), `SM_DoorFrame_01` | `ABFDoor` | Placeholder cube |
| Light switch | `SM_LightSwitch_01` | `ABFLightSwitch` | Placeholder cube |
| Cassette | `SM_Cassette_01` | `ABFPickup` (test item) | Placeholder cube |
| Footsteps | `MS_Footstep_Walk`, `MS_Footstep_Run`, `MS_Footstep_Crouch` (concrete; 6+ variations each) | `UBFFootstepComponent` | Missing |
| Door audio | `SC_Door_Open`, `SC_Door_Close`, `SC_Door_Locked`, `SC_Door_Unlock` | `ABFDoor` | Missing |
| Switch / pickup audio | `SC_LightSwitch_Toggle`, `SC_Pickup_Generic` | `ABFLightSwitch`, `ABFPickup` | Missing |
| Focus outline | `M_PP_InteractOutline` (custom depth stencil 1) | Focus highlight | Missing |

## Prompt 2 — radio and inventory

Needed to finish the Prompt 2 prototype (code slots exist for all of these):

| Asset | Name | Used by | Status |
|---|---|---|---|
| Input actions (11 more) | `IA_Flashlight`, `IA_FlashlightBrightness`, `IA_FlashlightCrank`, `IA_RadioToggle`, `IA_RadioTune` (Axis1D), `IA_RadioMarkBearing`, `IA_RadioRespond`, `IA_RadioPlayback`, `IA_Inventory`, `IA_MenuInspect` | `UBFInputConfig` | Placeholder (built in code) |
| Mapping context | `IMC_Inventory` | `UBFInputConfig` | Placeholder (built in code) |
| Signal table | `DT_RadioSignals` (row struct `FBFRadioSignalDefinition`), assigned in Project Settings → Game → BLACK FREQUENCY Radio | `UBFRadioSignalSubsystem` | Missing — the test station registers its 5 signals from code (`World/BFPrototypeContent`) |
| Station radio | `SM_Radio_Station_01` (tuning knob, needle, tape deck) | `ABFRadio` | Placeholder cube |
| Radio static | `SW_Radio_Static_Loop` (seamless, normalised) | `UBFRadioReceiverComponent::StaticLoop` | Missing |
| Radio power | `SC_Radio_PowerOn`, `SC_Radio_PowerOff` | `UBFRadioReceiverComponent` | Missing |
| Signal audio | `SW_Sig_Weather`, `SW_Sig_Numbers`, `SW_Sig_Technician`, `SW_Sig_Technician_Answered`, `SW_Sig_Unknown`, `SW_Tape_Technician_Day6` | `FBFRadioSignalDefinition::Audio` / variants | Missing (subtitles only) |
| Puzzle audio | `SC_Relay_Click`, `SC_Bolt_Open` | `ABFFrequencyPuzzle` | Missing |
| Flashlight | `SM_Flashlight_01`, `SC_Flashlight_Click`, `SC_Flashlight_Crank`, optional IES profile | `UBFFlashlightComponent`, pickup | Placeholder cube, no sound |
| Items | `SM_Battery_01`, `SM_Bandage_01`, `SM_Screwdriver_01`, `SM_Radio_Handheld_01`, `SM_Cassette_01` | `FBFItemData::InspectMesh` | Placeholder scaled cubes |

For the full game: an animated analog radio (`SK_` with knob, needle and dial emissive), static
layers (3+), interference sweeps, tuning clicks, 10+ voice recordings, 5+ unknown transmissions,
number stations, item icons (`T_Icon_*`, 256 × 256) for the final UMG inventory, keys (3+),
access cards (3), cassette tapes (6+), fuses and documents.

## Prompt 3 — THE LISTENER

- `SK_Listener` with skeleton, LODs and physics asset; `ABP_Listener`; animations: idle,
  walk, stalk, run, search, investigate, look-around, appear/vanish, grab/catch.
- Audio: distant calls, breathing, footsteps (distinct from the player's), chase stinger,
  proximity interference layer.
- VFX: `NS_Listener_Shadow`, `NS_Listener_Manifest`, light-flicker interaction.
- AI assets: `BT_Listener`, `BB_Listener`, EQS queries, `L_Test_AI` test map.

## Prompt 4 — world

Per location (`Environment/<Location>/`): modular kit, props, decals, materials, lighting
setups, ambience beds and spot sounds.

| Location | Key needs |
|---|---|
| Transmission station | Concrete/metal modular kit, radio room equipment, generator, antenna mast, staff quarters dressing |
| Underground laboratory | Lab modular kit, elevator, access-card readers, emergency lighting |
| Forest | Trees and foliage with Nanite or LODs, terrain materials, relay antennas, rain/fog VFX, wind ambience |
| Project Zero complex | Unique architecture, the transmitter, final-sequence set pieces |

Also: weather VFX (`NS_Rain`, fog volumes), power-failure lighting presets, HLOD setup.

## Prompt 5 — campaign and UI

- Widgets: `WBP_MainMenu`, `WBP_Pause`, `WBP_Settings`, `WBP_Inventory`, `WBP_Objectives`,
  `WBP_Radio`, `WBP_Credits`, `WBP_Subtitles`, `WBP_LoadSave`, prompt glyphs per device.
- Fonts (licensed for games), UI sounds, menu music.
- Documents (text + textures), dialogue and recordings (scripts, VO), ending sequences.
- Localisation string tables.

## Technical budgets

Draft targets for PC 1080p/60 on mid-range hardware; validated in Prompt 6.

| Category | Budget |
|---|---|
| Hero props | ≤ 20k triangles (or Nanite), 2k textures max |
| Small props | ≤ 3k triangles, 512–1k textures |
| THE LISTENER | ≤ 60k triangles LOD0, 4 LODs, 2 × 4k texture sets max |
| Texture format | BC7 for colour, BC5 normals, packed ORM |
| Audio | 48 kHz source WAV; loops seamless; voice −16 LUFS integrated |
| Streaming | Each location ≤ 1.5 GB resident on PC |

## Sourcing and licensing

Every external asset needs a recorded source, licence and author in
`Documentation/ASSET_LICENSES.md` (created with the first imported asset). No asset from another
game, and no asset whose licence forbids commercial use or redistribution on console
platforms.
