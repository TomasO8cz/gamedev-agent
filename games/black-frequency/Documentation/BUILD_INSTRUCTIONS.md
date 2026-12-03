# Build Instructions

## Requirements

Node.js 18+ and npm. (Playwright + Chromium only for the smoke/campaign tests.)

```bash
cd games/black-frequency
npm install
npm run build        # -> dist/black-frequency.html (single file) and dist/pwa/
npm test             # unit tests
npm run smoke        # browser smoke test (needs Playwright + Chromium)
npm run campaign     # full scripted playthrough, all 4 endings
```

## Play on a phone

1. **Easiest:** open the published link in Chrome (Android) or Safari (iOS). Rotate to landscape.
   Tap *New Game*. Headphones recommended.
2. **Offline file:** copy `dist/black-frequency.html` to the phone and open it in the browser
   (Android: Files → open with Chrome). Saves stay in that browser.
3. **Installable app (PWA):** host `dist/pwa/` on any HTTPS static host (GitHub Pages, Netlify,
   itch.io). Open it, then *Add to Home screen*. It runs full-screen and offline.

### GitHub Pages

Copy the contents of `dist/pwa/` to a `docs/` folder or a `gh-pages` branch, enable Pages in the
repository settings, and open `https://<user>.github.io/<repo>/`.

## Store builds (Android / iOS) with Capacitor

Requires a machine with Android Studio (Android) or macOS + Xcode (iOS).

```bash
npm install @capacitor/core @capacitor/cli @capacitor/android @capacitor/ios
npx cap init "Black Frequency" com.yourstudio.blackfrequency --web-dir dist/pwa
npx cap add android && npx cap add ios
npm run build && npx cap sync
npx cap open android   # build a signed AAB in Android Studio
npx cap open ios       # archive in Xcode
```

Lock orientation to landscape in the native projects, and set the app icon from 512 px PNGs.
