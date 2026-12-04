import * as THREE from 'three';
import { EffectComposer } from 'three/addons/postprocessing/EffectComposer.js';
import { RenderPass } from 'three/addons/postprocessing/RenderPass.js';
import { AfterimagePass } from 'three/addons/postprocessing/AfterimagePass.js';
import { OutputPass } from 'three/addons/postprocessing/OutputPass.js';

import { ZONES, zoneRows } from './world/levels.js';
import { Grid, CELL } from './world/grid.js';
import { buildZoneView } from './world/worldView.js';
import { itemModel } from './world/models.js';
import { TEX } from './world/textures.js';
import { Player } from './player/player.js';
import { Input, TouchControls } from './input/input.js';
import { Inventory } from './inventory/inventory.js';
import { ITEMS } from './inventory/items.js';
import { Flashlight } from './inventory/flashlight.js';
import { RadioModel } from './radio/radioModel.js';
import { SIGNALS, conditionMet } from './radio/signals.js';
import { Story } from './story/story.js';
import { CHAPTERS, DOCUMENTS, ENDINGS, NOTES } from './story/campaign.js';
import { HorrorDirector } from './director/director.js';
import { ListenerBrain } from './enemy/listenerBrain.js';
import { DIFFICULTY } from './enemy/difficulty.js';
import { createListenerView } from './enemy/listenerView.js';
import { SaveSystem, safeLocalStorage } from './save/saveSystem.js';
import { loadSettings, saveSettings, DEFAULT_SETTINGS, QUALITY } from './config/settings.js';
import { AudioEngine, Voice } from './audio/audio.js';
import { UI } from './ui/ui.js';
import { Minimap } from './ui/minimap.js';
import { clamp, wrapAngle } from './core/util.js';
import { makeRng } from './core/rng.js';

const C = (c) => c * CELL + CELL / 2;
const BLOCKING_TYPES = new Set(['locker', 'generator', 'tower', 'final', 'keypad', 'console', 'breaker', 'recorder']);
const PAUSING_SCREENS = new Set(['main', 'pause', 'settings', 'slots', 'confirm', 'credits', 'inventory', 'journal', 'document', 'inspect', 'choice', 'ending', 'death']);
const INTERACT_DIST = 2.4;
const PROFILE_KEY = 'blackfrequency.profile';

const HALE_TAPE = [
  ['Hale', 'If you found this, you opened the cabinet. Good. You listen.'],
  ['Hale', 'There is a voice on 93.7. It only started talking after I answered it. Do not make my mistake.'],
  ['Hale', 'The relay tower in the forest pings on 101.1. Follow the ping with the handheld. The gate key is in here with this tape.'],
];
const COPY_TAPE = [
  ['You?', 'Relief operator, Kestrel-9. Day one. The lights are already out.'],
  ['You?', 'I am you. I am a better you. I do not get scared. Keep me and I will keep you.'],
];

export class Game {
  constructor(container) {
    this.container = container;
    this.storage = safeLocalStorage();
    this.settings = loadSettings(this.storage);
    this.saves = new SaveSystem(this.storage);
    this.profile = this.loadProfile();

    // Renderer (threejs-scene-setup skill: capped pixel ratio, one loop, resize handling).
    this.canvas = document.createElement('canvas');
    this.canvas.className = 'game-canvas';
    container.appendChild(this.canvas);
    this.renderer = new THREE.WebGLRenderer({ canvas: this.canvas, antialias: false, powerPreference: 'high-performance' });
    this.renderer.outputColorSpace = THREE.SRGBColorSpace;
    this.renderer.toneMapping = THREE.ACESFilmicToneMapping;
    this.scene = new THREE.Scene();
    this.scene.fog = new THREE.Fog(0x000000, 4, 30);
    this.scene.background = new THREE.Color(0x000000);
    this.camera = new THREE.PerspectiveCamera(this.settings.fov, 1, 0.05, 60);
    this.camera.rotation.order = 'YXZ';
    this.scene.add(this.camera);
    this.hemi = new THREE.HemisphereLight(0x223044, 0x050505, 0.5);
    this.scene.add(this.hemi);
    // Soft fill so rooms are readable outside the flashlight cone (players asked for more visibility).
    this.fill = new THREE.AmbientLight(0x9aa4b8, 0.5);
    this.scene.add(this.fill);
    this.spot = new THREE.SpotLight(0xfff1d8, 0, 34, 0.5, 0.55, 1.2);
    this.spot.position.set(0.15, -0.1, 0);
    this.spot.target.position.set(0, -0.2, -5);
    this.camera.add(this.spot, this.spot.target);
    this.pool = [];
    this.raycaster = new THREE.Raycaster();
    this.raycaster.far = INTERACT_DIST;

    // Systems
    this.audio = new AudioEngine();
    this.voice = new Voice();
    this.input = new Input(this.canvas);
    this.uiRoot = document.createElement('div'); this.uiRoot.className = 'ui'; container.appendChild(this.uiRoot);
    this.ui = new UI(this.uiRoot, this);
    this.minimap = new Minimap(this.uiRoot.querySelector('.minimap'));
    this.touch = new TouchControls(this.uiRoot, this.input);
    this.player = new Player();
    this.story = new Story();
    this.inventory = new Inventory(8);
    this.flashlight = new Flashlight();
    this.radio = new RadioModel(SIGNALS);
    this.director = new HorrorDirector({ rand: Math.random });
    this.listenerView = createListenerView();
    this.scene.add(this.listenerView.root);
    this.rand = makeRng(Date.now() & 0xffff);
    this.story.onChange((t, d) => this.onStory(t, d));

    this.state = 'menu';
    this.zoneId = null; this.view = null; this.objs = {};
    this.world = this.freshWorld();
    this.projectiles = []; this.fx = [];
    this.timer = new THREE.Timer();
    this.timer.connect(document);
    this.accum = 0; this.fpsFrames = 0; this.fpsT = 0; this.fps = 0;
    this.time = 0;

    this.setupRain();
    this.setupInspect();
    this.applySettings(false);
    addEventListener('resize', () => this.resize());
    this.resize();
    document.addEventListener('visibilitychange', () => { if (document.hidden && this.state === 'playing') this.pause(); });
    const unlock = () => { this.audio.unlock(); this.applyAudio(); };
    addEventListener('pointerdown', unlock); addEventListener('keydown', unlock);

    this.ui.showMain(!!this.saves.latest(), this.profile.endings.map((e) => ENDINGS[e].title));
    this.renderer.setAnimationLoop(() => this.frame());
    window.BF = this.debugApi();
  }

