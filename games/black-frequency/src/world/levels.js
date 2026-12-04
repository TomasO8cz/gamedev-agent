// Zone data: maps, objects, lights, spawn points, AI patrol routes and weather.
// Pure data. One zone is loaded at a time (level streaming) by world/worldView.js.
// Coordinates are grid cells (CELL = 2 m). yaw 0 faces north (-z), PI faces south (+z).
const N = 0, S = Math.PI, E = -Math.PI / 2, W = Math.PI / 2;

export const ZONES = {
  station: {
    name: 'Kestrel-9 Transmission Station',
    seed: 9,
    rows: [
      'FFFFFFFFFFFFFFFFFFFFFFFFFFFFFF',
      'F,,T,,,,,,,,,,,,,,,,,,,,,,T,,F',
      'F,,BBBBBBBBBBBBBBBBBBBBBBBB,,F',
      'F,,B......#......#........B,,F',
      'F,,B......#......#........B,,F',
      'F,,B......#......#........B,,F',
      'F,,B......#......#........B,,F',
      'F,,B###D######D#######D###B,,F',
      'F,,B......................B,,F',
      'F,,B###D######D#######D###B,,F',
      'F,,B......#......#........B,,F',
      'F,,B......#......#........B,,F',
      'F,,B......#......#........B,,F',
      'F,,BBBBBBBBBBBDBBBBBBBBBBBB,,F',
      'F,,,,,,,,,,,,,,,,,,,,,,,,,,,,F',
      'F,T,,,,,,,,,,,,,,,,,,,,,,T,,,F',
      'F,,,,,,,,,,,,,,,,,,,,,,,,,,,,F',
      'F,,,T,,,,,,,,,,,,,,,,,,,,,T,,F',
      'F,,,,,,,,,,,,,,,,,,,,,,,,,,,,F',
      'FFFFFFFFFFFFFFGFFFFFFFFFFFFFFF',
    ],
    treeDensity: 0,
    ambient: { sky: 0x4a5a78, ground: 0x1c1c20, intensity: 0.7 },
    fog: { color: 0x10141c, near: 6, far: 42 },
    rain: { chapters: [1, 2, 3, 6] },
    powerFlag: 'station_power',
    spawns: {
      start: { x: 9, z: 17, yaw: N },
      from_forest: { x: 14, z: 18, yaw: N },
      from_lab: { x: 23, z: 11, yaw: E },
      ch6: { x: 23, z: 11, yaw: E },
    },
    patrol: [[5, 8], [24, 8], [6, 4], [13, 4], [21, 5], [6, 11], [13, 11], [21, 11], [14, 8]],
    manifest: [[5, 15], [25, 16], [25, 8], [4, 8], [20, 18], [3, 14]],
    lights: [
      { id: 'st_ctrl', x: 6, z: 5, color: 0xcfe3ff, power: true, on: true },
      { id: 'st_arch', x: 13, z: 5, color: 0xffe2b0, power: true, on: false },
      { id: 'st_gen', x: 21, z: 5, color: 0xff6040, power: false, on: true, emergency: true },
      { id: 'st_cor1', x: 8, z: 8, color: 0xdfe8ff, power: true, on: true },
      { id: 'st_cor2', x: 19, z: 8, color: 0xdfe8ff, power: true, on: true },
      { id: 'st_bunk', x: 6, z: 11, color: 0xffd9a0, power: true, on: false },
      { id: 'st_hall', x: 13, z: 11, color: 0xffe6c0, power: true, on: true },
      { id: 'st_work', x: 21, z: 11, color: 0xdfe8ff, power: true, on: true },
      { id: 'yard1', x: 10, z: 14, color: 0xffc070, power: false, on: true, outdoor: true, post: true },
      { id: 'yard2', x: 19, z: 14, color: 0xffc070, power: false, on: true, outdoor: true, post: true },
    ],
    objects: [
      { id: 'door_ctrl', type: 'door', x: 7, z: 7, lockable: true, lock: { flag: 'station_power', msg: 'The control room door is magnetic. No power.' } },
      { id: 'door_arch', type: 'door', x: 14, z: 7, lockable: true },
      { id: 'door_gen', type: 'door', x: 22, z: 7, lockable: true },
      { id: 'door_bunk', type: 'door', x: 7, z: 9, lockable: true },
      { id: 'door_hallc', type: 'door', x: 14, z: 9, lockable: true },
      { id: 'door_work', type: 'door', x: 22, z: 9, lockable: true },
      { id: 'door_main', type: 'door', x: 14, z: 13, lockable: true, exterior: true },
      { id: 'gate_forest', type: 'transition', x: 14, z: 19, model: 'gate', to: 'forest', spawn: 'from_station',
        requires: { item: 'gate_key', chapterMin: 3 }, msg: 'The forest gate is chained shut.', label: 'Open the gate',
        earlyMsg: 'You have the gate key, but you are not done at the station. Check your journal objectives first.' },

      { id: 'console', type: 'console', x: 6, z: 3, facing: S },
      { id: 'ctrl_desk', type: 'prop', model: 'desk', x: 8, z: 3, facing: S, blocking: true },
      { id: 'ctrl_chair', type: 'prop', model: 'chair', x: 6, z: 4, facing: N },
      { id: 'sw_ctrl', type: 'switch', x: 8, z: 6, facing: N, lights: ['st_ctrl'] },
      { id: 'doc_deadair', type: 'document', x: 8, z: 3, doc: 'doc_deadair', onProp: 0.8, when: { chapterMin: 6 } },
      { id: 'doc_hale_2', type: 'document', x: 9, z: 6, doc: 'doc_hale_2', onProp: 0 },

      { id: 'shelf_a1', type: 'prop', model: 'shelf', x: 11, z: 3, facing: S, blocking: true },
      { id: 'shelf_a2', type: 'prop', model: 'shelf', x: 16, z: 3, facing: S, blocking: true },
      { id: 'cabinet', type: 'keypad', x: 13, z: 3, facing: S, code: '3108', flag: 'cabinet_open',
        gives: [{ item: 'hale_tape', count: 1 }, { item: 'gate_key', count: 1 }] },
      { id: 'sw_arch', type: 'switch', x: 15, z: 6, facing: N, lights: ['st_arch'] },
      { id: 'arch_battery', type: 'pickup', x: 11, z: 6, item: 'battery', count: 1 },

      { id: 'generator', type: 'generator', x: 21, z: 4, facing: S, needs: 'fuse', flag: 'station_power' },
      { id: 'barrel1', type: 'prop', model: 'barrel', x: 25, z: 3, blocking: true },
      { id: 'barrel2', type: 'prop', model: 'barrel', x: 24, z: 3, blocking: true },
      { id: 'sw_gen', type: 'switch', x: 23, z: 6, facing: N, lights: ['st_gen'] },
      { id: 'decal_gen', type: 'decal', x: 18, z: 4, facing: E, text: 'FUSE IN BUNKS\n- D.H.' },

      { id: 'sw_cor', type: 'switch', x: 12, z: 8, facing: S, lights: ['st_cor1', 'st_cor2'] },

      { id: 'bed1', type: 'prop', model: 'bed', x: 4, z: 10, facing: E, blocking: true },
      { id: 'bed2', type: 'prop', model: 'bed', x: 4, z: 12, facing: E, blocking: true },
      { id: 'locker_bunk', type: 'locker', x: 9, z: 11, facing: W },
      { id: 'fuse', type: 'pickup', x: 5, z: 12, item: 'fuse', count: 1, when: { chapterMax: 1 } },
      { id: 'bunk_battery', type: 'pickup', x: 8, z: 12, item: 'battery', count: 1 },
      { id: 'bunk_pills', type: 'pickup', x: 5, z: 10, item: 'painkillers', count: 1 },
      { id: 'sw_bunk', type: 'switch', x: 8, z: 10, facing: S, lights: ['st_bunk'] },
      { id: 'decal_bunk', type: 'decal', x: 6, z: 12, facing: N, text: "DON'T ANSWER IT" },

      { id: 'hall_table', type: 'prop', model: 'table', x: 12, z: 10, blocking: true },
      { id: 'doc_hale_1', type: 'document', x: 12, z: 10, doc: 'doc_hale_1', onProp: 0.8 },
      { id: 'sw_hall', type: 'switch', x: 15, z: 12, facing: N, lights: ['st_hall'] },
      { id: 'trg_enter', type: 'trigger', x1: 11, z1: 10, x2: 16, z2: 12, flag: 'entered_station' },

      { id: 'workbench', type: 'prop', model: 'desk', x: 19, z: 10, facing: S, blocking: true },
      { id: 'crate_w1', type: 'prop', model: 'crate', x: 25, z: 12, blocking: true },
      { id: 'crate_w2', type: 'prop', model: 'crate', x: 25, z: 10, blocking: true },
      { id: 'hatch', type: 'transition', x: 24, z: 11, model: 'hatch', to: 'lab', spawn: 'from_station',
        requires: { item: 'access_card', chapterMin: 4 }, msg: 'A steel hatch. The card reader is dark: ACCESS CARD REQUIRED.', label: 'Descend the hatch' },
      { id: 'work_bottles', type: 'pickup', x: 20, z: 12, item: 'bottle', count: 2 },
      { id: 'locker_work', type: 'locker', x: 18, z: 12, facing: E },
      { id: 'sw_work', type: 'switch', x: 19, z: 12, facing: N, lights: ['st_work'] },
      { id: 'decal_work', type: 'decal', x: 25, z: 11, facing: W, text: 'IT LISTENS', when: { chapterMin: 4 } },
      { id: 'work_medkit', type: 'pickup', x: 21, z: 10, item: 'medkit', count: 1, when: { chapterMin: 6 } },

      { id: 'car', type: 'prop', model: 'car', x: 8, z: 16, blocking: true },
      { id: 'yard_bottle', type: 'pickup', x: 16, z: 15, item: 'bottle', count: 1 },
      { id: 'trg_dead_air', type: 'trigger', x1: 18, z1: 3, x2: 25, z2: 6, flag: 'gen_room_ch6', when: { chapterMin: 6 } },
    ],
  },

  forest: {
    name: 'Kestrel Forest',
    seed: 31,
    rows: [
      'FFFFFFFFFFFFFFGFFFFFFFFFFFFFFFFF',
      'F,,,,,,,,,,,,,:,,,,,,,,,,,,,,,,F',
      'F,,,,,,,,,,,,,:,,,,,,,,,,,,,,,,F',
      'F,,,,,,,,,,,,,:::::::::,,,,,,,,F',
      'F,,,,,,,,,,,,,,,,,,,,,:,,,,,,,,F',
      'F,,,,,,,,,,,,,,,,,,,,,:,,,,,,,,F',
      'F,,,:::::::::::::::::::,,,,,,,,F',
      'F,,,:,,,,,,,,,,,,,,,,,:,,,,,,,,F',
      'F,,,:,,,,,,,,,,,,,,,,,::::::,,,F',
      'F,,,:,,,,,,,,,,,,,,,,,,,,,,:,,,F',
      'F,BBDBBB,,,,,,,,,,,,,,,,,,:::::F',
      'F,B....B,,,,,,,,,,,,,,,,,,:::::F',
      'F,B....B,,,,,,,,,,,,,,,,,,:::::F',
      'F,B....B,,,,,,,,,,,,,,,,,,:::::F',
      'F,BBBBBB,,,,,,,,,,,,,,,,,,,,,,,F',
      'F,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,F',
      'F,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,F',
      'FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF',
    ],
    treeDensity: 0.2,
    ambient: { sky: 0x50648a, ground: 0x182018, intensity: 0.75 },
    fog: { color: 0x161b20, near: 4, far: 32 },
    rain: { chapters: [3, 4, 5, 6, 7] },
    lightning: true,
    spawns: { from_station: { x: 14, z: 1, yaw: S } },
    patrol: [[14, 3], [4, 7], [22, 8], [28, 12], [14, 6]],
    manifest: [[10, 4], [20, 12], [16, 15], [25, 3], [9, 9], [18, 2], [27, 15]],
    lights: [
      { id: 'cabin_lamp', x: 5, z: 12, color: 0xffa860, power: false, on: true, lantern: true },
    ],
    objects: [
      { id: 'gate_station', type: 'transition', x: 14, z: 0, model: 'gate', to: 'station', spawn: 'from_forest', label: 'Return to the station',
        setFlag: 'returned_station' },
      { id: 'door_cabin', type: 'door', x: 4, z: 10, lockable: true, exterior: true },
      { id: 'cabin_table', type: 'prop', model: 'table', x: 5, z: 11, blocking: true },
      { id: 'doc_hale_3', type: 'document', x: 5, z: 11, doc: 'doc_hale_3', onProp: 0.8 },
      { id: 'wrench', type: 'pickup', x: 3, z: 13, item: 'wrench', count: 1 },
      { id: 'access_card', type: 'pickup', x: 6, z: 13, item: 'access_card', count: 1 },
      { id: 'cabin_battery', type: 'pickup', x: 3, z: 11, item: 'battery', count: 1 },
      { id: 'cabin_bed', type: 'prop', model: 'bed', x: 6, z: 12, facing: N, blocking: true },
      { id: 'sw_cabin', type: 'switch', x: 3, z: 12, facing: E, lights: ['cabin_lamp'], label: 'Lantern' },
      { id: 'decal_cabin', type: 'decal', x: 4, z: 13, facing: N, text: '93.7\nDO NOT REPLY' },
      { id: 'tower', type: 'tower', x: 28, z: 12, needs: 'wrench', flag: 'antenna_repaired' },
      { id: 'forest_bottle', type: 'pickup', x: 22, z: 6, item: 'bottle', count: 1 },
      { id: 'forest_pills', type: 'pickup', x: 27, z: 9, item: 'painkillers', count: 1 },
      { id: 'trg_cabin', type: 'trigger', x1: 2, z1: 7, x2: 7, z2: 9, scripted: 'forest_watcher', once: true },
    ],
  },

  lab: {
    name: 'Underground Laboratory',
    seed: 77,
    rows: [
      '##############################',
      '#....#.......#......#........#',
      '#....#.......#......#........#',
      '#....#.......#......#........#',
      '#....#.......#......#........#',
      '##D######D######D#######D#####',
      '#............................#',
      '#............................#',
      '####D#####D######D######D#####',
      '#.......#.......#......#.....#',
      '#.......#.......#......#.....#',
      '#.......#.......#......#.....#',
      '##############################',
    ],
    treeDensity: 0,
    ambient: { sky: 0x3a4a5c, ground: 0x161616, intensity: 0.65 },
    fog: { color: 0x0c0e12, near: 5, far: 34 },
    powerFlag: 'lab_power',
    spawns: {
      from_station: { x: 3, z: 3, yaw: S },
      from_zero: { x: 26, z: 10, yaw: N },
      ch7: { x: 3, z: 3, yaw: S },
    },
    patrol: [[3, 6], [14, 7], [27, 6], [9, 3], [17, 3], [24, 3], [4, 10], [19, 10], [20, 6], [8, 7]],
    manifest: [[27, 7], [1, 7], [14, 7], [24, 2]],
    lights: [
      { id: 'lab_lift', x: 2, z: 3, color: 0xff4a3a, power: false, on: true, emergency: true },
      { id: 'lab_sec', x: 9, z: 3, color: 0xcfe0ff, power: true, on: true },
      { id: 'lab_brk', x: 17, z: 3, color: 0xff4a3a, power: false, on: true, emergency: true },
      { id: 'lab_arc', x: 24, z: 3, color: 0xcfe0ff, power: true, on: true },
      { id: 'lab_c1', x: 5, z: 6, color: 0xcfe0ff, power: true, on: true },
      { id: 'lab_c2', x: 14, z: 7, color: 0xcfe0ff, power: true, on: true },
      { id: 'lab_c3', x: 24, z: 6, color: 0xcfe0ff, power: true, on: true },
      { id: 'lab_dorm', x: 4, z: 10, color: 0xffe0b0, power: true, on: true },
      { id: 'lab_copy', x: 12, z: 10, color: 0x9fffd0, power: true, on: true },
      { id: 'lab_store', x: 19, z: 10, color: 0xcfe0ff, power: true, on: true },
      { id: 'lab_lobby', x: 26, z: 10, color: 0xcfe0ff, power: true, on: true },
    ],
    objects: [
      { id: 'lab_ladder', type: 'transition', x: 1, z: 1, model: 'ladder', to: 'station', spawn: 'from_lab', label: 'Climb to the station',
        requires: { chapterMax: 6 }, msg: 'There is no going back now.' },
      { id: 'ldoor_lift', type: 'door', x: 2, z: 5, lockable: true },
      { id: 'ldoor_sec', type: 'door', x: 9, z: 5, lockable: true },
      { id: 'ldoor_brk', type: 'door', x: 16, z: 5, lockable: true },
      { id: 'ldoor_arc', type: 'door', x: 24, z: 5, lockable: true },
      { id: 'ldoor_dorm', type: 'door', x: 4, z: 8, lockable: true },
      { id: 'ldoor_copy', type: 'door', x: 10, z: 8, lockable: true,
        lock: { flag: 'copy_heard', msg: 'The door will not move. Your radio hisses... something on 77.7?' } },
      { id: 'ldoor_store', type: 'door', x: 17, z: 8, lockable: true },
      { id: 'ldoor_lobby', type: 'door', x: 24, z: 8, lockable: true, lock: { item: 'keycard_l2', msg: 'Card reader: LEVEL 2 CLEARANCE REQUIRED.' } },

      { id: 'sec_desk', type: 'prop', model: 'desk', x: 8, z: 1, facing: S, blocking: true },
      { id: 'sec_monitors', type: 'prop', model: 'monitors', x: 10, z: 1, facing: S, blocking: true },
      { id: 'doc_security', type: 'document', x: 8, z: 1, doc: 'doc_security', onProp: 0.8 },
      { id: 'locker_sec', type: 'locker', x: 12, z: 4, facing: W },
      { id: 'sec_battery', type: 'pickup', x: 6, z: 4, item: 'battery', count: 1 },

      { id: 'breaker_a', type: 'breaker', x: 14, z: 1, facing: S, flag: 'breaker_a' },
      { id: 'breaker_b', type: 'breaker', x: 16, z: 1, facing: S, flag: 'breaker_b' },
      { id: 'breaker_c', type: 'breaker', x: 18, z: 1, facing: S, flag: 'breaker_c' },
      { id: 'decal_brk', type: 'decal', x: 19, z: 3, facing: W, text: 'ALL THREE.\nTHEN RUN.' },

      { id: 'arc_shelf1', type: 'prop', model: 'shelf', x: 21, z: 1, facing: S, blocking: true },
      { id: 'arc_shelf2', type: 'prop', model: 'shelf', x: 28, z: 1, facing: S, blocking: true },
      { id: 'arc_table', type: 'prop', model: 'table', x: 25, z: 2, blocking: true },
      { id: 'doc_hale_4', type: 'document', x: 25, z: 2, doc: 'doc_hale_4', onProp: 0.8 },
      { id: 'doc_zero', type: 'document', x: 22, z: 4, doc: 'doc_zero', onProp: 0 },
      { id: 'arc_bottles', type: 'pickup', x: 27, z: 4, item: 'bottle', count: 2 },

      { id: 'locker_c1', type: 'locker', x: 7, z: 7, facing: N },
      { id: 'locker_c2', type: 'locker', x: 20, z: 7, facing: N },

      { id: 'dorm_bed1', type: 'prop', model: 'bed', x: 1, z: 9, facing: E, blocking: true },
      { id: 'dorm_bed2', type: 'prop', model: 'bed', x: 1, z: 11, facing: E, blocking: true },
      { id: 'doc_voss', type: 'document', x: 5, z: 9, doc: 'doc_voss', onProp: 0 },
      { id: 'keycard', type: 'pickup', x: 6, z: 11, item: 'keycard_l2', count: 1, when: { chapterMin: 5 } },
      { id: 'dorm_medkit', type: 'pickup', x: 3, z: 11, item: 'medkit', count: 1 },
      { id: 'locker_dorm', type: 'locker', x: 7, z: 9, facing: W },

      { id: 'copy_recorder', type: 'recorder', x: 12, z: 11, facing: N },
      { id: 'copy_chair', type: 'prop', model: 'chair', x: 12, z: 10, facing: S },
      { id: 'decal_copy', type: 'decal', x: 15, z: 10, facing: W, text: 'IT SOUNDS\nLIKE YOU' },

      { id: 'store_crate1', type: 'prop', model: 'crate', x: 22, z: 11, blocking: true },
      { id: 'store_crate2', type: 'prop', model: 'crate', x: 17, z: 11, blocking: true },
      { id: 'charges', type: 'pickup', x: 21, z: 11, item: 'charges', count: 1, when: { chapterMin: 5 } },
      { id: 'store_bottles', type: 'pickup', x: 18, z: 9, item: 'bottle', count: 2 },
      { id: 'store_battery', type: 'pickup', x: 22, z: 9, item: 'battery', count: 1 },

      { id: 'elevator', type: 'transition', x: 27, z: 10, model: 'elevator', to: 'zero', spawn: 'from_lab', label: 'Take the elevator down',
        requires: { flag: 'lab_power', chapterMin: 7 }, msg: 'The elevator panel reads: PROJECT ZERO - SEALED.' },

      { id: 'trg_lab_enter', type: 'trigger', x1: 1, z1: 6, x2: 6, z2: 7, scripted: 'lab_blackout', once: true, when: { chapterMin: 4, chapterMax: 4 } },
      { id: 'trg_lab_hunt', type: 'trigger', x1: 1, z1: 6, x2: 28, z2: 7, scripted: 'listener_reveal', once: true, when: { chapterMin: 5, chapterMax: 5 } },
    ],
  },

  zero: {
    name: 'Project Zero',
    seed: 0,
    rows: [
      '########################',
      '#######..........#######',
      '#######..........#######',
      '#######..........#######',
      '#######..........#######',
      '###########D############',
      '#......................#',
      '#..##..##..##..##..##..#',
      '#......................#',
      '#..##..##..##..##..##..#',
      '#......................#',
      '###D######..######D#####',
      '#.....#..........#.....#',
      '#.....#..........#.....#',
      '#.....#..........#.....#',
      '########..........######',
      '########..........######',
      '########################',
    ],
    treeDensity: 0,
    ambient: { sky: 0x4a2a36, ground: 0x140a0c, intensity: 0.65 },
    fog: { color: 0x140a0c, near: 5, far: 32 },
    spawns: { from_lab: { x: 12, z: 16, yaw: N } },
    patrol: [[2, 6], [21, 6], [12, 8], [2, 10], [21, 10], [12, 13], [8, 6], [16, 10]],
    manifest: [[12, 6], [2, 8]],
    lights: [
      { id: 'z_ch1', x: 9, z: 2, color: 0xff2a2a, power: false, on: true },
      { id: 'z_ch2', x: 14, z: 2, color: 0xff2a2a, power: false, on: true },
      { id: 'z_h1', x: 5, z: 8, color: 0xa0b8ff, power: false, on: true },
      { id: 'z_h2', x: 18, z: 8, color: 0xa0b8ff, power: false, on: true },
      { id: 'z_mid', x: 12, z: 13, color: 0xa0b8ff, power: false, on: true },
      { id: 'z_w', x: 3, z: 13, color: 0xffd0a0, power: false, on: false },
      { id: 'z_e', x: 20, z: 13, color: 0xffd0a0, power: false, on: false },
    ],
    objects: [
      { id: 'zdoor_chamber', type: 'door', x: 11, z: 5, lockable: false },
      { id: 'zdoor_w', type: 'door', x: 3, z: 11, lockable: true },
      { id: 'zdoor_e', type: 'door', x: 18, z: 11, lockable: true },
      { id: 'z_elevator', type: 'transition', x: 12, z: 16, model: 'elevator', to: 'lab', spawn: 'from_zero', label: 'Elevator',
        requires: { flag: 'never' }, msg: 'The elevator has gone dead.' },
      { id: 'sw_zw', type: 'switch', x: 5, z: 12, facing: S, lights: ['z_w'] },
      { id: 'sw_ze', type: 'switch', x: 19, z: 12, facing: S, lights: ['z_e'] },
      { id: 'doc_hale_5', type: 'document', x: 2, z: 13, doc: 'doc_hale_5', onProp: 0 },
      { id: 'locker_zw', type: 'locker', x: 5, z: 14, facing: W },
      { id: 'z_battery', type: 'pickup', x: 1, z: 12, item: 'battery', count: 1 },
      { id: 'z_medkit', type: 'pickup', x: 22, z: 13, item: 'medkit', count: 1 },
      { id: 'locker_ze', type: 'locker', x: 18, z: 14, facing: E },
      { id: 'z_bottles', type: 'pickup', x: 21, z: 12, item: 'bottle', count: 2 },

      { id: 'final_transmit', type: 'final', x: 8, z: 1, model: 'transmitter', ending: 'transmission', facing: S },
      { id: 'final_core', type: 'final', x: 12, z: 1, model: 'core', ending: 'silence', facing: S },
      { id: 'final_pod', type: 'final', x: 15, z: 2, model: 'pod', ending: 'replacement', facing: W },
      { id: 'final_dial', type: 'final', x: 10, z: 3, model: 'dial', ending: 'loop', facing: S },
      { id: 'trg_chamber', type: 'trigger', x1: 7, z1: 1, x2: 16, z2: 4, flag: 'chamber_reached' },
      { id: 'decal_zero', type: 'decal', x: 7, z: 13, facing: E, text: 'WE WERE\nALL COPIES' },
    ],
  },
};

