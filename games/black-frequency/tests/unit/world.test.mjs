import { test } from 'node:test';
import assert from 'node:assert/strict';
import { ZONES, zoneRows } from '../../src/world/levels.js';
import { Grid, CELL } from '../../src/world/grid.js';
import { findPath } from '../../src/enemy/pathfinding.js';

const C = (c) => c * CELL + CELL / 2;

test('every zone map is rectangular and fully bordered', () => {
  for (const [id, z] of Object.entries(ZONES)) {
    const w = z.rows[0].length;
    z.rows.forEach((r, i) => assert.equal(r.length, w, `${id} row ${i} has ${r.length} chars, expected ${w}`));
    const g = new Grid(zoneRows(id));
    for (let x = 0; x < g.w; x++) { assert.ok(g.blocked(x, 0) || 'DG'.includes(g.ch(x, 0)), `${id} top border ${x}`); assert.ok(g.blocked(x, g.h - 1) || 'DG'.includes(g.ch(x, g.h - 1))); }
  }
});

test('objects, lights, spawns and patrol points sit on valid cells', () => {
  for (const [id, z] of Object.entries(ZONES)) {
    const g = new Grid(zoneRows(id));
    for (const o of z.objects) {
      if (o.type === 'trigger') continue;
      const ch = g.ch(o.x, o.z);
      if (o.type === 'door') assert.equal(ch, 'D', `${id}:${o.id} must be on a D cell`);
      else if (o.type === 'transition' && o.model === 'gate') assert.equal(ch, 'G', `${id}:${o.id}`);
      else assert.ok(!g.isWallChar(ch), `${id}:${o.id} is inside a wall (${o.x},${o.z})='${ch}'`);
      if (o.type === 'switch' || o.type === 'decal') {
        const f = o.facing ?? 0;
        const wx = o.x + Math.round(Math.sin(f)), wz = o.z + Math.round(Math.cos(f));
        assert.ok(g.isWallChar(g.ch(wx, wz)), `${id}:${o.id} needs a wall behind it at (${wx},${wz})`);
      }
    }
    for (const [sid, s] of Object.entries(z.spawns)) assert.ok(!g.isWallChar(g.ch(s.x, s.z)), `${id} spawn ${sid}`);
    for (const [x, zz] of z.patrol) assert.ok(!g.isWallChar(g.ch(x, zz)), `${id} patrol ${x},${zz}`);
    for (const l of z.lights) assert.ok(!g.isWallChar(g.ch(l.x, l.z)), `${id} light ${l.id}`);
  }
});

test('every pickup and interactable is reachable from the zone spawns (doors passable)', () => {
  for (const [id, z] of Object.entries(ZONES)) {
    const g = new Grid(zoneRows(id));
    const blocking = new Set(z.objects.filter((o) => o.blocking || ['locker', 'generator', 'tower', 'final', 'keypad', 'console', 'breaker', 'recorder'].includes(o.type) || (o.type === 'transition' && o.model !== 'hatch')).map((o) => o.x + ',' + o.z));
    const pass = (x, zz) => { const ch = g.ch(x, zz); return (ch === 'D' || !g.isWallChar(ch)) && !blocking.has(x + ',' + zz) && ch !== 'G'; };
    const s = Object.values(z.spawns)[0];
    const seen = g.reachable(s.x, s.z, pass);
    for (const o of z.objects) {
      if (o.type === 'trigger' || o.type === 'decal' || o.type === 'prop') continue;
      const near = [[0, 0], [1, 0], [-1, 0], [0, 1], [0, -1]].some(([dx, dz]) => seen.has((o.x + dx) + ',' + (o.z + dz)));
      assert.ok(near, `${id}:${o.id} at (${o.x},${o.z}) is unreachable`);
    }
  }
});

test('line of sight is blocked by walls and clear in open rooms', () => {
  const g = new Grid(ZONES.station.rows);
  assert.equal(g.lineOfSight(C(5), C(4), C(8), C(5)), true, 'inside control room');
  assert.equal(g.lineOfSight(C(5), C(4), C(5), C(11)), false, 'control room to bunks through walls');
});

test('A* finds paths through the lab and matches Dijkstra cost', () => {
  const g = new Grid(ZONES.lab.rows);
  const p = findPath(g, 3, 3, 26, 10);
  assert.ok(p && p.length > 10);
  const cost = (path) => path.slice(1).reduce((a, [x, z], i) => a + (x !== path[i][0] && z !== path[i][1] ? Math.SQRT2 : 1), 0);
  // Dijkstra via BFS-weighted (h = 0) reference: run A* with a zero-heuristic grid copy.
  const ref = findPathDijkstra(g, 3, 3, 26, 10);
  assert.ok(Math.abs(cost(p) - ref) < 1e-6, `A* ${cost(p)} vs Dijkstra ${ref}`);
  for (const [x, z] of p) assert.ok(!g.blocked(x, z));
});

function findPathDijkstra(g, sx, sz, gx, gz) {
  const dist = new Map([[sx + ',' + sz, 0]]);
  const open = [[0, sx, sz]];
  while (open.length) {
    open.sort((a, b) => a[0] - b[0]);
    const [d, x, z] = open.shift();
    if (x === gx && z === gz) return d;
    for (let oz = -1; oz <= 1; oz++) for (let ox = -1; ox <= 1; ox++) {
      if (!ox && !oz) continue;
      const nx = x + ox, nz = z + oz;
      if (g.blocked(nx, nz)) continue;
      if (ox && oz && (g.blocked(x + ox, z) || g.blocked(x, z + oz))) continue;
      const nd = d + (ox && oz ? Math.SQRT2 : 1);
      if (nd < (dist.get(nx + ',' + nz) ?? Infinity)) { dist.set(nx + ',' + nz, nd); open.push([nd, nx, nz]); }
    }
  }
  return Infinity;
}
