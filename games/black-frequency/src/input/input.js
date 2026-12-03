// Unified input (input-systems skill): gameplay reads named actions, never raw keys.
// Sources: keyboard + mouse (pointer lock), Gamepad API, and on-screen touch controls.
const KEYMAP = {
  KeyW: 'forward', ArrowUp: 'forward', KeyS: 'back', ArrowDown: 'back', KeyA: 'left', ArrowLeft: 'left', KeyD: 'right', ArrowRight: 'right',
  ShiftLeft: 'sprint', ShiftRight: 'sprint', KeyC: 'crouch', ControlLeft: 'crouch', KeyE: 'interact', KeyX: 'alt',
  KeyF: 'flashlight', KeyB: 'brightness', KeyR: 'radio', Tab: 'inventory', KeyI: 'inventory', KeyJ: 'journal', KeyQ: 'breath',
  KeyG: 'throw', KeyH: 'crank', Escape: 'pause', KeyP: 'pause', Backquote: 'debug',
};
const EDGE = new Set(['interact', 'alt', 'flashlight', 'brightness', 'radio', 'inventory', 'journal', 'throw', 'pause', 'crouch', 'debug', 'sprintToggle', 'crouchToggle']);

export function radialDeadzone(x, y, dead = 0.18) {
  const m = Math.hypot(x, y);
  if (m <= dead) return [0, 0];
  const s = Math.min((m - dead) / (1 - dead), 1);
  return [(x / m) * s, (y / m) * s];
}

export class Input {
  constructor(canvas) {
    this.canvas = canvas;
    this.keys = new Set();
    this.edges = new Set();
    this.touchHeld = new Set();
    this.look = { dx: 0, dy: 0 };
    this.touchMove = { x: 0, y: 0 };
    this.padMove = { x: 0, y: 0 };
    this.padLook = { x: 0, y: 0 };
    this.lastDevice = matchMedia('(pointer: coarse)').matches ? 'touch' : 'kbm';
    this.sprintToggled = false; this.crouchToggled = false;
    this.padPrev = [];
    this.uiNav = [];
    this.pointerLocked = false;
    this.gameplayActive = false;
    this.sens = { mouse: 1, touch: 1, pad: 1, invertY: false };

    addEventListener('keydown', (e) => {
      if (e.code === 'Tab') e.preventDefault();
      this.lastDevice = 'kbm';
      const a = KEYMAP[e.code];
      if (!e.repeat) {
        if (a) { this.keys.add(a); if (EDGE.has(a)) this.edges.add(a); }
        const nav = { ArrowUp: 'up', ArrowDown: 'down', ArrowLeft: 'left', ArrowRight: 'right', Enter: 'accept', Space: 'accept', Escape: 'back', Backspace: 'back' }[e.code];
        if (nav) this.uiNav.push(nav);
      }
    });
    addEventListener('keyup', (e) => { const a = KEYMAP[e.code]; if (a) this.keys.delete(a); });
    addEventListener('blur', () => { this.keys.clear(); this.touchHeld.clear(); });
    canvas.addEventListener('mousedown', () => {
      if (this.lastDevice === 'touch') return;
      if (this.gameplayActive && !this.pointerLocked) canvas.requestPointerLock?.();
    });
    document.addEventListener('pointerlockchange', () => { this.pointerLocked = document.pointerLockElement === canvas; });
    addEventListener('mousemove', (e) => {
      if (!this.pointerLocked) return;
      this.lastDevice = 'kbm';
      this.look.dx += e.movementX * 0.0022 * this.sens.mouse;
      this.look.dy += e.movementY * 0.0022 * this.sens.mouse * (this.sens.invertY ? -1 : 1);
    });
    addEventListener('mousedown', (e) => { if (this.pointerLocked && e.button === 0) this.edges.add('interact'); if (this.pointerLocked && e.button === 2) this.edges.add('flashlight'); });
    addEventListener('contextmenu', (e) => e.preventDefault());
  }

  held(a) {
    if (a === 'sprint') return this.keys.has('sprint') || this.touchHeld.has('sprint') || this.sprintToggled || this.padHeld?.sprint;
    if (a === 'crouch') return this.crouchToggled;
    return this.keys.has(a) || this.touchHeld.has(a) || !!this.padHeld?.[a];
  }
  pressed(a) { return this.edges.has(a); }
  press(a) { this.edges.add(a); }
  hold(a, on) { if (on) this.touchHeld.add(a); else this.touchHeld.delete(a); }
  addTouchLook(dx, dy) {
    this.lastDevice = 'touch';
    this.look.dx += dx * 0.0042 * this.sens.touch;
    this.look.dy += dy * 0.0042 * this.sens.touch * (this.sens.invertY ? -1 : 1);
  }

