import { CHAPTERS, RULES, ENDINGS } from './campaign.js';

// Story state: chapter, flags and objective progression. Pure; the game listens to `onChange`.
export class Story {
  constructor() { this.reset(); this.listeners = []; }
  reset() {
    this.chapter = 1;
    this.zone = 'station';
    this.flags = new Set();
    this.completed = new Set(); // objective ids
    this.ending = null;
  }
  has(f) { return this.flags.has(f); }
  onChange(fn) { this.listeners.push(fn); }
  emit(type, data) { for (const fn of this.listeners) fn(type, data); }
  get chapterDef() { return CHAPTERS[this.chapter]; }

  set(flag) {
    if (!flag || this.flags.has(flag)) return false;
    this.flags.add(flag);
    this.emit('flag', flag);
    this.evaluate();
    return true;
  }
  clear(flag) { this.flags.delete(flag); }
  setZone(z) { this.zone = z; this.evaluate(); }

  visibleObjectives() {
    const def = this.chapterDef;
    if (!def) return [];
    return def.objectives.filter((o) => !o.showWhen || this.has(o.showWhen)).map((o) => ({
      id: o.id,
      text: o.progress ? `${o.text} (${Math.min(o.progress(this), o.total)}/${o.total})` : o.text,
      done: this.completed.has(o.id),
    }));
  }

  // Applies derived-flag rules until stable, completes objectives, advances chapters.
  evaluate() {
    let changed = true, guard = 0;
    while (changed && guard++ < 20) {
      changed = false;
      for (const r of RULES) if (!this.flags.has(r.set) && r.when(this)) { this.flags.add(r.set); this.emit('flag', r.set); changed = true; }
      const def = this.chapterDef;
      if (!def) return;
      for (const o of def.objectives) {
        if (!this.completed.has(o.id) && this.flags.has(o.flag)) {
          this.completed.add(o.id);
          this.emit('objective', o);
          changed = true;
        }
      }
      if (def.objectives.every((o) => this.completed.has(o.id)) && this.chapter < 7) {
        this.chapter += 1;
        this.emit('chapter', CHAPTERS[this.chapter]);
        changed = true;
      }
    }
  }

  availableEndings(inv) {
    return Object.entries(ENDINGS).map(([id, e]) => ({ id, ok: e.requires(this, inv), deny: e.requires(this, inv) ? null : e.deny(this, inv) }));
  }

  toJSON() { return { chapter: this.chapter, zone: this.zone, flags: [...this.flags], completed: [...this.completed], ending: this.ending }; }
  load(d) {
    this.reset();
    if (!d) return;
    this.chapter = Math.min(7, Math.max(1, d.chapter | 0 || 1));
    this.zone = d.zone || 'station';
    this.flags = new Set(d.flags || []);
    this.completed = new Set(d.completed || []);
    this.ending = d.ending || null;
  }
}