  // ---------------------------------------------------------------------------------------
  // Settings / profile
  loadProfile() {
    try { const p = JSON.parse(this.storage.getItem(PROFILE_KEY) || '{}'); return { endings: Array.isArray(p.endings) ? p.endings.filter((e) => ENDINGS[e]) : [], loops: p.loops | 0 }; }
    catch { return { endings: [], loops: 0 }; }
  }
  saveProfile() { try { this.storage.setItem(PROFILE_KEY, JSON.stringify(this.profile)); } catch { /* storage full or blocked */ } }
  resetSettings() { Object.assign(this.settings, DEFAULT_SETTINGS); this.applySettings(); this.ui.pop(); this.ui.showSettings(); }
  applySettings(persist = true) {
    const s = this.settings, q = QUALITY[s.quality];
    this.renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1, 2) * q.pixelRatio * s.resolutionScale);
    this.camera.fov = s.fov; this.camera.far = q.drawDistance; this.camera.updateProjectionMatrix();
    this.renderer.toneMappingExposure = 1.35 * s.brightness;
    this.input.sens = { mouse: s.mouseSensitivity, touch: s.touchSensitivity, pad: s.gamepadSensitivity, invertY: s.invertY };
    this.uiRoot.classList.toggle('grain-on', s.filmGrain);
    this.uiRoot.classList.toggle('lefty', s.leftHanded);
    this.minimap.canvas.hidden = !s.minimap;
    this.uiRoot.style.setProperty('--grain', `url(${this.grainUrl ||= TEX.grain()})`);
    this.voice.enabled = s.voices; this.voice.volume = s.voice;
    if (this.pool.length !== q.lights) this.buildLightPool(q.lights);
    if (this.rainGeo) this.rain.geometry.setDrawRange(0, q.rain);
    if (this.brain) this.brain.diff = DIFFICULTY[s.difficulty];
    this.setupComposer();
    this.applyAudio();
    this.resize();
    if (persist) saveSettings(this.storage, s);
  }
  applyAudio() { const s = this.settings; this.audio.setLevels({ master: s.master, sfx: s.sfx, ambience: s.ambience, voice: s.voice }); }
  setupComposer() {
    if (this.settings.motionBlur && !this.composer) {
      this.composer = new EffectComposer(this.renderer);
      this.composer.addPass(new RenderPass(this.scene, this.camera));
      this.afterimage = new AfterimagePass(0.6);
      this.composer.addPass(this.afterimage);
      this.composer.addPass(new OutputPass());
    } else if (!this.settings.motionBlur && this.composer) { this.composer.dispose(); this.composer = null; }
  }
  buildLightPool(n) {
    for (const l of this.pool) this.scene.remove(l);
    this.pool = Array.from({ length: n }, () => { const l = new THREE.PointLight(0xffffff, 0, 11, 1.6); this.scene.add(l); return l; });
  }
  resize() {
    const w = this.container.clientWidth || innerWidth, h = this.container.clientHeight || innerHeight;
    this.renderer.setSize(w, h, false);
    this.camera.aspect = w / h; this.camera.updateProjectionMatrix();
    this.composer?.setSize(w, h);
    this.uiRoot.classList.toggle('portrait', h > w);
  }
  toggleFullscreen() {
    const d = document;
    if (!d.fullscreenElement) d.documentElement.requestFullscreen?.().then(() => screen.orientation?.lock?.('landscape').catch(() => {})).catch(() => this.ui.toast('Fullscreen is not available here.'));
    else d.exitFullscreen?.();
  }
  zoneName(id) { return ZONES[id]?.name || id; }

  // ---------------------------------------------------------------------------------------
  // Game flow
  freshWorld() { return { doors: {}, lights: {}, picked: [], triggers: [], used: [], hidden: [], explored: {} }; }
  confirmNewGame() {
    if (this.saves.latest()) this.ui.confirm('Start a new game? Your checkpoint will be replaced when you reach the next one. Manual save slots are kept.', 'new-confirm', 'New Game');
    else this.newGame();
  }
  async newGame(loop = false) {
    this.audio.unlock();
    await this.ui.fade(1, 400);
    this.ui.closeAll();
    this.story.reset();
    if (loop) this.story.flags.add('looped');
    this.inventory = new Inventory(8); this.inventory.add('battery', 1);
    this.flashlight = new Flashlight();
    this.radio = new RadioModel(SIGNALS);
    this.director.reset();
    this.world = this.freshWorld();
    this.player.reset();
    this.loadZone('station', 'start');
    this.beginPlay();
    this.startChapter(CHAPTERS[1], true);
    this.checkpoint();
    await this.ui.fade(0, 900);
  }
  continueGame() { const l = this.saves.latest(); if (l) this.loadFromSlot(l.slot); }
  beginPlay() {
    this.state = 'playing';
    this.ui.showHud(true);
    this.touch.show(true);
    this.input.gameplayActive = true;
    this.input.clearAll();
    this.audio.resume();
  }
  pause() {
    if (this.state !== 'playing') return;
    this.state = 'paused';
    this.voice.stop();
    document.exitPointerLock?.();
    this.ui.showPause(this.story);
  }
  resume() { this.ui.closeAll(); this.resumeFromScreen(); }
  resumeFromScreen() {
    if (this.ui.stack.length) return;
    if (this.state === 'paused' || this.state === 'playing') { this.state = 'playing'; this.input.clearAll(); this.cranking = false; }
  }
  onScreensChanged() {
    const top = this.ui.top();
    const blocking = top && PAUSING_SCREENS.has(top.name);
    if (this.state === 'playing' || this.state === 'paused') this.state = blocking ? 'paused' : 'playing';
    this.touch.show(!top && this.zoneId && (this.state === 'playing'));
    if (top) document.exitPointerLock?.();
    if (!top && this.radio.mode === 'console') { this.radio.mode = 'portable'; this.radio.on = this.portableWasOn; }
  }
  async quitToMenu() {
    this.voice.stop();
    this.state = 'menu';
    this.ui.closeAll(); this.ui.showHud(false); this.touch.show(false);
    this.input.gameplayActive = false;
    this.radio.on = false;
    this.ui.clearSubtitles();
    this.ui.showMain(!!this.saves.latest(), this.profile.endings.map((e) => ENDINGS[e].title));
  }

  startChapter(def, first = false) {
    this.ui.chapterCard(def.n, def.title);
    for (const [s, t] of def.intro || []) this.ui.subtitle(s, t);
    this.ui.setObjective(def.n, def.title, this.story.visibleObjectives());
    if (!first) this.audio.play('sting');
    this.director.quiet(20);
  }

  onStory(type, d) {
    if (type === 'objective') {
      this.ui.toast('Objective complete: ' + d.text);
      this.audio.play('unlock');
    }
    if (type === 'chapter') this.enterChapter(d);
    if (type === 'flag') {
      if (d === 'station_power' || d === 'lab_power') { this.refreshLights(); this.audio.play('breaker'); }
    }
    if (this.zoneId) this.ui.setObjective(this.story.chapter, this.story.chapterDef.title, this.story.visibleObjectives());
  }
  enterChapter(def) {
    // Chapter-specific world changes happen before the checkpoint is written.
    if (def.n === 6) {
      this.story.clear('station_power');
      this.story.flags.add('dead_air');
      this.refreshLights();
    }
    // Objects gated by chapter appear without a reload: rebuild the resident zone next frame.
    if (this.zone?.objects.some((o) => o.when)) this.zoneRebuild = true;
    this.configureListener();
    this.startChapter(def);
    setTimeout(() => this.checkpoint(), 50);
  }

  // ---------------------------------------------------------------------------------------
  // Zones (level streaming: one zone is resident at a time)
  storeExplored() { if (this.minimap?.grid && this.minimapZone && this.minimapWorld === this.world) this.world.explored[this.minimapZone] = this.minimap.exploredString(); }
  isObjVisible(o) {
    if (this.world.picked.includes(o.id)) return false;
    if (!o.when) return true;
    return conditionMet(o.when, this.story, this.zoneId);
  }
  loadZone(id, spawnId, pos) {
    this.storeExplored();
    if (this.view) { this.view.dispose(); this.view = null; }
    this.projectiles.forEach((p) => p.mesh.removeFromParent()); this.projectiles = [];
    const zone = ZONES[id];
    this.zoneId = id;
    this.zone = zone;
    this.story.setZone(id);
    const rows = zoneRows(id);
    this.view = buildZoneView(id, zone, rows, (o) => this.isObjVisible(o));
    this.grid = this.view.grid;
    this.scene.add(this.view.root);
    this.scene.fog.color.setHex(zone.fog.color);
    this.scene.background.setHex(zone.fog.color);
    this.scene.fog.near = zone.fog.near;
    this.scene.fog.far = Math.min(zone.fog.far, QUALITY[this.settings.quality].drawDistance - 2);
    this.hemi.color.setHex(zone.ambient.sky); this.hemi.groundColor.setHex(zone.ambient.ground);
    this.baseHemi = zone.ambient.intensity;

    // Runtime objects + grid blockers
    this.objs = {};
    this.hits = [];
    for (const o of zone.objects) {
      const v = this.view.views[o.id];
      const rec = { def: o, view: v };
      this.objs[o.id] = rec;
      if (o.type === 'door') {
        const st = this.world.doors[o.id] ||= { open: false, bolted: false, sealed: !!o.lock, broken: false };
        this.grid.setBlocker(o.x, o.z, () => !st.open);
        this.grid.setSightBlocker(o.x, o.z, () => !st.open);
        rec.state = st;
        if (v) { v.angle = st.open ? 1 : 0; this.poseDoor(rec, 1); }
      }
      if (o.type !== 'prop' && !this.isObjVisible(o)) continue;
      if ((o.blocking || BLOCKING_TYPES.has(o.type) || (o.type === 'transition' && o.model !== 'hatch' && o.model !== 'gate'))) this.grid.setBlocker(o.x, o.z, () => true);
      if (v?.hit) { v.hit.userData.objId = o.id; this.hits.push(v.hit); }
    }
    this.minimap.setZone(this.grid, zone.objects, this.world.explored?.[id], (o) => this.isObjVisible(o));
    this.minimapZone = id; this.minimapWorld = this.world;
    for (const l of zone.lights) if (this.world.lights[l.id] === undefined) this.world.lights[l.id] = l.on;
    this.refreshLights();

    // Spawn
    const sp = spawnId ? zone.spawns[spawnId] : null;
    if (sp) { this.player.x = C(sp.x); this.player.z = C(sp.z); this.player.yaw = sp.yaw; this.player.pitch = 0; }
    if (pos) Object.assign(this.player, pos);
    this.player.hiding = null;

    // Listener
    this.brain = new ListenerBrain({
      grid: this.grid, diff: DIFFICULTY[this.settings.difficulty], rand: this.rand, patrol: zone.patrol,
      doors: {
        at: (x, z) => { const o = zone.objects.find((d) => d.type === 'door' && d.x === x && d.z === z); if (!o) return null; const s = this.world.doors[o.id]; return { id: o.id, open: s.open, locked: s.bolted, sealed: s.sealed, x, z }; },
        open: (d) => this.setDoor(d.id, true, true),
        breakOpen: (d) => { const s = this.world.doors[d.id]; s.bolted = false; s.broken = true; this.setDoor(d.id, true, true); },
      },
      emit: (t, p) => this.onAi(t, p),
    });
    this.configureListener();
    this.lightningT = 15;
  }
  configureListener() {
    if (!this.brain) return;
    const phase = this.story.chapterDef.phase;
    this.brain.setPhase(phase);
    const hunting = phase === 3 && (this.story.chapter >= 6 || this.story.has('listener_revealed'));
    if (hunting) {
      const far = this.brain.farthestPatrolFrom(this.player.x, this.player.z);
      this.brain.startHunt(far[0], far[1]);
    }
  }
  async transition(o) {
    this.busy = true;
    this.audio.play(o.model === 'elevator' ? 'elevator' : o.model === 'gate' ? 'door_open' : 'door_close');
    await this.ui.fade(1, 500);
    const to = o.to;
    this.loadZone(to, o.spawn);
    if (to === 'forest') this.story.set('entered_forest');
    if (to === 'lab') this.story.set('entered_lab');
    if (to === 'zero') this.story.set('entered_zero');
    if (o.setFlag) this.story.set(o.setFlag);
    this.story.evaluate();
    this.ui.toast(this.zone.name, 2.5);
    if (!(this.brain.state === 'chase')) this.checkpoint();
    await this.ui.fade(0, 700);
    this.busy = false;
  }

  // ---------------------------------------------------------------------------------------
  // Save / load
  serialize() {
    this.storeExplored();
    return {
      story: this.story.toJSON(), player: this.player.toJSON(), inventory: this.inventory.toJSON(),
      flashlight: this.flashlight.toJSON(), radio: this.radio.toJSON(), world: this.world,
      director: this.director.toJSON(), savedAt: Date.now(),
    };
  }
  checkpoint() {
    if (this.state === 'menu') return;
    const r = this.saves.write('auto', this.serialize());
    if (!r.ok) this.ui.toast('Checkpoint could not be saved: ' + r.error);
  }
  saveToSlot(slot) {
    if (this.brain?.state === 'chase') { this.ui.toast('You cannot save while something is hunting you.'); return; }
    const r = this.saves.write(slot, this.serialize());
    this.ui.toast(r.ok ? 'Game saved.' : 'Save failed: ' + r.error);
    this.ui.pop(); this.ui.showSlots('save');
  }
  async loadFromSlot(slot) {
    const r = this.saves.read(slot);
    if (!r.ok) { this.ui.toast(r.reason === 'empty' ? 'That slot is empty.' : r.reason); return; }
    this.audio.unlock();
    await this.ui.fade(1, 300);
    this.ui.closeAll();
    this.applySave(r.data);
    if (r.fromBackup) this.ui.toast('The save was damaged; loaded the backup copy.');
    this.beginPlay();
    await this.ui.fade(0, 600);
  }
  applySave(d) {
    this.story.load(d.story);
    this.inventory = new Inventory(8); this.inventory.load(d.inventory);
    this.flashlight = new Flashlight(); this.flashlight.load(d.flashlight);
    this.radio = new RadioModel(SIGNALS); this.radio.load(d.radio);
    this.world = { ...this.freshWorld(), ...(d.world || {}) };
    this.director.load(d.director);
    this.player.load(d.player);
    const pos = { x: this.player.x, z: this.player.z, yaw: this.player.yaw, pitch: this.player.pitch };
    this.loadZone(this.story.zone, null, pos);
    this.ui.clearSubtitles();
    this.ui.setObjective(this.story.chapter, this.story.chapterDef.title, this.story.visibleObjectives());
    this.ui.chapterCard(this.story.chapter, this.story.chapterDef.title);
  }

  // ---------------------------------------------------------------------------------------
  // Interaction framework: each object type exposes prompt() and act(); the player controller
  // only knows "interact" and "alt". No object-specific logic lives in the player.
  has(item) { return this.inventory.has(item); }
  meets(req) {
    if (!req) return true;
    if (req.item && !this.has(req.item)) return false;
    if (req.flag && !this.story.has(req.flag)) return false;
    if (req.chapterMin && this.story.chapter < req.chapterMin) return false;
    if (req.chapterMax && this.story.chapter > req.chapterMax) return false;
    return true;
  }
  powerOn() { return this.zone.powerFlag ? this.story.has(this.zone.powerFlag) : true; }
  prompt(rec) {
    const o = rec.def, s = this.story;
    switch (o.type) {
      case 'door': {
        const st = rec.state;
        if (st.sealed) return { main: this.meets(o.lock) ? 'Unlock door' : 'Locked' };
        if (st.broken) return { main: 'Broken door' };
        if (st.bolted) return { main: 'Unbolt and open' };
        return { main: st.open ? 'Close door' : 'Open door', alt: o.lockable && !st.open ? 'Bolt door' : o.lockable && st.open ? 'Close and bolt' : null };
      }
      case 'switch': return { main: (this.world.lights[o.lights[0]] ? 'Switch off ' : 'Switch on ') + (o.label || 'lights') };
      case 'pickup': return { main: 'Pick up ' + ITEMS[o.item].name + (o.count > 1 ? ` (×${o.count})` : ''), alt: 'Inspect' };
      case 'document': return { main: 'Read: ' + DOCUMENTS[o.doc].title };
      case 'console': return { main: this.powerOn() ? 'Use the radio console' : 'Radio console (no power)' };
      case 'generator':
        if (s.has('station_power')) return { main: 'Generator running' };
        if (s.has('dead_air')) return { main: 'Restart the generator (loud!)' };
        return { main: this.has('fuse') ? 'Replace the fuse and start the generator' : 'Generator (blown fuse)' };
      case 'keypad': return { main: s.has(o.flag) ? 'Cabinet (open)' : 'Enter cabinet code' };
      case 'locker': return { main: 'Hide in locker' };
      case 'breaker': return { main: s.has(o.flag) ? 'Breaker on' : 'Throw breaker' };
      case 'tower': return { main: s.has(o.flag) ? 'Relay antenna (repaired)' : this.has('wrench') ? 'Tighten the antenna bolts' : 'Relay antenna (bolts loose)' };
      case 'recorder': return { main: s.has('copy_choice') ? 'Tape recorder (empty)' : 'Play the tape recorder' };
      case 'final': return { main: ENDINGS[o.ending].label };
      case 'transition': return { main: o.label || 'Enter' };
    }
    return null;
  }
  act(rec, which = 'main') {
    const o = rec.def, s = this.story, pos = { x: C(o.x), y: 1.2, z: C(o.z) };
    switch (o.type) {
      case 'door': {
        const st = rec.state;
        if (st.sealed) {
          if (!this.meets(o.lock)) { this.ui.toast(o.lock.msg || 'Locked.'); this.audio.play('door_locked', pos); return; }
          st.sealed = false; this.audio.play('unlock'); this.ui.toast('Unlocked.');
          this.setDoor(o.id, true); return;
        }
        if (st.broken) { this.ui.toast('It was torn off its hinges.'); return; }
        if (which === 'alt' && o.lockable) {
          if (st.open) this.setDoor(o.id, false);
          st.bolted = true; this.audio.play('door_lock', pos); this.ui.toast('Door bolted. It will hold for a while.');
          return;
        }
        if (st.bolted) { st.bolted = false; this.audio.play('door_lock', pos); this.setDoor(o.id, true); return; }
        this.setDoor(o.id, !st.open); return;
      }
      case 'switch': {
        const on = !this.world.lights[o.lights[0]];
        for (const id of o.lights) this.world.lights[id] = on;
        this.audio.play('switch', pos);
        const needsPower = this.zone.lights.some((l) => o.lights.includes(l.id) && l.power);
        if (on && needsPower && !this.powerOn()) this.ui.toast('Click. Nothing. There is no power.');
        this.refreshLights(); return;
      }
      case 'pickup': {
        if (which === 'alt') { this.inspect(o.item); return; }
        const added = this.inventory.add(o.item, o.count);
        if (added === 0) { this.ui.toast('Inventory full.'); this.audio.play('error'); return; }
        if (added < o.count) { o.count -= added; this.ui.toast(`Took ${added}. No room for the rest.`); this.audio.play('pickup'); return; }
        this.world.picked.push(o.id);
        this.removeObjectView(o.id);
        this.ui.toast('Picked up: ' + ITEMS[o.item].name);
        this.audio.play('pickup');
        s.set('got_' + o.item);
        return;
      }
      case 'document': {
        this.audio.play('paper');
        s.set('read_' + o.doc);
        this.ui.showDocument(o.doc);
        return;
      }
      case 'console': {
        if (!this.powerOn()) { this.ui.toast('The console is dead. No power.'); return; }
        s.set('console_used');
        this.portableWasOn = this.radio.on;
        this.radio.mode = 'console'; this.radio.on = true;
        this.audio.play('radio_on');
        this.ui.showRadio(); return;
      }
      case 'generator': {
        if (s.has('station_power')) { this.ui.toast('The generator is running.'); return; }
        if (s.has('dead_air') || this.has('fuse')) {
          if (!s.has('dead_air')) this.inventory.remove('fuse');
          this.audio.play('generator', pos);
          this.noise({ x: pos.x, z: pos.z, radius: s.has('dead_air') ? 26 : 16, kind: 'generator' });
          s.set('station_power');
          this.ui.toast('The generator coughs into life.');
          return;
        }
        this.ui.toast("The fuse is blown. Hale's note said there were spares."); this.audio.play('error'); return;
      }
      case 'keypad': {
        if (s.has(o.flag)) { this.ui.toast('The cabinet is empty now.'); return; }
        this.ui.showKeypad((code) => {
          if (code !== o.code) { this.audio.play('error'); return false; }
          const room = o.gives.every((g) => this.inventory.room(g.item) >= g.count);
          if (!room) { this.ui.toast('The cabinet opens, but you need to make room in your inventory first.'); this.audio.play('error'); return false; }
          for (const g of o.gives) { this.inventory.add(g.item, g.count); s.set('got_' + g.item); }
          s.set(o.flag);
          this.audio.play('unlock');
          if (rec.view) { rec.view.doorL.rotation.y = -1.4; rec.view.doorR.rotation.y = 1.4; }
          this.ui.pop(); this.resumeFromScreen();
          this.ui.toast('Inside: ' + o.gives.map((g) => ITEMS[g.item].name).join(', '));
          return true;
        });
        return;
      }
      case 'locker': this.hide(rec); return;
      case 'breaker': {
        if (s.has(o.flag)) return;
        if (rec.view) rec.view.lever.rotation.x = -0.9;
        this.audio.play('breaker', pos);
        this.noise({ x: pos.x, z: pos.z, radius: 9, kind: 'breaker' });
        s.set(o.flag);
        if (!s.has('lab_power')) this.ui.toast('Breaker on. ' + ['breaker_a', 'breaker_b', 'breaker_c'].filter((f) => s.has(f)).length + '/3');
        return;
      }
      case 'tower': {
        if (s.has(o.flag)) return;
        if (!this.has('wrench')) { this.ui.toast('The antenna bolts are loose. You need a wrench.'); return; }
        s.set(o.flag);
        this.audio.play('breaker', pos);
        this.ui.toast('Antenna repaired. The relay ping stops.');
        setTimeout(() => {
          this.radioEvent([['???', 'I hear you now.']]);
          const spot = this.findSpot(10, 18);
          if (spot && this.brain.phase === 2) { this.brain.manifestAt(spot[0], spot[1], 8, 'watch'); this.audio.play('sting'); }
        }, 2500);
        return;
      }
      case 'recorder': {
        if (s.has('copy_choice')) { this.ui.toast('The reels are empty.'); return; }
        this.playLines(COPY_TAPE);
        setTimeout(() => {
          if (this.state === 'menu') return;
          this.ui.showChoice('The tape in the recorder', 'It is your voice. You never recorded it. What do you do with the tape?', [
            { v: 'destroy', label: 'Destroy the tape', note: 'Pull the ribbon out and crush the reels.' },
            { v: 'keep', label: 'Keep the tape', note: 'It might be useful. It might be you.' },
          ], (v) => {
            if (v === 'destroy') { s.set('tape_destroyed'); this.audio.play('glass', pos); this.ui.toast('The voice stops mid-word.'); }
            else { if (!this.inventory.add('copy_tape', 1)) { this.ui.toast('No room. You leave it on the table... no. You make room in your pocket.'); this.inventory.capacity++; this.inventory.add('copy_tape', 1); } s.set('kept_copy_tape'); this.ui.toast('Taken: Unlabelled Tape'); }
            s.set('copy_choice');
          });
        }, 6500);
        return;
      }
      case 'final': {
        const e = ENDINGS[o.ending];
        if (!e.requires(s, this.inventory)) { this.ui.toast(e.deny(s, this.inventory), 5); this.audio.play('error'); return; }
        this.ui.showChoice(e.label + '?', 'This choice is final. It ends the story.', [{ v: 'yes', label: e.label }, { v: 'cancel', label: 'Not yet' }], (v) => { if (v === 'yes') this.triggerEnding(o.ending); });
        return;
      }
      case 'transition': {
        if (!this.meets(o.requires)) {
          let msg = o.msg || 'It will not open.';
          if (o.requires?.item && !this.has(o.requires.item) && this.meets({ ...o.requires, item: null })) msg += ` (Requires: ${ITEMS[o.requires.item].name})`;
          else if (o.requires?.item && this.has(o.requires.item) && o.requires.chapterMin && s.chapter < o.requires.chapterMin) msg = o.earlyMsg || 'You have the key, but something tells you your work here is not finished yet. Check your journal.';
          this.ui.toast(msg); this.audio.play('door_locked', pos); return;
        }
        this.transition(o); return;
      }
    }
  }
  setDoor(id, open, byAi = false) {
    const rec = this.objs[id]; if (!rec) return;
    const st = rec.state;
    if (st.open === open) return;
    if (!open && this.doorBlockedByBody(rec.def)) return;
    st.open = open;
    const pos = { x: C(rec.def.x), y: 1.2, z: C(rec.def.z) };
    this.audio.play(open ? 'door_open' : 'door_close', pos);
    if (!byAi) this.noise({ x: pos.x, z: pos.z, radius: open ? 5 : 6, kind: 'door' });
  }
  doorBlockedByBody(d) {
    const cx = C(d.x), cz = C(d.z);
    return Math.hypot(this.player.x - cx, this.player.z - cz) < 1.25;
  }
  poseDoor(rec, t) {
    const v = rec.view; if (!v) return;
    const target = rec.state.open ? 1 : 0;
    v.angle += (target - v.angle) * t;
    v.pivot.rotation.y = -v.angle * 1.7;
  }
  removeObjectView(id) {
    const rec = this.objs[id]; if (!rec?.view) return;
    rec.view.root.removeFromParent();
    this.hits = this.hits.filter((h) => h !== rec.view.hit);
    rec.view = null;
  }

  // Line trace from the camera, with a forgiving cone fallback for touch screens.
  updateTarget() {
    if (this.player.hiding) { this.target = null; return; }
    this.raycaster.setFromCamera({ x: 0, y: 0 }, this.camera);
    const hits = this.raycaster.intersectObjects([...this.hits, ...this.view.occluders], false);
    let rec = null;
    if (hits.length && hits[0].object.userData.objId) rec = this.objs[hits[0].object.userData.objId];
    if (!rec) {
      // Aim assist: nearest interactable within 14 degrees and in reach, with line of sight.
      const f = new THREE.Vector3(); this.camera.getWorldDirection(f);
      let best = 0.97;
      const p = new THREE.Vector3();
      for (const h of this.hits) {
        h.getWorldPosition(p);
        const d = p.distanceTo(this.camera.position);
        if (d > INTERACT_DIST + 0.3) continue;
        const dir = p.clone().sub(this.camera.position).normalize();
        const dot = dir.dot(f);
        if (dot > best && this.grid.lineOfSight(this.player.x, this.player.z, p.x, p.z)) { best = dot; rec = this.objs[h.userData.objId]; }
      }
    }
    this.target = rec;
  }

  // ---------------------------------------------------------------------------------------
  // Hiding, items, throwing
  hide(rec) {
    const o = rec.def, f = o.facing ?? 0;
    this.player.hiding = { id: o.id, wx: C(o.x), wz: C(o.z), yaw: f, exitX: C(o.x) - Math.sin(f) * CELL, exitZ: C(o.z) - Math.cos(f) * CELL };
    this.hideEnterT = 0.7;
    this.player.preHide = { x: this.player.x, z: this.player.z };
    this.player.yaw = f; this.player.pitch = 0;
    this.audio.play('door_close', { x: C(o.x), y: 1, z: C(o.z) });
    this.noise({ x: C(o.x), z: C(o.z), radius: 3, kind: 'locker' });
  }
  unhide() {
    const h = this.player.hiding; if (!h) return;
    this.player.hiding = null;
    const [x, z] = this.grid.circleHits(h.exitX, h.exitZ, 0.3) ? [this.player.preHide.x, this.player.preHide.z] : [h.exitX, h.exitZ];
    this.player.x = x; this.player.z = z;
    this.audio.play('door_open', { x: h.wx, y: 1, z: h.wz });
    this.noise({ x: h.wx, z: h.wz, radius: 3, kind: 'locker' });
  }
  useItem(id) {
    const d = ITEMS[id];
    if (d.kind === 'battery') {
      if (this.flashlight.battery > 95) { this.ui.toast('The flashlight battery is already full.'); return; }
      this.inventory.remove(id); this.flashlight.replaceBattery(); this.flashlight.on = true; this.ui.toast('Battery replaced.');
    } else if (d.kind === 'medical') {
      if (this.player.health >= 100) { this.ui.toast('You are not hurt.'); return; }
      this.inventory.remove(id); this.player.health = Math.min(100, this.player.health + d.heal); this.ui.toast(`Used ${d.name}.`);
    } else if (d.plays === 'hale_tape') {
      this.ui.closeAll(); this.resumeFromScreen();
      this.playLines(HALE_TAPE);
      setTimeout(() => this.story.set('tape_played'), 1000);
      return;
    } else { this.ui.toast('You cannot use that here.'); return; }
    this.audio.play('pickup');
    this.ui.showInventory(true);
  }
  inspect(itemId) {
    const d = ITEMS[itemId];
    this.inspectRoot.clear();
    const m = itemModel(itemId);
    const box = new THREE.Box3().setFromObject(m); const size = box.getSize(new THREE.Vector3()).length();
    m.scale.setScalar(1.2 / Math.max(size, 0.01));
    const c = new THREE.Box3().setFromObject(m).getCenter(new THREE.Vector3()); m.position.sub(c);
    this.inspectRoot.add(m);
    this.inspectRoot.rotation.set(0.5, 0, 0);
    this.ui.showInspect(d.name, d.desc);
  }
  inspectItem(id) { this.inspect(id); }
  setupInspect() {
    this.inspectScene = new THREE.Scene();
    this.inspectScene.background = new THREE.Color(0x050608);
    this.inspectCam = new THREE.PerspectiveCamera(40, 1, 0.01, 20); this.inspectCam.position.set(0, 0, 3);
    this.inspectScene.add(new THREE.HemisphereLight(0xffffff, 0x202020, 1.6));
    const key = new THREE.DirectionalLight(0xffffff, 2.2); key.position.set(2, 3, 4); this.inspectScene.add(key);
    this.inspectRoot = new THREE.Group(); this.inspectScene.add(this.inspectRoot);
    let id = null, lx = 0, ly = 0;
    this.uiRoot.addEventListener('pointerdown', (e) => { if (this.ui.top()?.name === 'inspect' && !e.target.closest('button')) { id = e.pointerId; lx = e.clientX; ly = e.clientY; } });
    addEventListener('pointermove', (e) => { if (e.pointerId !== id) return; this.inspectRoot.rotation.y += (e.clientX - lx) * 0.01; this.inspectRoot.rotation.x += (e.clientY - ly) * 0.01; lx = e.clientX; ly = e.clientY; });
    addEventListener('pointerup', () => { id = null; });
  }
  throwItem() {
    if (!this.has('bottle')) { this.ui.toast('Nothing to throw.'); return; }
    this.inventory.remove('bottle');
    const mesh = itemModel('bottle'); mesh.scale.setScalar(1.4);
    const dir = new THREE.Vector3(); this.camera.getWorldDirection(dir);
    mesh.position.copy(this.camera.position).addScaledVector(dir, 0.4);
    this.scene.add(mesh);
    this.projectiles.push({ mesh, vel: dir.multiplyScalar(11).add(new THREE.Vector3(0, 2.5, 0)) });
    this.audio.play('throw');
  }
  updateProjectiles(dt) {
    for (const p of this.projectiles) {
      p.vel.y -= 9.8 * dt;
      const next = p.mesh.position.clone().addScaledVector(p.vel, dt);
      p.mesh.rotation.x += dt * 12;
      const blocked = this.grid.blocked(Grid.toCell(next.x), Grid.toCell(next.z)) || next.y > 2.95 && !this.grid.isOutdoor(Grid.toCell(next.x), Grid.toCell(next.z));
      if (next.y <= 0.05 || blocked) {
        const at = blocked ? p.mesh.position : next;
        this.audio.play('glass', { x: at.x, y: 0.5, z: at.z });
        if (!p.silent) this.noise({ x: at.x, z: at.z, radius: 15, kind: 'bottle' });
        p.dead = true; p.mesh.removeFromParent();
      } else p.mesh.position.copy(next);
    }
    this.projectiles = this.projectiles.filter((p) => !p.dead);
  }

  // ---------------------------------------------------------------------------------------
  // Radio
  radioPower() {
    if (this.radio.mode === 'console') { this.ui.pop(); this.resumeFromScreen(); return; }
    this.radio.on = !this.radio.on; this.audio.play('radio_on');
    this.ui.updateRadio();
  }
  radioNudge(d) { if (!this.radio.on) { this.radio.on = true; this.audio.play('radio_on'); } this.radio.nudge(d); }
  openPortableRadio() {
    if (this.ui.isOpen('radio')) { this.ui.pop(); this.resumeFromScreen(); return; }
    this.radio.mode = 'portable';
    if (!this.radio.on) { this.radio.on = true; this.audio.play('radio_on'); }
    this.ui.showRadio();
  }
  playLines(lines) { for (const [sp, t] of lines) this.ui.subtitle(sp, t); }
  playRecording(id) {
    if (id === 'hale_tape') { this.playLines(HALE_TAPE); return; }
    const sig = SIGNALS.find((s) => s.id === id);
    if (sig) this.playLines(this.radio.linesFor(sig, this.story, this.zoneId));
  }
  radioEvent(lines) {
    this.audio.play('radio_on');
    this.radioGlitchT = 3.5;
    this.playLines(lines);
  }
  updateRadio(dt) {
    const r = this.radio;
    // Interference: the Listener disturbs the band when it is near (an audible warning).
    const b = this.brain;
    const d = Math.hypot(b.x - this.player.x, b.z - this.player.z);
    const near = b.state !== 'dormant' && b.state !== 'retreat' ? clamp(1 - d / 14, 0, 1) : 0;
    r.interference = Math.max(near, this.radioGlitchT > 0 ? 0.7 : 0);
    if (near > 0 && r.on) r.freq = Math.round((r.freq + (Math.random() - 0.5) * 0.02 * near) * 100) / 100;
    const res = r.update(dt, this.story, this.zoneId, this.player.x, this.player.z);
    this.radioRes = res;
    if (res.discovered) this.onDiscover(res.discovered);
    if (res.sig?.triangulate && res.strength > 0.85 && !this.story.has(res.sig.triangulate)) {
      this.story.set(res.sig.triangulate); this.ui.toast('Signal source located: the relay tower is right here.'); this.audio.play('unlock');
    }
    const staticLevel = r.on ? clamp(1 - res.strength * 1.1 + r.interference * 0.5, 0.05, 1) : 0;
    const glitch = this.radioGlitchT > 0;
    if (glitch) this.radioGlitchT -= dt;
    this.audio.setRadio(r.on || glitch, glitch ? 0.8 : staticLevel, res.strength, res.sig?.type);
    // A playing radio is noisy: the Listener can hear it.
    this.radioNoiseT = (this.radioNoiseT || 0) - dt;
    if (r.on && this.radioNoiseT <= 0) { this.radioNoiseT = 1.5; this.noise({ x: this.player.x, z: this.player.z, radius: 4 + staticLevel * 3, kind: 'radio' }); }
    let status = '';
    if (res.sig && res.strength > 0.25) {
      const known = r.discovered.has(res.sig.id);
      status = known ? `${res.sig.type.toUpperCase()} — recorded` : (r.lockId === res.sig.id ? 'Locking on… hold steady' : 'Signal detected — centre the needle');
    } else if (r.on) status = r.interference > 0.3 ? 'Heavy interference…' : 'Static.';
    this.ui.updateRadio(res.strength, status);
  }
  onDiscover(sig) {
    this.story.set(sig.flag);
    const note = NOTES.find((n) => n.announce === sig.flag);
    this.ui.toast(`Recorded transmission: ${sig.freq.toFixed(1)} MHz` + (note ? ' · Journal updated' : ''));
    this.audio.play('unlock');
    const lines = this.radio.linesFor(sig, this.story, this.zoneId);
    this.playLines(lines);
    if (sig.response) {
      const delay = lines.reduce((t, [, x]) => t + Math.min(8, 2.2 + x.length * 0.055), 0) * 1000 + 300;
      setTimeout(() => {
        if (this.state === 'menu') return;
        const rsp = sig.response;
        if (this.ui.isOpen('radio')) this.ui.pop();
        this.ui.showChoice('Transmission', rsp.prompt, [{ v: 'yes', label: rsp.yes }, { v: 'no', label: rsp.no }], (v) => {
          if (v === 'yes') { this.story.set(rsp.yesFlag); this.ui.subtitle('You', 'This is Kestrel-9. I hear you. Who is this?'); this.ui.subtitle('Unknown', '...thank you. Now I know what you sound like.'); }
          else { this.story.set(rsp.noFlag); this.ui.subtitle('You', '...'); this.ui.subtitle('Unknown', '...I will wait. I am very good at waiting.'); }
          this.story.set(rsp.doneFlag);
        });
      }, delay);
    }
  }

  // ---------------------------------------------------------------------------------------
  // Noise, AI and director
  noise(n) {
    if (!this.brain) return;
    this.brain.hear(n);
    if (this.settings.aiDebug) this.lastNoise = n;
  }
  onAi(type, p) {
    const pos = { x: this.brain.x, y: 1.5, z: this.brain.z };
    if (type === 'ai_door') this.audio.play(p.kind === 'open' ? 'door_open' : p.kind === 'bang' ? 'bang' : 'break', { x: C(p.door.x), y: 1.2, z: C(p.door.z) });
    if (type === 'ai_state' && p.to === 'chase') { this.audio.play('listener_click', pos); this.audio.play('sting'); this.vibrate([60, 40, 60]); }
    if (type === 'ai_attack' || type === 'ai_pull') {
      if (type === 'ai_pull') this.unhide();
      this.player.health -= p.damage;
      this.audio.play('scream'); this.ui.flashDamage(); this.vibrate([200, 50, 200]);
      this.director.quiet(30);
      if (this.player.health <= 0) this.die();
      else this.ui.subtitle('You', type === 'ai_pull' ? 'It saw me hide—' : 'Get away from me!');
    }
    if (type === 'ai_vanish' && p.reason === 'light') this.audio.play('listener_click', pos);
  }
  die() {
    this.player.dead = true;
    this.state = 'paused';
    this.voice.stop();
    this.ui.showDeath('THE LISTENER HEARD YOU');
  }
  vibrate(pattern) { if (this.settings.vibration) navigator.vibrate?.(pattern); }

  // Visibility of the player for the Listener's sight check.
  playerVisibility() {
    if (this.flashlight.output(this.time) > 0.05) return 1.15;
    let lit = 0;
    for (const f of this.view.fixtures) {
      if (!this.fixtureLit(f)) continue;
      const d = Math.hypot(f.wx - this.player.x, f.wz - this.player.z);
      if (d < 6 && this.grid.lineOfSight(f.wx, f.wz, this.player.x, this.player.z)) lit = Math.max(lit, 1 - d / 12);
    }
    const base = this.grid.isOutdoor(Grid.toCell(this.player.x), Grid.toCell(this.player.z)) ? 0.6 : 0.4;
    return clamp(Math.max(base, lit + 0.4) + (this.player.sprinting ? 0.1 : 0), 0, 1.2);
  }
  findSpot(minD, maxD) {
    const px = this.player.x, pz = this.player.z;
    const cands = [];
    for (const [x, z] of this.zone.manifest) cands.push([x, z]);
    for (let i = 0; i < 30; i++) cands.push([Math.floor(this.rand() * this.grid.w), Math.floor(this.rand() * this.grid.h)]);
    const f = this.player.forward();
    let best = null, bs = -1;
    for (const [x, z] of cands) {
      if (this.grid.blocked(x, z)) continue;
      const d = Math.hypot(C(x) - px, C(z) - pz);
      if (d < minD || d > maxD) continue;
      if (!this.grid.lineOfSight(px, pz, C(x), C(z))) continue;
      const dot = ((C(x) - px) * f[0] + (C(z) - pz) * f[1]) / d;
      const score = dot > 0.2 && dot < 0.92 ? 2 + dot : dot > 0 ? 1 : 0.3; // peripheral vision preferred
      if (score > bs) { bs = score; best = [x, z]; }
    }
    return best;
  }
  directorContext() {
    const px = this.player.x, pz = this.player.z;
    const indoor = !this.grid.isOutdoor(Grid.toCell(px), Grid.toCell(pz));
    const nearDoor = this.zone.objects.some((o) => o.type === 'door' && Math.hypot(C(o.x) - px, C(o.z) - pz) < 9);
    const lightsNear = this.view.fixtures.some((f) => this.fixtureLit(f) && Math.hypot(f.wx - px, f.wz - pz) < 10);
    return {
      chapter: this.story.chapter, zone: this.zoneId, phase: this.brain.phase,
      indoor, outdoor: !indoor, nearDoor, lightsNear, powerOn: !!this.zone.powerFlag && this.powerOn(),
      inChase: this.brain.state === 'chase', notChase: this.brain.state !== 'chase',
      spot: this.brain.state === 'dormant' && !!this.findSpot(9, 20),
      busy: this.busy || this.ui.subQueue.length > 0 || this.player.hiding,
    };
  }
  runDirectorEvent(e) {
    const p = this.player, [fx, fz] = p.forward();
    const behind = { x: p.x - fx * 2 + (Math.random() - 0.5), y: 1.5, z: p.z - fz * 2 + (Math.random() - 0.5) };
    switch (e.id) {
      case 'whisper': this.audio.play('whisper', behind); break;
      case 'footsteps_above': this.audio.play('steps_above', { x: p.x + 3, y: 5, z: p.z }); break;
      case 'knock': {
        const d = this.zone.objects.filter((o) => o.type === 'door').sort((a, b) => Math.hypot(C(a.x) - p.x, C(a.z) - p.z) - Math.hypot(C(b.x) - p.x, C(b.z) - p.z))[0];
        if (d) this.audio.play('knock', { x: C(d.x), y: 1.3, z: C(d.z) });
        break;
      }
      case 'distant_howl': this.audio.play('howl', { x: p.x + (Math.random() - 0.5) * 60, y: 3, z: p.z + (Math.random() - 0.5) * 60 }); break;
      case 'breath_behind': this.audio.play('breath', { x: p.x - fx * 1.2, y: 1.6, z: p.z - fz * 1.2 }); break;
      case 'radio_burst': this.radioEvent([['Unknown', '...turn around...']]); break;
      case 'radio_name': this.radioEvent([['Unknown', 'Relief operator. I know you can hear me. I know where you are standing.']]); break;
      case 'light_flicker':
        for (const f of this.view.fixtures) if (Math.hypot(f.wx - p.x, f.wz - p.z) < 12) f.flicker = 2.5;
        break;
      case 'object_fall': {
        const a = Math.random() * Math.PI * 2;
        let x = p.x + Math.cos(a) * 3, z = p.z + Math.sin(a) * 3;
        if (this.grid.blocked(Grid.toCell(x), Grid.toCell(z))) { x = p.x + fx * 2.5; z = p.z + fz * 2.5; }
        const mesh = itemModel('bottle'); mesh.scale.setScalar(1.4); mesh.position.set(x, 2.6, z);
        this.scene.add(mesh); this.projectiles.push({ mesh, vel: new THREE.Vector3(0, 0, 0), silent: true });
        break;
      }
      case 'power_failure':
        this.powerFailT = 8; this.audio.play('breaker', { x: p.x, y: 3, z: p.z }); this.refreshLights();
        setTimeout(() => this.audio.play('whisper', behind), 2500);
        break;
      case 'shadow_far': case 'figure_watch': case 'figure_creep': {
        const s = this.findSpot(9, 20); if (!s) break;
        this.brain.manifestAt(s[0], s[1], e.id === 'shadow_far' ? 4 : e.id === 'figure_watch' ? 9 : 14, e.id === 'figure_creep' ? 'creep' : 'watch');
        this.listenerView.setShadow(e.id === 'shadow_far');
        this.stingPending = true;
        break;
      }
    }
  }
  scripted(id) {
    const p = this.player;
    switch (id) {
      case 'forest_watcher': {
        this.brain.manifestAt(12, 8, 8, 'watch'); this.listenerView.setShadow(false); this.stingPending = true;
        this.ui.subtitle('You', 'There is someone standing in the trees.');
        break;
      }
      case 'lab_blackout':
        this.powerFailT = 6; this.refreshLights(); this.audio.play('breaker', { x: p.x, y: 3, z: p.z });
        setTimeout(() => { this.brain.manifestAt(27, 7, 10, 'creep'); this.listenerView.setShadow(false); this.stingPending = true; }, 3000);
        this.ui.subtitle('You', 'Emergency lighting. Of course.');
        break;
      case 'listener_reveal': {
        this.story.set('listener_revealed');
        const far = this.brain.farthestPatrolFrom(p.x, p.z);
        this.brain.startHunt(far[0], far[1]);
        this.brain.investigate(p.x + (Math.random() - 0.5) * 8, p.z + (Math.random() - 0.5) * 4);
        this.audio.play('sting'); this.audio.play('listener_click', { x: C(far[0]), y: 1.5, z: C(far[1]) });
        this.ui.subtitle('You', 'It is down here with me. Stay quiet. Stay in the dark.');
        this.ui.toast('Crouch, hide in lockers, hold your breath, throw bottles to distract it.', 6);
        break;
      }
    }
    this.director.quiet(25);
  }
  updateTriggers() {
    const cx = Grid.toCell(this.player.x), cz = Grid.toCell(this.player.z);
    for (const o of this.zone.objects) {
      if (o.type !== 'trigger') continue;
      if (cx < o.x1 || cx > o.x2 || cz < o.z1 || cz > o.z2) continue;
      if (o.when && !conditionMet(o.when, this.story, this.zoneId)) continue;
      if (o.flag) this.story.set(o.flag);
      if (o.scripted && !this.world.triggers.includes(o.id)) { this.world.triggers.push(o.id); this.scripted(o.scripted); }
    }
  }

  // ---------------------------------------------------------------------------------------
  // Lights
  fixtureLit(f) {
    if (!this.world.lights[f.id]) return false;
    if (f.power && !this.powerOn()) return false;
    if (this.powerFailT > 0 && !f.emergency && !f.outdoor) return false;
    return true;
  }
  refreshLights() { this.lightsDirty = true; }
  updateLights(dt) {
    if (this.powerFailT > 0 && (this.powerFailT -= dt) <= 0) { this.refreshLights(); for (const f of this.view.fixtures) f.flicker = 1.2; }
    this.lightT = (this.lightT || 0) - dt;
    const nearListener = this.brain.visible ? this.brain : null;
    for (const f of this.view.fixtures) {
      let k = this.fixtureLit(f) ? 1 : 0;
      if (k && f.flicker > 0) { f.flicker -= dt; k = Math.random() < 0.45 ? 0.05 : 1; }
      // Light manipulation: the Listener disturbs lights near it.
      if (k && nearListener && Math.hypot(f.wx - nearListener.x, f.wz - nearListener.z) < 7) k = Math.random() < 0.3 ? 0.1 : 0.8;
      if (k && f.lantern) k *= 0.85 + Math.sin(this.time * 9 + f.wx) * 0.1;
      f.k = k;
      f.emissive.color.copy(f.baseColor).multiplyScalar(k > 0 ? 0.3 + 0.7 * k : 0.04);
    }
    if (this.lightT <= 0 || this.lightsDirty) {
      this.lightT = 0.2; this.lightsDirty = false;
      const lit = this.view.fixtures.filter((f) => this.fixtureLit(f))
        .map((f) => ({ f, d: Math.hypot(f.wx - this.player.x, f.wz - this.player.z) }))
        .sort((a, b) => a.d - b.d).slice(0, this.pool.length);
      this.assigned = lit.map((x) => x.f);
    }
    this.pool.forEach((l, i) => {
      const f = this.assigned?.[i];
      if (!f) { l.intensity = 0; return; }
      l.position.set(f.wx, f.wy, f.wz);
      l.color.copy(f.baseColor);
      l.intensity = (f.post ? 60 : f.lantern ? 24 : 45) * f.k;
      l.distance = f.post ? 14 : 10;
    });
  }

  // ---------------------------------------------------------------------------------------
  // Weather
  setupRain() {
    const N = 2000;
    const pos = new Float32Array(N * 3);
    for (let i = 0; i < N; i++) { pos[i * 3] = (Math.random() - 0.5) * 30; pos[i * 3 + 1] = Math.random() * 12; pos[i * 3 + 2] = (Math.random() - 0.5) * 30; }
    this.rainGeo = new THREE.BufferGeometry();
    this.rainGeo.setAttribute('position', new THREE.BufferAttribute(pos, 3));
    this.rain = new THREE.Points(this.rainGeo, new THREE.PointsMaterial({ color: 0x8a9ab0, size: 0.06, transparent: true, opacity: 0.55, depthWrite: false, fog: true }));
    this.rain.frustumCulled = false;
    this.scene.add(this.rain);
  }
  rainActive() { return !!this.zone.rain && this.zone.rain.chapters.includes(this.story.chapter); }
  updateWeather(dt) {
    const indoor = !this.grid.isOutdoor(Grid.toCell(this.player.x), Grid.toCell(this.player.z));
    const raining = this.rainActive();
    this.rain.visible = raining && !indoor;
    if (this.rain.visible) {
      const a = this.rainGeo.attributes.position, n = Math.min(a.count, QUALITY[this.settings.quality].rain);
      for (let i = 0; i < n; i++) {
        let y = a.getY(i) - 16 * dt;
        if (y < 0) y += 12;
        a.setY(i, y);
      }
      a.needsUpdate = true;
      this.rain.position.set(this.player.x, 0, this.player.z);
    }
    let hemi = this.baseHemi * this.settings.brightness * 2.4;
    if (this.zone.lightning && raining) {
      this.lightningT -= dt;
      if (this.lightningT <= 0) { this.lightningT = 18 + Math.random() * 25; this.flashT = 0.35; setTimeout(() => this.audio.play('thunder'), 1200 + Math.random() * 1500); }
      if (this.flashT > 0) { this.flashT -= dt; if (Math.sin(this.flashT * 60) > 0) hemi += 3.5; }
    }
    this.hemi.intensity = hemi;
    this.fill.intensity = 1.3 * this.settings.brightness;
    const tension = this.brain.state === 'chase' ? 1 : this.brain.state === 'manifest' || this.brain.state === 'investigate' ? 0.6 : this.story.chapter / 10;
    this.audio.setAmbience({
      drone: 0.22, rain: raining ? 1 : 0, wind: this.zone.rain ? 0.7 : 0.15, indoor,
      hum: this.powerOn() && this.zone.powerFlag ? 1 : 0, tension,
    });
  }

  // ---------------------------------------------------------------------------------------
  // Endings
  triggerEnding(id) {
    this.story.ending = id;
    this.story.set('ending_chosen');
    if (!this.profile.endings.includes(id)) this.profile.endings.push(id);
    if (id === 'loop') this.profile.loops++;
    this.saveProfile();
    this.state = 'ending';
    this.radio.on = false; this.voice.stop();
    this.ui.showHud(false); this.touch.show(false);
    this.audio.play('sting');
    this.lastEnding = id;
    this.ui.showEnding(ENDINGS[id], this.profile.endings);
  }
  endingContinue() {
    if (this.lastEnding === 'loop') { this.newGame(true); return; }
    this.state = 'menu';
    this.ui.closeAll();
    this.ui.showMain(!!this.saves.latest(), this.profile.endings.map((e) => ENDINGS[e].title));
    this.ui.showCredits();
  }

  // ---------------------------------------------------------------------------------------
  // Main loop
  frame() {
    this.timer.update();
    const rawDt = Math.min(Math.max(this.timer.getDelta(), 0), 0.1);
    const lim = this.settings.fpsLimit;
    this.accum += rawDt;
    if (lim && this.accum < 1 / lim - 0.002) return;
    const dt = Math.min(this.accum, 0.05);
    this.accum = 0;
    this.time += dt;
    this.fpsFrames++; this.fpsT += dt;
    if (this.fpsT >= 1) { this.fps = Math.round(this.fpsFrames / this.fpsT); this.fpsFrames = 0; this.fpsT = 0; }

    this.input.poll(dt);
    const nav = this.input.takeNav();
    if (this.ui.stack.length) {
      for (const n of nav) this.ui.navigate(n);
      if (this.input.pressed('radio') && this.ui.top()?.name === 'radio') this.openPortableRadio();
      if (this.input.pressed('inventory') && this.ui.top()?.name === 'inventory') { this.ui.pop(); this.resumeFromScreen(); }
      if (this.input.pressed('journal') && this.ui.top()?.name === 'journal') { this.ui.pop(); this.resumeFromScreen(); }
    }
    this.ui.update(dt);

    if (this.state === 'playing' || (this.state === 'paused' && this.cranking)) this.updatePlaying(dt);
    if (this.zoneId) this.ui.setFps(this.settings.showFps, this.fps, `· ${this.renderer.info.render.calls} draws`);
    this.input.endFrame();

    if (this.ui.top()?.name === 'inspect') {
      if (!this.input.pointerLocked) this.inspectRoot.rotation.y += dt * 0.3;
      const r = this.canvas;
      this.inspectCam.aspect = r.width / r.height; this.inspectCam.updateProjectionMatrix();
      this.renderer.render(this.inspectScene, this.inspectCam);
    } else if (this.view) {
      if (this.composer) { this.afterimage.uniforms.damp.value = clamp(0.55 + Math.abs(this.lookSpeed || 0) * 0.02, 0.55, 0.8); this.composer.render(dt); }
      else this.renderer.render(this.scene, this.camera);
    } else {
      this.renderer.render(this.scene, this.camera);
    }
  }

  updatePlaying(dt) {
    const inp = this.input, p = this.player;
    if (this.zoneRebuild && !this.busy) {
      this.zoneRebuild = false;
      const keepBrain = this.brain;
      this.loadZone(this.zoneId, null, { x: p.x, z: p.z, yaw: p.yaw, pitch: p.pitch });
      if (keepBrain && keepBrain.phase === this.brain.phase && keepBrain.state !== 'dormant') {
        Object.assign(this.brain, { x: keepBrain.x, z: keepBrain.z, state: keepBrain.state, awareness: keepBrain.awareness, lastKnown: keepBrain.lastKnown, visible: keepBrain.visible });
        this.brain.repath(keepBrain.goal?.x ?? p.x, keepBrain.goal?.z ?? p.z);
      }
    }
    if (this.cranking) {
      this.flashlight.crank(dt); this.ui.refreshBattery();
      this.crankT = (this.crankT || 0) - dt;
      if (this.crankT <= 0) { this.crankT = 0.45; this.audio.play('crank'); this.noise({ x: p.x, z: p.z, radius: 5, kind: 'crank' }); }
      if (this.state !== 'playing') return;
    }
    const screen = this.ui.top()?.name; // radio / keypad keep the world running
    const free = !screen;

    if (free && !p.dead) {
      if (inp.pressed('pause')) { this.pause(); return; }
      if (inp.pressed('crouch') && inp.lastDevice !== 'touch') { inp.crouchToggled = !inp.crouchToggled; if (inp.crouchToggled) inp.sprintToggled = false; }
      if (inp.pressed('flashlight')) { if (this.flashlight.battery <= 0) this.ui.toast('The flashlight battery is dead.'); else { this.flashlight.toggle(); this.audio.play('switch'); } }
      if (inp.pressed('brightness')) { this.ui.toast('Flashlight brightness ' + this.flashlight.cycleLevel() + '/3'); }
      if (inp.pressed('radio')) this.openPortableRadio();
      if (inp.pressed('inventory')) { this.ui.showInventory(); return; }
      if (inp.pressed('journal')) { this.ui.showJournal(); return; }
      if (inp.pressed('throw')) this.throwItem();
      if (inp.pressed('debug')) { this.settings.aiDebug = !this.settings.aiDebug; }
      if (p.hiding && (inp.pressed('interact')) && this.hideEnterT <= 0) this.unhide();
      else if (this.target && !this.busy) {
        if (inp.pressed('interact')) this.act(this.target, 'main');
        else if (inp.pressed('alt') && this.prompt(this.target)?.alt) this.act(this.target, 'alt');
      }
      inp.crank = inp.held('crank');
      if (inp.held('crank') && !this.cranking) { this.flashlight.crank(dt); this.crankT = (this.crankT || 0) - dt; if (this.crankT <= 0) { this.crankT = 0.45; this.audio.play('crank'); this.noise({ x: p.x, z: p.z, radius: 5, kind: 'crank' }); } }
    } else {
      inp.touchMove.x = inp.touchMove.y = 0;
    }

    // Player
    if (!free) { inp.takeLook(); }
    const before = p.yaw;
    const res = free ? p.update(dt, inp, this.grid, this.settings, (n) => this.noise(n)) : (p.updateBreath(dt, inp, (n) => this.noise(n)), { step: null });
    this.lookSpeed = wrapAngle(p.yaw - before) / Math.max(dt, 1e-3);
    if (res.step) this.audio.footstep(res.step.surface, res.step.intensity);
    if (p.gasped) { p.gasped = false; this.audio.play('gasp'); }
    if (p.panted) { p.panted = false; if (this.story.chapter >= 3) this.audio.noiseBurst({ dur: 0.5, type: 'bandpass', freq: 1100, vol: 0.05, attack: 0.1 }); }
    if (this.hideEnterT > 0) this.hideEnterT -= dt;

    // Camera
    if (p.hiding) {
      this.camera.position.set(p.hiding.wx - Math.sin(p.hiding.yaw) * 0.15, 1.6, p.hiding.wz - Math.cos(p.hiding.yaw) * 0.15);
      p.yaw = p.hiding.yaw + clamp(wrapAngle(p.yaw - p.hiding.yaw), -0.5, 0.5);
      p.pitch = clamp(p.pitch, -0.4, 0.3);
    } else {
      const s = Math.sin(p.yaw), c = Math.cos(p.yaw);
      this.camera.position.set(p.x + c * p.bobX, p.eyeH + p.bobY, p.z - s * p.bobX);
    }
    this.camera.rotation.set(p.pitch, p.yaw, 0);
    this.camera.updateMatrixWorld();
    const [fx, fz] = p.forward();
    this.audio.updateListener(this.camera.position.x, this.camera.position.y, this.camera.position.z, fx, fz);

    // Flashlight
    const ok = this.flashlight.on;
    this.flashlight.update(dt);
    if (ok && !this.flashlight.on) { this.ui.toast('Your flashlight died. Use a battery or crank it (Inventory).'); }
    const out = this.flashlight.output(this.time);
    this.spot.intensity = out * 75;
    this.spot.angle = 0.55 + (3 - this.flashlight.level) * 0.05;

    // Doors animate toward their state
    for (const id in this.objs) { const r = this.objs[id]; if (r.def.type === 'door' && r.view) this.poseDoor(r, 1 - Math.exp(-dt * 8)); }

    // Interaction
    this.updateTarget();
    const pr = free && this.target ? this.prompt(this.target) : null;
    const hidingPrompt = p.hiding ? { main: 'Leave the locker' } : null;
    this.ui.setPrompt(hidingPrompt || pr, inp.lastDevice);
    this.touch.setInteract((hidingPrompt || pr)?.main ? shortLabel((hidingPrompt || pr).main) : null, pr?.alt || null);
    this.touch.setState({ sprint: inp.sprintToggled, crouch: inp.crouchToggled, light: this.flashlight.on, radio: this.radio.on, throwable: this.has('bottle') });

    this.updateTriggers();
    this.updateProjectiles(dt);
    this.updateRadio(dt);

    // Listener
    const b = this.brain;
    const hidden = !!p.hiding && this.hideEnterT <= 0;
    const toL = Math.hypot(b.x - p.x, b.z - p.z);
    const dirDot = toL > 0 ? ((b.x - p.x) * fx + (b.z - p.z) * fz) / toL : 0;
    const losToL = this.grid.lineOfSight(p.x, p.z, b.x, b.z);
    const lookingAt = b.visible && dirDot > 0.82 && losToL;
    b.update(dt, {
      x: p.x, z: p.z, hidden, hideSpot: p.hiding, enteringHide: p.hiding && this.hideEnterT > 0 ? p.hiding : null,
      visibility: this.playerVisibility(), crouched: p.crouched,
      litMe: out > 0.1 && dirDot > 0.95 && toL < 16 && losToL, lookingAt,
    });
    if (b.state !== 'manifest') this.listenerView.setShadow(false);
    if (lookingAt && this.stingPending) { this.stingPending = false; this.audio.play('sting'); this.vibrate(40); }
    this.listenerView.update(dt, b, this.time);
    if (b.visible && b.state !== 'manifest' && b.speed > 0.2) {
      this.lStepT = (this.lStepT || 0) - dt * b.speed;
      if (this.lStepT <= 0) { this.lStepT = 1.3; this.audio.play('listener_step', { x: b.x, y: 0.3, z: b.z }); }
    }
    const chase = b.state === 'chase';
    this.audio.heartbeat(dt, chase ? 1 : b.state === 'investigate' || b.state === 'search' ? clamp(1 - toL / 18, 0, 0.7) : 0);

    // Director (only outside scripted beats, never during a chase)
    const ev = this.director.update(dt, this.directorContext());
    if (ev) this.runDirectorEvent(ev);

    this.updateLights(dt);
    this.updateWeather(dt);

    // HUD
    this.ui.setMeters(this.flashlight.battery, p.stamina, p.breath / 7 * 100, this.flashlight.on);
    this.minimap.update(dt, p, this.world, (id) => this.world.doors[id]);
    this.ui.setMiniRadio(this.radio.on && this.radio.mode === 'portable' && screen !== 'radio', this.radio.freq, this.radioRes?.strength || 0);
    const fear = chase ? 1 : b.visible ? 0.5 : 0;
    this.ui.setVignette(p.health, hidden, p.holdingBreath, fear);
    if (this.settings.aiDebug) {
      this.ui.setDebug(true, { ...b.debugInfo(), visibility: this.playerVisibility().toFixed(2), hidden: String(hidden), lastNoise: this.lastNoise ? `${this.lastNoise.kind} r=${this.lastNoise.radius.toFixed(1)}` : '-', director: this.director.history.slice(0, 3).join(', ') || '-' });
      this.listenerView.debug(true, b, this.scene);
    } else { this.ui.setDebug(false); this.listenerView.debug(false); }
  }

  // ---------------------------------------------------------------------------------------
  // Test / QA hooks (used by tests/smoke/*.mjs). Not needed for normal play.
  debugApi() {
    const g = this;
    return {
      game: g,
      state: () => ({ state: g.state, zone: g.zoneId, chapter: g.story.chapter, flags: [...g.story.flags], x: g.player.x, z: g.player.z, health: g.player.health, inventory: g.inventory.toJSON(), ai: g.brain?.debugInfo(), screens: g.ui.stack.map((s) => s.name), draws: g.renderer.info.render.calls, triangles: g.renderer.info.render.triangles, fps: g.fps }),
      teleport: (cx, cz, yaw) => { g.player.x = C(cx); g.player.z = C(cz); if (yaw !== undefined) g.player.yaw = yaw; g.player.hiding = null; },
      interact: (id, which = 'main') => { const r = g.objs[id]; if (!r) throw new Error('No object ' + id + ' in zone ' + g.zoneId); g.act(r, which); return g.prompt(r); },
      prompt: (id) => g.prompt(g.objs[id]),
      tune: (f, mode = 'portable') => { g.radio.mode = mode; g.radio.on = true; g.radio.tune(f); },
      advance: (secs) => { for (let t = 0; t < secs; t += 1 / 30) g.updatePlaying(1 / 30); },
      choose: (v) => g.ui.handle('choice', { dataset: { v } }),
      keypad: (code) => g.ui.keySubmit(code),
      closeScreens: () => { g.ui.closeAll(); g.resumeFromScreen(); },
      give: (id, n = 1) => g.inventory.add(id, n),
    };
  }
}

function shortLabel(s) {
  if (s.length <= 16) return s;
  const first = s.split(/[ :(]/)[0];
  return { Pick: 'Take', Read: 'Read', Open: 'Open', Close: 'Close', Switch: 'Switch', Hide: 'Hide', Throw: 'Throw', Enter: 'Code', Use: 'Use', Replace: 'Fix', Restart: 'Start', Tighten: 'Repair', Play: 'Play', Unlock: 'Unlock', Unbolt: 'Unbolt', Leave: 'Leave', Climb: 'Climb', Descend: 'Descend', Take: 'Take', Return: 'Go', Plant: 'Plant', Broadcast: 'Broadcast', Step: 'Step in', Tune: 'Tune' }[first] || first;
}
