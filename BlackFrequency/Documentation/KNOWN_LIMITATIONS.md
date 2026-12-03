# BLACK FREQUENCY — Known Limitations

Honest list of what is missing, unverified or provisional. Update it whenever an item is fixed
or a new one is found.

## Environment

| # | Limitation | Impact | Resolution |
|---|---|---|---|
| E1 | **Unreal Engine is not installed** where Prompts 0–1 were written (Linux cloud container, no MSVC). | No Unreal C++ has been compiled; UHT has not processed any header; nothing has run in the editor. Compile errors are possible. | Build on Windows with UE 5.8 (DEVELOPMENT_PLAN.md → Gate 1). |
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
| P8 | Inventory is minimal. | Add/remove/has/stack/capacity only. No UI, use, inspection from inventory or saving (Prompt 2). |
| P9 | Radio is a placeholder. | On/off and an optional static loop only. |
| P10 | Footstep surfaces are not distinguished. | One sound per gait. Physical-material-based surfaces arrive with the Audio work. |
| P11 | Highlight on focus needs a post-process. | Focused objects write custom depth stencil 1, but no outline material exists yet, so nothing is visible. The prompt text is the feedback for now. |
| P12 | "Quit to Desktop" is shown on all platforms. | Console certification forbids it; hide it per platform when consoles are in scope. |
| P13 | The test station is runtime-built graybox. | `ABFTestStationBuilder` exists only until the real `L_TransmissionStation` level is authored (Prompt 4); delete it then. |

## Not started (by design)

Prompts 2–6 have not been started. The brief requires the Prompt 1 prototype to be tested
before the next major system begins, and that test needs Unreal on Windows (E1). Folders for
these systems contain only a `README.md` describing their contract.
