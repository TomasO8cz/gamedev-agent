// Smoke test: loads the built single-file game in a landscape phone emulation, starts a new game,
// walks through the opening, and checks rendering, errors, context-loss recovery and touch UI.
import { createRequire } from 'node:module';
const { chromium, devices } = createRequire(import.meta.url)('playwright');
import { fileURLToPath } from 'node:url';
import { join, dirname } from 'node:path';
import { mkdirSync } from 'node:fs';

const root = join(dirname(fileURLToPath(import.meta.url)), '../..');
const shots = process.env.SHOTS || join(root, 'dist/shots');
mkdirSync(shots, { recursive: true });
const browser = await chromium.launch({ args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader'] });
const ctx = await browser.newContext({ ...devices['Pixel 7 landscape'], deviceScaleFactor: 1 });
const page = await ctx.newPage();
const errors = [];
page.on('pageerror', (e) => errors.push(e.message));
page.on('console', (m) => { if (m.type() === 'error') errors.push(m.text()); });
await page.goto('file://' + join(root, 'dist/black-frequency.html'));
await page.waitForFunction(() => window.BF, null, { timeout: 20000 });
await page.waitForTimeout(800);
await page.screenshot({ path: join(shots, '01-menu.png') });
await page.tap('[data-act=new]');
await page.waitForFunction(() => BF.state().state === 'playing', null, { timeout: 10000 });
await page.waitForTimeout(1800);
await page.screenshot({ path: join(shots, '02-arrival.png') });
const s1 = await page.evaluate(() => BF.state());
// Drive the joystick forward for 2 seconds.
const vp = page.viewportSize();
const sx = vp.width * 0.18, sy = vp.height * 0.7;
const cdp = await ctx.newCDPSession(page);
const tp = (type, pts) => cdp.send('Input.dispatchTouchEvent', { type, touchPoints: pts });
await tp('touchStart', [{ x: sx, y: sy, id: 1 }]);
for (let i = 1; i <= 10; i++) { await tp('touchMove', [{ x: sx, y: sy - i * 5, id: 1 }]); await page.waitForTimeout(20); }
await page.waitForTimeout(2000);
await tp('touchEnd', []);
const s2 = await page.evaluate(() => BF.state());
// Teleport inside the hall, look around.
await page.evaluate(() => { BF.teleport(13, 11, 0); });
await page.waitForTimeout(800);
await page.screenshot({ path: join(shots, '03-hall.png') });
await page.evaluate(() => { BF.teleport(6, 5, 0); BF.game.story.set('station_power'); });
await page.waitForTimeout(800);
await page.screenshot({ path: join(shots, '04-control.png') });
await page.evaluate(() => { BF.game.renderer.forceContextLoss(); });
await page.waitForTimeout(300);
await page.evaluate(() => { BF.game.renderer.forceContextRestore(); });
await page.waitForTimeout(800);
await page.screenshot({ path: join(shots, '05-restored.png') });
const s3 = await page.evaluate(() => BF.state());
await browser.close();
const result = { moved: Math.hypot(s2.x - s1.x, s2.z - s1.z).toFixed(2), draws: s3.draws, triangles: s3.triangles, fps: s3.fps, chapter: s3.chapter, errors };
console.log(JSON.stringify(result, null, 2));
process.exit(errors.length || +result.moved < 1 ? 1 : 0);