  // Polls the gamepad; call once per frame before reading actions.
  poll(dt) {
    const pads = navigator.getGamepads ? navigator.getGamepads() : [];
    const pad = [...pads].find((p) => p && p.connected);
    this.padHeld = {};
    this.padMove.x = this.padMove.y = 0;
    if (!pad) return;
    const b = (i) => !!pad.buttons[i]?.pressed;
    const [mx, my] = radialDeadzone(pad.axes[0] || 0, pad.axes[1] || 0);
    const [lx, ly] = radialDeadzone(pad.axes[2] || 0, pad.axes[3] || 0, 0.15);
    const any = mx || my || lx || ly || pad.buttons.some((x) => x.pressed);
    if (any) this.lastDevice = 'pad';
    this.padMove.x = mx; this.padMove.y = -my;
    // Response curve on look for fine aim near centre, scaled by dt (sticks are a rate).
    const curve = (v) => Math.sign(v) * Math.pow(Math.abs(v), 1.6);
    this.look.dx += curve(lx) * 2.6 * dt * this.sens.pad;
    this.look.dy += curve(ly) * 2.0 * dt * this.sens.pad * (this.sens.invertY ? -1 : 1);
    const map = { 0: 'interact', 1: 'crouch', 2: 'flashlight', 3: 'radio', 9: 'pause', 8: 'inventory', 5: 'throw', 12: 'journal', 13: 'brightness', 14: 'alt' };
    pad.buttons.forEach((btn, i) => {
      const was = this.padPrev[i];
      if (btn.pressed && !was) {
        if (map[i]) this.edges.add(map[i]);
        const nav = { 12: 'up', 13: 'down', 14: 'left', 15: 'right', 0: 'accept', 1: 'back', 9: 'back' }[i];
        if (nav) this.uiNav.push(nav);
        if (i === 10) this.sprintToggled = !this.sprintToggled; // L3 toggles sprint
      }
      this.padPrev[i] = btn.pressed;
    });
    this.padHeld.sprint = b(6);
    this.padHeld.breath = b(4);
    this.padHeld.crank = b(7) && b(4);
    if (Math.abs(pad.axes[1] || 0) > 0.6 && !this.navHeldY) { this.uiNav.push((pad.axes[1] > 0) ? 'down' : 'up'); this.navHeldY = true; }
    if (Math.abs(pad.axes[1] || 0) < 0.3) this.navHeldY = false;
  }

  move() {
    let x = 0, y = 0;
    if (this.keys.has('forward')) y += 1; if (this.keys.has('back')) y -= 1;
    if (this.keys.has('right')) x += 1; if (this.keys.has('left')) x -= 1;
    const km = Math.hypot(x, y); if (km > 1) { x /= km; y /= km; }
    x += this.touchMove.x + this.padMove.x; y += this.touchMove.y + this.padMove.y;
    const m = Math.hypot(x, y); if (m > 1) { x /= m; y /= m; }
    return { x, y };
  }
  takeLook() { const l = { ...this.look }; this.look.dx = this.look.dy = 0; return l; }
  takeNav() { const n = this.uiNav; this.uiNav = []; return n; }
  endFrame() { this.edges.clear(); }
  clearAll() { this.edges.clear(); this.keys.clear(); this.touchHeld.clear(); this.look.dx = this.look.dy = 0; this.uiNav = []; this.touchMove.x = this.touchMove.y = 0; }
}

