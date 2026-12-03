import * as THREE from 'three';
import { makeRng } from '../core/rng.js';

// Procedural canvas textures: no external assets, tiny download, consistent art direction
// (cold concrete, rusted metal, wet forest). Cached and shared across zones.
const cache = new Map();

function canvasTex(key, size, draw, repeat = 1) {
  if (cache.has(key)) return cache.get(key);
  const c = document.createElement('canvas');
  c.width = c.height = size;
  const g = c.getContext('2d');
  draw(g, size, makeRng(key.length * 7919 + size));
  const t = new THREE.CanvasTexture(c);
  t.colorSpace = THREE.SRGBColorSpace;
  t.wrapS = t.wrapT = THREE.RepeatWrapping;
  t.repeat.set(repeat, repeat);
  t.anisotropy = 2;
  cache.set(key, t);
  return t;
}

function noise(g, s, r, base, amp, count = 2200, size = 2) {
  g.fillStyle = base; g.fillRect(0, 0, s, s);
  for (let i = 0; i < count; i++) {
    const v = Math.floor((r() - 0.5) * amp);
    g.fillStyle = `rgba(${128 + v},${128 + v},${128 + v},0.08)`;
    g.fillRect(r() * s, r() * s, size + r() * size, size + r() * size);
  }
}

