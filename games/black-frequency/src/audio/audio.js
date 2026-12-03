// Procedural WebAudio engine (audio-design skill): buses for SFX / ambience / voice under a
// master with a limiter, sliders squared before use, pooled one-shots, positional sounds.
// Every sound is synthesised: no audio files to download.
export class AudioEngine {
  constructor() {
    this.ctx = null;
    this.enabled = false;
    this.levels = { master: 0.9, sfx: 0.9, ambience: 0.8, voice: 1.0 };
    this.active = 0;
  }
  // Must be called from a user gesture (mobile autoplay policy).
  unlock() {
    if (this.ctx) { if (this.ctx.state === 'suspended') this.ctx.resume(); return; }
    const AC = window.AudioContext || window.webkitAudioContext;
    if (!AC) return;
    const ctx = this.ctx = new AC();
    this.master = ctx.createGain();
    const limiter = ctx.createDynamicsCompressor();
    limiter.threshold.value = -6; limiter.ratio.value = 12; limiter.attack.value = 0.003; limiter.release.value = 0.25;
    this.master.connect(limiter).connect(ctx.destination);
    this.bus = {};
    for (const b of ['sfx', 'ambience', 'voice']) { this.bus[b] = ctx.createGain(); this.bus[b].connect(this.master); }
    this.noiseBuf = this.makeNoise(2, 'white');
    this.brownBuf = this.makeNoise(3, 'brown');
    this.setupAmbience();
    this.setupRadio();
    this.setupHeart();
    this.applyLevels();
    this.enabled = true;
  }
  makeNoise(seconds, kind) {
    const len = this.ctx.sampleRate * seconds;
    const buf = this.ctx.createBuffer(1, len, this.ctx.sampleRate);
    const d = buf.getChannelData(0);
    let last = 0;
    for (let i = 0; i < len; i++) {
      const w = Math.random() * 2 - 1;
      if (kind === 'brown') { last = (last + 0.02 * w) / 1.02; d[i] = last * 3.5; } else d[i] = w;
    }
    return buf;
  }
  setLevels(l) { Object.assign(this.levels, l); this.applyLevels(); }
  applyLevels() {
    if (!this.ctx) return;
    const t = this.ctx.currentTime;
    const sq = (v) => v * v; // perceptual taper
    this.master.gain.setTargetAtTime(sq(this.levels.master), t, 0.05);
    this.bus.sfx.gain.setTargetAtTime(sq(this.levels.sfx), t, 0.05);
    this.bus.ambience.gain.setTargetAtTime(sq(this.levels.ambience), t, 0.05);
    this.bus.voice.gain.setTargetAtTime(sq(this.levels.voice), t, 0.05);
  }
  suspend() { this.ctx?.suspend(); }
  resume() { this.ctx?.resume(); }

