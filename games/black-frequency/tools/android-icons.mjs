// Renders public/icon.svg into Android launcher PNGs (needs Playwright + Chromium).
import { createRequire } from 'node:module';
import { readFileSync } from 'node:fs';
const { chromium } = createRequire(import.meta.url)('playwright');
const svg = readFileSync(new URL('../public/icon.svg', import.meta.url), 'utf8');
const sizes = { mdpi: 48, hdpi: 72, xhdpi: 96, xxhdpi: 144, xxxhdpi: 192 };
const browser = await chromium.launch();
const page = await browser.newPage();
for (const [d, px] of Object.entries(sizes)) {
  for (const round of [false, true]) {
    await page.setViewportSize({ width: px, height: px });
    await page.setContent(`<body style="margin:0;background:transparent"><div style="width:${px}px;height:${px}px;overflow:hidden;border-radius:${round ? '50%' : '18%'}">${svg.replace('<svg ', `<svg width="${px}" height="${px}" `)}</div></body>`);
    const dir = new URL(`../android/app/src/main/res/mipmap-${d}/`, import.meta.url);
    await page.screenshot({ path: new URL(round ? 'ic_launcher_round.png' : 'ic_launcher.png', dir).pathname, omitBackground: true });
  }
}
await browser.close();
console.log('icons written');
