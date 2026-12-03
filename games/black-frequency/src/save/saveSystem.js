// Versioned, crash-tolerant save system (save-systems skill): JSON, integer version, backup copy,
// migrations, refuse newer saves. Storage is injected (localStorage in the browser, a Map in tests).
export const SAVE_VERSION = 2;
export const SLOTS = ['auto', 'slot1', 'slot2', 'slot3'];
const PREFIX = 'blackfrequency.save.';

export const MIGRATIONS = {
  // v1 stored `battery` at the top level; v2 nests flashlight state.
  1: (d) => { d.flashlight = { on: true, level: 2, battery: d.battery ?? 100 }; delete d.battery; return d; },
};

export class SaveSystem {
  constructor(storage) { this.storage = storage; }
  key(slot) { return PREFIX + slot; }

  write(slot, data) {
    const payload = JSON.stringify({ ...data, version: SAVE_VERSION, savedAt: data.savedAt || Date.now() });
    try {
      const prev = this.storage.getItem(this.key(slot));
      // Write new data to a temp key first, then keep the previous good save as .bak.
      this.storage.setItem(this.key(slot) + '.tmp', payload);
      if (prev) this.storage.setItem(this.key(slot) + '.bak', prev);
      this.storage.setItem(this.key(slot), payload);
      this.storage.removeItem(this.key(slot) + '.tmp');
      return { ok: true };
    } catch (e) {
      return { ok: false, error: String(e && e.message || e) };
    }
  }

  parse(raw) {
    if (!raw) return null;
    let d;
    try { d = JSON.parse(raw); } catch { return null; }
    if (!d || typeof d !== 'object' || d.version === undefined) return null;
    return d;
  }

  // Returns {ok, data} | {ok:false, reason}
  read(slot) {
    const tries = [this.key(slot), this.key(slot) + '.bak'];
    for (let i = 0; i < tries.length; i++) {
      let d;
      try { d = this.parse(this.storage.getItem(tries[i])); } catch { d = null; }
      if (!d) continue;
      let v = d.version | 0;
      if (v > SAVE_VERSION) return { ok: false, reason: 'This save comes from a newer version of the game.' };
      while (v < SAVE_VERSION) {
        const m = MIGRATIONS[v];
        if (!m) return { ok: false, reason: 'Save version ' + v + ' cannot be migrated.' };
        d = m(d); v += 1; d.version = v;
      }
      if (!this.validate(d)) continue;
      return { ok: true, data: d, fromBackup: i > 0 };
    }
    return { ok: false, reason: 'empty' };
  }

  validate(d) {
    return d && d.story && typeof d.story.chapter === 'number' && d.player && Array.isArray(d.inventory);
  }

  list() {
    return SLOTS.map((slot) => {
      const r = this.read(slot);
      return r.ok ? { slot, chapter: r.data.story.chapter, zone: r.data.story.zone, savedAt: r.data.savedAt } : { slot, empty: true };
    });
  }
  latest() {
    let best = null;
    for (const s of this.list()) if (!s.empty && (!best || s.savedAt > best.savedAt)) best = s;
    return best;
  }
  remove(slot) {
    for (const k of ['', '.bak', '.tmp']) this.storage.removeItem(this.key(slot) + k);
  }
}

// In-memory storage with the localStorage API (tests, or when localStorage is blocked).
export class MemoryStorage {
  constructor() { this.m = new Map(); }
  getItem(k) { return this.m.has(k) ? this.m.get(k) : null; }
  setItem(k, v) { this.m.set(k, String(v)); }
  removeItem(k) { this.m.delete(k); }
}

export function safeLocalStorage() {
  try {
    const ls = globalThis.localStorage;
    ls.setItem('__bf_probe', '1');
    ls.removeItem('__bf_probe');
    return ls;
  } catch {
    return new MemoryStorage();
  }
}