  // ---- Continuous layers ----------------------------------------------------------------
  loopNoise(buf, filterType, freq, q, bus) {
    const src = this.ctx.createBufferSource(); src.buffer = buf; src.loop = true;
    const f = this.ctx.createBiquadFilter(); f.type = filterType; f.frequency.value = freq; f.Q.value = q;
    const g = this.ctx.createGain(); g.gain.value = 0;
    src.connect(f).connect(g).connect(bus); src.start();
    return { src, f, g };
  }
  setupAmbience() {
    const ctx = this.ctx;
    this.droneGain = ctx.createGain(); this.droneGain.gain.value = 0;
    const lp = ctx.createBiquadFilter(); lp.type = 'lowpass'; lp.frequency.value = 220;
    this.drones = [43.65, 44.1, 65.4].map((f) => { const o = ctx.createOscillator(); o.type = 'sawtooth'; o.frequency.value = f; o.connect(lp); o.start(); return o; });
    lp.connect(this.droneGain).connect(this.bus.ambience);
    this.rain = this.loopNoise(this.noiseBuf, 'lowpass', 2200, 0.3, this.bus.ambience);
    this.wind = this.loopNoise(this.brownBuf, 'bandpass', 400, 0.6, this.bus.ambience);
    this.hum = ctx.createOscillator(); this.hum.type = 'square'; this.hum.frequency.value = 50;
    const hf = ctx.createBiquadFilter(); hf.type = 'lowpass'; hf.frequency.value = 160;
    this.humGain = ctx.createGain(); this.humGain.gain.value = 0;
    this.hum.connect(hf).connect(this.humGain).connect(this.bus.ambience); this.hum.start();
  }
  setAmbience({ drone = 0.15, rain = 0, wind = 0, hum = 0, indoor = false, tension = 0 }) {
    if (!this.ctx) return;
    const t = this.ctx.currentTime;
    this.droneGain.gain.setTargetAtTime(drone * (0.6 + tension * 0.8), t, 1.5);
    this.drones[2].frequency.setTargetAtTime(65.4 + tension * 8, t, 2);
    this.rain.g.gain.setTargetAtTime(rain * (indoor ? 0.18 : 0.5), t, 0.8);
    this.rain.f.frequency.setTargetAtTime(indoor ? 500 : 2400, t, 0.5);
    this.wind.g.gain.setTargetAtTime(wind * (indoor ? 0.15 : 0.6), t, 1.2);
    this.wind.f.frequency.setTargetAtTime(300 + Math.sin(t * 0.3) * 120, t, 2);
    this.humGain.gain.setTargetAtTime(hum * 0.05, t, 0.5);
  }

  setupRadio() {
    this.static = this.loopNoise(this.noiseBuf, 'bandpass', 2600, 0.7, this.bus.voice);
    const ctx = this.ctx;
    this.tone = ctx.createOscillator(); this.tone.type = 'sine'; this.tone.frequency.value = 880;
    this.toneGain = ctx.createGain(); this.toneGain.gain.value = 0;
    this.tone.connect(this.toneGain).connect(this.bus.voice); this.tone.start();
  }
  // level 0..1 of static; signal 0..1; kind for the carrier character.
  setRadio(on, staticLevel, signal, kind) {
    if (!this.ctx) return;
    const t = this.ctx.currentTime;
    this.static.g.gain.setTargetAtTime(on ? staticLevel * 0.35 : 0, t, 0.05);
    this.static.f.frequency.setTargetAtTime(1800 + staticLevel * 2000, t, 0.1);
    let tone = 0;
    if (on && signal > 0.05) {
      if (kind === 'beacon') tone = (Math.floor(t * 1.5) % 2 === 0 && (t * 1.5) % 1 < 0.2) ? signal * 0.12 : 0;
      else if (kind === 'numbers') tone = (t % 1.2 < 0.12) ? signal * 0.08 : 0;
      else if (kind === 'fragment' || kind === 'unknown') { tone = signal * 0.04; this.tone.frequency.setTargetAtTime(110 + Math.sin(t * 3) * 30, t, 0.05); }
      if (kind !== 'fragment' && kind !== 'unknown') this.tone.frequency.setTargetAtTime(kind === 'beacon' ? 1200 : 660, t, 0.02);
    }
    this.toneGain.gain.setTargetAtTime(tone, t, 0.02);
  }

  setupHeart() { this.heartT = 0; this.heartRate = 0; }
  heartbeat(dt, intensity) {
    if (!this.ctx || intensity <= 0.05) { this.heartT = 0; return; }
    this.heartT -= dt;
    if (this.heartT <= 0) {
      this.heartT = 1.1 - intensity * 0.6;
      this.thump(0.5 * intensity, 55); setTimeout(() => this.thump(0.35 * intensity, 48), 180);
    }
  }
  thump(vol, f) {
    const ctx = this.ctx, t = ctx.currentTime;
    const o = ctx.createOscillator(); o.frequency.setValueAtTime(f, t); o.frequency.exponentialRampToValueAtTime(30, t + 0.15);
    const g = ctx.createGain(); g.gain.setValueAtTime(vol, t); g.gain.exponentialRampToValueAtTime(0.001, t + 0.2);
    o.connect(g).connect(this.bus.sfx); o.start(t); o.stop(t + 0.22);
  }

