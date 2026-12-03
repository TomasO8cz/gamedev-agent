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

*Implemented* in Prompt 2 (prototype; untested in engine — see DEVELOPMENT_PLAN.md):

- **Band** 87.5–108.0 MHz in 0.05 MHz steps (mouse wheel, `[` `]` or the D-pad; held keys
  repeat). A hidden "black" band reached by modifying the radio in Chapter 4 is still planned.
- **Two receivers.** The *station set* (`ABFRadio`) is sensitive and omnidirectional and has a
  tape deck; the player stands at it and works the dial until they step away. The *handheld
  receiver* (a key item found in the closet) goes everywhere but is weaker and directional:
  it hears what it points at.
- **Reception.** Each signal has a width (half-bandwidth) and fades in through static with a
  cos² falloff. Ranged signals also fall off with distance and antenna direction. Interference
  (the generator now, THE LISTENER from Prompt 3) drowns signals and raises static.
- **Display.** Frequency readout, a band needle, five strength bars, an INTERFERENCE warning,
  the signal's name (a category label such as "Number sequence" until it is discovered) and a
  subtitle that is garbled in proportion to signal strength: weak signals are partly unreadable.
- **Discovery.** Holding a clear ("locked") signal for 1.5 s logs it. Logged voice transmissions
  and tapes can be replayed on the station's tape deck.
- **Responses.** Some signals can be answered while locked. Answering sets a story flag (endings
  read these) and is loud: from Prompt 3 it is a noise event THE LISTENER can hear.
- **Story changes transmissions.** A signal can appear, vanish, move or change its content when
  flags change (e.g. the technician's live log changes after the player answers the unknown
  carrier).
- **Frequency puzzles.** "Hold these frequencies, in order": sweeping across a wrong target is
  harmless, deliberately holding one resets the sequence.
- **Triangulation.** Take a bearing with the handheld while locked, move at least ~15° around
  the source, take a second: the two bearings are intersected and, if the estimate is within
  4 m, the source is marked as located with a distance and compass direction.

The test station demonstrates the loop: the cassette says "91.7" → the station set clears the
technician's weak log on 91.7 → it points to the number station on 94.1 → its numbers open the
closet → the handheld receiver inside lets the player triangulate the unknown carrier on 101.7
(and answer it).

## Inventory and flashlight

*Brief:* limited capacity, pickup, inspection, descriptions, usage, key items, batteries,
medical supplies, tools, quest items. Flashlight with battery consumption, recharge, battery
replacement, adjustable brightness, flicker at low battery.

*Implemented* in Prompt 2:

- **8 slots**, one item type per slot up to its stack size (batteries 4, bandages 3). Adding is
  all-or-nothing. **Key and quest items go to a separate, unlimited pouch** so a full
  inventory can never block progress.
- **Inventory screen** (Tab / I / Select): list with quantities, description, why an item can't
  be used right now; *Use* and *Inspect* (rotate the item in front of the camera). The world
  keeps running while it is open — the inventory is not a safe room.
- **Categories:** generic, key, battery, medical, tool, quest. Use effects: battery, medical,
  flashlight toggle, radio toggle, play recording.
- **Flashlight:** needs the flashlight item. A full battery lasts 5 minutes at the brightest of
  3 levels (longer when dimmer). Below 20 % it flickers more and more and the HUD warns. A
  hand-crank (hold H / LB) recharges slowly and makes noise every half second — light against
  stealth. Batteries replace the charge.
- **Health** exists so medical items work; damage arrives with THE LISTENER (Prompt 3) and
  death with checkpoints (Prompt 4/5). Until then health cannot drop below 1.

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