// On-screen touch controls: floating stick on the left, drag-to-look on the right, thumb buttons.
export class TouchControls {
  constructor(root, input) {
    this.input = input;
    this.el = document.createElement('div');
    this.el.className = 'touch';
    this.el.innerHTML = `
      <div class="t-zone t-move"></div><div class="t-zone t-look"></div>
      <div class="stick" hidden><div class="knob"></div></div>
      <div class="t-btns">
        <button class="tb tb-interact" data-a="interact" hidden><span class="tb-label">Use</span></button>
        <button class="tb tb-alt" data-a="alt" hidden><span class="tb-label">Lock</span></button>
        <button class="tb tb-crouch" data-toggle="crouch" aria-label="Crouch">${icon('crouch')}</button>
        <button class="tb tb-sprint" data-toggle="sprint" aria-label="Sprint">${icon('sprint')}</button>
        <button class="tb tb-breath" data-hold="breath" aria-label="Hold breath">${icon('breath')}</button>
        <button class="tb tb-throw" data-a="throw" aria-label="Throw" hidden>${icon('throw')}</button>
        <button class="tb tb-light" data-a="flashlight" aria-label="Flashlight">${icon('light')}</button>
        <button class="tb tb-radio" data-a="radio" aria-label="Radio">${icon('radio')}</button>
        <button class="tb tb-bag" data-a="inventory" aria-label="Inventory">${icon('bag')}</button>
      </div>`;
    root.appendChild(this.el);
    this.stick = this.el.querySelector('.stick'); this.knob = this.el.querySelector('.knob');
    this.moveId = null; this.lookId = null;
    const mz = this.el.querySelector('.t-move'), lz = this.el.querySelector('.t-look');
    const R = 56;
    mz.addEventListener('pointerdown', (e) => {
      if (this.moveId !== null) return;
      this.moveId = e.pointerId; this.ox = e.clientX; this.oy = e.clientY;
      mz.setPointerCapture(e.pointerId);
      this.stick.hidden = false; this.stick.style.left = (e.clientX - 60) + 'px'; this.stick.style.top = (e.clientY - 60) + 'px';
      this.knob.style.transform = 'translate(0px,0px)';
      input.lastDevice = 'touch';
    });
    mz.addEventListener('pointermove', (e) => {
      if (e.pointerId !== this.moveId) return;
      let dx = e.clientX - this.ox, dy = e.clientY - this.oy;
      const m = Math.hypot(dx, dy); if (m > R) { dx = dx / m * R; dy = dy / m * R; }
      this.knob.style.transform = `translate(${dx}px,${dy}px)`;
      const [x, y] = radialDeadzone(dx / R, -dy / R, 0.15);
      input.touchMove.x = x; input.touchMove.y = y;
    });
    const endMove = (e) => { if (e.pointerId !== this.moveId) return; this.moveId = null; this.stick.hidden = true; input.touchMove.x = input.touchMove.y = 0; };
    mz.addEventListener('pointerup', endMove); mz.addEventListener('pointercancel', endMove);
    lz.addEventListener('pointerdown', (e) => { if (this.lookId !== null) return; this.lookId = e.pointerId; this.lx = e.clientX; this.ly = e.clientY; lz.setPointerCapture(e.pointerId); });
    lz.addEventListener('pointermove', (e) => {
      if (e.pointerId !== this.lookId) return;
      input.addTouchLook(e.clientX - this.lx, e.clientY - this.ly); this.lx = e.clientX; this.ly = e.clientY;
    });
    const endLook = (e) => { if (e.pointerId === this.lookId) this.lookId = null; };
    lz.addEventListener('pointerup', endLook); lz.addEventListener('pointercancel', endLook);

    for (const b of this.el.querySelectorAll('.tb')) {
      b.addEventListener('pointerdown', (e) => {
        e.preventDefault(); input.lastDevice = 'touch';
        if (b.dataset.a) input.press(b.dataset.a);
        if (b.dataset.hold) { input.hold(b.dataset.hold, true); b.classList.add('on'); }
        if (b.dataset.toggle === 'sprint') { input.sprintToggled = !input.sprintToggled; if (input.sprintToggled) input.crouchToggled = false; }
        if (b.dataset.toggle === 'crouch') { input.crouchToggled = !input.crouchToggled; if (input.crouchToggled) input.sprintToggled = false; }
        navigator.vibrate?.(8);
      });
      const up = () => { if (b.dataset.hold) { input.hold(b.dataset.hold, false); b.classList.remove('on'); } };
      b.addEventListener('pointerup', up); b.addEventListener('pointercancel', up); b.addEventListener('pointerleave', up);
    }
  }
  show(on) { this.el.hidden = !on; if (!on) { this.input.touchMove.x = this.input.touchMove.y = 0; this.moveId = this.lookId = null; this.stick.hidden = true; } }
  setInteract(label, altLabel) {
    const bi = this.el.querySelector('.tb-interact'), ba = this.el.querySelector('.tb-alt');
    bi.hidden = !label; if (label) bi.querySelector('.tb-label').textContent = label;
    ba.hidden = !altLabel; if (altLabel) ba.querySelector('.tb-label').textContent = altLabel;
  }
  setState({ sprint, crouch, light, radio, throwable }) {
    this.el.querySelector('.tb-sprint').classList.toggle('on', !!sprint);
    this.el.querySelector('.tb-crouch').classList.toggle('on', !!crouch);
    this.el.querySelector('.tb-light').classList.toggle('on', !!light);
    this.el.querySelector('.tb-radio').classList.toggle('on', !!radio);
    this.el.querySelector('.tb-throw').hidden = !throwable;
  }
}

export function icon(name) {
  const p = {
    crouch: '<path d="M12 4a2 2 0 1 1 0 4 2 2 0 0 1 0-4zm-3 6h5l2 4h3v2h-4l-1.5-3-1.5 3 2 4h-2.5l-3-6z"/>',
    sprint: '<path d="M13 3a2 2 0 1 1 0 4 2 2 0 0 1 0-4zM8 21l2-6-2-2 1-5 4 1 2 3h3v2h-4l-1.5-2-.5 3 2 2-1 4z"/>',
    breath: '<path d="M4 12h9a3 3 0 1 0-3-3M4 16h12a3 3 0 1 1-3 3M4 8h4"/>',
    throw: '<path d="M10 3h4v3l2 3v11H8V9l2-3z"/>',
    light: '<path d="M7 3h10l-2 7v11H9V10z M12 13v3"/>',
    radio: '<path d="M4 9h16v11H4z M7 9l9-5 M8 13h3 M15 14a2 2 0 1 0 0 .1"/>',
    bag: '<path d="M5 8h14l-1 13H6z M9 8a3 3 0 0 1 6 0"/>',
  }[name];
  return `<svg viewBox="0 0 24 24" width="26" height="26" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linejoin="round" stroke-linecap="round">${p}</svg>`;
}