  // ---- One-shots ------------------------------------------------------------------------
  out(pos) {
    // pos: {x, y, z} world position -> panner; null -> head-locked.
    if (!pos) return this.bus.sfx;
    const p = this.ctx.createPanner();
    p.panningModel = 'equalpower'; p.distanceModel = 'inverse'; p.refDistance = 2; p.maxDistance = 60; p.rolloffFactor = 1.2;
    p.positionX.value = pos.x; p.positionY.value = pos.y ?? 1.5; p.positionZ.value = pos.z;
    p.connect(this.bus.sfx);
    return p;
  }
  noiseBurst({ dur = 0.1, type = 'bandpass', freq = 800, q = 1, vol = 0.3, pos = null, attack = 0.005, sweep = null, buf = null }) {
    if (!this.ctx || this.active > 24) return;
    const ctx = this.ctx, t = ctx.currentTime;
    const src = ctx.createBufferSource(); src.buffer = buf || this.noiseBuf;
    src.playbackRate.value = 0.8 + Math.random() * 0.4;
    const f = ctx.createBiquadFilter(); f.type = type; f.frequency.setValueAtTime(freq, t); f.Q.value = q;
    if (sweep) f.frequency.exponentialRampToValueAtTime(sweep, t + dur);
    const g = ctx.createGain(); g.gain.setValueAtTime(0.0001, t); g.gain.exponentialRampToValueAtTime(vol, t + attack); g.gain.exponentialRampToValueAtTime(0.0001, t + dur);
    src.connect(f).connect(g).connect(this.out(pos));
    this.active++; src.onended = () => this.active--;
    src.start(t, Math.random() * 1.5, dur + 0.05);
  }
  tone2({ f0 = 440, f1 = null, dur = 0.2, type = 'sine', vol = 0.2, pos = null, delay = 0 }) {
    if (!this.ctx) return;
    const ctx = this.ctx, t = ctx.currentTime + delay;
    const o = ctx.createOscillator(); o.type = type; o.frequency.setValueAtTime(f0, t);
    if (f1) o.frequency.exponentialRampToValueAtTime(f1, t + dur);
    const g = ctx.createGain(); g.gain.setValueAtTime(0.0001, t); g.gain.exponentialRampToValueAtTime(vol, t + 0.01); g.gain.exponentialRampToValueAtTime(0.0001, t + dur);
    o.connect(g).connect(this.out(pos)); o.start(t); o.stop(t + dur + 0.05);
  }

