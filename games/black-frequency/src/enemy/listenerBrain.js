import { findPath } from './pathfinding.js';
import { checkSight, checkHearing } from './perception.js';
import { Grid, CELL } from '../world/grid.js';
import { wrapAngle, clamp } from '../core/util.js';

const C = (c) => c * CELL + CELL / 2;
const TICK = 0.125; // perception at 8 Hz (game-ai skill: 5-10 Hz, never per frame)

// THE LISTENER - hybrid enemy brain. Phases:
//  1 Presence: invisible; director stages distant sounds, shadows, interference.
//  2 Manifestation: visible appearances at chosen spots, observes the player, no attacks.
//  3 Hunt: patrol -> investigate -> chase -> search -> patrol, with door handling.
export class ListenerBrain {
  constructor({ grid, diff, rand, patrol, doors, emit }) {
    this.grid = grid; this.diff = diff; this.rand = rand; this.patrol = patrol || [];
    this.doors = doors; // { at(x,z) -> door|null, open(door), breakOpen(door) }
    this.emit = emit || (() => {});
    this.phase = 1;
    this.state = 'dormant';
    this.x = 0; this.z = 0; this.yaw = 0;
    this.visible = false;
    this.awareness = 0;
    this.lastKnown = null; // {x, z, t}
    this.path = null; this.pathIdx = 0;
    this.goal = null;
    this.timer = 0; this.tickT = Math.random() * TICK;
    this.stateT = 0;
    this.searchPoints = [];
    this.hearLog = []; // debug
    this.watchedHide = null; // locker the Listener saw the player enter
    this.doorWait = 0; this.bangT = 0;
    this.seenNow = false; this.seenReason = '';
    this.reactT = 0;
    this.manifestT = 0;
    this.time = 0;
    this.speed = 0;
    this.lastPatrol = -1;
    this.repathT = 0; this.lostT = 0;
  }

  setPhase(p) {
    this.phase = p;
    if (p < 3) this.setState('dormant');
  }
  placeAt(cx, cz) { this.x = C(cx); this.z = C(cz); this.path = null; }

  setState(s) {
    if (this.state === s) return;
    const prev = this.state;
    this.state = s; this.stateT = 0;
    this.visible = !['dormant', 'retreat'].includes(s);
    this.emit('ai_state', { from: prev, to: s });
  }

  // --- Phase 2 / director staging ---------------------------------------------------------
  manifestAt(cx, cz, duration = 6, mode = 'watch') {
    this.placeAt(cx, cz);
    this.manifestMode = mode;
    this.manifestT = duration;
    this.setState('manifest');
  }
  vanish() { if (this.state === 'manifest') this.setState('dormant'); }

  startHunt(cx, cz) {
    this.placeAt(cx, cz);
    this.awareness = 0; this.lastKnown = null; this.watchedHide = null;
    this.setState('patrol');
    this.pickPatrol();
  }

  // --- Hearing -----------------------------------------------------------------------------
  hear(noise) {
    if (this.phase < 3 || ['dormant', 'retreat', 'manifest'].includes(this.state)) return false;
    const r = checkHearing(this, noise, this.grid, this.diff);
    if (!r.heard) return false;
    this.hearLog.unshift({ kind: noise.kind, x: noise.x, z: noise.z, t: this.time });
    this.hearLog.length = Math.min(this.hearLog.length, 5);
    if (this.state === 'chase') return true;
    // Quiet sounds give a less precise position.
    const err = r.loud ? 0.5 : 2.0;
    const tx = noise.x + (this.rand() - 0.5) * err * 2, tz = noise.z + (this.rand() - 0.5) * err * 2;
    this.awareness = Math.min(0.95, this.awareness + (r.loud ? 0.35 : 0.15));
    this.investigate(tx, tz);
    return true;
  }

  investigate(x, z) {
    this.goal = { x, z };
    this.setState('investigate');
    this.repath(x, z);
  }

  // --- Paths --------------------------------------------------------------------------------
  cost = (x, z) => {
    const ch = this.grid.ch(x, z);
    if (this.grid.isWallChar(ch)) return Infinity;
    const door = this.doors.at(x, z);
    if (door) return door.sealed ? Infinity : door.open ? 1 : door.locked ? 6 : 2;
    return this.grid.blocked(x, z) ? Infinity : 1;
  };
  repath(wx, wz) {
    const sx = Grid.toCell(this.x), sz = Grid.toCell(this.z);
    let gx = Grid.toCell(wx), gz = Grid.toCell(wz);
    if (this.cost(gx, gz) === Infinity) {
      // nearest passable neighbour of the goal
      let best = null;
      for (let oz = -1; oz <= 1; oz++) for (let ox = -1; ox <= 1; ox++) {
        if (this.cost(gx + ox, gz + oz) !== Infinity && !best) best = [gx + ox, gz + oz];
      }
      if (!best) { this.path = null; return false; }
      [gx, gz] = best;
    }
    this.path = findPath(this.grid, sx, sz, gx, gz, this.cost);
    this.pathIdx = 1;
    return !!this.path;
  }
  pickPatrol() {
    if (!this.patrol.length) return;
    let i = Math.floor(this.rand() * this.patrol.length);
    if (i === this.lastPatrol) i = (i + 1) % this.patrol.length;
    this.lastPatrol = i;
    const [cx, cz] = this.patrol[i];
    this.goal = { x: C(cx), z: C(cz) };
    this.repath(this.goal.x, this.goal.z);
  }
  farthestPatrolFrom(px, pz) {
    let best = this.patrol[0], bd = -1;
    for (const p of this.patrol) {
      const d = Math.hypot(C(p[0]) - px, C(p[1]) - pz);
      if (d > bd) { bd = d; best = p; }
    }
    return best;
  }

