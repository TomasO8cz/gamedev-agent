# Asset Requirements

The current build contains **no external asset files**. Everything is generated in code:

| Category | Current implementation | For a commercial release |
|---|---|---|
| Environment meshes | Boxes/cylinders/cones (`world/models.js`, `worldView.js`) | Modular kit: walls with trims, doors, windows, consoles, lab set, pine set (glTF, LOD0-2) |
| Textures | 128 px canvas textures (concrete, rust panel, tiles, rock, bark, needles, metal, wood, paper) | 1K PBR sets (albedo/normal/ORM), KTX2 compressed |
| Listener | Primitive body with procedural animation | Rigged skinned mesh, idle / walk / run / listen / grab animations |
| Items | Primitive models used for pickups and inspection | 12 hero props with 2K textures for the inspect view |
| Audio | Procedural WebAudio (noise, oscillators, filters) | Recorded foley (footsteps per surface, doors, generator), ambience beds, music stingers |
| Voice | Browser speech synthesis (optional) + subtitles | Voice actors: Hale, Voss, numbers station, the Unknown, the Copy (= player VO) |
| UI | CSS + inline SVG icons, system fonts | Licensed typeface, icon set, store artwork, trailer |
| Icon / store | `public/icon.svg` | 512 px PNG icons, feature graphic, screenshots per store |

Licensing: three.js is MIT. No third-party art, audio or fonts are bundled. Any purchased or
generated asset must be logged with source and licence before release (see
`RELEASE_CHECKLIST.md`).
