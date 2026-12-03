// Data-driven radio signals. Each signal: id, freq (MHz), type, lines (voice / subtitle script),
// strength (0..1), conditions, optional `source` (zone + cell for triangulation), optional response,
// `console` (needs the station's big antenna), `variants` (story events rewrite the transmission).
export const FREQ_MIN = 60.0;
export const FREQ_MAX = 110.0;
export const BANDWIDTH = 0.35; // MHz either side where a signal can be heard at all

export const SIGNALS = [
  {
    id: 'weather', freq: 72.4, type: 'beacon', strength: 0.9, console: true, flag: 'sig_weather',
    when: { chapterMin: 2, flags: ['station_power'] },
    lines: [['Beacon', 'Kestrel automated weather. Wind north-east, eleven knots. Visibility falling. Rain until further notice.']],
    variants: [{ when: { chapterMin: 5 }, lines: [['Beacon', 'Kestrel automated weather. Visibility zero. Do not go outside. Do not go below.']] }],
  },
  {
    id: 'hale_log_1', freq: 89.5, type: 'voice', strength: 0.7, console: true, flag: 'sig_hale_log_1', recording: true,
    when: { chapterMin: 2, flags: ['station_power'] },
    lines: [
      ['Hale', 'Operator log, Kestrel-9. If this is playing, the loop recorder is still running.'],
      ['Hale', 'The numbers station is back on 96.3. Same four digits. I think they open something.'],
      ['Hale', 'And if anything on the band says your name - do not answer it.'],
    ],
  },
  {
    id: 'numbers', freq: 96.3, type: 'numbers', strength: 0.8, console: true, flag: 'sig_numbers', recording: true,
    when: { chapterMin: 2, flags: ['station_power'] },
    lines: [['Numbers', 'Kestrel. Kestrel. Three. One. Zero. Eight. ... Three. One. Zero. Eight.']],
  },
  {
    id: 'emergency', freq: 105.0, type: 'broadcast', strength: 0.6, flag: 'sig_emergency', recording: true,
    when: { chapterMin: 1 },
    lines: [['Broadcast', 'This is an emergency broadcast for the Kestrel district. Remain indoors. Keep your radio switched on.']],
    variants: [
      { when: { chapterMin: 4 }, lines: [['Broadcast', 'This is an emergency broadcast. Remain indoors. Keep your radio switched on. It needs to hear you.']] },
      { when: { chapterMin: 6 }, lines: [['Broadcast', 'Remain. Indoors. Remain. Listening. Remain.']] },
    ],
  },
  {
    id: 'unknown', freq: 93.7, type: 'unknown', strength: 0.85, flag: 'sig_unknown', recording: true,
    when: { chapterMin: 2, flags: ['tape_played'] },
    lines: [
      ['Unknown', '...is anyone there... I can hear you breathing...'],
      ['Unknown', '...you came to replace him. Answer me. Please answer me...'],
    ],
    response: { prompt: 'The voice is waiting for an answer.', yes: 'Answer it', no: 'Stay silent', yesFlag: 'answered_signal', noFlag: 'silent_signal', doneFlag: 'unknown_heard' },
  },
  {
    id: 'relay', freq: 101.1, type: 'beacon', strength: 1.0, flag: 'sig_relay',
    when: { chapterMin: 3, chapterMax: 3 },
    source: { zone: 'forest', x: 28, z: 12, range: 60 },
    triangulate: 'source_found',
    lines: [['Relay', '(a slow electronic ping, repeating every two seconds)']],
  },
  {
    id: 'listener', freq: 66.0, type: 'unknown', strength: 0.75, flag: 'sig_listener', recording: true,
    when: { chapterMin: 3, flags: ['antenna_repaired'] },
    lines: [['???', 'I hear you now.'], ['???', 'I hear all of you now.']],
  },
  {
    id: 'copy', freq: 77.7, type: 'voice', strength: 0.9, flag: 'copy_heard', recording: true,
    when: { chapterMin: 5, zones: ['lab'] },
    lines: [
      ['You?', "Kestrel-9, relief operator. I've arrived. The lights are already out."],
      ['You?', "I'm in the recording booth. The door is open now. Come and see me."],
    ],
  },
  {
    id: 'fragment_1', freq: 64.2, type: 'fragment', strength: 0.55, console: true, flag: 'sig_fragment_1', recording: true,
    when: { chapterMin: 6, flags: ['station_power'] },
    lines: [['Dead air', '...six...']],
  },
  {
    id: 'fragment_2', freq: 81.9, type: 'fragment', strength: 0.55, console: true, flag: 'sig_fragment_2', recording: true,
    when: { chapterMin: 6, flags: ['station_power'] },
    lines: [['Dead air', '...one...']],
  },
  {
    id: 'fragment_3', freq: 107.5, type: 'fragment', strength: 0.55, console: true, flag: 'sig_fragment_3', recording: true,
    when: { chapterMin: 6, flags: ['station_power'] },
    lines: [['Dead air', '...point eight. Sixty-one point eight.']],
  },
  {
    id: 'black', freq: 61.8, type: 'unknown', strength: 1.0, flag: 'sig_black', recording: true,
    when: { chapterMin: 7 },
    lines: [['Black Frequency', '(a thousand voices whispering in unison - one of them is yours)']],
  },
];

export function conditionMet(when, story, zone) {
  if (!when) return true;
  if (when.chapterMin && story.chapter < when.chapterMin) return false;
  if (when.chapterMax && story.chapter > when.chapterMax) return false;
  if (when.flags && !when.flags.every((f) => story.has(f))) return false;
  if (when.notFlags && when.notFlags.some((f) => story.has(f))) return false;
  if (when.zones && !when.zones.includes(zone)) return false;
  return true;
}
