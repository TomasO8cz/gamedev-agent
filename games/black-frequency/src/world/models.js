import * as THREE from 'three';
import { TEX } from './textures.js';

// Primitive-built models. Everything is boxes, cylinders and spheres so the whole game ships
// without external assets. Models face -z (north) at rotation 0.
const matCache = new Map();
export function mat(key, make) {
  if (!matCache.has(key)) { const m = make(); m.userData.shared = true; matCache.set(key, m); }
  return matCache.get(key);
}
export const M = {
  concrete: () => mat('concrete', () => new THREE.MeshLambertMaterial({ map: TEX.concrete() })),
  exterior: () => mat('exterior', () => new THREE.MeshLambertMaterial({ map: TEX.exterior() })),
  floor: () => mat('floor', () => new THREE.MeshLambertMaterial({ map: TEX.floor() })),
  ceiling: () => mat('ceiling', () => new THREE.MeshLambertMaterial({ map: TEX.ceiling() })),
  ground: () => mat('ground', () => new THREE.MeshLambertMaterial({ map: TEX.ground() })),
  path: () => mat('path', () => new THREE.MeshLambertMaterial({ map: TEX.path() })),
  rock: () => mat('rock', () => new THREE.MeshLambertMaterial({ map: TEX.rock() })),
  bark: () => mat('bark', () => new THREE.MeshLambertMaterial({ map: TEX.bark() })),
  needles: () => mat('needles', () => new THREE.MeshLambertMaterial({ map: TEX.needles() })),
  metal: () => mat('metal', () => new THREE.MeshLambertMaterial({ map: TEX.metal() })),
  wood: () => mat('wood', () => new THREE.MeshLambertMaterial({ map: TEX.wood() })),
  paper: () => mat('paper', () => new THREE.MeshLambertMaterial({ map: TEX.paper(), emissive: 0x1a1810 })),
  locker: () => mat('locker', () => new THREE.MeshLambertMaterial({ map: TEX.locker() })),
  dark: () => mat('dark', () => new THREE.MeshLambertMaterial({ color: 0x141518 })),
  rubber: () => mat('rubber', () => new THREE.MeshLambertMaterial({ color: 0x0b0b0b })),
  fabric: () => mat('fabric', () => new THREE.MeshLambertMaterial({ color: 0x3b4450 })),
  carPaint: () => mat('carPaint', () => new THREE.MeshLambertMaterial({ color: 0x3a1c1a })),
  glass: () => mat('glass', () => new THREE.MeshLambertMaterial({ color: 0x9fd0e0, transparent: true, opacity: 0.25, depthWrite: false })),
  greenGlow: () => mat('greenGlow', () => new THREE.MeshBasicMaterial({ color: 0x5dff9a })),
  amberGlow: () => mat('amberGlow', () => new THREE.MeshBasicMaterial({ color: 0xffb040 })),
  redGlow: () => mat('redGlow', () => new THREE.MeshBasicMaterial({ color: 0xff3030 })),
};

export function box(w, h, d, material, x = 0, y = 0, z = 0, parent) {
  const m = new THREE.Mesh(new THREE.BoxGeometry(w, h, d), material);
  m.position.set(x, y, z);
  if (parent) parent.add(m);
  return m;
}
export function cyl(rt, rb, h, material, x = 0, y = 0, z = 0, parent, seg = 10) {
  const m = new THREE.Mesh(new THREE.CylinderGeometry(rt, rb, h, seg), material);
  m.position.set(x, y, z);
  if (parent) parent.add(m);
  return m;
}

// ---- Static props --------------------------------------------------------------------------
export function propModel(kind) {
  const g = new THREE.Group();
  switch (kind) {
    case 'desk':
      box(1.7, 0.08, 0.8, M.wood(), 0, 0.78, 0, g);
      for (const [x, z] of [[-0.8, -0.35], [0.8, -0.35], [-0.8, 0.35], [0.8, 0.35]]) box(0.06, 0.78, 0.06, M.metal(), x, 0.39, z, g);
      box(0.5, 0.35, 0.4, M.dark(), 0.5, 1.0, -0.1, g);
      break;
    case 'table':
      box(1.2, 0.07, 1.2, M.wood(), 0, 0.76, 0, g);
      for (const [x, z] of [[-0.5, -0.5], [0.5, -0.5], [-0.5, 0.5], [0.5, 0.5]]) box(0.07, 0.76, 0.07, M.wood(), x, 0.38, z, g);
      break;
    case 'chair':
      box(0.5, 0.06, 0.5, M.fabric(), 0, 0.47, 0, g);
      box(0.5, 0.5, 0.06, M.fabric(), 0, 0.75, 0.22, g);
      for (const [x, z] of [[-0.2, -0.2], [0.2, -0.2], [-0.2, 0.2], [0.2, 0.2]]) box(0.04, 0.47, 0.04, M.metal(), x, 0.23, z, g);
      break;
    case 'shelf':
      for (let i = 0; i < 4; i++) box(1.8, 0.05, 0.5, M.metal(), 0, 0.3 + i * 0.55, -0.6, g);
      for (const x of [-0.88, 0.88]) box(0.05, 2.1, 0.5, M.metal(), x, 1.05, -0.6, g);
      for (let i = 0; i < 6; i++) box(0.25 + (i % 3) * 0.1, 0.3, 0.3, i % 2 ? M.paper() : M.dark(), -0.6 + i * 0.25, 0.47 + (i % 3) * 0.55, -0.6, g);
      break;
    case 'bed':
      box(0.9, 0.35, 1.9, M.metal(), 0, 0.2, 0, g);
      box(0.85, 0.15, 1.85, M.fabric(), 0, 0.45, 0, g);
      box(0.6, 0.1, 0.35, M.paper(), 0, 0.57, -0.7, g);
      break;
    case 'crate':
      box(1.1, 1.0, 1.1, M.wood(), 0, 0.5, 0, g);
      box(0.8, 0.7, 0.8, M.wood(), 0.1, 1.35, -0.1, g);
      break;
    case 'barrel':
      cyl(0.35, 0.35, 1.0, M.metal(), 0, 0.5, 0, g);
      cyl(0.36, 0.36, 0.05, M.rubber(), 0, 0.98, 0, g);
      break;
    case 'monitors':
      box(1.6, 0.8, 0.7, M.dark(), 0, 0.4, 0, g);
      for (let i = 0; i < 3; i++) { box(0.45, 0.35, 0.3, M.dark(), -0.5 + i * 0.5, 1.0, 0, g); box(0.38, 0.27, 0.01, M.greenGlow(), -0.5 + i * 0.5, 1.0, -0.16, g); }
      break;
    case 'car':
      box(1.9, 0.8, 4.2, M.carPaint(), 0, 0.7, 0, g);
      box(1.7, 0.65, 2.2, M.carPaint(), 0, 1.4, 0.3, g);
      box(1.6, 0.5, 0.05, M.glass(), 0, 1.45, -0.82, g);
      for (const [x, z] of [[-0.95, -1.3], [0.95, -1.3], [-0.95, 1.3], [0.95, 1.3]]) { const w = cyl(0.38, 0.38, 0.25, M.rubber(), x, 0.38, z, g, 12); w.rotation.z = Math.PI / 2; }
      box(0.3, 0.12, 0.05, M.amberGlow(), -0.65, 0.8, -2.11, g); box(0.3, 0.12, 0.05, M.amberGlow(), 0.65, 0.8, -2.11, g);
      break;
    default:
      box(0.8, 0.8, 0.8, M.wood(), 0, 0.4, 0, g);
  }
  return g;
}