export const ZONE_IDS = Object.keys(ZONES);

import { makeRng } from '../core/rng.js';

// Final map rows for a zone: scatters trees on open outdoor ground (deterministic per zone seed),
// keeping paths, doors, objects, spawns and their neighbours clear.
const rowCache = new Map();
export function zoneRows(id) {
  if (rowCache.has(id)) return rowCache.get(id);
  const z = ZONES[id];
  const cells = z.rows.map((r) => r.split(''));
  if (z.treeDensity > 0) {
    const rand = makeRng(z.seed);
    const keep = new Set();
    const mark = (x, zz) => { for (let a = -1; a <= 1; a++) for (let b = -1; b <= 1; b++) keep.add((x + a) + ',' + (zz + b)); };
    for (const o of z.objects) if (o.type !== 'trigger') mark(o.x, o.z);
    for (const s of Object.values(z.spawns)) mark(s.x, s.z);
    for (const [x, zz] of [...z.patrol, ...z.manifest]) mark(x, zz);
    cells.forEach((row, zz) => row.forEach((c, x) => { if (c === ':' || c === 'D' || c === 'G') mark(x, zz); }));
    cells.forEach((row, zz) => row.forEach((c, x) => {
      if (c === ',' && !keep.has(x + ',' + zz) && rand() < z.treeDensity) row[x] = 'T';
    }));
  }
  const rows = cells.map((r) => r.join(''));
  rowCache.set(id, rows);
  return rows;
}
