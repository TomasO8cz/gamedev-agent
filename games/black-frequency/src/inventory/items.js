// Item definitions (data-driven). `kind` drives what "Use" does.
export const ITEMS = {
  battery: { name: 'Battery', kind: 'battery', stack: 3, desc: 'A 9V battery. Replaces the flashlight cell (restores 100%).', color: 0x3a6fd8 },
  medkit: { name: 'Medical Kit', kind: 'medical', heal: 60, stack: 1, desc: 'Field dressing, antiseptic and a syringe of something labelled "for shock". Restores 60 health.', color: 0xd8d8d8 },
  painkillers: { name: 'Painkillers', kind: 'medical', heal: 25, stack: 2, desc: 'Half a blister pack. Restores 25 health.', color: 0xffffff },
  bottle: { name: 'Empty Bottle', kind: 'throwable', stack: 3, desc: 'Throw it to make a noise somewhere else. The Listener follows sound.', color: 0x2f6a3a },
  fuse: { name: 'Generator Fuse', kind: 'key', stack: 1, desc: 'A 60A cartridge fuse. Fits the station generator.', color: 0xc8a040 },
  wrench: { name: 'Adjustable Wrench', kind: 'tool', stack: 1, desc: 'Heavy and reliable. Good for antenna bolts.', color: 0x8a8f96 },
  gate_key: { name: 'Gate Key', kind: 'key', stack: 1, desc: 'A brass key on a tag: "FOREST GATE - DO NOT LEAVE OPEN".', color: 0xd4b048 },
  access_card: { name: 'Access Card', kind: 'key', stack: 1, desc: 'Magnetic card, Kestrel-9 maintenance. The name has been scratched off.', color: 0xe0e0e0 },
  keycard_l2: { name: 'Level 2 Keycard', kind: 'key', stack: 1, desc: 'DR. M. VOSS - PROJECT ZERO - LEVEL 2.', color: 0xd04040 },
  hale_tape: { name: "Hale's Tape", kind: 'quest', stack: 1, desc: 'A cassette labelled "LISTEN TO THIS FIRST". Use it to play it on your recorder.', color: 0x222222, plays: 'hale_tape' },
  copy_tape: { name: 'Unlabelled Tape', kind: 'quest', stack: 1, desc: 'Your voice is on it. You never recorded it.', color: 0x6a1010 },
  charges: { name: 'Demolition Charges', kind: 'quest', stack: 1, desc: 'Two shaped charges with a shared timer. Enough to silence a machine.', color: 0x6a6a30 },
};

export function itemDef(id) {
  const d = ITEMS[id];
  if (!d) throw new Error('Unknown item ' + id);
  return d;
}
