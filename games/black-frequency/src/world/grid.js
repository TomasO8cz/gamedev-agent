// Grid model of a zone. Pure logic: collision, line of sight and pathing all read this,
// the renderer only draws it. CELL metres per cell.
export const CELL = 2;

// Map legend (see Documentation/PROJECT_ARCHITECTURE.md):
//  '#' concrete wall  'B' exterior wall  'F' boundary rock/fence  'T' tree
//  '.' indoor floor (ceiling)  ',' outdoor ground  ':' outdoor path  'D' door  'G' gate (door, outdoor)
//  ' ' void
const SOLID = new Set(['#', 'B', 'F', 'T', ' ']);
const OUTDOOR = new Set([',', ':', 'T', 'F', 'G']);

export class Grid {
  constructor(rows) {
    this.rows = rows;
    this.h = rows.length;
    this.w = rows[0].length;
    this.cells = rows.map((r) => r.split(''));
    this.blockers = new Map(); // "x,z" -> () => bool  (doors, props)
    this.soundBlockers = new Map();
  }
  key(x, z) { return x + ',' + z; }
  inside(x, z) { return x >= 0 && z >= 0 && x < this.w && z < this.h; }
  ch(x, z) { return this.inside(x, z) ? this.cells[z][x] : ' '; }
  isWallChar(c) { return SOLID.has(c); }
  isOutdoor(x, z) { return OUTDOOR.has(this.ch(x, z)); }
  setBlocker(x, z, fn) { this.blockers.set(this.key(x, z), fn); }
  removeBlocker(x, z) { this.blockers.delete(this.key(x, z)); }
  // Static or dynamic (closed door / prop) obstruction for movement.
  blocked(x, z) {
    if (SOLID.has(this.ch(x, z))) return true;
    const b = this.blockers.get(this.key(x, z));
    return b ? b() : false;
  }
  // Sight is blocked by walls, trees and closed doors (props are low and do not block sight).
  blocksSight(x, z) {
    if (SOLID.has(this.ch(x, z))) return true;
    const b = this.soundBlockers.get(this.key(x, z));
    return b ? b() : false;
  }
  setSightBlocker(x, z, fn) { this.soundBlockers.set(this.key(x, z), fn); }
  static toCell(v) { return Math.floor(v / CELL); }
  static center(c) { return c * CELL + CELL / 2; }

  // Circle vs grid collision. Moves (x,z) by (dx,dz) with axis separation and returns new pos.
  move(x, z, dx, dz, r) {
    let nx = x + dx;
    if (this.circleHits(nx, z, r)) nx = x;
    let nz = z + dz;
    if (this.circleHits(nx, nz, r)) nz = z;
    return [nx, nz];
  }
  circleHits(x, z, r) {
    const minX = Grid.toCell(x - r), maxX = Grid.toCell(x + r);
    const minZ = Grid.toCell(z - r), maxZ = Grid.toCell(z + r);
    for (let cz = minZ; cz <= maxZ; cz++) {
      for (let cx = minX; cx <= maxX; cx++) {
        if (!this.blocked(cx, cz)) continue;
        const px = Math.max(cx * CELL, Math.min(x, cx * CELL + CELL));
        const pz = Math.max(cz * CELL, Math.min(z, cz * CELL + CELL));
        if ((px - x) * (px - x) + (pz - z) * (pz - z) < r * r) return true;
      }
    }
    return false;
  }

  // Grid DDA line of sight in world units. Returns true when nothing blocks the segment.
  lineOfSight(ax, az, bx, bz) {
    let cx = Grid.toCell(ax), cz = Grid.toCell(az);
    const tx = Grid.toCell(bx), tz = Grid.toCell(bz);
    const dx = bx - ax, dz = bz - az;
    const stepX = dx > 0 ? 1 : -1, stepZ = dz > 0 ? 1 : -1;
    const tDeltaX = dx !== 0 ? Math.abs(CELL / dx) : Infinity;
    const tDeltaZ = dz !== 0 ? Math.abs(CELL / dz) : Infinity;
    let tMaxX = dx !== 0 ? ((stepX > 0 ? (cx + 1) * CELL - ax : ax - cx * CELL) / Math.abs(dx)) : Infinity;
    let tMaxZ = dz !== 0 ? ((stepZ > 0 ? (cz + 1) * CELL - az : az - cz * CELL) / Math.abs(dz)) : Infinity;
    let guard = 0;
    while ((cx !== tx || cz !== tz) && guard++ < 512) {
      if (tMaxX < tMaxZ) { tMaxX += tDeltaX; cx += stepX; } else { tMaxZ += tDeltaZ; cz += stepZ; }
      if (cx === tx && cz === tz) break;
      if (this.blocksSight(cx, cz)) return false;
    }
    return true;
  }

  // Flood fill from a cell over walkable cells; `canPass(x,z)` overrides blocking (keys held).
  reachable(sx, sz, canPass = (x, z) => !this.blocked(x, z)) {
    const seen = new Set([this.key(sx, sz)]);
    const q = [[sx, sz]];
    while (q.length) {
      const [x, z] = q.shift();
      for (const [ox, oz] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) {
        const nx = x + ox, nz = z + oz, k = this.key(nx, nz);
        if (!this.inside(nx, nz) || seen.has(k) || !canPass(nx, nz)) continue;
        seen.add(k);
        q.push([nx, nz]);
      }
    }
    return seen;
  }
}
