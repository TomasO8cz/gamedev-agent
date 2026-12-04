// Campaign data: chapters, objectives, documents, dialogue and endings. Pure data + small predicates.
// Flags are plain strings. Conventions: got_<item>, read_<docId>, sig_<signalId>.

export const EVIDENCE_FLAGS = ['read_doc_hale_1', 'sig_hale_log_1', 'tape_played', 'read_doc_hale_3', 'read_doc_hale_4', 'read_doc_hale_5'];
export const evidenceCount = (s) => EVIDENCE_FLAGS.filter((f) => s.has(f)).length;

const countOf = (flags) => (s) => flags.filter((f) => s.has(f)).length;

export const CHAPTERS = [
  null,
  {
    n: 1, title: 'The Arrival', phase: 1, zone: 'station', spawn: 'start',
    intro: [
      ['You', 'Kestrel-9. Forty kilometres from the nearest road, and the lights are already out.'],
      ['You', 'Daniel Hale ran this station alone for two years. Three weeks ago he stopped answering.'],
    ],
    objectives: [
      { id: 'c1_enter', text: 'Enter the transmission station', flag: 'entered_station' },
      { id: 'c1_fuse', text: 'Find a replacement fuse for the generator', flag: 'got_fuse' },
      { id: 'c1_power', text: 'Restore power in the generator room', flag: 'station_power' },
      { id: 'c1_console', text: 'Reach the radio console in the control room', flag: 'console_used', showWhen: 'station_power' },
    ],
  },
  {
    n: 2, title: 'The Signal', phase: 1,
    intro: [['You', 'The console is warm. Somebody was using it not long ago.']],
    objectives: [
      { id: 'c2_signals', text: 'Find transmissions on the console radio', flag: 'c2_signals_done',
        progress: countOf(['sig_weather', 'sig_hale_log_1', 'sig_numbers']), total: 3 },
      { id: 'c2_cabinet', text: 'Open the archive cabinet', flag: 'cabinet_open' },
      { id: 'c2_tape', text: "Play Hale's tape", flag: 'tape_played', showWhen: 'cabinet_open' },
      { id: 'c2_unknown', text: 'Find the frequency Hale warned you about', flag: 'unknown_heard', showWhen: 'tape_played' },
    ],
  },
  {
    n: 3, title: 'Something Outside', phase: 2,
    intro: [['You', 'Whatever answered me is out there. Past the gate. Near the old relay tower.']],
    objectives: [
      { id: 'c3_gate', text: 'Unlock the forest gate south of the yard', flag: 'entered_forest' },
      { id: 'c3_tri', text: 'Triangulate the relay ping (101.1) with your portable radio', flag: 'source_found' },
      { id: 'c3_cabin', text: "Search the hunter's cabin", flag: 'got_access_card' },
      { id: 'c3_tower', text: 'Repair the relay antenna', flag: 'antenna_repaired', showWhen: 'source_found' },
      { id: 'c3_return', text: 'Return to the station', flag: 'c3_returned', showWhen: 'antenna_repaired' },
    ],
  },
  {
    n: 4, title: 'Below Zero', phase: 2,
    intro: [['You', "The hatch in the workshop. Hale's card should open it."]],
    objectives: [
      { id: 'c4_hatch', text: 'Open the hatch in the workshop', flag: 'entered_lab' },
      { id: 'c4_power', text: 'Restore power in the lab', flag: 'lab_power',
        progress: countOf(['breaker_a', 'breaker_b', 'breaker_c']), total: 3, showWhen: 'entered_lab' },
      { id: 'c4_security', text: 'Search the security office', flag: 'read_doc_security', showWhen: 'entered_lab' },
    ],
  },
  {
    n: 5, title: 'The Copy', phase: 3,
    intro: [['You', 'Something is moving down here. It is not hiding anymore.']],
    objectives: [
      { id: 'c5_listen', text: 'Find out who is broadcasting on 77.7', flag: 'copy_heard' },
      { id: 'c5_booth', text: 'Enter the recording booth', flag: 'copy_choice', showWhen: 'copy_heard' },
      { id: 'c5_keycard', text: "Find Dr. Voss's keycard", flag: 'got_keycard_l2' },
      { id: 'c5_escape', text: 'Escape up the ladder to the station', flag: 'c5_escaped', showWhen: 'got_keycard_l2' },
    ],
  },
  {
    n: 6, title: 'Dead Air', phase: 3, zone: 'station', spawn: 'ch6',
    intro: [
      ['You', 'The station is dark again. And I am not alone up here either.'],
      ['You', 'Restart the generator. Then listen for the dead air.'],
    ],
    objectives: [
      { id: 'c6_power', text: 'Restart the generator', flag: 'station_power' },
      { id: 'c6_frag', text: 'Record the dead-air fragments on the console', flag: 'fragments_done',
        progress: countOf(['sig_fragment_1', 'sig_fragment_2', 'sig_fragment_3']), total: 3, showWhen: 'station_power' },
      { id: 'c6_descend', text: 'Descend through the hatch to the lab', flag: 'c6_descended', showWhen: 'fragments_done' },
    ],
  },
  {
    n: 7, title: 'Black Frequency', phase: 3,
    intro: [['You', '61.8. The Black Frequency. Everything Hale tried to bury is under this lab.']],
    objectives: [
      { id: 'c7_elevator', text: 'Take the elevator to Project Zero', flag: 'entered_zero' },
      { id: 'c7_chamber', text: 'Reach the transmitter chamber', flag: 'chamber_reached', showWhen: 'entered_zero' },
      { id: 'c7_decide', text: 'Decide what happens to the Black Frequency', flag: 'ending_chosen', showWhen: 'chamber_reached' },
    ],
  },
];

