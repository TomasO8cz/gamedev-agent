# Known Limitations

## Platform

* **Not an Unreal Engine project.** Unreal Engine is not installed in this workspace (no editor,
  no Windows toolchain), so the prompts' UE5 C++ build could not be produced. The game is a
  three.js web game. No `.uproject`, Windows `.exe` or iOS build was made here.
* The Android APK is the web game inside a Capacitor WebView. It was built and its signature
  verified, but it has **not been run on a device or emulator** here (no KVM in the container).
  It is signed with the debug key (sideloading only, not Play Store).
* **No console support is claimed.** PS5 / Xbox Series require licensed SDKs and dev kits; none
  were used. The input, save and settings layers are written to be portable, nothing more.
* iOS builds need macOS + Xcode — see `BUILD_INSTRUCTIONS.md`.

## Content and assets

* All art is primitive geometry with procedural textures; all sound is synthesized. This is a
  vertical-slice level of presentation, not release-quality art (see `ASSET_REQUIREMENTS.md`).
* Voices use the browser's speech synthesis when enabled; quality and availability vary by
  device. Subtitles always work.
* The Listener has no skeletal animation; it moves with procedural sway.

## Technical

* Performance numbers were measured in headless Chromium with software rendering (SwiftShader),
  not on phones. Real-device numbers are unknown until tested.
* Saves live in browser storage. Clearing site data, or private/incognito mode, loses them.
  iOS may evict storage of sites not added to the home screen after a period of inactivity.
* Pointer lock is unavailable inside some embedded viewers; desktop look then uses drag.
* Gamepad support follows the browser's "standard" mapping; non-standard pads may be mis-mapped.
* Ray-traced/real-time global illumination from the prompts is not attempted; lighting uses a
  fixed pool of point lights (3-8 by quality preset) assigned to the nearest fixtures.
* `window.BF` (debug/test API) is always exposed; remove or gate it before a store release.
* The service worker (offline play) is registered only when served over HTTPS from your own host.

## Unreal port

The code is organised in the same modules the prompts specify, so a UE5 port maps directly:
`listenerBrain` → AIController + StateTree/Behavior Tree with AIPerception (sight + hearing),
`radioModel` → `URadioComponent` with `USignalDataAsset`s, `director` → `UHorrorDirectorSubsystem`,
`story/campaign` → DataTables + `UCampaignSubsystem`, `saveSystem` → `USaveGame` with version field,
zones → World Partition / level streaming. Unit tests document the expected behaviour.