// ---- Pickup / inventory item models -------------------------------------------------------
export function itemModel(id) {
  const g = new THREE.Group();
  const lam = (c, e = 0x000000) => new THREE.MeshLambertMaterial({ color: c, emissive: e });
  switch (id) {
    case 'battery': cyl(0.05, 0.05, 0.16, lam(0x2a5bd0), 0, 0.08, 0, g); cyl(0.02, 0.02, 0.03, lam(0xcccccc), 0, 0.175, 0, g); break;
    case 'medkit': box(0.36, 0.14, 0.26, lam(0xdddddd), 0, 0.07, 0, g); box(0.16, 0.01, 0.05, lam(0xcc1111), 0, 0.145, 0, g); box(0.05, 0.01, 0.16, lam(0xcc1111), 0, 0.145, 0, g); break;
    case 'painkillers': box(0.14, 0.03, 0.08, lam(0xffffff), 0, 0.015, 0, g); box(0.1, 0.01, 0.05, lam(0x3a8ad0), 0, 0.035, 0, g); break;
    case 'bottle': { const b = cyl(0.05, 0.06, 0.24, lam(0x1f5a2a), 0, 0.12, 0, g); b.material.transparent = true; b.material.opacity = 0.85; cyl(0.02, 0.03, 0.08, lam(0x1f5a2a), 0, 0.28, 0, g); break; }
    case 'fuse': cyl(0.04, 0.04, 0.18, lam(0xd8d0b0), 0, 0.04, 0, g).rotation.z = Math.PI / 2; cyl(0.045, 0.045, 0.03, lam(0xc8a040), 0.08, 0.04, 0, g).rotation.z = Math.PI / 2; cyl(0.045, 0.045, 0.03, lam(0xc8a040), -0.08, 0.04, 0, g).rotation.z = Math.PI / 2; break;
    case 'wrench': box(0.32, 0.025, 0.05, lam(0x8a8f96), 0, 0.02, 0, g); box(0.06, 0.025, 0.1, lam(0x8a8f96), 0.17, 0.02, 0, g); break;
    case 'gate_key': box(0.12, 0.01, 0.03, lam(0xd4b048), 0, 0.01, 0, g); cyl(0.035, 0.035, 0.012, lam(0xd4b048), -0.07, 0.01, 0, g); box(0.05, 0.005, 0.08, lam(0xdddddd), -0.12, 0.01, 0.03, g); break;
    case 'access_card': box(0.17, 0.006, 0.11, lam(0xe0e0e0), 0, 0.005, 0, g); box(0.17, 0.007, 0.02, lam(0x202020), 0, 0.006, -0.03, g); break;
    case 'keycard_l2': box(0.17, 0.006, 0.11, lam(0xc03030), 0, 0.005, 0, g); box(0.05, 0.007, 0.05, lam(0xe8d080), 0.04, 0.006, 0.02, g); break;
    case 'hale_tape': case 'copy_tape':
      box(0.2, 0.03, 0.13, lam(id === 'copy_tape' ? 0x5a1010 : 0x202020), 0, 0.015, 0, g);
      box(0.12, 0.032, 0.05, lam(0xddd8c0), 0, 0.016, -0.02, g); break;
    case 'charges': box(0.2, 0.12, 0.12, lam(0x6a6a30), -0.11, 0.06, 0, g); box(0.2, 0.12, 0.12, lam(0x6a6a30), 0.11, 0.06, 0, g); box(0.08, 0.04, 0.06, lam(0x111111, 0x400000), 0, 0.14, 0, g); break;
    default: box(0.15, 0.15, 0.15, lam(0x888888), 0, 0.075, 0, g);
  }
  return g;
}
