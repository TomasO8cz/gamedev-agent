# BLACK FREQUENCY — Game Design Document

Version 0.1 (Prompt 0). **Status legend:** *Brief* = stated in the project brief and fixed.
*Draft* = proposed here to make the design concrete; needs confirmation by the creative lead.

## Contents

- [Overview](#overview)
- [Design pillars](#design-pillars)
- [Core loop](#core-loop)
- [Player](#player)
- [Interaction and inspection](#interaction-and-inspection)
- [The radio](#the-radio)
- [Inventory and flashlight](#inventory-and-flashlight)
- [THE LISTENER](#the-listener)
- [Horror Director](#horror-director)
- [World](#world)
- [Campaign](#campaign)
- [Endings](#endings)
- [UI and settings](#ui-and-settings)
- [Accessibility and comfort](#accessibility-and-comfort)
- [Out of scope](#out-of-scope)

## Overview

| | |
|---|---|
| Genre | First-person psychological horror (*Brief*) |
| Players | Singleplayer (*Brief*) |
| Platforms | Windows first; PS5 and Xbox Series X\|S later (*Brief*) |
| Engine | Unreal Engine 5, C++ with Blueprint integration (*Brief*) |
| Length | 5–7 hours across seven chapters (*Draft*) |
| Combat | None. The player hides, listens, misleads and escapes (*Draft*, follows from the brief's countermeasures) |

**Premise (*Draft*).** The player is a radio technician sent to a remote, half-abandoned
transmission station to find out why it keeps broadcasting on a frequency that should not
exist. Beneath the station lies the laboratory of *Project Zero*, a program that tried to
transmit a person. Something answered. It listens.

## Design pillars

1. **Sound is the threat and the tool.** The radio finds the way forward; every sound the player
   makes can be heard.
2. **Earned fear, not random scares.** Every scare has a cause in the world, the story or the
   player's actions (the Horror Director never fires context-free jumpscares — *Brief*).
3. **A fair, non-omniscient enemy.** THE LISTENER perceives through rules the player can learn
   (*Brief*).
4. **Physical, analog interaction.** Knobs, switches, tapes, doors; minimal HUD.
5. **Doubt.** The station, the transmissions and eventually the player's own identity
   ("The Copy") are unreliable.

## Core loop

Explore → listen (radio, environment) → decode a lead (frequency, document, recording) →
reach a new area while managing light, noise and battery → survive THE LISTENER's escalating
presence → story beat or choice → repeat.

## Player

Implemented in Prompt 1 (see DEVELOPMENT_PLAN.md for verification status).

| Parameter | Value | Notes |
|---|---|---|
| Walk | 250 cm/s | Deliberately slow, careful pace |
| Sprint | 430 cm/s (hold) | Forward only; loudest footsteps |
| Crouch | 140 cm/s (hold or toggle) | Quietest; lower eye height |
| Eye height | 152 cm standing, ≈97 cm crouched | Smoothly interpolated |
| Interaction reach | 220 cm | Line trace; blocked by walls |
| Footstep loudness (AI) | crouch 0.12 · walk 0.45 · sprint 1.0 | Hearing range scales with loudness |
| Head bob | 0–100 %, default 50 % | Vertical 1.4 cm, lateral 0.8 cm at walk; 0 % = none |
| Jump | None | Keeps traversal grounded and readable |

Planned additions: slow walk and hold breath (Prompt 3 countermeasures), stamina-free sprint
limited by noise rather than a meter (*Draft*).

## Interaction and inspection

- One **Interact** action for everything. A small text prompt shows the verb ("Open",
  "Turn lights off", "Examine Unlabelled Cassette").
- **Inspection** brings an object in front of the camera to rotate it. Pickups can be taken or
  put back exactly where they were; documents are look-only.
- Doors open away from the player, can be locked and unlocked with key items, and report
  locked-door attempts to the Horror Director.

## The radio

*Brief* features: frequency tuning, frequency display, signal strength indicator, static,
interference, signal categories, voice recordings, unknown transmissions, recording playback,
frequency puzzles, signal triangulation. Signals are data-driven: ID, frequency, type, audio,
strength, story conditions, discovery state, optional response. Story events can modify
transmissions.

*Draft* details for Prompt 2:

- Band 87.5–108.0 MHz FM plus a hidden "black" band reached by modifying the radio in Chapter 4.
- Tuning by continuous knob (analog stick / mouse drag); signals have a width and strength
  falloff, so the player hears them fade in through static.
- **Triangulation:** signal strength depends on the radio's position and facing; walking towards
  a source raises strength. Two bearings marked on the station map locate a source.
- THE LISTENER's presence causes interference proportional to its proximity — the radio is
  also a warning device, and turning it off makes the player quieter but blind.

## Inventory and flashlight

*Brief:* limited capacity, pickup, inspection, descriptions, usage, key items, batteries,
medical supplies, tools, quest items. Flashlight with battery consumption, recharge, battery
replacement, adjustable brightness, flicker at low battery.

*Draft:* 8 slots; batteries stack to 4; key and quest items do not take normal slots in the
final version (to avoid soft-locks); a hand-crank recharges slowly and noisily (noise vs. light
trade-off).

## THE LISTENER

*Brief.* A hybrid horror enemy with three phases:

| Phase | Behavior |
|---|---|
| 1 — The Presence | Distant sounds, shadows, radio interference, environmental disturbances, limited scripted appearances. No direct combat. |
| 2 — The Manifestation | Visible appearances, environment and light manipulation, suspicious movement, tracking and observing the player, context-dependent appearances. |
| 3 — The Hunt | Patrol, hearing-based investigation, visual detection, last known location, searching, chasing, losing the player, returning to patrol. |

Countermeasures: crouching, hiding, turning off lights, throwing objects, holding breath,
locking doors, moving slowly. Rules: no exact knowledge of the player's location, no seeing
through walls, no detecting hidden players without a gameplay reason. Configurable difficulty
and a debug view (state, detection, last known location, target, hearing events).

*Draft:* Phase by chapter — 1: Chapters 1–2, 2: Chapters 3–4, 3: Chapters 5–7, with scripted
exceptions. Being caught restarts from the last checkpoint (no health bar).

## Horror Director

*Brief:* central event manager; events depend on chapter, location, previous events, story
decisions and progression; categories: audio hallucinations, visual anomalies, power failures,
radio events, entity appearances, scripted encounters; weighted selection, cooldowns,
anti-repetition; no context-free jumpscares.

*Draft:* a global "tension" value rises with exposure and falls in safe rooms; events have a
tension window, so quiet stretches are guaranteed after intense ones.

## World

*Brief* locations, connected and streamed:

1. **Main transmission station** — hub; radio room, generator room, antenna mast, staff quarters.
2. **Underground laboratory** — beneath the station; power-dependent, elevators, access cards.
3. **Forest** — between the station and the complex; weather, fog, rain, antenna relays.
4. **Project Zero complex** — the source; final chapters.

Environment systems: doors, keys, access cards, elevators, electrical systems, generators,
environmental audio, weather (rain, fog), lighting, environmental storytelling.

## Campaign

Chapter titles are *Brief*; summaries are *Draft*.

| # | Title | Draft summary | Main location |
|---|---|---|---|
| 1 | The Arrival | Arrive at the station, restore power, find the radio room. Tutorial for movement, interaction, radio basics. | Station |
| 2 | The Signal | Tune into the impossible frequency; first recordings of the previous crew. Phase 1 presence begins. | Station |
| 3 | Something Outside | Triangulate a source in the forest; relay antennas; first manifestation. | Forest |
| 4 | Below Zero | Enter the laboratory beneath the station; learn what Project Zero transmitted. | Laboratory |
| 5 | The Copy | Evidence that someone with the player's voice has been transmitting for weeks. The Hunt begins. | Laboratory → Forest |
| 6 | Dead Air | Every frequency goes silent; navigate by sound alone to the complex. | Forest → Complex |
| 7 | Black Frequency | Reach the source and decide what to do with the signal. | Complex |

Systems: story progression, objectives, documents, audio recordings, radio discoveries, player
choices, story flags, character dialogue, environmental clues (*Brief*).

## Endings

Titles are *Brief*; the conditions are *Draft*. Each depends on meaningful player actions, not
on a single final button (*Brief*).

| Ending | Draft condition |
|---|---|
| 1. Silence | Destroy the transmitter; requires having found the generator schematics and cutting power in Chapter 6. |
| 2. Transmission | Answer the signal; requires having responded to most unknown transmissions. |
| 3. The Replacement | Fail to establish your identity: ignore the Chapter 5 evidence and let "the Copy" leave in your place. |
| 4. The Loop | Discover every recording of previous technicians; the station resets with you as the next voice on the tape. |

## UI and settings

Minimal diegetic-first HUD: a small dot crosshair (brighter when something is usable), an
interaction prompt, short messages. Full menu set in Prompt 5: main menu, continue, new game,
load, settings, credits, pause, inventory, objectives, radio interface (*Brief*).

Settings (*Brief*): resolution, fullscreen, graphics quality, VSync, FPS limit, FOV, mouse
sensitivity, gamepad sensitivity, subtitles, audio levels, motion blur, film grain. Prompt 1
already provides mouse/gamepad sensitivity, invert Y, head bob, FOV, crouch mode, display mode
and VSync.

## Accessibility and comfort

Head bob slider down to 0, FOV up to 110, motion blur off by default, hold/toggle crouch,
subtitles with speaker names and sound captions for key audio cues (Prompt 5), full gamepad
support, no information conveyed by sound alone without an optional visual cue (radio signal
meter) (*Draft*).

## Out of scope

Multiplayer, combat/weapons, procedural levels, VR.