// Derived flags, re-evaluated whenever a flag changes.
export const RULES = [
  { set: 'c2_signals_done', when: (s) => countOf(['sig_weather', 'sig_hale_log_1', 'sig_numbers'])(s) >= 3 },
  { set: 'lab_power', when: (s) => s.has('breaker_a') && s.has('breaker_b') && s.has('breaker_c') },
  { set: 'fragments_done', when: (s) => countOf(['sig_fragment_1', 'sig_fragment_2', 'sig_fragment_3'])(s) >= 3 },
  { set: 'c3_returned', when: (s) => s.chapter === 3 && s.zone === 'station' && s.has('antenna_repaired') && s.has('got_access_card') },
  { set: 'c5_escaped', when: (s) => s.chapter === 5 && s.zone === 'station' && s.has('got_keycard_l2') },
  { set: 'c6_descended', when: (s) => s.chapter === 6 && s.zone === 'lab' && s.has('fragments_done') },
];

export const ENDINGS = {
  silence: {
    title: 'SILENCE',
    label: 'Plant the charges on the core',
    requires: (s, inv) => inv.has('charges') && s.has('tape_destroyed'),
    deny: (s, inv) => (!inv.has('charges') ? 'You have nothing that could destroy it. (The lab storage room held demolition charges.)'
      : 'Your copy is still out there on tape. Destroying the core would only leave it alone in the dark.'),
    text: [
      'The charges take the core apart in a single white second.',
      'Every radio within four hundred kilometres goes quiet at the same moment. The silence lasts for days.',
      'When the relief team finds Kestrel-9, the logbook has one line in your handwriting: "Nothing is listening anymore."',
      'You are never sure whether that is a relief.',
    ],
  },
  transmission: {
    title: 'TRANSMISSION',
    label: "Broadcast Hale's warning on every frequency",
    requires: (s) => s.has('answered_signal') && evidenceCount(s) >= 4,
    deny: (s) => (!s.has('answered_signal') ? 'You never answered it. It will not carry a voice it has not heard.'
      : `You do not know enough to warn anyone. (Evidence found: ${evidenceCount(s)}/6, need 4.)`),
    text: [
      "You read Hale's notes into the transmitter, every page, every date.",
      'The Black Frequency carries your voice across the whole band. Ships, airports, kitchen radios.',
      'By morning, a thousand people are tuning in to find out whether it is true.',
      'By the next night, something on the other side is tuning in to them.',
    ],
  },
  replacement: {
    title: 'THE REPLACEMENT',
    label: 'Step into the chamber',
    requires: (s, inv) => s.has('kept_copy_tape') && inv.has('copy_tape'),
    deny: () => 'The chamber needs a voice to copy. You destroyed the only recording.',
    text: [
      'The tape slides into the chamber reader. The glass closes. It is warm, almost kind.',
      'Your voice speaks from the speakers, calm and certain, finishing your sentences.',
      'Three weeks later a relief operator arrives at Kestrel-9. You meet them at the gate and smile.',
      'You do not remember the forest. You do not remember being afraid. You remember everything else.',
    ],
  },
  loop: {
    title: 'THE LOOP',
    label: 'Tune the dial to 61.8',
    requires: (s) => s.has('fragments_done'),
    deny: () => 'You do not know where to tune.',
    text: [
      'The needle settles on 61.8. The static clears into perfect, endless dead air.',
      'Headlights. Rain on the windscreen. A gravel road forty kilometres from anywhere.',
      'Kestrel-9. The lights are already out.',
      'Somewhere in the station, a radio is playing your voice. It sounds tired. It has done this before.',
    ],
  },
};

