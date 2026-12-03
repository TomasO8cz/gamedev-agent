import * as THREE from 'three';
import { mergeGeometries } from 'three/addons/utils/BufferGeometryUtils.js';
import { CELL, Grid } from './grid.js';
import { textTexture } from './textures.js';
import { M, box, cyl, propModel, itemModel } from './models.js';
import { makeRng } from '../core/rng.js';

export const WALL_H = 3;
const C = (c) => c * CELL + CELL / 2;

// Builds the three.js view of one zone. Static geometry is instanced or merged per material
// (draw-call budget); interactive objects stay separate so they can animate.
export function buildZoneView(zoneId, zone, rows, isVisible) {
  const root = new THREE.Group();
  root.name = 'zone:' + zoneId;
  const grid = new Grid(rows);
  const rand = makeRng(zone.seed + 101);
  const disposables = [];
  const occluders = []; // for interaction ray blocking

  // ---- Instanced walls / floors / ceilings / trees ------------------------------------------
  const lists = { '#': [], B: [], F: [], T: [], floorIn: [], floorPath: [], ceil: [] };
  grid.cells.forEach((row, z) => row.forEach((ch, x) => {
    if (ch === '#') lists['#'].push([x, z]);
    else if (ch === 'B') lists.B.push([x, z]);
    else if (ch === 'F') lists.F.push([x, z]);
    else if (ch === 'T') lists.T.push([x, z]);
    else if (ch === '.') { lists.floorIn.push([x, z]); lists.ceil.push([x, z]); }
    else if (ch === ':') lists.floorPath.push([x, z]);
    else if (ch === 'D' && !grid.isOutdoor(x, z)) {
      const outN = grid.isOutdoor(x, z - 1) || grid.isOutdoor(x, z + 1) || grid.isOutdoor(x - 1, z) || grid.isOutdoor(x + 1, z);
      lists.floorIn.push([x, z]); if (!outN || true) lists.ceil.push([x, z]);
    }
  }));
  const m4 = new THREE.Matrix4(), q = new THREE.Quaternion(), s = new THREE.Vector3(), p = new THREE.Vector3();
  const inst = (geo, material, cells, place) => {
    if (!cells.length) return null;
    const mesh = new THREE.InstancedMesh(geo, material, cells.length);
    cells.forEach((c, i) => { place(c, i); mesh.setMatrixAt(i, m4); });
    mesh.instanceMatrix.needsUpdate = true;
    mesh.computeBoundingSphere();
    disposables.push(geo);
    root.add(mesh);
    return mesh;
  };
  const wallGeo = new THREE.BoxGeometry(CELL, WALL_H, CELL);
  const simple = ([x, z]) => { m4.makeTranslation(C(x), WALL_H / 2, C(z)); };
  const w1 = inst(wallGeo, M.concrete(), lists['#'], simple);
  const w2 = inst(wallGeo.clone(), M.exterior(), lists.B, simple);
  const w3 = inst(new THREE.BoxGeometry(CELL, 1, CELL), M.rock(), lists.F, ([x, z]) => {
    const h = 3.5 + rand() * 2.5; q.setFromEuler(new THREE.Euler(0, rand() * 0.6, 0)); s.set(1.05, h, 1.05); p.set(C(x), h / 2, C(z)); m4.compose(p, q, s);
  });
  [w1, w2, w3].forEach((m) => m && occluders.push(m));

  // Trees: trunk + two needle cones per cell.
  if (lists.T.length) {
    const trunkG = new THREE.CylinderGeometry(0.16, 0.26, 1, 6);
    const coneG = new THREE.ConeGeometry(1, 1, 7);
    const tr = lists.T.map(([x, z]) => ({ x: C(x) + (rand() - 0.5) * 0.8, z: C(z) + (rand() - 0.5) * 0.8, h: 7 + rand() * 5, r: 1.0 + rand() * 0.6, rot: rand() * 6 }));
    const trunks = inst(trunkG, M.bark(), tr, (t) => { q.setFromEuler(new THREE.Euler(0, t.rot, 0)); s.set(1, t.h, 1); p.set(t.x, t.h / 2, t.z); m4.compose(p, q, s); });
    const cones1 = inst(coneG, M.needles(), tr, (t) => { q.setFromEuler(new THREE.Euler(0, t.rot, 0)); s.set(t.r * 1.3, t.h * 0.55, t.r * 1.3); p.set(t.x, t.h * 0.45, t.z); m4.compose(p, q, s); });
    inst(coneG.clone(), M.needles(), tr, (t) => { q.setFromEuler(new THREE.Euler(0, t.rot + 1, 0)); s.set(t.r, t.h * 0.45, t.r); p.set(t.x, t.h * 0.78, t.z); m4.compose(p, q, s); });
    occluders.push(trunks, cones1);
  }

  // Ground: one plane for outdoor zones, instanced tiles for indoor floors and ceilings.
  const W = grid.w * CELL, H = grid.h * CELL;
  if (grid.cells.some((r) => r.some((c) => c === ',' || c === ':'))) {
    const g = new THREE.PlaneGeometry(W, H);
    const uv = g.attributes.uv; for (let i = 0; i < uv.count; i++) uv.setXY(i, uv.getX(i) * W / 4, uv.getY(i) * H / 4);
    const ground = new THREE.Mesh(g, M.ground()); ground.rotation.x = -Math.PI / 2; ground.position.set(W / 2, 0, H / 2);
    root.add(ground); disposables.push(g);
  }
  const tileG = new THREE.PlaneGeometry(CELL, CELL); tileG.rotateX(-Math.PI / 2);
  inst(tileG, M.floor(), lists.floorIn, ([x, z]) => m4.makeTranslation(C(x), 0.01, C(z)));
  inst(tileG.clone(), M.path(), lists.floorPath, ([x, z]) => m4.makeTranslation(C(x), 0.015, C(z)));
  const ceilG = new THREE.PlaneGeometry(CELL, CELL); ceilG.rotateX(Math.PI / 2);
  inst(ceilG, M.ceiling(), lists.ceil, ([x, z]) => m4.makeTranslation(C(x), WALL_H, C(z)));

  // ---- Objects -----------------------------------------------------------------------------
  const staticGroup = new THREE.Group();
  const views = {}; // id -> { root, hit, anim }
  const fixtures = [];
  const dyn = new THREE.Group(); root.add(dyn);

  const place = (o, g, depth = 0.6, y = 0) => {
    const f = o.facing ?? 0;
    g.rotation.y = f;
    const back = o.wallMounted ? CELL / 2 - depth / 2 : 0;
    g.position.set(C(o.x) + Math.sin(f) * back, y, C(o.z) + Math.cos(f) * back);
  };
  const hitBox = (w, h, d, parent, x = 0, y = 0, z = 0) => {
    const m = new THREE.Mesh(new THREE.BoxGeometry(w, h, d), new THREE.MeshBasicMaterial({ visible: false }));
    m.position.set(x, y, z); parent.add(m); disposables.push(m.geometry); return m;
  };

  for (const o of zone.objects) {
    if (o.type === 'trigger') continue;
    if (o.type !== 'prop' && !isVisible(o)) continue;
    switch (o.type) {
      case 'prop': {
        const g = propModel(o.model);
        place(o, g);
        staticGroup.add(g);
        break;
      }
      case 'door': {
        const along = grid.isWallChar(grid.ch(o.x - 1, o.z)) && grid.isWallChar(grid.ch(o.x + 1, o.z));
        const g = new THREE.Group();
        g.position.set(C(o.x), 0, C(o.z));
        if (!along) g.rotation.y = Math.PI / 2;
        const wallMat = o.exterior || grid.ch(o.x - 1, o.z) === 'B' || grid.ch(o.x, o.z - 1) === 'B' ? M.exterior() : M.concrete();
        const frame = new THREE.Group(); frame.position.copy(g.position); frame.rotation.copy(g.rotation);
        box(0.25, WALL_H, CELL, wallMat, -0.875, WALL_H / 2, 0, frame);
        box(0.25, WALL_H, CELL, wallMat, 0.875, WALL_H / 2, 0, frame);
        box(1.5, WALL_H - 2.3, CELL, wallMat, 0, 2.3 + (WALL_H - 2.3) / 2, 0, frame);
        staticGroup.add(frame);
        const pivot = new THREE.Group(); pivot.position.set(-0.75, 0, 0); g.add(pivot);
        const panel = box(1.5, 2.3, 0.08, o.lock?.item === 'keycard_l2' || o.lock?.flag ? M.metal() : M.wood(), 0.75, 1.15, 0, pivot);
        box(0.06, 0.06, 0.18, M.metal(), 1.35, 1.05, 0, pivot);
        if (o.lock) box(0.12, 0.2, 0.04, o.lock.item ? M.redGlow() : M.amberGlow(), 1.3, 1.35, 0.06, pivot);
        disposables.push(panel.geometry);
        dyn.add(g);
        views[o.id] = { root: g, hit: panel, pivot, angle: 0, along };
        break;
      }
      case 'switch': {
        const g = new THREE.Group(); o.wallMounted = true; place(o, g, 0.1, 0);
        box(0.14, 0.22, 0.04, M.metal(), 0, 1.3, 0, g);
        const lever = box(0.04, 0.1, 0.04, M.amberGlow(), 0, 1.33, -0.04, g);
        const hit = hitBox(0.4, 0.5, 0.3, g, 0, 1.3, -0.05);
        dyn.add(g); views[o.id] = { root: g, hit, lever };
        break;
      }
      case 'breaker': {
        const g = new THREE.Group(); o.wallMounted = true; place(o, g, 0.3, 0);
        box(0.6, 0.8, 0.25, M.metal(), 0, 1.3, 0, g);
        const lever = box(0.08, 0.35, 0.08, M.redGlow(), 0, 1.3, -0.16, g);
        const hit = hitBox(0.7, 0.9, 0.4, g, 0, 1.3, -0.05);
        dyn.add(g); views[o.id] = { root: g, hit, lever };
        break;
      }
      case 'pickup': {
        const g = itemModel(o.item);
        g.scale.setScalar(1.6);
        g.position.set(C(o.x) + (rand() - 0.5) * 0.6, (o.onProp || 0) + 0.02, C(o.z) + (rand() - 0.5) * 0.6);
        g.rotation.y = rand() * 6;
        const hit = hitBox(0.5, 0.4, 0.5, g, 0, 0.1, 0);
        dyn.add(g); views[o.id] = { root: g, hit, glow: true };
        break;
      }
      case 'document': {
        const g = new THREE.Group();
        const sheet = box(0.3, 0.005, 0.4, M.paper(), 0, 0.005, 0, g);
        g.position.set(C(o.x) + 0.2, (o.onProp || 0) + 0.01, C(o.z) - 0.1); g.rotation.y = 0.3;
        const hit = hitBox(0.6, 0.3, 0.6, g, 0, 0.1, 0);
        disposables.push(sheet.geometry);
        dyn.add(g); views[o.id] = { root: g, hit, glow: true };
        break;
      }
      case 'decal': {
        const tex = textTexture(o.text);
        const plane = new THREE.Mesh(new THREE.PlaneGeometry(1.8, 0.9), new THREE.MeshLambertMaterial({ map: tex, transparent: true, depthWrite: false }));
        const f = o.facing ?? 0;
        plane.rotation.y = f + Math.PI; // plane faces +z by default; flip to face `facing`
        plane.position.set(C(o.x) + Math.sin(f) * (CELL / 2 - 0.02), 1.6, C(o.z) + Math.cos(f) * (CELL / 2 - 0.02));
        disposables.push(plane.geometry, tex, plane.material);
        root.add(plane);
        break;
      }
      case 'console': {
        const g = new THREE.Group(); o.wallMounted = true; place(o, g, 1.0);
        box(1.9, 0.9, 0.9, M.metal(), 0, 0.45, 0, g);
        box(1.9, 1.0, 0.4, M.dark(), 0, 1.4, 0.25, g);
        for (let i = 0; i < 4; i++) box(0.3, 0.18, 0.02, M.greenGlow(), -0.6 + i * 0.4, 1.55, 0.04, g);
        const dial = cyl(0.12, 0.12, 0.05, M.amberGlow(), 0, 1.15, 0.04, g, 16); dial.rotation.x = Math.PI / 2;
        box(0.06, 1.2, 0.06, M.metal(), 0.8, 2.3, 0.3, g);
        const hit = hitBox(2, 1.9, 1.2, g, 0, 0.95, 0);
        dyn.add(g); views[o.id] = { root: g, hit, dial };
        break;
      }
      case 'generator': {
        const g = new THREE.Group(); place(o, g);
        box(1.6, 1.1, 1.0, M.metal(), 0, 0.55, 0, g);
        const drum = cyl(0.4, 0.4, 1.3, M.dark(), 0, 0.9, 0, g, 12); drum.rotation.z = Math.PI / 2;
        cyl(0.08, 0.08, 1.6, M.rubber(), 0.6, 1.9, 0.3, g);
        const lamp = box(0.12, 0.12, 0.04, new THREE.MeshBasicMaterial({ color: 0x401010 }), -0.5, 0.9, -0.52, g);
        const hit = hitBox(1.8, 1.4, 1.2, g, 0, 0.7, 0);
        dyn.add(g); views[o.id] = { root: g, hit, lamp, drum };
        disposables.push(lamp.material);
        break;
      }
      case 'keypad': {
        const g = new THREE.Group(); o.wallMounted = true; place(o, g, 0.7);
        box(1.0, 2.0, 0.6, M.metal(), 0, 1.0, 0, g);
        const doorL = box(0.48, 1.9, 0.04, M.metal(), -0.25, 1.0, -0.32, g);
        const doorR = box(0.48, 1.9, 0.04, M.metal(), 0.25, 1.0, -0.32, g);
        const pad = box(0.14, 0.2, 0.03, M.greenGlow(), 0.3, 1.2, -0.35, g);
        const hit = hitBox(1.1, 2.1, 0.8, g, 0, 1.0, 0);
        dyn.add(g); views[o.id] = { root: g, hit, doorL, doorR, pad };
        break;
      }
      case 'locker': {
        const g = new THREE.Group(); o.wallMounted = true; place(o, g, 0.7);
        box(0.9, 2.1, 0.7, M.locker(), 0, 1.05, 0, g);
        box(0.86, 0.02, 0.02, M.dark(), 0, 1.65, -0.36, g);
        const hit = hitBox(1.0, 2.2, 0.9, g, 0, 1.05, 0);
        dyn.add(g); views[o.id] = { root: g, hit };
        break;
      }
      case 'tower': {
        const g = new THREE.Group(); place(o, g);
        const hgt = 9;
        for (const [x, z] of [[-0.6, -0.6], [0.6, -0.6], [-0.6, 0.6], [0.6, 0.6]]) { const leg = box(0.08, hgt, 0.08, M.metal(), x * 0.7, hgt / 2, z * 0.7, g); leg.rotation.z = x * -0.03; }
        for (let y = 1; y < hgt; y += 1.2) { box(0.95, 0.05, 0.05, M.metal(), 0, y, -0.42, g); box(0.95, 0.05, 0.05, M.metal(), 0, y, 0.42, g); box(0.05, 0.05, 0.95, M.metal(), -0.42, y, 0, g); box(0.05, 0.05, 0.95, M.metal(), 0.42, y, 0, g); }
        const dish = new THREE.Group(); dish.position.set(0, hgt - 0.5, 0); g.add(dish);
        cyl(0.7, 0.2, 0.25, M.metal(), 0, 0, -0.4, dish, 14).rotation.x = Math.PI / 2;
        const beacon = box(0.15, 0.15, 0.15, new THREE.MeshBasicMaterial({ color: 0x300000 }), 0, hgt + 0.2, 0, g);
        box(1.0, 0.6, 0.5, M.metal(), 0, 0.3, -0.7, g); // junction box
        const hit = hitBox(1.6, 2.2, 1.8, g, 0, 1.1, -0.3);
        dyn.add(g); views[o.id] = { root: g, hit, dish, beacon };
        disposables.push(beacon.material);
        break;
      }
      case 'recorder': {
        const g = new THREE.Group(); place(o, g);
        box(1.2, 0.75, 0.7, M.wood(), 0, 0.375, 0, g);
        box(0.8, 0.35, 0.45, M.dark(), 0, 0.93, 0, g);
        const r1 = cyl(0.13, 0.13, 0.03, M.metal(), -0.2, 1.12, 0, g, 16), r2 = cyl(0.13, 0.13, 0.03, M.metal(), 0.2, 1.12, 0, g, 16);
        box(0.06, 0.04, 0.02, M.redGlow(), 0.3, 0.85, -0.23, g);
        const hit = hitBox(1.3, 1.3, 0.9, g, 0, 0.65, 0);
        dyn.add(g); views[o.id] = { root: g, hit, reels: [r1, r2] };
        break;
      }
      case 'final': {
        const g = new THREE.Group(); place(o, g);
        let hit, pulse;
        if (o.model === 'transmitter') {
          box(1.8, 2.6, 1.2, M.dark(), 0, 1.3, 0, g);
          for (let i = 0; i < 5; i++) box(1.5, 0.04, 0.02, M.redGlow(), 0, 0.5 + i * 0.45, -0.61, g);
          box(0.9, 0.5, 0.5, M.metal(), 0, 1.0, -0.8, g);
          hit = hitBox(1.9, 2.7, 1.8, g, 0, 1.3, -0.2);
        } else if (o.model === 'core') {
          pulse = new THREE.Mesh(new THREE.SphereGeometry(0.7, 20, 14), new THREE.MeshBasicMaterial({ color: 0xff2020 }));
          pulse.position.y = 1.5; g.add(pulse); disposables.push(pulse.geometry, pulse.material);
          for (let i = 0; i < 6; i++) { const r = box(0.06, 3, 0.06, M.metal(), Math.cos(i) * 0.95, 1.5, Math.sin(i) * 0.95, g); r.rotation.z = 0.05; }
          cyl(1.1, 1.2, 0.3, M.metal(), 0, 0.15, 0, g, 16);
          hit = hitBox(2.0, 3.0, 2.0, g, 0, 1.5, 0);
        } else if (o.model === 'pod') {
          cyl(0.7, 0.7, 2.4, M.glass(), 0, 1.3, 0, g, 16);
          cyl(0.8, 0.8, 0.2, M.metal(), 0, 0.1, 0, g, 16); cyl(0.8, 0.8, 0.2, M.metal(), 0, 2.55, 0, g, 16);
          pulse = cyl(0.2, 0.2, 1.8, new THREE.MeshBasicMaterial({ color: 0x103040 }), 0, 1.2, 0, g, 8);
          disposables.push(pulse.material);
          hit = hitBox(1.6, 2.7, 1.6, g, 0, 1.3, 0);
        } else {
          cyl(0.25, 0.35, 1.0, M.metal(), 0, 0.5, 0, g, 10);
          box(0.6, 0.35, 0.3, M.dark(), 0, 1.15, 0, g);
          pulse = cyl(0.08, 0.08, 0.04, M.amberGlow(), 0, 1.15, -0.16, g, 14); pulse.rotation.x = Math.PI / 2;
          hit = hitBox(0.9, 1.5, 0.9, g, 0, 0.75, 0);
        }
        dyn.add(g); views[o.id] = { root: g, hit, pulse };
        break;
      }
      case 'transition': {
        const g = new THREE.Group();
        let hit;
        if (o.model === 'gate') {
          g.position.set(C(o.x), 0, C(o.z));
          for (let i = -4; i <= 4; i++) box(0.05, 2.6, 0.05, M.metal(), i * 0.22, 1.3, 0, g);
          box(2.0, 0.08, 0.08, M.metal(), 0, 2.4, 0, g); box(2.0, 0.08, 0.08, M.metal(), 0, 0.3, 0, g);
          box(0.2, 0.3, 0.12, M.dark(), 0.3, 1.2, 0, g);
          hit = hitBox(2, 2.8, 0.8, g, 0, 1.3, 0);
        } else if (o.model === 'hatch') {
          g.position.set(C(o.x), 0, C(o.z));
          box(1.4, 0.06, 1.4, M.metal(), 0, 0.03, 0, g);
          box(0.6, 0.04, 0.08, M.dark(), 0, 0.07, 0.3, g);
          box(0.12, 0.08, 0.12, M.redGlow(), 0.55, 0.06, -0.55, g);
          hit = hitBox(1.6, 0.6, 1.6, g, 0, 0.2, 0);
        } else if (o.model === 'ladder') {
          g.position.set(C(o.x), 0, C(o.z));
          for (const x of [-0.25, 0.25]) box(0.05, WALL_H, 0.05, M.metal(), x, WALL_H / 2, -0.8, g);
          for (let y = 0.3; y < WALL_H; y += 0.35) box(0.5, 0.04, 0.04, M.metal(), 0, y, -0.8, g);
          box(1.2, 0.05, 1.2, M.dark(), 0, WALL_H - 0.02, -0.4, g);
          hit = hitBox(1.0, 2.6, 0.8, g, 0, 1.3, -0.6);
        } else { // elevator
          g.position.set(C(o.x), 0, C(o.z));
          box(1.9, 2.8, 0.2, M.metal(), 0, 1.4, 0.85, g);
          box(0.85, 2.4, 0.05, M.dark(), -0.44, 1.2, 0.73, g); box(0.85, 2.4, 0.05, M.dark(), 0.44, 1.2, 0.73, g);
          box(0.12, 0.2, 0.04, M.amberGlow(), 0.95, 1.3, 0.7, g);
          g.rotation.y = 0;
          hit = hitBox(1.9, 2.8, 0.8, g, 0, 1.4, 0.6);
        }
        dyn.add(g); views[o.id] = { root: g, hit };
        break;
      }
    }
  }

  // Light fixtures (the game assigns a pool of real lights to the nearest powered fixtures).
  for (const l of zone.lights) {
    const g = new THREE.Group();
    const emissive = new THREE.MeshBasicMaterial({ color: l.color });
    disposables.push(emissive);
    let y = WALL_H - 0.08;
    if (l.post) {
      cyl(0.06, 0.08, 3.8, M.metal(), 0, 1.9, 0, g);
      box(0.5, 0.12, 0.3, M.dark(), 0, 3.8, 0, g);
      box(0.4, 0.04, 0.2, emissive, 0, 3.73, 0, g);
      y = 3.6;
    } else if (l.lantern) {
      box(0.18, 0.28, 0.18, emissive, 0, 2.2, 0, g);
      box(0.01, 0.7, 0.01, M.dark(), 0, 2.7, 0, g);
      y = 2.2;
    } else {
      box(0.7, 0.06, 0.25, M.metal(), 0, WALL_H - 0.03, 0, g);
      box(0.62, 0.03, 0.18, emissive, 0, WALL_H - 0.07, 0, g);
    }
    g.position.set(C(l.x), 0, C(l.z));
    root.add(g);
    fixtures.push({ ...l, wx: C(l.x), wy: y - 0.3, wz: C(l.z), emissive, baseColor: new THREE.Color(l.color), flicker: 0 });
  }

  root.add(mergeStatic(staticGroup, disposables));
  return { root, grid, views, fixtures, occluders, dispose: () => disposeAll(root, disposables) };
}

