import { SIGNALS, BANDWIDTH, FREQ_MIN, FREQ_MAX, conditionMet } from './signals.js';
import { clamp } from '../core/util.js';
import { CELL } from '../world/grid.js';

export const LOCK_TIME = 1.2; // seconds a signal must be held before it is "discovered"

// Pure radio model: tuning, per-signal reception, discovery and interference.
export class RadioModel {
  constructor(signals = SIGNALS) {
    this.signals = signals;
    this.freq = 88.0;
    this.on = false;
    this.mode = 'portable'; // or 'console'
    this.discovered = new Set();
    this.lockT = 0;
    this.lockId = null;
    this.interference = 0; // 0..1, set by game (Listener proximity, director events)
  }
  tune(f) { this.freq = Math.round(clamp(f, FREQ_MIN, FREQ_MAX) * 10) / 10; }
  nudge(d) { this.tune(this.freq + d); }

  active(story, zone) {
    return this.signals.filter((s) => conditionMet(s.when, story, zone) && (!s.console || this.mode === 'console'));
  }
  linesFor(sig, story, zone) {
    let lines = sig.lines;
    for (const v of sig.variants || []) if (conditionMet(v.when, story, zone)) lines = v.lines;
    return lines;
  }
  // Reception of one signal at the current tuning: 0..1.
  reception(sig, zone, px, pz) {
    const d = Math.abs(this.freq - sig.freq);
    if (d > BANDWIDTH) return 0;
    let r = (1 - d / BANDWIDTH) * sig.strength;
    if (sig.source) {
      if (zone !== sig.source.zone) return r * 0.12; // faint from another zone
      const sx = sig.source.x * CELL + CELL / 2, sz = sig.source.z * CELL + CELL / 2;
      const dd = Math.hypot(px - sx, pz - sz);
      r *= clamp(1 - dd / sig.source.range, 0.05, 1);
    }
    return clamp(r * (1 - this.interference * 0.6), 0, 1);
  }
  // Best signal and overall strength; advances discovery lock. Returns {sig, strength, discovered}.
  update(dt, story, zone, px, pz) {
    if (!this.on) { this.lockT = 0; this.lockId = null; return { sig: null, strength: 0, discovered: null }; }
    let best = null, bestR = 0;
    for (const s of this.active(story, zone)) {
      const r = this.reception(s, zone, px, pz);
      if (r > bestR) { bestR = r; best = s; }
    }
    let discovered = null;
    const centred = best && Math.abs(this.freq - best.freq) <= 0.15;
    if (best && centred && bestR > 0.3) {
      if (this.lockId !== best.id) { this.lockId = best.id; this.lockT = 0; }
      this.lockT += dt;
      if (this.lockT >= LOCK_TIME && !this.discovered.has(best.id)) {
        this.discovered.add(best.id);
        discovered = best;
      }
    } else { this.lockT = 0; this.lockId = null; }
    return { sig: best, strength: bestR, discovered };
  }
  toJSON() { return { freq: this.freq, discovered: [...this.discovered] }; }
  load(d) { if (!d) return; this.tune(d.freq ?? 88); this.discovered = new Set(d.discovered || []); }
}
