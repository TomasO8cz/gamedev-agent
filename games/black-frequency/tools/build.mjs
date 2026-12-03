// Builds dist/black-frequency.html: one self-contained file (three.js + game + CSS inlined),
// playable offline. Also writes dist/pwa/ (index.html + manifest + service worker + icon)
// for hosting on any static HTTPS host so the game installs to a phone home screen.
import { build } from 'esbuild';
import { readFileSync, writeFileSync, mkdirSync, copyFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';

const root = join(dirname(fileURLToPath(import.meta.url)), '..');
const out = await build({
  entryPoints: [join(root, 'src/main.js')], bundle: true, format: 'esm', minify: true, write: false,
  target: ['es2020', 'safari15'], legalComments: 'none', logLevel: 'warning',
});
const js = out.outputFiles[0].text.replace(/<\/script/gi, '<\\/script');
const css = readFileSync(join(root, 'src/styles.css'), 'utf8');
const tpl = readFileSync(join(root, 'index.html'), 'utf8');
const page = (manifest) => tpl.replace('<!--MANIFEST-->', manifest).replace('/*STYLES*/', () => css).replace('/*SCRIPT*/', () => js);
mkdirSync(join(root, 'dist/pwa'), { recursive: true });
writeFileSync(join(root, 'dist/black-frequency.html'), page(''));
writeFileSync(join(root, 'dist/pwa/index.html'), page('<link rel="manifest" href="manifest.webmanifest"><link rel="icon" href="icon.svg"><link rel="apple-touch-icon" href="icon.svg">'));
for (const f of ['manifest.webmanifest', 'sw.js', 'icon.svg']) copyFileSync(join(root, 'public', f), join(root, 'dist/pwa', f));
const kb = (Buffer.byteLength(page('')) / 1024).toFixed(0);
console.log(`dist/black-frequency.html ${kb} KB, dist/pwa/ ready`);
