import { weightedPick } from '../core/util.js';
import { DIRECTOR_EVENTS } from './directorEvents.js';

// Central horror event manager: weighted selection with per-event cooldowns, a global gap that
// shrinks as the campaign advances, no same category twice in a row, and decay on recent repeats.
export class HorrorDirector {
  constructor({ rand, events = DIRECTOR_EVENTS } = {}) {
    this.rand = rand || Math.random;
    this.events = events;
    this.reset();
  }
  reset() {
    this.time = 0;
    this.nextAt = 25;
    this.readyAt = {}; // id -> time
    this.history = []; // recent ids
    this.fired = new Set(); // once-events
    this.lastCategory = null;
    this.enabled = true;
  }
  gapFor(chapter) { return Math.max(16, 42 - chapter * 3.5) + this.rand() * 14; }
  quiet(seconds) { this.nextAt = Math.max(this.nextAt, this.time + seconds); }

  eligible(ctx) {
    return this.events.filter((e) => {
      if (ctx.chapter < e.chapters[0] || ctx.chapter > e.chapters[1]) return false;
      if (e.zones && !e.zones.includes(ctx.zone)) return false;
      if (e.phases && !e.phases.includes(ctx.phase)) return false;
      if ((this.readyAt[e.id] ?? 0) > this.time) return false;
      if (e.once && this.fired.has(e.id)) return false;
      if (this.history[0] === e.id) return false;
      if (e.category === this.lastCategory) return false;
      for (const n of e.needs || []) if (!ctx[n]) return false;
      return true;
    });
  }

  // Returns an event definition to run now, or null.
  update(dt, ctx) {
    this.time += dt;
    if (!this.enabled || ctx.inChase || ctx.busy) return null;
    if (this.time < this.nextAt) return null;
    const pool = this.eligible(ctx);
    this.nextAt = this.time + this.gapFor(ctx.chapter);
    if (!pool.length) return null;
    const recent = (id) => this.history.slice(0, 6).filter((h) => h === id).length;
    const ev = weightedPick(pool, (e) => e.weight / (1 + recent(e.id) * 1.5), this.rand);
    if (!ev) return null;
    this.readyAt[ev.id] = this.time + ev.cooldown;
    this.history.unshift(ev.id);
    this.history.length = Math.min(this.history.length, 12);
    this.lastCategory = ev.category;
    if (ev.once) this.fired.add(ev.id);
    return ev;
  }
  toJSON() { return { fired: [...this.fired] }; }
  load(d) { this.reset(); for (const id of d?.fired || []) this.fired.add(id); }
}
