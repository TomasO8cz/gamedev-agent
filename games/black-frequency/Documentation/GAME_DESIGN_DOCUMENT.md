# BLACK FREQUENCY — Game Design Document

**Genre:** single-player first-person psychological horror · **Platforms:** mobile browsers
(Android / iOS) and desktop browsers; installable PWA · **Session:** 60-120 minutes per ending.

## Pitch

You are the relief operator sent to Kestrel-9, a remote transmission station whose operator,
Daniel Hale, went silent three weeks ago. Something on the radio band knows your name. Below the
station is Project Zero, a lab that found a signal at 61.8 MHz that answers back — and learns
to sound like whoever it hears.

## Pillars

1. **Listening is the core verb.** The radio finds the story, the puzzles and the danger.
2. **Sound is a weapon both ways.** The Listener hunts by sound; your noise is your risk.
3. **No cheap scares.** Every appearance has a context; the enemy is never omniscient.
4. **Choices that you earn.** Endings depend on what you found and what you chose.

## Core loop

Explore → find power / keys / clues → tune the radio → unlock the next space → survive the
Listener → choose.

## Player

| Value | Number |
|---|---|
| Walk / sprint / crouch speed | 2.6 / 4.8 / 1.35 m/s |
| Stamina | 100, sprint drains 20/s, regen 14/s after 0.8 s; exhausted until 30 |
| Held breath | 7 s; running out causes a gasp (noise radius 7 m) |
| Health | 100; Listener hit 40/55/70 (easy/normal/hard) |
| Footstep noise radius | sprint 13 m, walk 6 m, slow walk 2.5 m, crouch 1.5 m (outdoor x0.8) |
| Interaction range | 2.4 m line trace, 14° aim assist for touch |

## Minimap

Top-right, north-up, centred on the player; tap to enlarge to the whole zone. Cells are revealed
only within 4 cells **and** in line of sight, and the explored state is saved per zone. Shows walls,
doors (green open, amber closed, red locked/bolted), exits (blue), items (yellow) and points of
interest (violet). The Listener is never shown. Can be turned off in Settings.

## Journal notes

The Objectives tab lists **Notes**: clues written down automatically (data in `NOTES`,
`story/campaign.js`). Reading Hale's torn page adds a hint to listen on 96.3 at the console;
recording the numbers station writes the cabinet code 3108; taking the gate key notes where the
gate is and that it opens in Chapter 3. Notes grey out once used. Trying the gate with the key
before Chapter 3 now explains why it stays shut.

## Visibility

Version 0.9.0 raised overall lighting after playtest feedback that the game was too dark: soft
ambient fill light, brighter sky light and fog, a wider and stronger flashlight, brighter lamps,
longer draw distances, and a Brightness slider up to 300 %.

## Radio

Range 60.0-110.0 MHz, 0.1 MHz steps. A signal is audible within ±0.35 MHz; holding it within
±0.15 MHz for 1.2 s records it. Console-only signals need the station antenna. The relay ping
weakens with distance from its source (triangulation). The Listener within 14 m adds
interference and drifts the tuning — a warning. A powered radio is itself a small noise source.

| Freq | Signal | Unlock | Purpose |
|---|---|---|---|
| 72.4 | Weather beacon (console) | Ch2, power | Ch2 objective; text changes in Ch5 |
| 89.5 | Hale's log (console) | Ch2 | Evidence; tells you to fear 93.7 |
| 96.3 | Numbers station (console) | Ch2 | Cabinet code 3108 |
| 105.0 | Emergency broadcast | Ch1 | Rewritten by story in Ch4 and Ch6 |
| 93.7 | Unknown voice | after Hale's tape | **Choice: answer or stay silent** |
| 101.1 | Relay ping (forest source) | Ch3 | Triangulate the tower |
| 66.0 | "I hear you now." | antenna repaired | Story beat |
| 77.7 | Your own voice (lab) | Ch5 | Opens the recording booth |
| 64.2 / 81.9 / 107.5 | Dead-air fragments (console) | Ch6, power restored | Digits of 61.8 |
| 61.8 | The Black Frequency | Ch7 | Finale |

