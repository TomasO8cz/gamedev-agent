import { ITEMS } from '../inventory/items.js';
import { DOCUMENTS, visibleNotes } from '../story/campaign.js';
import { SIGNALS, FREQ_MIN, FREQ_MAX } from '../radio/signals.js';
import { QUALITY } from '../config/settings.js';

const esc = (s) => String(s).replace(/[&<>"]/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));

// DOM UI: HUD + a screen stack (game-ui-ux skill). Only the top screen takes input; every screen
// focuses a control when shown so keyboard and gamepad players are never stuck.
export class UI {
  constructor(root, game) {
    this.root = root; this.game = game;
    this.stack = [];
    root.insertAdjacentHTML('beforeend', `
      <div class="hud" hidden>
        <div class="crosshair"></div>
        <div class="prompt" hidden></div>
        <div class="objective"><div class="obj-chapter"></div><div class="obj-text"></div></div>
        <div class="meters">
          <div class="meter m-battery" title="Flashlight battery"><span>LIGHT</span><i></i></div>
          <div class="meter m-stamina"><span>STAMINA</span><i></i></div>
          <div class="meter m-breath"><span>BREATH</span><i></i></div>
        </div>
        <canvas class="minimap" aria-label="Map. Tap to enlarge."></canvas>
        <div class="miniradio" hidden><b class="mr-freq"></b><span class="mr-bars"></span></div>
        <button class="pausebtn focusable" data-act="pause" aria-label="Pause">II</button>
        <div class="toast"></div>
        <div class="debug" hidden></div>
        <div class="fps" hidden></div>
      </div>
      <div class="vignette"></div><div class="damage"></div><div class="grain"></div>
      <div class="hideview" hidden><div class="slits"></div><div class="hidehint">Hidden. Hold your breath if it comes close.</div><button class="hidebtn" data-act="unhide">Leave</button></div>
      <div class="subtitles"></div>
      <div class="chaptercard" hidden><small></small><h2></h2></div>
      <div class="fade"></div>
      <div class="screens"></div>
      <div class="rotate-hint">Turn your phone sideways for the best experience.<button data-act="dismiss-rotate">Play anyway</button></div>
    `);
    this.$ = (sel) => root.querySelector(sel);
    this.hud = this.$('.hud');
    this.screens = this.$('.screens');
    this.subs = this.$('.subtitles');
    root.addEventListener('click', (e) => {
      const b = e.target.closest('[data-act]');
      if (!b || b.disabled) return;
      this.game.audio.play('ui');
      this.handle(b.dataset.act, b);
    });
    this.subQueue = []; this.subT = 0;
    this.toastT = 0;
  }

  // ---- Screen stack -----------------------------------------------------------------------
  top() { return this.stack[this.stack.length - 1]; }
  push(name, html, opts = {}) {
    const el = document.createElement('div');
    el.className = 'screen screen-' + name + (opts.overlay ? ' overlay' : '');
    el.innerHTML = html;
    this.stack.forEach((s) => s.el.classList.add('covered'));
    this.screens.appendChild(el);
    this.stack.push({ name, el, opts });
    this.focusFirst(el);
    this.game.onScreensChanged();
    return el;
  }
  pop() {
    const s = this.stack.pop();
    if (s) { s.el.remove(); s.opts.onClose?.(); }
    const t = this.top();
    if (t) { t.el.classList.remove('covered'); this.focusFirst(t.el); }
    this.game.onScreensChanged();
  }
  closeAll() { while (this.stack.length) this.pop(); }
  replaceTop(name, html, opts) { if (this.stack.length) { const s = this.stack.pop(); s.el.remove(); } return this.push(name, html, opts); }
  isOpen(name) { return this.stack.some((s) => s.name === name); }
  focusFirst(el) {
    const f = el.querySelector('[autofocus]') || el.querySelector('.focusable:not([disabled]), button:not([disabled])');
    if (f) f.focus({ preventScroll: true });
  }
  // Gamepad / keyboard spatial navigation inside the top screen.
  navigate(dir) {
    const t = this.top(); if (!t) return;
    if (dir === 'back') { this.handle('back'); return; }
    const items = [...t.el.querySelectorAll('button:not([disabled]), input, select')].filter((b) => b.offsetParent !== null);
    const cur = document.activeElement && t.el.contains(document.activeElement) ? document.activeElement : null;
    if (dir === 'accept') {
      if (cur) { if (cur.tagName === 'INPUT' && cur.type === 'checkbox') { cur.checked = !cur.checked; cur.dispatchEvent(new Event('change', { bubbles: true })); } else cur.click(); }
      return;
    }
    if (cur && cur.tagName === 'INPUT' && cur.type === 'range' && (dir === 'left' || dir === 'right')) {
      cur.value = +cur.value + (dir === 'right' ? 1 : -1) * (+cur.step || 1); cur.dispatchEvent(new Event('input', { bubbles: true })); return;
    }
    if (cur && cur.tagName === 'SELECT' && (dir === 'left' || dir === 'right')) {
      cur.selectedIndex = Math.max(0, Math.min(cur.options.length - 1, cur.selectedIndex + (dir === 'right' ? 1 : -1)));
      cur.dispatchEvent(new Event('change', { bubbles: true })); return;
    }
    if (!cur) { items[0]?.focus(); return; }
    const r0 = cur.getBoundingClientRect();
    const cx = r0.left + r0.width / 2, cy = r0.top + r0.height / 2;
    let best = null, bd = Infinity;
    for (const b of items) {
      if (b === cur) continue;
      const r = b.getBoundingClientRect();
      const dx = r.left + r.width / 2 - cx, dy = r.top + r.height / 2 - cy;
      const ok = { up: dy < -4, down: dy > 4, left: dx < -4, right: dx > 4 }[dir];
      if (!ok) continue;
      const primary = dir === 'up' || dir === 'down' ? Math.abs(dy) : Math.abs(dx);
      const secondary = dir === 'up' || dir === 'down' ? Math.abs(dx) : Math.abs(dy);
      const score = primary + secondary * 2.5;
      if (score < bd) { bd = score; best = b; }
    }
    best?.focus();
    best?.scrollIntoView?.({ block: 'nearest' });
  }

  // ---- Actions ---------------------------------------------------------------------------
  handle(act, el) {
    const g = this.game;
    const t = this.top();
    switch (act) {
      case 'back':
        if (!t) { g.pause(); return; }
        if (t.opts.noBack) return;
        if (t.name === 'pause') { g.resume(); return; }
        this.pop(); if (!this.stack.length) g.resumeFromScreen(); return;
      case 'pause': g.pause(); return;
      case 'resume': g.resume(); return;
      case 'new': return g.confirmNewGame();
      case 'new-confirm': return g.newGame();
      case 'continue': return g.continueGame();
      case 'load-menu': return this.showSlots('load');
      case 'save-menu': return this.showSlots('save');
      case 'slot': return el.dataset.mode === 'save' ? g.saveToSlot(el.dataset.slot) : g.loadFromSlot(el.dataset.slot);
      case 'settings': return this.showSettings();
      case 'credits': return this.showCredits();
      case 'quit': return g.quitToMenu();
      case 'reload-checkpoint': return g.loadFromSlot('auto');
      case 'inv-select': return this.selectItem(+el.dataset.i);
      case 'inv-use': return g.useItem(el.dataset.id);
      case 'inv-inspect': return g.inspectItem(el.dataset.id);
      case 'inv-throw': this.closeAll(); g.resumeFromScreen(); return g.throwItem();
      case 'light-level': g.flashlight.cycleLevel(); return this.showInventory(true);
      case 'tab': return this.showJournal(el.dataset.tab);
      case 'doc': return this.showDocument(el.dataset.id, true);
      case 'rec': return g.playRecording(el.dataset.id);
      case 'radio-nudge': return g.radioNudge(+el.dataset.d);
      case 'radio-power': return g.radioPower();
      case 'radio-close': this.pop(); if (!this.stack.length) g.resumeFromScreen(); return;
      case 'key': return this.keypadKey(el.dataset.k);
      case 'choice': { const fn = this.choiceFn; this.choiceFn = null; this.pop(); g.resumeFromScreen(); fn?.(el.dataset.v); return; }
      case 'ending-continue': return g.endingContinue();
      case 'unhide': return g.unhide();
      case 'dismiss-rotate': this.root.classList.add('rotate-dismissed'); return;
      case 'fullscreen': return g.toggleFullscreen();
      case 'reset-settings': return g.resetSettings();
    }
  }

  // ---- Main menu & pause -------------------------------------------------------------------
  showMain(hasSave, endingsSeen) {
    this.closeAll();
    this.push('main', `
      <div class="title-wrap">
        <h1 class="title" data-text="BLACK FREQUENCY">BLACK FREQUENCY</h1>
        <p class="tagline">Something on the band knows your name.</p>
        <div class="menu">
          ${hasSave ? '<button class="focusable" data-act="continue" autofocus>Continue</button>' : ''}
          <button class="focusable" data-act="new" ${hasSave ? '' : 'autofocus'}>New Game</button>
          <button class="focusable" data-act="load-menu">Load Game</button>
          <button class="focusable" data-act="settings">Settings</button>
          <button class="focusable" data-act="credits">Credits</button>
          <button class="focusable" data-act="fullscreen">Fullscreen</button>
        </div>
        <p class="endings-seen">${endingsSeen.length ? 'Endings discovered: ' + endingsSeen.map(esc).join(' · ') : 'Headphones recommended. Play in the dark.'}</p>
      </div>`, { noBack: true });
  }
  showPause(story) {
    this.push('pause', `
      <div class="panel">
        <h2>Paused</h2><p class="muted">Chapter ${story.chapter}: ${esc(story.chapterDef.title)}</p>
        <div class="menu">
          <button class="focusable" data-act="resume" autofocus>Resume</button>
          <button class="focusable" data-act="tab" data-tab="objectives">Journal</button>
          <button class="focusable" data-act="save-menu">Save Game</button>
          <button class="focusable" data-act="load-menu">Load Game</button>
          <button class="focusable" data-act="settings">Settings</button>
          <button class="focusable" data-act="quit">Quit to Main Menu</button>
        </div>
      </div>`);
  }
  confirm(text, yesAct, yesLabel = 'Yes') {
    this.push('confirm', `<div class="panel"><p>${esc(text)}</p><div class="menu row"><button data-act="${yesAct}">${esc(yesLabel)}</button><button data-act="back" autofocus>Cancel</button></div></div>`);
  }
  showSlots(mode) {
    const list = this.game.saves.list();
    const label = { auto: 'Checkpoint (auto)', slot1: 'Slot 1', slot2: 'Slot 2', slot3: 'Slot 3' };
    const rows = list.filter((s) => mode === 'load' || s.slot !== 'auto').map((s) => `
      <button class="slot focusable" data-act="slot" data-mode="${mode}" data-slot="${s.slot}" ${mode === 'load' && s.empty ? 'disabled' : ''}>
        <b>${label[s.slot]}</b><span>${s.empty ? 'Empty' : `Chapter ${s.chapter} · ${esc(this.game.zoneName(s.zone))} · ${new Date(s.savedAt).toLocaleString()}`}</span>
      </button>`).join('');
    this.push('slots', `<div class="panel"><h2>${mode === 'save' ? 'Save Game' : 'Load Game'}</h2><div class="menu">${rows}<button data-act="back">Back</button></div></div>`);
  }
  showCredits() {
    this.push('credits', `<div class="panel credits"><h2>Credits</h2>
      <p><b>BLACK FREQUENCY</b></p>
      <p>Design, code, audio synthesis and writing: the Black Frequency team.</p>
      <p>Built with three.js (MIT licence) and the Web Audio API. Every model, texture and sound is generated in code.</p>
      <p>Thanks for listening.</p>
      <div class="menu"><button data-act="back" autofocus>Back</button></div></div>`);
  }
  showDeath(text) {
    this.closeAll();
    this.push('death', `<div class="panel death"><h2>${esc(text)}</h2><p class="muted">The static closes over you.</p>
      <div class="menu"><button data-act="reload-checkpoint" autofocus>Load last checkpoint</button><button data-act="quit">Main Menu</button></div></div>`, { noBack: true });
  }

  // ---- Settings ----------------------------------------------------------------------------
  showSettings() {
    const s = this.game.settings;
    const range = (k, label, min, max, step, fmt = (v) => v) => `<label class="set"><span>${label}</span><input type="range" data-k="${k}" min="${min}" max="${max}" step="${step}" value="${s[k]}"><output>${fmt(s[k])}</output></label>`;
    const check = (k, label) => `<label class="set"><span>${label}</span><input type="checkbox" data-k="${k}" ${s[k] ? 'checked' : ''}></label>`;
    const select = (k, label, opts) => `<label class="set"><span>${label}</span><select data-k="${k}">${opts.map(([v, l]) => `<option value="${v}" ${String(s[k]) === String(v) ? 'selected' : ''}>${l}</option>`).join('')}</select></label>`;
    const el = this.push('settings', `<div class="panel wide"><h2>Settings</h2><div class="settings-grid">
      <h3>Graphics</h3>
      ${select('quality', 'Graphics quality', Object.keys(QUALITY).map((q) => [q, q[0].toUpperCase() + q.slice(1)]))}
      ${range('resolutionScale', 'Resolution scale', 0.5, 1.5, 0.05, (v) => Math.round(v * 100) + '%')}
      ${select('fpsLimit', 'FPS limit', [[30, '30'], [60, '60'], [0, 'Unlimited (display refresh)']])}
      ${range('fov', 'Field of view', 55, 100, 1)}
      ${range('brightness', 'Brightness', 0.5, 3, 0.05)}
      ${check('motionBlur', 'Motion blur')}
      ${check('filmGrain', 'Film grain')}
      ${range('headBob', 'Head bob', 0, 1, 0.05)}
      <button class="set-btn" data-act="fullscreen">Toggle fullscreen</button>
      <h3>Controls</h3>
      ${range('touchSensitivity', 'Touch look sensitivity', 0.2, 3, 0.05)}
      ${range('mouseSensitivity', 'Mouse sensitivity', 0.2, 3, 0.05)}
      ${range('gamepadSensitivity', 'Gamepad sensitivity', 0.2, 3, 0.05)}
      ${check('invertY', 'Invert look Y')}
      ${check('leftHanded', 'Swap touch sides (left-handed)')}
      ${check('vibration', 'Vibration')}
      <h3>Audio &amp; Text</h3>
      ${range('master', 'Master volume', 0, 1, 0.05)}
      ${range('sfx', 'Effects volume', 0, 1, 0.05)}
      ${range('ambience', 'Ambience volume', 0, 1, 0.05)}
      ${range('voice', 'Radio volume', 0, 1, 0.05)}
      ${check('voices', 'Synthesized radio voices')}
      ${check('subtitles', 'Subtitles')}
      ${select('subtitleSize', 'Subtitle size', [['small', 'Small'], ['medium', 'Medium'], ['large', 'Large']])}
      <h3>Gameplay</h3>
      ${select('difficulty', 'Listener difficulty', [['easy', 'Easy'], ['normal', 'Normal'], ['hard', 'Hard']])}
      ${check('minimap', 'Minimap (tap it to enlarge)')}
      ${check('aiDebug', 'AI debug overlay')}
      ${check('showFps', 'Show FPS')}
      </div><div class="menu row"><button data-act="reset-settings">Reset to defaults</button><button data-act="back" autofocus>Done</button></div></div>`);
    el.addEventListener('input', (e) => this.onSetting(e));
    el.addEventListener('change', (e) => this.onSetting(e));
  }
  onSetting(e) {
    const k = e.target.dataset.k; if (!k) return;
    const s = this.game.settings;
    let v;
    if (e.target.type === 'checkbox') v = e.target.checked;
    else if (e.target.type === 'range') v = +e.target.value;
    else v = typeof s[k] === 'number' ? +e.target.value : e.target.value;
    s[k] = v;
    const out = e.target.parentElement.querySelector('output');
    if (out) out.textContent = k === 'resolutionScale' ? Math.round(v * 100) + '%' : v;
    this.game.applySettings();
  }

  // ---- HUD ---------------------------------------------------------------------------------
  showHud(on) { this.hud.hidden = !on; }
  setPrompt(text, device) {
    const p = this.$('.prompt');
    if (!text) { p.hidden = true; return; }
    p.hidden = false;
    const key = device === 'pad' ? 'Ⓐ' : device === 'touch' ? '' : 'E';
    p.innerHTML = (key ? `<kbd>${key}</kbd> ` : '') + esc(text.main) + (text.alt ? ` <span class="alt">${device === 'pad' ? '◀' : device === 'touch' ? '' : '<kbd>X</kbd>'} ${esc(text.alt)}</span>` : '');
  }
  setObjective(chapter, title, objectives) {
    this.$('.obj-chapter').textContent = `CHAPTER ${chapter} — ${title.toUpperCase()}`;
    const cur = objectives.find((o) => !o.done);
    this.$('.obj-text').textContent = cur ? cur.text : '';
  }
  setMeters(battery, stamina, breath, flashOn) {
    const set = (sel, v, show) => { const m = this.$(sel); m.querySelector('i').style.width = Math.max(0, v) + '%'; m.classList.toggle('hidden', !show); m.classList.toggle('low', v < 20); };
    set('.m-battery', battery, true);
    this.$('.m-battery').classList.toggle('off', !flashOn);
    set('.m-stamina', stamina, stamina < 99);
    set('.m-breath', breath, breath < 99);
  }
  setMiniRadio(on, freq, strength) {
    const m = this.$('.miniradio'); m.hidden = !on;
    if (!on) return;
    m.querySelector('.mr-freq').textContent = freq.toFixed(1) + ' MHz';
    const bars = Math.round(strength * 5);
    m.querySelector('.mr-bars').innerHTML = [1, 2, 3, 4, 5].map((i) => `<i class="${i <= bars ? 'on' : ''}" style="height:${4 + i * 3}px"></i>`).join('');
  }
  toast(text, secs = 3) { const t = this.$('.toast'); t.textContent = text; t.classList.add('show'); this.toastT = secs; }
  chapterCard(n, title) {
    const c = this.$('.chaptercard');
    c.querySelector('small').textContent = 'CHAPTER ' + n; c.querySelector('h2').textContent = title;
    c.hidden = false; c.classList.remove('anim'); void c.offsetWidth; c.classList.add('anim');
    clearTimeout(this.cardTimer); this.cardTimer = setTimeout(() => { c.hidden = true; }, 5200);
  }
  subtitle(speaker, text, secs) {
    this.subQueue.push({ speaker, text, secs: secs || Math.min(8, 2.2 + text.length * 0.055) });
  }
  clearSubtitles() { this.subQueue = []; this.subT = 0; this.subs.innerHTML = ''; }
  setDebug(on, info) { const d = this.$('.debug'); d.hidden = !on; if (on && info) d.innerHTML = Object.entries(info).map(([k, v]) => `<div><b>${esc(k)}</b> ${esc(v)}</div>`).join(''); }
  setFps(on, fps, extra = '') { const f = this.$('.fps'); f.hidden = !on; if (on) f.textContent = fps + ' FPS ' + extra; }
  flashDamage() { const d = this.$('.damage'); d.classList.remove('hit'); void d.offsetWidth; d.classList.add('hit'); }
  setVignette(health, hiding, holding, fear) {
    const v = this.$('.vignette');
    v.style.opacity = String(Math.min(1, 0.35 + (100 - health) / 140 + fear * 0.35 + (holding ? 0.25 : 0)));
    v.classList.toggle('blood', health < 50);
    this.$('.hideview').hidden = !hiding;
  }
  fade(to, ms = 600) {
    const f = this.$('.fade'); f.style.transition = `opacity ${ms}ms`; f.style.opacity = to ? '1' : '0';
    return new Promise((r) => setTimeout(r, ms));
  }
  update(dt) {
    if (this.toastT > 0 && (this.toastT -= dt) <= 0) this.$('.toast').classList.remove('show');
    if (this.subT > 0) { this.subT -= dt; if (this.subT <= 0) this.subs.innerHTML = ''; }
    if (this.subT <= 0 && this.subQueue.length) {
      const s = this.subQueue.shift();
      this.subT = s.secs;
      if (this.game.settings.subtitles) this.subs.innerHTML = `<p class="sub sub-${this.game.settings.subtitleSize}"><b>${esc(s.speaker)}:</b> ${esc(s.text)}</p>`;
      this.game.voice.speak(s.speaker, s.text);
    }
  }

  // ---- Inventory -----------------------------------------------------------------------------
  showInventory(refresh = false) {
    const g = this.game, inv = g.inventory, f = g.flashlight;
    const slots = Array.from({ length: inv.capacity }, (_, i) => {
      const s = inv.slots[i];
      return s ? `<button class="islot focusable" data-act="inv-select" data-i="${i}" style="--c:#${ITEMS[s.id].color.toString(16).padStart(6, '0')}"><i></i><span>${esc(ITEMS[s.id].name)}</span>${s.count > 1 ? `<b>×${s.count}</b>` : ''}</button>`
        : `<button class="islot empty" disabled></button>`;
    }).join('');
    const html = `<div class="panel wide inv"><h2>Inventory <small>${inv.slots.length}/${inv.capacity} slots</small></h2>
      <div class="inv-grid">${slots}</div>
      <div class="inv-detail"><p class="muted">Select an item.</p></div>
      <div class="flash-box"><b>Flashlight</b> <span class="bat">${Math.round(f.battery)}%</span> · Brightness ${f.level}/3
        <button data-act="light-level">Change brightness</button>
        <button class="crank" aria-label="Hold to crank-charge">Hold to crank (noisy)</button></div>
      <div class="menu row"><button data-act="back" autofocus>Close</button></div></div>`;
    const el = refresh && this.top()?.name === 'inventory' ? (this.top().el.innerHTML = html, this.top().el) : this.push('inventory', html);
    const crank = el.querySelector('.crank');
    const on = (e) => { e.preventDefault(); g.cranking = true; crank.classList.add('on'); };
    const off = () => { g.cranking = false; crank.classList.remove('on'); };
    crank.addEventListener('pointerdown', on); crank.addEventListener('pointerup', off); crank.addEventListener('pointerleave', off);
    crank.addEventListener('keydown', (e) => { if (e.key === 'Enter' || e.key === ' ') on(e); }); crank.addEventListener('keyup', off);
    if (this.selected != null && inv.slots[this.selected]) this.selectItem(this.selected);
    if (refresh) this.focusFirst(el);
  }
  selectItem(i) {
    this.selected = i;
    const s = this.game.inventory.slots[i]; if (!s) return;
    const d = ITEMS[s.id];
    const usable = ['battery', 'medical'].includes(d.kind) || d.plays;
    const el = this.top().el.querySelector('.inv-detail');
    el.innerHTML = `<h3>${esc(d.name)}</h3><p>${esc(d.desc)}</p><div class="menu row">
      ${usable ? `<button data-act="inv-use" data-id="${s.id}">${d.plays ? 'Play' : 'Use'}</button>` : ''}
      ${d.kind === 'throwable' ? '<button data-act="inv-throw">Throw now</button>' : ''}
      <button data-act="inv-inspect" data-id="${s.id}">Inspect</button></div>`;
    el.querySelector('button')?.focus();
  }
  refreshBattery() { const b = this.top()?.el.querySelector('.bat'); if (b) b.textContent = Math.round(this.game.flashlight.battery) + '%'; }

  showInspect(name, desc) {
    this.push('inspect', `<div class="inspect-ui"><h3>${esc(name)}</h3><p>${esc(desc)}</p><p class="muted">Drag to rotate</p><button data-act="back" autofocus>Close</button></div>`, { overlay: true });
  }

  // ---- Journal: objectives / documents / recordings ----------------------------------------
  showJournal(tab = 'objectives') {
    const g = this.game;
    let body = '';
    if (tab === 'objectives') {
      body = `<h3>Chapter ${g.story.chapter}: ${esc(g.story.chapterDef.title)}</h3><ul class="objs">${g.story.visibleObjectives().map((o) => `<li class="${o.done ? 'done' : ''}">${esc(o.text)}</li>`).join('')}</ul>`;
      const notes = visibleNotes(g.story);
      if (notes.length) body += `<h3>Notes</h3><ul class="objs notes">${notes.map((n) => `<li class="${n.isDone ? 'done' : ''}">${esc(n.text)}</li>`).join('')}</ul>`;
    } else if (tab === 'documents') {
      const read = Object.keys(DOCUMENTS).filter((id) => g.story.has('read_' + id));
      body = read.length ? `<div class="menu">${read.map((id) => `<button data-act="doc" data-id="${id}">${esc(DOCUMENTS[id].title)}</button>`).join('')}</div>` : '<p class="muted">No documents yet.</p>';
    } else {
      const recs = SIGNALS.filter((s) => s.recording && g.radio.discovered.has(s.id));
      body = recs.length ? `<div class="menu">${recs.map((s) => `<button data-act="rec" data-id="${s.id}">${s.freq.toFixed(1)} MHz — ${esc(s.lines[0][0])}</button>`).join('')}</div>` : '<p class="muted">No recordings yet. Tune the radio.</p>';
      if (g.story.has('tape_played')) body += `<p class="muted">Hale's tape is in your journal: <button data-act="rec" data-id="hale_tape">Replay Hale's tape</button></p>`;
    }
    const html = `<div class="panel wide"><h2>Journal</h2>
      <div class="tabs"><button data-act="tab" data-tab="objectives" class="${tab === 'objectives' ? 'sel' : ''}">Objectives</button><button data-act="tab" data-tab="documents" class="${tab === 'documents' ? 'sel' : ''}">Documents</button><button data-act="tab" data-tab="recordings" class="${tab === 'recordings' ? 'sel' : ''}">Recordings</button></div>
      <div class="journal-body">${body}</div><div class="menu row"><button data-act="back">Close</button></div></div>`;
    if (this.top()?.name === 'journal') { this.top().el.innerHTML = html; this.top().el.querySelector('.tabs .sel')?.focus(); } else this.push('journal', html);
  }
  showDocument(id, fromJournal = false) {
    const d = DOCUMENTS[id];
    this.push('document', `<div class="panel paper"><h2>${esc(d.title)}</h2><p class="muted">${esc(d.author)}</p><pre>${esc(d.body)}</pre><div class="menu row"><button data-act="back" autofocus>${fromJournal ? 'Back' : 'Close'}</button></div></div>`);
  }

  // ---- Radio -------------------------------------------------------------------------------
  showRadio() {
    const g = this.game;
    const el = this.push('radio', `<div class="radio-ui">
      <div class="radio-head"><b class="r-mode"></b><button class="r-pow" data-act="radio-power"></button><button data-act="radio-close" autofocus>Close</button></div>
      <div class="r-display"><span class="r-freq">--.-</span><small>MHz</small><div class="r-bars"></div></div>
      <div class="r-band"><div class="r-scale">${Array.from({ length: 11 }, (_, i) => `<span style="left:${i * 10}%">${FREQ_MIN + i * 5}</span>`).join('')}</div><div class="r-needle"></div></div>
      <p class="r-hint">Drag the band to tune. Hold a signal centred to record it.</p>
      <div class="r-buttons"><button data-act="radio-nudge" data-d="-1">◀◀ 1.0</button><button data-act="radio-nudge" data-d="-0.1">◀ 0.1</button><button data-act="radio-nudge" data-d="0.1">0.1 ▶</button><button data-act="radio-nudge" data-d="1">1.0 ▶▶</button></div>
      <div class="r-status"></div>
    </div>`, { overlay: true });
    const band = el.querySelector('.r-band');
    let id = null, lastX = 0;
    band.addEventListener('pointerdown', (e) => { id = e.pointerId; lastX = e.clientX; band.setPointerCapture(id); });
    band.addEventListener('pointermove', (e) => {
      if (e.pointerId !== id) return;
      const w = band.getBoundingClientRect().width;
      g.radio.tune(g.radio.freq + ((e.clientX - lastX) / w) * (FREQ_MAX - FREQ_MIN) * 0.35);
      lastX = e.clientX;
    });
    band.addEventListener('pointerup', () => { id = null; });
    this.updateRadio();
  }
  updateRadio(strength = 0, status = '') {
    const t = this.top(); if (!t || t.name !== 'radio') return;
    const g = this.game, r = g.radio, el = t.el;
    el.querySelector('.r-freq').textContent = r.on ? r.freq.toFixed(1) : '--.-';
    el.querySelector('.r-mode').textContent = r.mode === 'console' ? 'STATION CONSOLE (long-range antenna)' : 'PORTABLE RADIO';
    el.querySelector('.r-pow').textContent = r.on ? 'Turn off' : 'Turn on';
    el.querySelector('.r-needle').style.left = ((r.freq - FREQ_MIN) / (FREQ_MAX - FREQ_MIN) * 100) + '%';
    const bars = Math.round(strength * 8);
    el.querySelector('.r-bars').innerHTML = Array.from({ length: 8 }, (_, i) => `<i class="${i < bars ? 'on' : ''}"></i>`).join('');
    el.querySelector('.r-status').textContent = status;
    el.classList.toggle('off', !r.on);
  }

  // ---- Keypad / choices / endings ------------------------------------------------------------
  showKeypad(onSubmit) {
    this.keyCode = ''; this.keySubmit = onSubmit;
    this.push('keypad', `<div class="panel keypad"><h2>Cabinet lock</h2><div class="kp-display">____</div>
      <div class="kp-grid">${[1, 2, 3, 4, 5, 6, 7, 8, 9, 'C', 0, 'OK'].map((k) => `<button data-act="key" data-k="${k}" ${k === 1 ? 'autofocus' : ''}>${k}</button>`).join('')}</div>
      <div class="menu row"><button data-act="back">Step away</button></div></div>`);
  }
  keypadKey(k) {
    const el = this.top().el.querySelector('.kp-display');
    if (k === 'C') this.keyCode = '';
    else if (k === 'OK') { const ok = this.keySubmit(this.keyCode); if (!ok) { this.keyCode = ''; el.classList.add('bad'); setTimeout(() => el.classList.remove('bad'), 400); } return; }
    else if (this.keyCode.length < 4) { this.keyCode += k; this.game.audio.play('beep'); }
    el.textContent = (this.keyCode + '____').slice(0, 4);
  }
  showChoice(title, text, options, fn) {
    this.choiceFn = fn;
    this.push('choice', `<div class="panel choice"><h2>${esc(title)}</h2><p>${esc(text)}</p><div class="menu">${options.map((o, i) => `<button data-act="choice" data-v="${esc(o.v)}" ${i === 0 ? 'autofocus' : ''} ${o.disabled ? 'disabled' : ''}>${esc(o.label)}${o.note ? `<small>${esc(o.note)}</small>` : ''}</button>`).join('')}</div></div>`, { noBack: !options.some((o) => o.v === 'cancel') });
  }
  showEnding(e, seen) {
    this.closeAll();
    this.push('ending', `<div class="ending"><small>ENDING ${seen.length} OF 4 DISCOVERED</small><h1>${esc(e.title)}</h1>${e.text.map((p) => `<p>${esc(p)}</p>`).join('')}
      <div class="menu"><button data-act="ending-continue" autofocus>Continue</button></div></div>`, { noBack: true });
  }
}
