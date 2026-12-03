# Bug Report

Found and fixed during development (all verified by re-running the relevant test):

| # | Severity | Issue | Fix |
|---|---|---|---|
| 1 | High | Chapter-gated objects (e.g. Ch5 recording booth) did not appear if the player was already in the zone when the chapter changed | Deferred zone rebuild on chapter change |
| 2 | High | Listener path cost treated sealed (keycard) doors as passable and got stuck | Sealed doors cost Infinity; bolted doors cost 6 and are broken |
| 3 | Medium | Gamepad sprint read the wrong button | Uses LT (button 6) |
| 4 | Medium | Inventory and settings screens overflowed on 360 px-tall landscape phones | Flex centering + compact slot layout under 420 px height |
| 5 | Medium | Room lighting too dark on default brightness | Pool light intensities raised |
| 6 | Low | Director "object fall" events emitted noise and woke the Listener | Silent projectiles no longer post noise |
| 7 | Low | Hearing through one wall was too strong / too weak in tests | Wall muffling factor 0.65 |

## Open issues

* None known as blocking. Unverified areas: real-device performance, iOS Safari audio behaviour
  with the hardware mute switch, speech-synthesis voices on Android WebView.
