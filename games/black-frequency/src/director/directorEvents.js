// Horror Director event catalogue. Execution lives in game.js (`runDirectorEvent`).
// Conditions: chapter range, zones, Listener phases, context needs. No context-free jumpscares:
// entity appearances are always at a distance and need a valid spot in the player's surroundings.
export const DIRECTOR_EVENTS = [
  { id: 'whisper', category: 'audio', weight: 3, cooldown: 70, chapters: [1, 7], text: null },
  { id: 'footsteps_above', category: 'audio', weight: 2, cooldown: 90, chapters: [1, 4], zones: ['station', 'lab'], needs: ['indoor'] },
  { id: 'knock', category: 'audio', weight: 2, cooldown: 80, chapters: [2, 7], zones: ['station', 'lab', 'zero'], needs: ['nearDoor'] },
  { id: 'distant_howl', category: 'audio', weight: 2, cooldown: 100, chapters: [1, 4], zones: ['station', 'forest'], needs: ['outdoor'] },
  { id: 'breath_behind', category: 'audio', weight: 2, cooldown: 120, chapters: [3, 7], phases: [2, 3], needs: ['notChase'] },
  { id: 'radio_burst', category: 'radio', weight: 2, cooldown: 110, chapters: [2, 7] },
  { id: 'radio_name', category: 'radio', weight: 1, cooldown: 200, chapters: [3, 7], once: true },
  { id: 'light_flicker', category: 'visual', weight: 3, cooldown: 45, chapters: [1, 7], needs: ['lightsNear'] },
  { id: 'object_fall', category: 'visual', weight: 2, cooldown: 90, chapters: [2, 7], needs: ['indoor'] },
  { id: 'power_failure', category: 'power', weight: 2, cooldown: 150, chapters: [2, 5], zones: ['station', 'lab'], needs: ['powerOn', 'notChase'] },
  { id: 'shadow_far', category: 'entity', weight: 2, cooldown: 80, chapters: [1, 2], phases: [1], needs: ['spot'] },
  { id: 'figure_watch', category: 'entity', weight: 3, cooldown: 70, chapters: [3, 4], phases: [2], needs: ['spot', 'notChase'] },
  { id: 'figure_creep', category: 'entity', weight: 2, cooldown: 110, chapters: [3, 4], phases: [2], needs: ['spot', 'notChase'] },
];
