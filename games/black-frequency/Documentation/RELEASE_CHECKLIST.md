# Release Checklist

## Done

- [x] All gameplay systems from Prompts 1-5 implemented
- [x] 7 chapters, 4 endings, reachable in automated playthroughs
- [x] Versioned saves with backup and migrations; settings persisted
- [x] Touch, keyboard/mouse and gamepad input; menus navigable by all three
- [x] Subtitles, subtitle size, brightness, head bob toggle, motion blur toggle, difficulty
- [x] Unit, smoke and campaign tests pass (see `TESTING_PLAN.md`)
- [x] No third-party assets bundled (three.js MIT, Capacitor MIT)
- [x] Android project + debug APK; minimap; brightness pass

## Before a public release

- [ ] Playtest on real phones; fill in `PERFORMANCE_REPORT.md`
- [ ] External playtest (5+ people) for fear pacing, difficulty and clarity of objectives
- [ ] Replace placeholder art and synthesized audio (`ASSET_REQUIREMENTS.md`), log every licence
- [ ] Record voice acting
- [ ] Final name / trademark search for "Black Frequency"
- [ ] Privacy policy (the game collects no data; still required by stores)
- [ ] Age rating questionnaire (IARC) — horror themes, no gore
- [ ] Store assets: icon 512 px, feature graphic, screenshots, trailer, description
- [ ] Release keystore + signed AAB, internal testing track (Play) / TestFlight (iOS)
- [ ] Accessibility pass: colour-blind check, photosensitivity warning for lightning/flicker
- [ ] Remove or gate the `window.BF` debug API
- [ ] Crash/error reporting (opt-in) if desired