export const TEX = {
  concrete: () => canvasTex('concrete', 128, (g, s, r) => {
    noise(g, s, r, '#5b5d5f', 255, 2600);
    g.strokeStyle = 'rgba(0,0,0,0.25)'; g.lineWidth = 1;
    g.beginPath(); g.moveTo(0, s * 0.5); g.lineTo(s, s * 0.5); g.stroke();
    for (let i = 0; i < 6; i++) { // water stains
      const grd = g.createLinearGradient(0, 0, 0, s);
      grd.addColorStop(0, 'rgba(20,18,15,0.0)'); grd.addColorStop(1, 'rgba(20,18,15,0.25)');
      g.fillStyle = grd; g.fillRect(r() * s, r() * s * 0.5, 2 + r() * 6, s);
    }
  }),
  exterior: () => canvasTex('exterior', 128, (g, s, r) => {
    noise(g, s, r, '#4a4640', 200, 1500);
    g.fillStyle = 'rgba(0,0,0,0.35)';
    for (let y = 0; y < s; y += 16) g.fillRect(0, y, s, 2); // corrugated panels
    for (let i = 0; i < 30; i++) { g.fillStyle = `rgba(110,60,30,${0.1 + r() * 0.2})`; g.fillRect(r() * s, r() * s, 3 + r() * 10, 2 + r() * 20); }
  }),
  floor: () => canvasTex('floor', 128, (g, s, r) => {
    noise(g, s, r, '#3a3b3a', 160, 1800);
    g.strokeStyle = 'rgba(0,0,0,0.45)'; g.lineWidth = 2;
    for (let i = 0; i <= s; i += 32) { g.beginPath(); g.moveTo(i, 0); g.lineTo(i, s); g.stroke(); g.beginPath(); g.moveTo(0, i); g.lineTo(s, i); g.stroke(); }
  }),
  ceiling: () => canvasTex('ceiling', 64, (g, s, r) => { noise(g, s, r, '#2c2d2f', 120, 500); }),
  ground: () => canvasTex('ground', 128, (g, s, r) => {
    noise(g, s, r, '#1f2318', 200, 3000, 3);
    for (let i = 0; i < 400; i++) { g.fillStyle = `rgba(${40 + r() * 30},${60 + r() * 40},${30},0.35)`; g.fillRect(r() * s, r() * s, 1, 3 + r() * 4); }
  }, 1),
  path: () => canvasTex('path', 64, (g, s, r) => { noise(g, s, r, '#2e2a24', 220, 900, 2); }),
  rock: () => canvasTex('rock', 128, (g, s, r) => {
    noise(g, s, r, '#262826', 220, 2500, 4);
    g.strokeStyle = 'rgba(0,0,0,0.4)';
    for (let i = 0; i < 14; i++) { g.beginPath(); g.moveTo(r() * s, r() * s); g.lineTo(r() * s, r() * s); g.stroke(); }
  }),
  bark: () => canvasTex('bark', 64, (g, s, r) => {
    g.fillStyle = '#2a2018'; g.fillRect(0, 0, s, s);
    for (let i = 0; i < 40; i++) { g.fillStyle = `rgba(0,0,0,${0.2 + r() * 0.3})`; g.fillRect(r() * s, 0, 1 + r() * 2, s); }
  }),
  needles: () => canvasTex('needles', 64, (g, s, r) => {
    g.fillStyle = '#0f1d14'; g.fillRect(0, 0, s, s);
    for (let i = 0; i < 300; i++) { g.fillStyle = `rgba(${20 + r() * 30},${50 + r() * 40},${30 + r() * 20},0.7)`; g.fillRect(r() * s, r() * s, 1, 3); }
  }),
  metal: () => canvasTex('metal', 64, (g, s, r) => {
    noise(g, s, r, '#5d6266', 120, 600);
    for (let i = 0; i < 10; i++) { g.fillStyle = `rgba(120,70,40,${0.1 + r() * 0.25})`; g.fillRect(r() * s, r() * s, 2 + r() * 8, 2 + r() * 8); }
  }),
  wood: () => canvasTex('wood', 64, (g, s, r) => {
    g.fillStyle = '#4a3322'; g.fillRect(0, 0, s, s);
    for (let y = 0; y < s; y += 2) { g.fillStyle = `rgba(0,0,0,${r() * 0.18})`; g.fillRect(0, y, s, 1); }
  }),
  paper: () => canvasTex('paper', 64, (g, s, r) => {
    g.fillStyle = '#d8d0bc'; g.fillRect(0, 0, s, s);
    g.fillStyle = 'rgba(40,40,60,0.6)';
    for (let y = 8; y < s - 6; y += 5) g.fillRect(6, y, 20 + r() * 32, 1);
  }),
  locker: () => canvasTex('locker', 64, (g, s, r) => {
    noise(g, s, r, '#3e4a4c', 120, 500);
    g.fillStyle = 'rgba(0,0,0,0.8)';
    for (let y = 6; y < 22; y += 4) g.fillRect(16, y, 32, 2);
  }),
  grain: () => {
    const c = document.createElement('canvas'); c.width = c.height = 128;
    const g = c.getContext('2d'); const img = g.createImageData(128, 128); const r = makeRng(5);
    for (let i = 0; i < img.data.length; i += 4) { const v = r() * 255; img.data[i] = img.data[i + 1] = img.data[i + 2] = v; img.data[i + 3] = 255; }
    g.putImageData(img, 0, 0);
    return c.toDataURL();
  },
};

export function textTexture(text, { color = '#b31b1b', w = 512, h = 256, font = 'bold 64px "Courier New", monospace' } = {}) {
  const c = document.createElement('canvas'); c.width = w; c.height = h;
  const g = c.getContext('2d');
  g.clearRect(0, 0, w, h);
  g.font = font; g.textAlign = 'center'; g.textBaseline = 'middle';
  const lines = text.split('\n');
  const r = makeRng(text.length * 31);
  lines.forEach((ln, i) => {
    const y = h / 2 + (i - (lines.length - 1) / 2) * 70;
    for (let k = 0; k < 3; k++) { // smeared paint
      g.fillStyle = color; g.globalAlpha = 0.35 + k * 0.25;
      g.fillText(ln, w / 2 + (r() - 0.5) * 4, y + (r() - 0.5) * 4);
    }
    g.globalAlpha = 0.5;
    for (let d = 0; d < 12; d++) g.fillRect(w * 0.2 + r() * w * 0.6, y + 20, 2, 10 + r() * 30); // drips
  });
  const t = new THREE.CanvasTexture(c);
  t.colorSpace = THREE.SRGBColorSpace;
  return t;
}
