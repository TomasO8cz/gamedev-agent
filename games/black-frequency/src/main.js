import { Game } from './game.js';

// Entry point. Errors are shown on screen so testers on phones can report them.
function showError(msg) {
  let el = document.querySelector('.fatal');
  if (!el) { el = document.createElement('div'); el.className = 'fatal'; document.body.appendChild(el); }
  el.textContent = 'Something went wrong: ' + msg;
}
addEventListener('error', (e) => showError(e.message));
addEventListener('unhandledrejection', (e) => showError(String(e.reason?.message || e.reason)));

try {
  const probe = document.createElement('canvas');
  if (!(probe.getContext('webgl2') || probe.getContext('webgl'))) throw new Error('This device or browser does not support WebGL.');
  new Game(document.getElementById('app'));
} catch (e) {
  showError(e.message);
}

if ('serviceWorker' in navigator && location.protocol === 'https:' && location.hostname !== 'localhost' && !location.hostname.endsWith('claude.ai') && document.querySelector('link[rel=manifest]')) {
  navigator.serviceWorker.register('./sw.js').catch(() => {});
}