## Inventory

8 slots, stacking per item (battery 3, painkillers 2, bottle 3). Items: battery, medical kit (+60),
painkillers (+25), empty bottle (throwable distraction, 15 m noise), generator fuse, wrench, gate
key, access card, Level 2 keycard, Hale's tape, unlabelled tape, demolition charges. Items can be
inspected in 3D, used, thrown. Flashlight: 3 brightness levels (0.175/0.3/0.55 % per second: about 9.5 / 5.5 / 3 minutes per battery), flickers
below 15 %, battery replacement, noisy hand crank (+4.5 %/s).

## The Listener

Faceless, 2.5 m, hunts by hearing first. Three phases:

1. **Presence (Ch1-2):** distant sounds, shadows at range, radio interference. No contact.
2. **Manifestation (Ch3-4):** visible appearances at peripheral spots, watches and creeps when not
   looked at, flickers lights. Vanishes when approached (< 4.5 m) or lit by the flashlight. No attacks.
3. **Hunt (Ch5-7):** patrol → investigate (noise) → chase (sight) → search (last known position)
   → patrol. Opens doors; bangs on bolted doors and breaks them after 8/6/4 s.

Detection rules (no omniscience): sight needs range (13/17/21 m scaled by player visibility and
crouching), a 100-120° cone and grid line of sight; proximity (< 1.6 m, no wall); hearing radius
reduced by a third through walls; reaction delay before awareness rises. Hidden players are only
found if the Listener **saw them enter** the locker.

Countermeasures: crouch, hide in lockers, switch lights off, flashlight off, throw bottles, hold
breath, bolt doors, move slowly (small stick deflection).

## Horror Director

Picks an event every 16-42 s (shorter in later chapters) from a weighted catalogue filtered by
chapter, zone, Listener phase and context (indoors, near a door, near lights, valid spawn spot,
not during a chase or scripted beat). Per-event cooldowns, no same category twice in a row,
repeat decay, one-shot events. Categories: audio hallucinations (whispers, knocks, footsteps
above, breath), visual anomalies (light flicker, falling bottle), power failures, radio events,
entity appearances. Scripted encounters: forest watcher, lab blackout, Listener reveal.

## World

| Zone | Contents |
|---|---|
| Kestrel-9 station | yard, 7 rooms, generator, console, archive cabinet, workshop hatch, forest gate |
| Kestrel Forest | dense pines, rain + lightning, hunter's cabin, relay tower |
| Underground lab | lift room, security, breakers, archive, dorm, recording booth, storage, elevator lobby |
| Project Zero | pillared hall, side rooms, transmitter chamber with the four ending devices |

## Campaign

1. **The Arrival** — enter, find the fuse, restore power, reach the console.
2. **The Signal** — record 3 transmissions, crack the cabinet (3108), play Hale's tape, answer (or not) 93.7.
3. **Something Outside** — open the gate, triangulate 101.1, search the cabin, repair the antenna, return.
4. **Below Zero** — open the hatch, restore lab power (3 breakers), search security.
5. **The Copy** — the Listener hunts. Find 77.7, enter the booth, **destroy or keep the tape**, take Voss's keycard, escape.
6. **Dead Air** — the station is dark and hunted. Restart the generator (loud), record three fragments, descend.
7. **Black Frequency** — reach Project Zero and decide.

## Endings

| Ending | Requirement (player actions) |
|---|---|
| Silence | Carry the demolition charges **and** destroyed the copy tape |
| Transmission | **Answered** the 93.7 voice **and** found ≥ 4 of 6 pieces of Hale's evidence |
| The Replacement | **Kept** the copy tape |
| The Loop | Always available (tune to 61.8); restarts the story with a `looped` flag |

Unavailable endings explain what is missing when chosen.