// Journal notes: clues the player has learned, written down automatically.
// A note shows when all `has` flags are set and none of `not`; `done` greys it out.
export const NOTES = [
  { id: 'code_hint', has: ['read_doc_hale_2'], not: ['sig_numbers', 'cabinet_open'],
    text: 'Hale: the archive cabinet uses the four digits read out on 96.3 MHz. Listen on the station radio console (needs power).' },
  { id: 'cabinet_code', has: ['sig_numbers'], done: 'cabinet_open', announce: 'sig_numbers',
    text: 'Archive cabinet code: 3108 (numbers station, 96.3 MHz).' },
  { id: 'gate_key', has: ['got_gate_key'], done: 'entered_forest',
    text: 'Gate key: opens the forest gate at the south end of the yard, once your work at the station console is done (Chapter 3).' },
];

export function visibleNotes(story) {
  return NOTES.filter((n) => n.has.every((f) => story.has(f)) && !(n.not || []).some((f) => story.has(f)))
    .map((n) => ({ ...n, isDone: !!(n.done && story.has(n.done)) }));
}

export const DOCUMENTS = {
  doc_hale_1: {
    title: 'Note on the hall table', author: 'D. Hale',
    body: `To whoever they send next,

If you are reading this I am either asleep in the bunks or I am gone. If the radio is on, turn it off. If the radio is OFF, do not touch it until you have read everything I left.

The generator blew its fuse again. Spares are in the bunk room.

Do not answer anything on the band that knows your name.

- Daniel`,
  },
  doc_hale_2: {
    title: 'Operator log, page torn', author: 'D. Hale',
    body: `Day 38. The Kestrel numbers started again at 96.3. Same four digits every night.

Day 39. The cabinet in the archive uses the same four digits. I did not set that code.

Day 40. Something walked around the station at 03:10. Not an animal. It stopped every time I stopped breathing.`,
  },
  doc_hale_3: {
    title: "Hale's notebook (cabin)", author: 'D. Hale',
    body: `I followed the relay ping out here with the handheld. Signal strength climbs the closer you get to the tower. It led me straight to the antenna.

The antenna is not broken. Someone loosened the bolts. Someone wanted it QUIET.

Below the station there is a lab. Project Zero. They were not building a transmitter. They were building a receiver for something that answers.

I left my access card here. If I do not come back, you will need it for the hatch.`,
  },
  doc_security: {
    title: 'Security incident report #0', author: 'Lab Security',
    body: `INCIDENT: Subject "LISTENER" breached containment during test 14 (Black Frequency, 61.8 MHz).

BEHAVIOUR: Subject has no eyes we can identify. It hunts by SOUND first. It reacts to light at close range. It does not open locked doors quickly. It does not see inside closed lockers unless it watches you enter.

ACTION: Dr. M. Voss retains the Level 2 keycard. Project Zero elevator sealed.

NOTE: Staff report hearing their own voices on 77.7 after the breach.`,
  },
  doc_hale_4: {
    title: 'Letter, never sent', author: 'D. Hale',
    body: `Mara,

The copies are not recordings. The chamber listens to a voice long enough and then it can BE that voice. It learned yours. Now it is learning mine.

If they ever reopen this place, somebody has to tell everyone. Or somebody has to blow it apart. I can't decide which is more cowardly.

- D.`,
  },
  doc_zero: {
    title: 'Project Zero - summary', author: 'Dr. M. Voss',
    body: `Project Zero studies a structured signal found at 61.8 MHz in 1974.

The signal responds to transmissions. Given a voice sample, it produces a perfect reply in that voice. Given enough samples, it produces a perfect person.

Test 14 produced something that was not a person.`,
  },
  doc_voss: {
    title: 'Dr. Voss - private notes', author: 'Dr. M. Voss',
    body: `I keep the keycard under my pillow. I do not trust my own voice on the intercom anymore.

The storage room has the demolition charges from the original dig. If the core ever has to go, they will do it, but only if every copy is gone too. A copy without its source keeps calling.`,
  },
  doc_deadair: {
    title: 'Scrawled on the console desk', author: 'D. Hale',
    body: `DEAD AIR: when the power comes back after it cuts out, three fragments sit in the static.
One low, one in the middle, one at the very top of the dial.
Each one is a digit. Together they are the Black Frequency.
Listen for where the static goes quiet.`,
  },
  doc_hale_5: {
    title: 'Final page', author: 'D. Hale',
    body: `I made it to the chamber. It offered to make a copy of me who isn't afraid. I said no.

If you got here, you have the same choice I had. The dial goes back to the beginning. The core can be destroyed. The transmitter can tell the world.

Or you can let it keep you.

Whatever you choose, choose it yourself. Do not let the voice that sounds like you decide.`,
  },
};

export const DOC_IDS = Object.keys(DOCUMENTS);
