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

## Android APK (Capacitor) — included

The repository contains a ready Capacitor 7 Android project in `android/` and a prebuilt debug APK
at `dist/android/BlackFrequency-0.9.0.apk` (package `com.blackfrequency.game`, min Android 6.0 /
API 23, target API 35, landscape, full-screen, screen kept awake).

### Install on a phone

1. Download `BlackFrequency-0.9.0.apk` to the phone.
2. Open it; allow *Install unknown apps* for the browser / file manager when Android asks.
3. Launch *Black Frequency*. Headphones recommended.

The APK is signed with the Android **debug** key. It is fine for personal sideloading but cannot
be uploaded to Google Play.

### Rebuild

Requirements: JDK 21, Android SDK (platform 35, build-tools 35), `ANDROID_HOME` set.

```bash
npm install
export ANDROID_HOME=$HOME/android-sdk
npm run android            # web build -> cap sync -> gradlew assembleDebug
# APK: android/app/build/outputs/apk/debug/app-debug.apk
npm run android:icons      # re-render launcher icons from public/icon.svg
```

### Google Play release

1. Create an upload keystore (`keytool -genkey -v -keystore upload.jks -alias upload -keyalg RSA -keysize 2048 -validity 10000`) and **keep it private** (never commit it).
2. Add a `signingConfigs.release` block in `android/app/build.gradle` reading the passwords from
   environment variables, then run `./gradlew bundleRelease` to get an `.aab`.
3. Bump `versionCode` / `versionName` for every upload.

## iOS

Requires macOS + Xcode: `npm install @capacitor/ios@7 && npx cap add ios && npx cap open ios`.
