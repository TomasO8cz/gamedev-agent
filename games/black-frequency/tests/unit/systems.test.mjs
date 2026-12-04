import { test } from 'node:test';
import assert from 'node:assert/strict';
import { Inventory } from '../../src/inventory/inventory.js';
import { Flashlight, LOW_BATTERY } from '../../src/inventory/flashlight.js';
import { RadioModel, LOCK_TIME } from '../../src/radio/radioModel.js';
import { SIGNALS } from '../../src/radio/signals.js';
import { Story } from '../../src/story/story.js';
import { CHAPTERS, ENDINGS } from '../../src/story/campaign.js';
import { HorrorDirector } from '../../src/director/director.js';
import { SaveSystem, MemoryStorage, SAVE_VERSION } from '../../src/save/saveSystem.js';
import { makeRng } from '../../src/core/rng.js';

test('inventory respects capacity and stack sizes', () => {
  const inv = new Inventory(3);
  assert.equal(inv.add('battery', 5), 5); // 2 slots (3 + 2)
  assert.equal(inv.slots.length, 2);
  assert.equal(inv.add('medkit', 3), 1); // only one slot left, stack 1
  assert.equal(inv.room('bottle'), 0);
  assert.equal(inv.remove('battery', 4), 4);
  assert.equal(inv.count('battery'), 1);
  const copy = new Inventory(3); copy.load(inv.toJSON());
  assert.deepEqual(copy.toJSON(), inv.toJSON());
});

test('flashlight drains, flickers when low, recharges and accepts a new battery', () => {
  const f = new Flashlight();
  f.level = 3;
  for (let i = 0; i < 1000; i++) f.update(0.1);
  assert.ok(f.battery < 100);
  f.battery = LOW_BATTERY - 5; f.on = true;
  const samples = Array.from({ length: 200 }, (_, i) => f.output(i * 0.013));
  assert.ok(Math.min(...samples) < Math.max(...samples) * 0.2, 'low battery must flicker');
  f.crank(2); assert.ok(f.battery > LOW_BATTERY - 5);
  f.replaceBattery(); assert.equal(f.battery, 100);
  f.battery = 0.01; f.on = true; f.update(1); assert.equal(f.on, false);
});

test('radio: tuning, console-only signals, discovery lock and triangulation by distance', () => {
  const story = new Story(); story.chapter = 2; story.flags.add('station_power');
  const r = new RadioModel(SIGNALS); r.on = true;
  r.tune(96.3);
  r.mode = 'portable';
  let res = r.update(0.1, story, 'station', 0, 0);
  assert.equal(res.sig, null, 'numbers station needs the console');
  r.mode = 'console';
  let found = null;
  for (let t = 0; t < LOCK_TIME + 0.3; t += 0.1) { res = r.update(0.1, story, 'station', 0, 0); if (res.discovered) found = res.discovered; }
  assert.equal(found?.id, 'numbers');
  r.tune(96.8); res = r.update(0.1, story, 'station', 0, 0);
  assert.ok(res.strength < 0.2);
  // triangulation
  story.chapter = 3; r.mode = 'portable'; r.tune(101.1);
  const tower = { x: 28 * 2 + 1, z: 12 * 2 + 1 };
  const far = r.update(0.1, story, 'forest', 2, 2).strength;
  const near = r.update(0.1, story, 'forest', tower.x - 3, tower.z).strength;
  assert.ok(near > 0.85 && far < near, `near ${near} far ${far}`);
  r.tune(200); assert.equal(r.freq, 110);
});

test('story events modify transmissions (variants)', () => {
  const story = new Story();
  const r = new RadioModel(SIGNALS);
  const em = SIGNALS.find((s) => s.id === 'emergency');
  story.chapter = 1; const a = r.linesFor(em, story, 'station')[0][1];
  story.chapter = 6; const b = r.linesFor(em, story, 'station')[0][1];
  assert.notEqual(a, b);
});

test('story: objectives complete, derived flags apply and chapters advance', () => {
  const s = new Story();
  const seen = [];
  s.onChange((t, d) => t === 'chapter' && seen.push(d.n));
  for (const f of ['entered_station', 'got_fuse', 'station_power', 'console_used']) s.set(f);
  assert.equal(s.chapter, 2);
  for (const f of ['sig_weather', 'sig_hale_log_1', 'sig_numbers']) s.set(f);
  assert.ok(s.has('c2_signals_done'));
  s.set('breaker_a'); s.set('breaker_b'); s.set('breaker_c');
  assert.ok(s.has('lab_power'));
  assert.deepEqual(seen, [2]);
  assert.ok(CHAPTERS.slice(1).every((c) => c.objectives.length >= 3));
});

