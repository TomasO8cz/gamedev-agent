// Full campaign run-through in a real browser build: all 7 chapters, all 4 endings, save/load.
// Drives the game through its own interaction framework (BF.interact = the same code path as
// pressing Use on an object), radio tuning and choices. Run: npm run build && npm run campaign
import { createRequire } from 'node:module';
import { fileURLToPath } from 'node:url';
import { join, dirname } from 'node:path';
const { chromium, devices } = createRequire(import.meta.url)('playwright');

const root = join(dirname(fileURLToPath(import.meta.url)), '../..');
const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader'] });
const page = await (await browser.newContext({ ...devices['Pixel 7 landscape'], deviceScaleFactor: 1 })).newPage();
const errors = [];
page.on('pageerror', (e) => errors.push(e.message));
page.on('console', (m) => { if (m.type() === 'error') errors.push(m.text()); });
await page.goto('file://' + join(root, 'dist/black-frequency.html'));
await page.waitForFunction(() => window.BF);

const log = [];
const check = (cond, msg) => { log.push((cond ? 'PASS ' : 'FAIL ') + msg); if (!cond) throw new Error('FAIL ' + msg); };
const ev = (fn, arg) => page.evaluate(fn, arg);
const st = () => ev(() => BF.state());
const adv = (s = 0.5) => ev((x) => { BF.game.player.health = 100; BF.advance(x); }, s);
const act = async (id, x, z, which = 'main') => { await ev(([id, x, z, w]) => { BF.closeScreens(); if (x !== undefined) BF.teleport(x, z); BF.interact(id, w); }, [id, x, z, which]); await adv(0.2); };
const waitZone = (zone) => page.waitForFunction((z) => BF.state().zone === z && !BF.game.busy, zone, { timeout: 8000 });
const tune = async (f, mode) => { await ev(([f, m]) => { BF.closeScreens(); BF.tune(f, m); }, [f, mode]); await adv(2.2); };
const chapter = async (n) => { await adv(0.3); const s = await st(); check(s.chapter === n, `reached chapter ${n} (now ${s.chapter})`); };
const waitScreen = (name, ms = 20000) => page.waitForFunction((n) => BF.state().screens.includes(n), name, { timeout: ms });

async function playthrough({ answer, keepTape }) {
  await ev(() => BF.game.newGame());
  await page.waitForFunction(() => BF.state().state === 'playing');
  await ev(() => { BF.game.settings.difficulty = 'easy'; BF.game.applySettings(false); });
  // Chapter 1
  await ev(() => BF.teleport(13, 11)); await adv(0.3);
  await act('doc_hale_1', 12, 11);
  await act('door_ctrl', 7, 8);
  check((await ev(() => BF.game.world.doors.door_ctrl.sealed)), 'control room stays locked without power');
  await act('generator', 21, 5);
  check(!(await st()).flags.includes('station_power'), 'generator needs a fuse');
  await act('fuse', 5, 11);
  await act('generator', 21, 5);
  check((await st()).flags.includes('station_power'), 'power restored');
  await act('door_ctrl', 7, 8);
  await act('console', 6, 4);
  await chapter(2);
  // Chapter 2
  for (const f of [72.4, 89.5, 96.3]) await tune(f, 'console');
  check((await st()).flags.includes('c2_signals_done'), 'found the three console transmissions');
  await act('cabinet', 13, 4);
  check(!(await ev(() => BF.keypad('1111'))), 'wrong cabinet code rejected');
  check(await ev(() => BF.keypad('3108')), 'cabinet code 3108 accepted');
  await ev(() => { BF.closeScreens(); BF.game.useItem('hale_tape'); });
  await page.waitForTimeout(1300); await adv(0.1);
  check((await st()).flags.includes('tape_played'), "Hale's tape played");
  await tune(93.7, 'portable');
  await waitScreen('choice');
  await ev((v) => BF.choose(v), answer ? 'yes' : 'no');
  await chapter(3);
  // Chapter 3
  await act('gate_forest', 14, 18);
  await waitZone('forest');
  await ev(() => { BF.teleport(27, 11); BF.tune(101.1, 'portable'); }); await adv(1.5);
  check((await st()).flags.includes('source_found'), 'triangulated the relay signal');
  await act('doc_hale_3', 5, 12);
  await act('wrench', 3, 12); await act('access_card', 5, 13);
  await act('tower', 27, 11);
  check((await st()).flags.includes('antenna_repaired'), 'antenna repaired');
  await act('gate_station', 14, 1);
  await waitZone('station');
  await chapter(4);
  // Chapter 4
  await act('hatch', 23, 11);
  await waitZone('lab');
  await adv(0.5);
  for (const [id, x] of [['breaker_a', 14], ['breaker_b', 16], ['breaker_c', 18]]) await act(id, x, 2);
  check((await st()).flags.includes('lab_power'), 'lab power restored by three breakers');
  await act('doc_security', 8, 2);
  await chapter(5);
  // Chapter 5
  await adv(0.5);
  await act('doc_hale_4', 25, 3);
  await act('ldoor_copy', 10, 7);
  check(await ev(() => BF.game.world.doors.ldoor_copy.sealed), 'recording booth sealed until 77.7 is heard');
  await tune(77.7, 'portable');
  check((await st()).flags.includes('copy_heard'), 'heard the copy on 77.7');
  await act('ldoor_copy', 10, 7);
  await act('copy_recorder', 12, 10);
  await waitScreen('choice', 15000);
  await ev((v) => BF.choose(v), keepTape ? 'keep' : 'destroy');
  await act('keycard', 6, 10);
  await act('charges', 20, 11);
  const inv = (await st()).inventory.map((i) => i.id);
  check(inv.includes('keycard_l2') && inv.includes('charges'), 'picked up keycard and charges (chapter-gated objects appeared)');
  await act('lab_ladder', 2, 2);
  await waitZone('station');
  await chapter(6);
  // Chapter 6
  await adv(0.5);
  check(!(await st()).flags.includes('station_power'), 'dead air: station power is out');
  await act('generator', 21, 5);
  for (const f of [64.2, 81.9, 107.5]) await tune(f, 'console');
  check((await st()).flags.includes('fragments_done'), 'recorded the three dead-air fragments');
  await act('hatch', 23, 11);
  await waitZone('lab');
  await chapter(7);
  // Chapter 7
  await adv(0.5);
  await act('ldoor_lobby', 24, 7);
  await act('elevator', 26, 10);
  await waitZone('zero');
  await act('doc_hale_5', 2, 13);
  await ev(() => BF.teleport(11, 3)); await adv(0.3);
  check((await st()).flags.includes('chamber_reached'), 'reached the transmitter chamber');
  const save = await ev(() => { BF.game.saveToSlot('slot3'); BF.closeScreens(); return BF.game.saves.read('slot3').ok; });
  check(save, 'manual save in chapter 7');
}

