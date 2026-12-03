import { clamp } from '../core/util.js';

// Flashlight battery model. Brightness levels 1..3 drain faster. Hand crank recharges slowly
// (and is noisy - the game posts a noise event while cranking).
export const BRIGHTNESS = [0, 0.55, 1.0, 1.6];
export const DRAIN_PER_SEC = [0, 0.175, 0.3, 0.55]; // % per second at each level (halved in 0.9.1: battery lasts twice as long)
export const CRANK_PER_SEC = 4.5;
export const LOW_BATTERY = 15;

export class Flashlight {
  constructor() { this.on = true; this.level = 2; this.battery = 100; this.flickerT = 0; }
  toggle() { if (this.battery > 0) this.on = !this.on; else this.on = false; return this.on; }
  cycleLevel() { this.level = this.level >= 3 ? 1 : this.level + 1; return this.level; }
  replaceBattery() { this.battery = 100; }
  crank(dt) { this.battery = clamp(this.battery + CRANK_PER_SEC * dt, 0, 100); }
  update(dt, drainScale = 1) {
    if (!this.on) return;
    this.battery = clamp(this.battery - DRAIN_PER_SEC[this.level] * dt * drainScale, 0, 100);
    if (this.battery <= 0) this.on = false;
  }
  // Light output 0..~1.6; flickers below LOW_BATTERY using a deterministic-ish noise from time.
  output(time) {
    if (!this.on || this.battery <= 0) return 0;
    let out = BRIGHTNESS[this.level];
    if (this.battery < LOW_BATTERY) {
      const f = Math.sin(time * 23.0) * Math.sin(time * 7.3 + 1.7) + Math.sin(time * 41.0) * 0.5;
      const weak = this.battery / LOW_BATTERY;
      if (f > 0.55 + weak * 0.5) out *= 0.08;
      out *= 0.45 + 0.55 * weak;
    }
    return out;
  }
  toJSON() { return { on: this.on, level: this.level, battery: this.battery }; }
  load(d) { if (!d) return; this.on = !!d.on; this.level = clamp(d.level | 0 || 2, 1, 3); this.battery = clamp(+d.battery || 0, 0, 100); }
}
