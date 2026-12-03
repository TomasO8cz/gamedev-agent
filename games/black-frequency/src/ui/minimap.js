// Minimap: north-up, centred on the player, reveals the zone as it is explored.
// Pure canvas 2D. The Listener is never drawn (the map must not remove the fear).
import { Grid } from '../world/grid.js';

const REVEAL = 4; // cells around the player that get revealed (only cells in line of sight)
const COL = {
  indoor: '#4b5564', outdoor: '#34453a', path: '#5d5a44', wall: '#a9b2bf', tree: '#1f3324',
  doorOpen: '#6fffb0', doorClosed: '#d9a040', doorLocked: '#c8352a',
  pickup: '#ffe27a', exit: '#7ab8ff', interest: '#c9a0ff', player: '#ffffff',
};
const INTEREST = new Set(['console', 'generator', 'breaker', 'keypad', 'recorder', 'tower', 'final', 'document', 'locker']);

export class Minimap {
  constructor(canvas, onToggle) {
    this.canvas = canvas; this.ctx = canvas.getContext('2d');
    this.big = false; this.t = 0;
    canvas.addEventListener('pointerdown', (e) => { e.stopPropagation(); this.big = !this.big; canvas.classList.toggle('big', this.big); onToggle?.(this.big); });
  }
  setZone(grid, objects, explored, isVisible) {
    this.grid = grid; this.objects = objects; this.isVisible = isVisible || (() => true);
    const n = grid.w * grid.h;
    this.seen = new Uint8Array(n);
    if (typeof explored === 'string' && explored.length === n) for (let i = 0; i < n; i++) this.seen[i] = explored.charCodeAt(i) === 49 ? 1 : 0;
  }
  exploredString() { return this.seen ? Array.from(this.seen, (v) => (v ? '1' : '0')).join('') : ''; }
  reveal(px, pz) {
    const g = this.grid, cx = Grid.toCell(px), cz = Grid.toCell(pz);
    for (let z = cz - REVEAL; z <= cz + REVEAL; z++) for (let x = cx - REVEAL; x <= cx + REVEAL; x++) {
      if (!g.inside(x, z) || (x - cx) ** 2 + (z - cz) ** 2 > REVEAL * REVEAL + 1) continue;
      const i = z * g.w + x;
      if (this.seen[i]) continue;
      // Walls are revealed when a neighbour is visible; floors need line of sight.
      if (g.isWallChar(g.ch(x, z)) || g.lineOfSight(px, pz, Grid.center(x), Grid.center(z))) this.seen[i] = 1;
    }
  }
  update(dt, player, world, doorState) {
    if (!this.grid || this.canvas.hidden) return;
    this.t -= dt;
    if (this.t > 0) return;
    this.t = 0.1; // 10 Hz is plenty for a map
    this.reveal(player.x, player.z);
    this.draw(player, world, doorState);
  }
  draw(player, world, doorState) {
    const c = this.canvas, ctx = this.ctx, g = this.grid;
    const dpr = Math.min(window.devicePixelRatio || 1, 2);
    const W = c.clientWidth, H = c.clientHeight;
    if (!W || !H) return;
    if (c.width !== Math.round(W * dpr) || c.height !== Math.round(H * dpr)) { c.width = Math.round(W * dpr); c.height = Math.round(H * dpr); }
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    ctx.clearRect(0, 0, W, H);
    ctx.fillStyle = this.big ? 'rgba(4,6,8,0.94)' : 'rgba(4,6,8,0.78)'; ctx.fillRect(0, 0, W, H);
    // Small map: 22 cells across around the player. Big map: the whole zone fitted.
    const s = this.big ? Math.min(W / g.w, H / g.h) : W / 22;
    const pcx = player.x / 2, pcz = player.z / 2; // player in cell units
    const ox = this.big ? (W - g.w * s) / 2 : W / 2 - pcx * s;
    const oz = this.big ? (H - g.h * s) / 2 : H / 2 - pcz * s;
    const x0 = Math.max(0, Math.floor(-ox / s)), x1 = Math.min(g.w, Math.ceil((W - ox) / s));
    const z0 = Math.max(0, Math.floor(-oz / s)), z1 = Math.min(g.h, Math.ceil((H - oz) / s));
    const sz = Math.ceil(s);
    for (let z = z0; z < z1; z++) for (let x = x0; x < x1; x++) {
      if (!this.seen[z * g.w + x]) continue;
      const ch = g.ch(x, z);
      let col = null;
      if (ch === '.' || ch === 'D') col = COL.indoor;
      else if (ch === ',' || ch === 'G') col = COL.outdoor;
      else if (ch === ':') col = COL.path;
      else if (ch === 'T') col = COL.tree;
      else if (ch === '#' || ch === 'B' || ch === 'F') col = COL.wall;
      if (!col) continue;
      ctx.fillStyle = col;
      ctx.fillRect(Math.floor(ox + x * s), Math.floor(oz + z * s), sz, sz);
    }
    const dot = (x, z, col, r) => {
      if (!this.seen[z * g.w + x]) return;
      ctx.fillStyle = col; ctx.beginPath();
      ctx.arc(ox + (x + 0.5) * s, oz + (z + 0.5) * s, r, 0, Math.PI * 2); ctx.fill();
    };
    const r = Math.max(2, s * 0.32);
    for (const o of this.objects) {
      if (o.type === 'door') {
        const st = doorState(o.id);
        const col = !st ? COL.doorClosed : st.open ? COL.doorOpen : st.sealed || st.bolted ? COL.doorLocked : COL.doorClosed;
        if (this.seen[o.z * g.w + o.x]) { ctx.fillStyle = col; ctx.fillRect(ox + (o.x + 0.2) * s, oz + (o.z + 0.2) * s, s * 0.6, s * 0.6); }
      } else if (o.type === 'transition') dot(o.x, o.z, COL.exit, r * 1.2);
      else if (o.type === 'pickup' && this.isVisible(o)) dot(o.x, o.z, COL.pickup, r);
      else if (INTEREST.has(o.type) && this.isVisible(o)) dot(o.x, o.z, COL.interest, r * 0.8);
    }
    // Player arrow (forward = -sin(yaw), -cos(yaw); map z grows downwards).
    const px = ox + pcx * s, pz = oz + pcz * s;
    const fx = -Math.sin(player.yaw), fz = -Math.cos(player.yaw);
    const L = Math.max(7, s * 0.9);
    ctx.fillStyle = COL.player; ctx.strokeStyle = '#000'; ctx.lineWidth = 1.5;
    ctx.beginPath();
    ctx.moveTo(px + fx * L, pz + fz * L);
    ctx.lineTo(px - fx * L * 0.6 + fz * L * 0.55, pz - fz * L * 0.6 - fx * L * 0.55);
    ctx.lineTo(px - fx * L * 0.3, pz - fz * L * 0.3);
    ctx.lineTo(px - fx * L * 0.6 - fz * L * 0.55, pz - fz * L * 0.6 + fx * L * 0.55);
    ctx.closePath(); ctx.stroke(); ctx.fill();
    // North marker
    ctx.fillStyle = 'rgba(217,214,204,0.7)'; ctx.font = '10px "Courier New", monospace'; ctx.textAlign = 'center';
    ctx.fillText('N', W / 2, 11);
    if (this.big) { ctx.textAlign = 'left'; ctx.fillText('Tap to close', 8, H - 8); }
  }
}