function mergeStatic(group, disposables) {
  group.updateMatrixWorld(true);
  const byMat = new Map();
  group.traverse((o) => {
    if (!o.isMesh) return;
    let g = o.geometry.index ? o.geometry.toNonIndexed() : o.geometry.clone();
    g.applyMatrix4(o.matrixWorld);
    for (const k of Object.keys(g.attributes)) if (!['position', 'normal', 'uv'].includes(k)) g.deleteAttribute(k);
    if (!byMat.has(o.material)) byMat.set(o.material, []);
    byMat.get(o.material).push(g);
    o.geometry.dispose();
  });
  const out = new THREE.Group();
  for (const [material, geos] of byMat) {
    const merged = mergeGeometries(geos, false);
    geos.forEach((g) => g.dispose());
    if (!merged) continue;
    disposables.push(merged);
    out.add(new THREE.Mesh(merged, material));
  }
  return out;
}

function disposeAll(root, disposables) {
  root.traverse((o) => {
    if (o.isMesh) {
      o.geometry?.dispose();
      // Shared materials (models.js cache) are kept; per-object materials are disposed.
      for (const m of [].concat(o.material || [])) if (!m.userData?.shared) m.dispose();
    }
  });
  for (const d of disposables) d.dispose?.();
  root.removeFromParent();
}