  // Follows the path; handles doors. Returns true when the goal is reached.
  follow(dt, speed) {
    this.speed = speed;
    if (!this.path || this.pathIdx >= this.path.length) return true;
    if (this.doorWait > 0) { this.doorWait -= dt; return false; }
    const [cx, cz] = this.path[this.pathIdx];
    const door = this.doors.at(cx, cz);
    if (door && !door.open) {
      const near = Math.hypot(C(cx) - this.x, C(cz) - this.z) < CELL * 1.05;
      if (near) {
        if (!door.locked) { this.doors.open(door); this.doorWait = 0.5; this.emit('ai_door', { door, kind: 'open' }); return false; }
        this.bangT += dt;
        if (Math.floor(this.bangT / 0.9) !== Math.floor((this.bangT - dt) / 0.9)) this.emit('ai_door', { door, kind: 'bang' });
        if (this.bangT >= this.diff.breakDoor) { this.doors.breakOpen(door); this.bangT = 0; this.emit('ai_door', { door, kind: 'break' }); }
        return false;
      }
    }
    const tx = C(cx), tz = C(cz);
    const dx = tx - this.x, dz = tz - this.z;
    const d = Math.hypot(dx, dz);
    const step = speed * dt;
    if (d <= Math.max(0.15, step)) {
      this.x = tx; this.z = tz; this.pathIdx++;
      return this.pathIdx >= this.path.length;
    }
    this.x += (dx / d) * step; this.z += (dz / d) * step;
    const want = Math.atan2(-dx, -dz);
    this.yaw += wrapAngle(want - this.yaw) * clamp(dt * 8, 0, 1);
    return false;
  }
  faceToward(x, z, dt, rate = 6) {
    const want = Math.atan2(-(x - this.x), -(z - this.z));
    this.yaw += wrapAngle(want - this.yaw) * clamp(dt * rate, 0, 1);
  }

  // --- Main update --------------------------------------------------------------------------
  // player: { x, z, hidden, hideSpot, enteringHide, visibility, crouched, litMe }
  update(dt, player) {
    this.time += dt;
    this.stateT += dt;
    if (this.state === 'manifest') return this.updateManifest(dt, player);
    if (this.phase < 3 || this.state === 'dormant') return;

    if (this.state === 'retreat') {
      if (this.stateT > 9) { const p = this.farthestPatrolFrom(player.x, player.z); this.placeAt(p[0], p[1]); this.setState('patrol'); this.pickPatrol(); }
      return;
    }

    // Perception tick
    this.tickT -= dt;
    if (this.tickT <= 0) {
      this.tickT = TICK;
      const s = checkSight(this, player, this.grid, this.diff);
      this.seenNow = s.seen; this.seenReason = s.reason;
      if (s.seen) {
        const closeness = 1 - clamp(s.distance / this.diff.sightRange, 0, 1);
        const gain = s.reason === 'proximity' ? 3 : this.diff.awarenessRate * (0.4 + closeness * 1.6);
        this.reactT += TICK;
        if (this.reactT >= this.diff.reaction || this.state === 'chase') this.awareness = Math.min(1.5, this.awareness + gain * TICK);
        this.lastKnown = { x: player.x, z: player.z, t: this.time };
        if (player.enteringHide) this.watchedHide = player.enteringHide;
      } else {
        this.reactT = 0;
        if (this.state !== 'chase') this.awareness = Math.max(0, this.awareness - 0.2 * TICK);
      }
    }

    const aware = this.awareness;
    switch (this.state) {
      case 'patrol': {
        if (aware >= 1) { this.setState('chase'); break; }
        if (aware >= 0.4 && this.lastKnown) { this.investigate(this.lastKnown.x, this.lastKnown.z); break; }
        if (this.follow(dt, this.diff.patrolSpeed)) {
          if (this.stateT > 1.5 || !this.path) { this.pickPatrol(); this.stateT = 0; }
        }
        break;
      }
      case 'investigate': {
        if (aware >= 1) { this.setState('chase'); break; }
        if (this.seenNow && this.lastKnown && this.stateT > 0.5) { this.goal = { ...this.lastKnown }; this.repath(this.goal.x, this.goal.z); this.stateT = 0; }
        const done = this.follow(dt, this.diff.investigateSpeed);
        if (done || !this.path) {
          this.lookT = (this.lookT || 0) + dt;
          this.yaw += dt * 1.6;
          if (this.lookT > 2.5) { this.lookT = 0; this.beginSearch(this.goal || { x: this.x, z: this.z }); }
        }
        break;
      }
      case 'chase': {
        if (this.seenNow) {
          if (!this.repathT || this.repathT <= 0) { this.repath(player.x, player.z); this.repathT = 0.3; }
        } else if (this.time - (this.lastKnown?.t ?? 0) > 0.2) {
          // Lost sight: commit to the last known position only (no live tracking).
          if (!this.lostT) { this.lostT = 0; this.repath(this.lastKnown.x, this.lastKnown.z); }
          this.lostT += dt;
        }
        if (this.seenNow) this.lostT = 0;
        this.repathT -= dt;
        const done = this.follow(dt, this.diff.chaseSpeed);
        const d = Math.hypot(player.x - this.x, player.z - this.z);
        if (this.seenNow && d < 1.25) { this.emit('ai_attack', { damage: this.diff.damage }); this.awareness = 0; this.setState('retreat'); this.lostT = 0; break; }
        if (!this.seenNow && (done || !this.path || this.lostT > this.diff.loseTime)) {
          this.lostT = 0;
          this.awareness = 0.6;
          this.beginSearch(this.lastKnown);
        }
        break;
      }
      case 'search': {
        if (aware >= 1) { this.setState('chase'); break; }
        // A locker the player was SEEN entering gets checked.
        if (this.watchedHide && player.hidden && player.hideSpot === this.watchedHide) {
          const h = this.watchedHide;
          if (!this.checkingHide) { this.checkingHide = true; this.repath(h.wx, h.wz); }
          const done = this.follow(dt, this.diff.investigateSpeed);
          if (done || Math.hypot(h.wx - this.x, h.wz - this.z) < 1.6) {
            this.checkingHide = false; this.watchedHide = null;
            this.emit('ai_pull', { damage: this.diff.damage });
            this.awareness = 0; this.setState('retreat');
          }
          break;
        }
        const done = this.follow(dt, this.diff.investigateSpeed * 0.8);
        if (done || !this.path) {
          this.yaw += dt * 2.0;
          this.pauseT = (this.pauseT || 0) + dt;
          if (this.pauseT > 1.4) {
            this.pauseT = 0;
            const next = this.searchPoints.shift();
            if (next) { this.goal = next; this.repath(next.x, next.z); }
            else { this.watchedHide = null; this.awareness = 0; this.setState('patrol'); this.pickPatrol(); }
          }
        }
        break;
      }
    }
  }