  footstep(surface, intensity, pos = null) {
    const v = 0.05 + intensity * 0.2;
    if (surface === 'outdoor') this.noiseBurst({ dur: 0.16, type: 'lowpass', freq: 900 + Math.random() * 400, vol: v, pos });
    else this.noiseBurst({ dur: 0.09, type: 'bandpass', freq: 500 + Math.random() * 300, q: 1.5, vol: v * 1.2, pos });
  }
  play(name, pos = null) {
    if (!this.ctx) return;
    switch (name) {
      case 'door_open': this.tone2({ f0: 180, f1: 320, dur: 0.6, type: 'sawtooth', vol: 0.03, pos }); this.noiseBurst({ dur: 0.2, freq: 300, vol: 0.1, pos }); break;
      case 'door_close': this.noiseBurst({ dur: 0.25, type: 'lowpass', freq: 300, vol: 0.4, pos }); break;
      case 'door_lock': this.tone2({ f0: 2200, dur: 0.05, type: 'square', vol: 0.05, pos }); this.tone2({ f0: 1600, dur: 0.06, type: 'square', vol: 0.05, pos, delay: 0.07 }); break;
      case 'door_locked': this.noiseBurst({ dur: 0.12, freq: 600, q: 3, vol: 0.2, pos }); this.noiseBurst({ dur: 0.12, freq: 500, q: 3, vol: 0.2, pos }); break;
      case 'bang': this.noiseBurst({ dur: 0.35, type: 'lowpass', freq: 220, vol: 0.9, pos }); this.thump(0.4, 70); break;
      case 'break': this.noiseBurst({ dur: 0.8, type: 'lowpass', freq: 1200, sweep: 200, vol: 0.9, pos }); break;
      case 'switch': this.tone2({ f0: 3000, dur: 0.03, type: 'square', vol: 0.06, pos }); break;
      case 'pickup': this.tone2({ f0: 520, f1: 780, dur: 0.15, vol: 0.06 }); break;
      case 'paper': this.noiseBurst({ dur: 0.25, type: 'highpass', freq: 3000, vol: 0.08 }); break;
      case 'beep': this.tone2({ f0: 1400, dur: 0.07, type: 'square', vol: 0.04 }); break;
      case 'error': this.tone2({ f0: 220, dur: 0.25, type: 'square', vol: 0.05 }); break;
      case 'unlock': this.tone2({ f0: 880, dur: 0.08, vol: 0.06 }); this.tone2({ f0: 1320, dur: 0.12, vol: 0.06, delay: 0.09 }); break;
      case 'generator': this.noiseBurst({ dur: 1.6, type: 'lowpass', freq: 200, sweep: 800, vol: 0.7, pos, buf: this.brownBuf }); this.tone2({ f0: 30, f1: 50, dur: 1.5, type: 'sawtooth', vol: 0.15, pos }); break;
      case 'breaker': this.noiseBurst({ dur: 0.12, type: 'lowpass', freq: 600, vol: 0.5, pos }); this.tone2({ f0: 60, dur: 0.4, type: 'square', vol: 0.06, pos }); break;
      case 'glass': for (let i = 0; i < 4; i++) this.tone2({ f0: 2500 + Math.random() * 3000, dur: 0.15 + Math.random() * 0.2, vol: 0.08, pos, delay: i * 0.03 }); this.noiseBurst({ dur: 0.3, type: 'highpass', freq: 3000, vol: 0.4, pos }); break;
      case 'throw': this.noiseBurst({ dur: 0.2, type: 'bandpass', freq: 1200, sweep: 400, vol: 0.06 }); break;
      case 'thunder': this.noiseBurst({ dur: 3.5, type: 'lowpass', freq: 400, sweep: 60, vol: 0.9, buf: this.brownBuf, attack: 0.1 }); break;
      case 'whisper': for (let i = 0; i < 5; i++) this.noiseBurst({ dur: 0.18 + Math.random() * 0.2, type: 'bandpass', freq: 2000 + Math.random() * 2500, q: 6, vol: 0.18, pos, attack: 0.04 }); break;
      case 'knock': for (let i = 0; i < 3; i++) setTimeout(() => this.noiseBurst({ dur: 0.1, type: 'lowpass', freq: 350, vol: 0.7, pos }), i * 330); break;
      case 'steps_above': for (let i = 0; i < 6; i++) setTimeout(() => this.noiseBurst({ dur: 0.12, type: 'lowpass', freq: 180, vol: 0.5, pos }), i * 520); break;
      case 'howl': this.tone2({ f0: 300, f1: 520, dur: 2.2, type: 'sine', vol: 0.05, pos }); this.tone2({ f0: 303, f1: 260, dur: 2.6, type: 'triangle', vol: 0.04, pos, delay: 0.4 }); break;
      case 'breath': this.noiseBurst({ dur: 1.0, type: 'bandpass', freq: 900, q: 1.2, vol: 0.25, pos, attack: 0.4 }); break;
      case 'gasp': this.noiseBurst({ dur: 0.6, type: 'bandpass', freq: 1300, q: 1, vol: 0.3, attack: 0.05 }); break;
      case 'sting': this.tone2({ f0: 90, f1: 45, dur: 2.0, type: 'sawtooth', vol: 0.12 }); this.noiseBurst({ dur: 1.2, type: 'highpass', freq: 4000, sweep: 9000, vol: 0.12 }); break;
      case 'listener_step': this.noiseBurst({ dur: 0.18, type: 'lowpass', freq: 260, vol: 0.55, pos }); break;
      case 'listener_click': for (let i = 0; i < 6; i++) this.tone2({ f0: 1800 + Math.random() * 600, dur: 0.02, type: 'square', vol: 0.05, pos, delay: i * 0.05 }); break;
      case 'scream': this.noiseBurst({ dur: 1.2, type: 'bandpass', freq: 1800, q: 2, sweep: 600, vol: 0.9, attack: 0.02 }); this.tone2({ f0: 600, f1: 140, dur: 1.2, type: 'sawtooth', vol: 0.2 }); break;
      case 'fall': this.noiseBurst({ dur: 0.3, type: 'bandpass', freq: 900, vol: 0.5, pos }); this.tone2({ f0: 1900, dur: 0.3, vol: 0.05, pos, delay: 0.05 }); break;
      case 'radio_on': this.noiseBurst({ dur: 0.15, type: 'highpass', freq: 2000, vol: 0.2 }); break;
      case 'ui': this.tone2({ f0: 900, dur: 0.04, type: 'triangle', vol: 0.04 }); break;
      case 'crank': this.noiseBurst({ dur: 0.12, type: 'bandpass', freq: 1500, q: 4, vol: 0.12 }); break;
      case 'elevator': this.tone2({ f0: 40, f1: 60, dur: 2.5, type: 'sawtooth', vol: 0.15 }); this.noiseBurst({ dur: 2.5, type: 'lowpass', freq: 300, vol: 0.4, buf: this.brownBuf }); break;
    }
  }
  updateListener(x, y, z, fx, fz) {
    if (!this.ctx) return;
    if (![x, y, z, fx, fz].every(Number.isFinite)) return;
    const L = this.ctx.listener, t = this.ctx.currentTime;
    if (L.positionX) {
      L.positionX.setValueAtTime(x, t); L.positionY.setValueAtTime(y, t); L.positionZ.setValueAtTime(z, t);
      L.forwardX.setValueAtTime(fx, t); L.forwardY.setValueAtTime(0, t); L.forwardZ.setValueAtTime(fz, t);
      L.upX.setValueAtTime(0, t); L.upY.setValueAtTime(1, t); L.upZ.setValueAtTime(0, t);
    } else if (L.setPosition) { L.setPosition(x, y, z); L.setOrientation(fx, 0, fz, 0, 1, 0); }
  }
}

// Optional synthesized voices for radio transmissions (subtitles are always available).
export class Voice {
  constructor() { this.enabled = true; this.synth = typeof speechSynthesis !== 'undefined' ? speechSynthesis : null; this.volume = 1; }
  speak(speaker, text) {
    if (!this.enabled || !this.synth || /^\(.*\)$/.test(text)) return;
    try {
      const u = new SpeechSynthesisUtterance(text.replace(/\.\.\./g, ', '));
      u.lang = 'en-US';
      const voiceProfile = { Hale: [0.8, 0.9], Numbers: [0.3, 0.75], Beacon: [1.2, 0.95], Unknown: [0.6, 0.8], '???': [0.1, 0.6], 'You?': [1.0, 0.9], 'Dead air': [0.2, 0.6], 'Black Frequency': [0.1, 0.5], Broadcast: [1.0, 1.0] }[speaker] || [1, 1];
      u.pitch = voiceProfile[0]; u.rate = voiceProfile[1]; u.volume = this.volume;
      this.synth.speak(u);
    } catch { /* speech not available */ }
  }
  stop() { try { this.synth?.cancel(); } catch { /* ignore */ } }
}