test('endings depend on player actions', () => {
  const s = new Story(); const inv = new Inventory();
  const ok = () => Object.fromEntries(s.availableEndings(inv).map((e) => [e.id, e.ok]));
  s.set('fragments_done');
  assert.deepEqual(ok(), { silence: false, transmission: false, replacement: false, loop: true });
  inv.add('charges'); s.set('tape_destroyed');
  assert.equal(ok().silence, true);
  s.set('answered_signal');
  assert.equal(ok().transmission, false);
  for (const f of ['read_doc_hale_1', 'sig_hale_log_1', 'tape_played', 'read_doc_hale_3']) s.set(f);
  assert.equal(ok().transmission, true);
  const s2 = new Story(); const inv2 = new Inventory();
  s2.set('kept_copy_tape'); inv2.add('copy_tape');
  assert.equal(ENDINGS.replacement.requires(s2, inv2), true);
});

test('director: weighted, cooldowns, no category repeat, no events during a chase', () => {
  const d = new HorrorDirector({ rand: makeRng(4) });
  const ctx = { chapter: 3, zone: 'station', phase: 2, indoor: true, outdoor: false, notChase: true, lightsNear: true, powerOn: true, nearDoor: true, spot: true, inChase: false };
  const fired = [];
  for (let t = 0; t < 3000; t += 0.5) { const e = d.update(0.5, ctx); if (e) fired.push(e); }
  assert.ok(fired.length > 30, 'events fire over time: ' + fired.length);
  for (let i = 1; i < fired.length; i++) assert.notEqual(fired[i].category, fired[i - 1].category);
  const once = fired.filter((e) => e.id === 'radio_name');
  assert.ok(once.length <= 1);
  const d2 = new HorrorDirector({ rand: makeRng(4) });
  let n = 0; for (let t = 0; t < 600; t += 0.5) if (d2.update(0.5, { ...ctx, inChase: true })) n++;
  assert.equal(n, 0);
});

test('save system: round trip, backup fallback, migration and refusing newer saves', () => {
  const st = new MemoryStorage(); const ss = new SaveSystem(st);
  const data = (ch) => ({ story: { chapter: ch, zone: 'lab', flags: ['a'] }, player: { x: 1, z: 2 }, inventory: [{ id: 'battery', count: 2 }] });
  assert.ok(ss.write('slot1', data(3)).ok);
  assert.ok(ss.write('slot1', data(4)).ok);
  assert.equal(ss.read('slot1').data.story.chapter, 4);
  st.setItem('blackfrequency.save.slot1', '{"version": 2, "sto');
  const r = ss.read('slot1');
  assert.equal(r.ok, true); assert.equal(r.fromBackup, true); assert.equal(r.data.story.chapter, 3);
  st.setItem('blackfrequency.save.slot2', JSON.stringify({ ...data(2), version: 1, battery: 40 }));
  const m = ss.read('slot2');
  assert.equal(m.data.version, SAVE_VERSION); assert.equal(m.data.flashlight.battery, 40);
  st.setItem('blackfrequency.save.slot3', JSON.stringify({ ...data(2), version: 99 }));
  assert.equal(ss.read('slot3').ok, false);
  assert.equal(ss.latest().slot, 'slot1');
});

test('a full battery lasts at least 3 minutes even at the brightest level', async () => {
  const { DRAIN_PER_SEC } = await import('../../src/inventory/flashlight.js');
  assert.ok(100 / DRAIN_PER_SEC[3] >= 180, 'level 3 battery life');
  assert.ok(100 / DRAIN_PER_SEC[1] >= 540, 'level 1 battery life');
});

test('journal notes: hint after Hale\'s page, code after the numbers station, done after the cabinet', async () => {
  const { visibleNotes } = await import('../../src/story/campaign.js');
  const flags = new Set();
  const story = { has: (f) => flags.has(f) };
  assert.equal(visibleNotes(story).length, 0);
  flags.add('read_doc_hale_2');
  assert.deepEqual(visibleNotes(story).map((n) => n.id), ['code_hint']);
  flags.add('sig_numbers');
  const notes = visibleNotes(story);
  assert.deepEqual(notes.map((n) => n.id), ['cabinet_code']);
  assert.match(notes[0].text, /3108/);
  assert.equal(notes[0].isDone, false);
  flags.add('cabinet_open');
  assert.equal(visibleNotes(story)[0].isDone, true);
});