  beginSearch(center) {
    this.setState('search');
    this.checkingHide = false;
    this.searchPoints = [];
    const cx = Grid.toCell(center.x), cz = Grid.toCell(center.z);
    for (let tries = 0; tries < 40 && this.searchPoints.length < 3; tries++) {
      const x = cx + Math.floor(this.rand() * 9) - 4, z = cz + Math.floor(this.rand() * 9) - 4;
      if (this.cost(x, z) === 1 && this.grid.lineOfSight(C(cx), C(cz), C(x), C(z))) this.searchPoints.push({ x: C(x), z: C(z) });
    }
    const first = this.searchPoints.shift() || center;
    this.goal = first;
    this.repath(first.x, first.z);
  }

  updateManifest(dt, player) {
    this.manifestT -= dt;
    this.faceToward(player.x, player.z, dt, 3);
    const d = Math.hypot(player.x - this.x, player.z - this.z);
    // Vanishes when approached, when lit by the flashlight for a moment, or when time is up.
    this.litT = player.litMe ? (this.litT || 0) + dt : 0;
    if (d < 4.5 || this.litT > 0.9 || this.manifestT <= 0) {
      this.emit('ai_vanish', { reason: d < 4.5 ? 'approach' : this.litT > 0.9 ? 'light' : 'time' });
      this.setState(this.phase >= 3 ? 'patrol' : 'dormant');
      if (this.phase >= 3) { const p = this.farthestPatrolFrom(player.x, player.z); this.placeAt(p[0], p[1]); this.pickPatrol(); }
      return;
    }
    // Suspicious movement: creeps closer only while the player is not looking at it.
    if (this.manifestMode === 'creep' && !player.lookingAt) {
      const dx = player.x - this.x, dz = player.z - this.z;
      const step = Math.min(1.2 * dt, d - 5);
      if (step > 0) {
        const [nx, nz] = this.grid.move(this.x, this.z, (dx / d) * step, (dz / d) * step, 0.3);
        this.x = nx; this.z = nz;
      }
    }
  }

  debugInfo() {
    return {
      phase: this.phase, state: this.state, awareness: +this.awareness.toFixed(2),
      seen: this.seenNow ? this.seenReason : 'no (' + this.seenReason + ')',
      lastKnown: this.lastKnown ? `${this.lastKnown.x.toFixed(1)}, ${this.lastKnown.z.toFixed(1)}` : '-',
      target: this.goal ? `${this.goal.x.toFixed(1)}, ${this.goal.z.toFixed(1)}` : '-',
      heard: this.hearLog.map((h) => h.kind).join(', ') || '-',
    };
  }
}
