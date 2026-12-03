// Player settings with defaults, quality presets and persistence.
export const QUALITY = {
  low:    { pixelRatio: 0.6, lights: 3, rain: 300, drawDistance: 32, trees: 0.7 },
  medium: { pixelRatio: 0.85, lights: 4, rain: 700, drawDistance: 40, trees: 1 },
  high:   { pixelRatio: 1.0, lights: 6, rain: 1200, drawDistance: 46, trees: 1 },
  ultra:  { pixelRatio: 1.5, lights: 8, rain: 2000, drawDistance: 54, trees: 1 },
};

export const DEFAULT_SETTINGS = {
  quality: 'medium',
  resolutionScale: 1.0,
  fpsLimit: 60,          // 30 | 60 | 0 (unlimited, follows display refresh)
  fov: 72,
  touchSensitivity: 1.0,
  mouseSensitivity: 1.0,
  gamepadSensitivity: 1.0,
  invertY: false,
  headBob: 0.6,
  brightness: 1.0,
  subtitles: true,
  subtitleSize: 'medium',
  voices: true,          // speech synthesis for radio voices, if the device has it
  master: 0.9, sfx: 0.9, ambience: 0.8, voice: 1.0,
  motionBlur: false,
  filmGrain: true,
  vibration: true,
  difficulty: 'normal',
  aiDebug: false,
  showFps: false,
  minimap: true,
  leftHanded: false,
};

const KEY = 'blackfrequency.settings';

export function loadSettings(storage) {
  try {
    const raw = storage.getItem(KEY);
    const d = raw ? JSON.parse(raw) : {};
    const s = { ...DEFAULT_SETTINGS };
    for (const k of Object.keys(DEFAULT_SETTINGS)) if (d[k] !== undefined && typeof d[k] === typeof DEFAULT_SETTINGS[k]) s[k] = d[k];
    if (!QUALITY[s.quality]) s.quality = DEFAULT_SETTINGS.quality;
    return s;
  } catch { return { ...DEFAULT_SETTINGS }; }
}
export function saveSettings(storage, s) {
  try { storage.setItem(KEY, JSON.stringify(s)); return true; } catch { return false; }
}
