# BLACK FREQUENCY — Known Limitations

Honest list of what is missing, unverified or provisional. Update it whenever an item is fixed
or a new one is found.

## Environment

| # | Limitation | Impact | Resolution |
|---|---|---|---|
| E1 | **Unreal Engine is not installed** where Prompts 0–2 were written (Linux cloud container, no MSVC). | No Unreal C++ has been compiled; UHT has not processed any header; nothing has run in the editor. Compile errors are possible. | Build on Windows with UE 5.8 (DEVELOPMENT_PLAN.md → Gate 1). |
| E2 | **No assets exist.** No `.uasset`/`.umap` files were created (they are binary and can only be authored in the editor). | Placeholder engine cubes, no sounds, no maps, no input assets. | Prompt 1 runs in an empty level via the auto-built test station; see ASSET_REQUIREMENTS.md. |
| E3 | `EngineAssociation` is `5.8` (the version this repository's docs track). | Opening with another version prompts for conversion. | Edit the field or use *Switch Unreal Engine version*. Code avoids 5.8-only APIs where known; `UCharacterMovementComponent::SetCrouchedHalfHeight` needs 5.1+, and `EAutomationTestFlags` is handled for pre- and post-5.5. |
| E4 | No console SDKs, dev kits or platform plugins. | **No console compatibility is claimed.** | Requires authorized PS5/Xbox developer access (Prompt 6 documents the requirements). |

## Prompt 1 prototype — unverified until Gate 1

| # | Limitation | Notes |
|---|---|---|
| P1 | Mouse look scale is untuned. | Uses the UE first-person template convention (raw mouse delta into `AddControllerYaw/PitchInput` with the engine's legacy input scale). `ABFPlayerCharacter::MouseLookScale` exists to tune it in PIE. |
| P1b | Gamepad look rate (`GamepadLookRate = 60`) is untuned. | Also multiplied by the legacy yaw/pitch input scale. Tune together with P1. |
| P2 | Door swing does not sweep. | The leaf rotates kinematically; it can pass through a player standing in its arc. Acceptable for the prototype; Prompt 4 doors should block or push. |
| P3 | Input device detection is a heuristic. | Glyphs switch when a look action of that device fires; pressing only buttons does not switch. CommonUI replaces it in Prompt 5. |
| P4 | Canvas HUD and menu are prototypes. | Engine default fonts, no localisation review, no animations. Replaced by UMG/CommonUI in Prompt 5; the `FBFPauseMenu` model carries over. |
| P5 | Esc ends PIE in the editor. | Engine default. Use P or the gamepad Start button in PIE; Esc works in standalone/packaged builds. |
| P6 | Key remapping is not available. | Bindings are built in code. Authoring `DA_InputConfig` with Player Mappable Key Settings enables remapping. |
| P7 | Head bob has no roll. | The camera uses pawn control rotation, which overrides relative rotation. Vertical and lateral offsets only. |
| P8 | ~~Inventory is minimal.~~ | Fixed in Prompt 2 (UI, use, inspection, saving). |
| P9 | ~~Radio is a placeholder.~~ | Replaced by the Prompt 2 radio. |
| P10 | Footstep surfaces are not distinguished. | One sound per gait. Physical-material-based surfaces arrive with the Audio work. |
| P11 | Highlight on focus needs a post-process. | Focused objects write custom depth stencil 1, but no outline material exists yet, so nothing is visible. The prompt text is the feedback for now. |
| P12 | "Quit to Desktop" is shown on all platforms. | Console certification forbids it; hide it per platform when consoles are in scope. |
| P13 | The test station is runtime-built graybox. | `ABFTestStationBuilder` exists only until the real `L_TransmissionStation` level is authored (Prompt 4); delete it then. |

## Prompt 2 prototype — unverified until Gates 1 and 2

| # | Limitation | Notes |
|---|---|---|
| R0 | **Gate 1 was skipped at the user's request.** | Prompt 2 was built on top of Prompt 1 code that has never compiled or run. Errors in Prompt 1 may surface as Prompt 2 problems. Run both gates on the first Windows build before Prompt 3. |
| R1 | Engine APIs used for the first time are unverified. | Most at risk: `UInputTriggerPulse` setup, `UInputMappingContext::GetMappings()` (used to copy menu bindings into `IMC_Inventory`), `UDataTable::ForeachRow`, `ULocalLightComponent::SetIntensityUnits` on the flashlight, `UGameInstance` created with `NewObject` in automation tests. |
| R2 | Signals, items and tuning values are in code. | `World/BFPrototypeContent` defines the 5 signals and 6 items; `DT_RadioSignals` support exists but no table has been authored. Items move to `DT_Items` in Prompt 5. Strengths, ranges, flashlight lumens and drain times are first guesses. |
| R3 | No radio audio. | Every sound slot is empty, so the radio is silent; the HUD panel (bars, garbled subtitles) carries the feedback. Audio loads use `LoadSynchronous` (fine for a few clips; switch to async streaming with the real assets). |
| R4 | Save covers a subset of the world. | Saved: story flags, taken pickups, radio discoveries, inventory, flashlight, health, handheld radio state, player position. Not saved: door open/closed state, light switches, station radio dial/power, active tape. The closet door's lock *is* restored (derived from the puzzle flag). |
| R5 | Inventory items are saved with their full definitions. | Changing an item's text or stats does not update existing saves until items are referenced by ID from a data table (Prompt 5). |
| R6 | One save slot, synchronous. | `Slot_0` from the pause menu only; `SaveGameToSlot` blocks briefly. Slots, checkpoints, autosave and async writes are Prompt 5. |
| R7 | In-place load is a fallback. | An unsaved (transient) level cannot be reopened, so it is restored in place: doors and other unsaved actors keep their current state. Save the level (DEVELOPMENT_PLAN.md) for a clean reload. |
| R8 | Triangulation is simplified. | Bearings are 2D, only the newest two count, and accuracy depends on how well the player points the handheld. The estimate is drawn with debug shapes, not on an in-game map. |
| R9 | No death. | Health cannot drop below 1 until checkpoints exist (Prompt 4/5); there are no damage sources before THE LISTENER. |
| R10 | Inventory screen is canvas-drawn and text only. | No icons, no item rotation preview inside the screen (inspection leaves the screen instead). Replaced by UMG/CommonUI in Prompt 5. |
| R11 | The world keeps running in the inventory. | Deliberate (tension), but THE LISTENER does not exist yet, so the risk is untested. Revisit after Prompt 3. |
| R12 | Hidden pickups stay in memory. | Taken pickups with a `PickupSaveId` are hidden and disabled instead of destroyed so loads can restore them. Negligible now; revisit if levels hold hundreds. |
| R13 | Development cheats are console commands. | `BFDamage`, `BFSetFlag`, `BFBattery` are `Exec` functions on the controller; the console is not available in Shipping builds. |

## Not started (by design)

Prompts 3–6 have not been started. Folders for these systems contain only a `README.md`
describing their contract.
