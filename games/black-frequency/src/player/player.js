import { clamp, damp } from '../core/util.js';
import { Grid } from '../world/grid.js';

// First-person player: movement, stamina, crouch, breath holding, head bob and noise emission.
// Pure logic over the zone Grid; the game copies the result onto the camera.
export const PLAYER = {
  walk: 2.6, sprint: 4.8, crouch: 1.35, radius: 0.3,
  eye: 1.62, eyeCrouch: 1.0,
  staminaDrain: 20, staminaRegen: 14, breathMax: 7, // seconds of held breath
  noise: { sprint: 13, walk: 6, slow: 2.5, crouch: 1.5, pant: 3.5, gasp: 7 },
};

export class Player {
  constructor() { this.reset(); }
  reset() {
    this.x = 0; this.z = 0; this.yaw = 0; this.pitch = 0;
    this.eyeH = PLAYER.eye; this.crouched = false; this.sprinting = false;
    this.stamina = 100; this.exhausted = false; this.staminaDelay = 0;
    this.breath = PLAYER.breathMax; this.holdingBreath = false;
    this.health = 100; this.speed = 0; this.moving = 0;
    this.bobPhase = 0; this.bobX = 0; this.bobY = 0; this.lastStep = 0;
    this.pantT = 0; this.hiding = null; this.dead = false;
    this.speedMul = 1;
  }
  forward() { return [-Math.sin(this.yaw), -Math.cos(this.yaw)]; }

  // emit(noise) posts {x, z, radius, kind}; returns {step: {intensity, surface}} or null
  update(dt, input, grid, settings, emit) {
    const out = { step: null };
    const look = input.takeLook();
    this.yaw -= look.dx;
    this.pitch = clamp(this.pitch - look.dy, -1.35, 1.35);
    if (this.hiding || this.dead) { this.speed = 0; this.moving = 0; this.updateBreath(dt, input, emit); return out; }

    this.crouched = input.held('crouch');
    const m = input.move();
    const mag = Math.min(1, Math.hypot(m.x, m.y));
    const wantsSprint = input.held('sprint') && m.y > 0.3 && !this.crouched && !this.exhausted;
    this.sprinting = wantsSprint && mag > 0.5;
    let target = this.crouched ? PLAYER.crouch : this.sprinting ? PLAYER.sprint : PLAYER.walk;
    target *= mag * this.speedMul;
    if (this.health < 30) target *= 0.85;
    this.speed = damp(this.speed, target, 12, dt);
    if (mag > 0.01) {
      const s = Math.sin(this.yaw), c = Math.cos(this.yaw);
      // forward is (-sin, -cos); right is (cos, -sin)
      const dx = (m.x * c - m.y * s) / (mag || 1), dz = (-m.x * s - m.y * c) / (mag || 1);
      const before = [this.x, this.z];
      [this.x, this.z] = grid.move(this.x, this.z, dx * this.speed * dt, dz * this.speed * dt, PLAYER.radius);
      this.moving = Math.hypot(this.x - before[0], this.z - before[1]) / Math.max(dt, 1e-4);
    } else this.moving = damp(this.moving, 0, 10, dt);

    // Stamina
    if (this.sprinting && this.moving > 0.5) { this.stamina -= PLAYER.staminaDrain * dt; this.staminaDelay = 0.8; }
    else if ((this.staminaDelay -= dt) <= 0) this.stamina += PLAYER.staminaRegen * dt;
    this.stamina = clamp(this.stamina, 0, 100);
    if (this.stamina <= 0) this.exhausted = true;
    if (this.exhausted && this.stamina > 30) this.exhausted = false;

    // Eye height and head bob (adjustable; zero intensity = steady camera).
    this.eyeH = damp(this.eyeH, this.crouched ? PLAYER.eyeCrouch : PLAYER.eye, 10, dt);
    const intensity = settings.headBob;
    const freq = this.sprinting ? 2.1 : this.crouched ? 1.2 : 1.7; // steps per second-ish
    if (this.moving > 0.2) {
      const prev = this.bobPhase;
      this.bobPhase += dt * freq * Math.PI * (0.6 + this.moving / PLAYER.sprint);
      const amp = (this.sprinting ? 0.065 : this.crouched ? 0.025 : 0.04) * intensity;
      this.bobY = Math.abs(Math.sin(this.bobPhase)) * amp;
      this.bobX = Math.sin(this.bobPhase) * amp * 0.5;
      if (Math.floor(prev / Math.PI) !== Math.floor(this.bobPhase / Math.PI)) {
        const outdoor = grid.isOutdoor(Grid.toCell(this.x), Grid.toCell(this.z));
        const n = PLAYER.noise;
        let radius = this.crouched ? n.crouch : this.sprinting ? n.sprint : mag < 0.55 ? n.slow : n.walk;
        if (outdoor) radius *= 0.8;
        emit({ x: this.x, z: this.z, radius, kind: this.sprinting ? 'running' : this.crouched ? 'creeping' : 'footsteps' });
        out.step = { intensity: this.sprinting ? 1 : this.crouched ? 0.15 : mag < 0.55 ? 0.3 : 0.55, surface: outdoor ? 'outdoor' : 'indoor' };
      }
    } else {
      this.bobY = damp(this.bobY, 0, 8, dt); this.bobX = damp(this.bobX, 0, 8, dt);
    }
    this.updateBreath(dt, input, emit);
    return out;
  }

  updateBreath(dt, input, emit) {
    const want = input.held('breath') && this.breath > 0;
    if (want) {
      this.holdingBreath = true;
      this.breath -= dt;
      if (this.breath <= 0) { this.breath = 0; this.holdingBreath = false; this.gasped = true; emit({ x: this.x, z: this.z, radius: PLAYER.noise.gasp, kind: 'gasp' }); this.breathLock = 1.5; }
    } else {
      this.holdingBreath = false;
      this.breathLock = Math.max(0, (this.breathLock || 0) - dt);
      this.breath = Math.min(PLAYER.breathMax, this.breath + dt * 1.2);
    }
    if (this.breathLock > 0) this.holdingBreath = false;
    // Heavy breathing after sprinting is audible unless you hold your breath.
    if (this.stamina < 40 && !this.holdingBreath) {
      this.pantT -= dt;
      if (this.pantT <= 0) { this.pantT = 1.2; emit({ x: this.x, z: this.z, radius: PLAYER.noise.pant, kind: 'panting' }); this.panted = true; }
    }
  }
  toJSON() { return { x: this.x, z: this.z, yaw: this.yaw, pitch: this.pitch, health: this.health, stamina: this.stamina }; }
  load(d) { this.reset(); Object.assign(this, { x: +d.x || 0, z: +d.z || 0, yaw: +d.yaw || 0, pitch: +d.pitch || 0, health: clamp(+d.health || 100, 1, 100) }); }
}
