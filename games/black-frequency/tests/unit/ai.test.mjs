import { test } from 'node:test';
import assert from 'node:assert/strict';
import { Grid, CELL } from '../../src/world/grid.js';
import { ListenerBrain } from '../../src/enemy/listenerBrain.js';
import { DIFFICULTY } from '../../src/enemy/difficulty.js';
import { makeRng } from '../../src/core/rng.js';

// Isolated AI test map: two rooms joined by a door, plus a locker cell.
const ROWS = [
  '##############',
  '#.....#......#',
  '#.....D......#',
  '#.....#......#',
  '#.....#......#',
  '##############',
];
const C = (c) => c * CELL + CELL / 2;

function setup(doorState = { open: false, locked: false }) {
  const g = new Grid(ROWS);
  const door = { x: 6, z: 2, ...doorState };
  g.setBlocker(6, 2, () => !door.open);
  g.setSightBlocker(6, 2, () => !door.open);
  const events = [];
  const brain = new ListenerBrain({
    grid: g, diff: DIFFICULTY.normal, rand: makeRng(7), patrol: [[2, 2], [4, 4], [2, 4]],
    doors: { at: (x, z) => (x === 6 && z === 2 ? door : null), open: (d) => { d.open = true; }, breakOpen: (d) => { d.open = true; d.locked = false; d.broken = true; } },
    emit: (t, p) => events.push([t, p]),
  });
  brain.phase = 3;
  return { g, door, brain, events };
}
const player = (x, z, extra = {}) => ({ x: C(x), z: C(z), hidden: false, visibility: 1, crouched: false, ...extra });
const run = (brain, p, secs) => { for (let t = 0; t < secs; t += 1 / 30) brain.update(1 / 30, p); };

test('does not see the player through a wall or closed door', () => {
  const { brain } = setup();
  brain.startHunt(2, 2);
  run(brain, player(10, 2), 5);
  assert.notEqual(brain.state, 'chase');
  assert.equal(brain.lastKnown, null, 'must not know the player position');
});

test('detects a visible player, chases and attacks', () => {
  const { brain, events } = setup({ open: true });
  brain.startHunt(2, 2);
  brain.yaw = -Math.PI / 2; // face east
  const p = player(8, 2);
  let chased = false;
  for (let t = 0; t < 12; t += 1 / 30) { brain.update(1 / 30, p); if (brain.state === 'chase') chased = true; }
  assert.ok(chased, 'should chase');
  assert.ok(events.some(([t]) => t === 'ai_attack'), 'should reach and attack the player');
});

test('hears a noise, investigates, opens a closed door, then searches and returns to patrol', () => {
  const { brain, door, events } = setup({ open: false });
  brain.startHunt(2, 2);
  const p = player(12, 4, { hidden: true });
  assert.ok(brain.hear({ x: C(9), z: C(2), radius: 24, kind: 'generator' }));
  assert.equal(brain.state, 'investigate');
  const states = new Set();
  for (let t = 0; t < 40; t += 1 / 30) { brain.update(1 / 30, p); states.add(brain.state); }
  assert.ok(door.open, 'opened the door');
  assert.ok(states.has('search'));
  assert.ok(states.has('patrol'));
  assert.ok(events.some(([t, d]) => t === 'ai_door' && d.kind === 'open'));
});

test('a locked door is broken only after banging for the configured time', () => {
  const { brain, door } = setup({ open: false, locked: true });
  brain.startHunt(4, 2);
  brain.investigate(C(9), C(2));
  run(brain, player(12, 4, { hidden: true }), DIFFICULTY.normal.breakDoor - 1.5);
  assert.equal(door.open, false);
  run(brain, player(12, 4, { hidden: true }), 6);
  assert.equal(door.broken, true);
});

test('loses the player after sight is broken and searches the last known position', () => {
  const { brain } = setup({ open: true });
  brain.startHunt(2, 2); brain.yaw = -Math.PI / 2;
  const p = player(5, 2);
  for (let t = 0; t < 1.5 && brain.state !== 'chase'; t += 1 / 30) brain.update(1 / 30, p);
  assert.equal(brain.state, 'chase');
  p.hidden = true; p.x = C(12); p.z = C(4); // player is gone and hidden
  const states = new Set();
  for (let t = 0; t < 25; t += 1 / 30) { brain.update(1 / 30, p); states.add(brain.state); }
  assert.ok(states.has('search'));
  assert.ok(Math.hypot(brain.lastKnown.x - C(5), brain.lastKnown.z - C(2)) < 0.01, 'last known stays where it saw the player');
});

test('crouching in darkness shortens detection range', () => {
  const a = setup({ open: true }).brain; a.startHunt(1, 2); a.yaw = -Math.PI / 2;
  const b = setup({ open: true }).brain; b.startHunt(1, 2); b.yaw = -Math.PI / 2;
  const far = (extra) => player(8, 2, extra);
  run(a, far({ visibility: 1 }), 0.5);
  run(b, far({ visibility: 0.45, crouched: true }), 0.5);
  assert.equal(a.seenNow, true);
  assert.equal(b.seenNow, false);
});

test('a player seen entering a locker gets pulled out; an unseen hider is safe', () => {
  const s1 = setup({ open: true }); const brain = s1.brain;
  brain.startHunt(2, 2); brain.yaw = -Math.PI / 2;
  const spot = { wx: C(9), wz: C(3) };
  const p = player(8, 2, { enteringHide: spot });
  run(brain, p, 0.8);
  assert.equal(brain.watchedHide, spot);
  p.hidden = true; p.hideSpot = spot; p.enteringHide = null;
  brain.awareness = 0.6; brain.beginSearch({ x: C(8), z: C(2) });
  let pulled = false;
  for (let t = 0; t < 15; t += 1 / 30) { brain.update(1 / 30, p); if (s1.events.some(([e]) => e === 'ai_pull')) pulled = true; }
  assert.ok(pulled);

  const s2 = setup({ open: false });
  s2.brain.startHunt(2, 2);
  const hidden = player(9, 3, { hidden: true, hideSpot: { wx: C(9), wz: C(3) } });
  s2.brain.hear({ x: C(8), z: C(2), radius: 12, kind: 'step' });
  for (let t = 0; t < 30; t += 1 / 30) s2.brain.update(1 / 30, hidden);
  assert.ok(!s2.events.some(([e]) => e === 'ai_pull' || e === 'ai_attack'));
});

test('phase 2 manifestation vanishes when approached or lit, never attacks', () => {
  const { brain, events } = setup({ open: true });
  brain.setPhase(2);
  brain.manifestAt(10, 2, 10);
  run(brain, player(3, 2, { litMe: true }), 1.5);
  assert.equal(brain.state, 'dormant');
  assert.ok(events.some(([t, d]) => t === 'ai_vanish' && d.reason === 'light'));
  assert.ok(!events.some(([t]) => t === 'ai_attack'));
});
