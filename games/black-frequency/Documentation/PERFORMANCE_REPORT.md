# Performance Report

**Environment:** headless Chromium (Playwright), software WebGL (SwiftShader), 1280×720,
"medium" preset, Linux container. **These are not phone measurements**; SwiftShader is usually
slower than a phone GPU for fill but has no thermal throttling. Use them as relative numbers.

| Zone | Build time | Draw calls | Triangles | Textures | Programs | FPS (headless) |
|---|---|---|---|---|---|---|
| Station | 9 ms | 98 | 6 150 | 14 | 7 | 58 |
| Forest (rain) | 4 ms | 67 | 4 934 | 14 | 7 | 58 |
| Lab | 5 ms | 36 | 4 134 | 14 | 7 | 60 |
| Project Zero | 4 ms | 50 | 4 922 | 14 | 7 | 45 |

* Bundle: 751 194 bytes single HTML (200 293 bytes gzip), no external downloads.
* Only one zone is resident; geometry is disposed on transition (geometry count drops each switch).
* Walls/floors/trees are instanced; static props are merged per material.
* A fixed pool of point lights means no shader recompiles when lights change.
* No real-time shadow maps (kept off for mobile GPUs); darkness comes from fog and the light pool.
* Perception at 8 Hz, director on timers, path re-plans throttled.

## Quality presets

| Preset | Pixel ratio (× device ratio) | Point lights | Rain drops | Draw distance |
|---|---|---|---|---|
| Low | 0.6 | 3 | 300 | 26 m |
| Medium | 0.85 | 4 | 700 | 32 m |
| High | 1.0 | 6 | 1200 | 40 m |
| Ultra | 1.5 | 8 | 2000 | 48 m |

## To do on devices

| Device | Preset | Avg FPS | 1 % low | Thermal after 30 min | Notes |
|---|---|---|---|---|---|
| (low-end Android) | | | | | |
| (mid Android) | | | | | |
| (iPhone) | | | | | |