async function tryEnding(id, objId, expectOk) {
  await ev(() => BF.closeScreens());
  await act(objId, undefined, undefined);
  const screens = (await st()).screens;
  if (!expectOk) { check(!screens.includes('choice'), `ending ${id} correctly unavailable`); return; }
  check(screens.includes('choice'), `ending ${id} offered`);
  await ev(() => BF.choose('yes'));
  await adv(0.1);
  const s = await st();
  check(s.screens.includes('ending') && BF_ENDING(s) === id, `ending ${id} reached`);
}
const BF_ENDING = (s) => s.flags.includes('ending_chosen') && s.ending;

try {
  // Run A: answered the signal, kept the copy tape.
  await playthrough({ answer: true, keepTape: true });
  for (const [id, obj, ok] of [['silence', 'final_core', false], ['transmission', 'final_transmit', true]]) {
    if (!ok) { await tryEnding(id, obj, ok); continue; }
    await ev(() => BF.closeScreens()); await act(obj, 9, 3);
    await ev(() => BF.choose('yes'));
    const s = await ev(() => ({ ending: BF.game.story.ending, screens: BF.state().screens }));
    check(s.ending === id && s.screens.includes('ending'), `ending ${id} reached`);
    // Reload chapter 7 save for the next ending.
    await ev(() => BF.game.loadFromSlot('slot3')); await page.waitForFunction(() => BF.state().state === 'playing' && BF.state().zone === 'zero');
  }
  check((await st()).chapter === 7, 'save/load restores chapter 7 in Project Zero');
  await act('final_pod', 14, 3); await ev(() => BF.choose('yes'));
  check((await ev(() => BF.game.story.ending)) === 'replacement', 'ending replacement reached');
  await ev(() => BF.game.loadFromSlot('slot3')); await page.waitForFunction(() => BF.state().state === 'playing' && BF.state().zone === 'zero');
  await act('final_dial', 10, 4); await ev(() => BF.choose('yes'));
  check((await ev(() => BF.game.story.ending)) === 'loop', 'ending loop reached');

  // Run B: stayed silent, destroyed the tape -> Silence available, Transmission and Replacement denied.
  await playthrough({ answer: false, keepTape: false });
  await act('final_transmit', 9, 3);
  check(!(await st()).screens.includes('choice'), 'transmission denied without answering the signal');
  await act('final_pod', 14, 3);
  check(!(await st()).screens.includes('choice'), 'replacement denied after destroying the tape');
  await act('final_core', 12, 3); await ev(() => BF.choose('yes'));
  check((await ev(() => BF.game.story.ending)) === 'silence', 'ending silence reached');
  const profile = await ev(() => BF.game.profile.endings.slice().sort());
  check(profile.join(',') === 'loop,replacement,silence,transmission', 'all four endings recorded in the profile');
} catch (e) {
  log.push(String(e.stack || e));
}
await browser.close();
console.log(log.join('\n'));
console.log('page errors:', JSON.stringify(errors));
const failed = log.some((l) => !l.startsWith('PASS'));
console.log(failed || errors.length ? 'CAMPAIGN: FAIL' : `CAMPAIGN: PASS (${log.length} checks)`);
process.exit(failed || errors.length ? 1 : 0);
