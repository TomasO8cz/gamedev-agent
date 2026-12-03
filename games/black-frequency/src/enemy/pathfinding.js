// A* on the zone grid, 8-way with no corner cutting (game-ai skill), octile heuristic.
// `cost(x,z)` returns Infinity for impassable cells, otherwise >= 1.
export function findPath(grid, sx, sz, gx, gz, cost = (x, z) => (grid.blocked(x, z) ? Infinity : 1), maxExpand = 4000) {
  if (!grid.inside(gx, gz) || cost(gx, gz) === Infinity) return null;
  const W = grid.w;
  const idx = (x, z) => z * W + x;
  const g = new Map(), came = new Map();
  const open = [{ x: sx, z: sz, f: 0 }];
  g.set(idx(sx, sz), 0);
  const h = (x, z) => {
    const dx = Math.abs(x - gx), dz = Math.abs(z - gz);
    return (dx + dz) + (Math.SQRT2 - 2) * Math.min(dx, dz);
  };
  const closed = new Set();
  let expanded = 0;
  while (open.length) {
    let bi = 0;
    for (let i = 1; i < open.length; i++) if (open[i].f < open[bi].f) bi = i;
    const cur = open.splice(bi, 1)[0];
    const ci = idx(cur.x, cur.z);
    if (closed.has(ci)) continue;
    closed.add(ci);
    if (cur.x === gx && cur.z === gz) {
      const path = [[gx, gz]];
      let k = ci;
      while (came.has(k)) { k = came.get(k); path.push([k % W, Math.floor(k / W)]); }
      return path.reverse();
    }
    if (++expanded > maxExpand) return null;
    for (let oz = -1; oz <= 1; oz++) for (let ox = -1; ox <= 1; ox++) {
      if (!ox && !oz) continue;
      const nx = cur.x + ox, nz = cur.z + oz;
      if (!grid.inside(nx, nz)) continue;
      const c = cost(nx, nz);
      if (c === Infinity) continue;
      if (ox && oz && (cost(cur.x + ox, cur.z) === Infinity || cost(cur.x, cur.z + oz) === Infinity)) continue;
      const ng = g.get(ci) + c * (ox && oz ? Math.SQRT2 : 1);
      const ni = idx(nx, nz);
      if (ng < (g.get(ni) ?? Infinity)) {
        g.set(ni, ng);
        came.set(ni, ci);
        open.push({ x: nx, z: nz, f: ng + h(nx, nz) });
      }
    }
  }
  return null;
}
