// Rainbow Island: Dance Party. Ducky throws a party at dusk on a dance floor that lights up in the notes' colours, and
// the dance squad (Rainbow mode's five newest friends) arrive one by one, each showing its own move, then all take a
// turn on the toy's DANCE beat. One timeline for the sound (audio.mjs) and the picture (party.js). Times in seconds.
// The opening (INTRO) is also the first part of the what's-new demo (tools/video/record_whatsnew.mjs).
export const FPS = 30;
export const DUR = 58;

const NOTE = { C: 0, D: 2, E: 4, F: 5, G: 7, A: 9, B: 11 };
export const midi = (s) => {
  const m = /^([A-G])(#?)(\d)$/.exec(s);
  return 12 * (+m[3] + 1) + NOTE[m[1]] + (m[2] ? 1 : 0);
};

// fr: the sound (kid.c KID_SOUND); drums: its keys are drums (no notes in its bubble); name: the band's word
export const CAST = {
  DUCKY:      { fr: 0,  pos: [-8.4, 0, -0.6], name: "DUCKY" },
  KITTY:      { fr: 16, pos: [8.4, 0, -0.6], name: "KITTY" },
  WOBBLE:     { fr: 95, pos: [-5.0, 0.24, 2.0], name: "WOBBLE" },
  QUEEN_BUTTERFLY: { fr: 96, pos: [-2.5, 1.3, 3.0], name: "QUEEN BUTTERFLY", hover: true },
  BOOMBOX:    { fr: 97, pos: [0, 0.24, 3.6], name: "BOOMBOX", drums: true },
  POM_POM:    { fr: 98, pos: [2.5, 0.24, 3.0], name: "POM-POM" },
  STRETCH:    { fr: 99, pos: [5.0, 0.24, 2.0], name: "STRETCH" },
};
export const SQUAD = ["WOBBLE", "QUEEN_BUTTERFLY", "BOOMBOX", "POM_POM", "STRETCH"];

// how each arrives
export const ENTER = {
  DUCKY:      { t: 0, kind: "there" },
  KITTY:      { t: 0, kind: "there" },
  WOBBLE:     { t: 5.0, kind: "drop", from: [-5.0, 12, 2.0] },
  QUEEN_BUTTERFLY: { t: 8.2, kind: "flutter", from: [-14, 9, -4] },
  BOOMBOX:    { t: 12.6, kind: "drop", from: [0, 14, 3.6] },
  POM_POM:    { t: 16.4, kind: "bounce", from: [13, 0, 6] },
  STRETCH:    { t: 20.2, kind: "pop" },                          // (a jack-in-the-box: up on its spring from nothing)
};

// the party: Ducky's DANCE beat (kid.c KID_BEATS: 112 bpm)
export const BEAT_FRIEND = "DUCKY";
export const BPM = 112;
export const SPB = 60 / BPM;
export const PARTY = { t0: 25.4, bars: 12 };
PARTY.t1 = PARTY.t0 + PARTY.bars * 4 * SPB;
export const beatAt = (b) => PARTY.t0 + b * SPB;

const lines = [];
const line = (t, who, notes, o = {}) => lines.push({ t, who, notes, bubble: o.bubble !== false && !CAST[who].drums, oct: o.oct || 0, tag: o.tag });
const tune = (list, spb) => {
  const out = [];
  let at = 0;
  for (const [n, d] of list) {
    if (n) out.push([at * spb, n, d * spb * 0.92]);
    at += d;
  }
  return out;
};
const even = (ns, step, len = step * 0.9) => ns.map((n, i) => [i * step, n, len]);

// ---- 0. DANCE PARTY, a letter at a time, and Ducky's welcome
export const TITLE = { t0: 0.6, step: 0.16, text: "DANCE PARTY", out: 2.9 };
line(TITLE.t0, "DUCKY", ["C4", "E4", "G4", "C5", "E5", null, "G4", "C5", "E5", "G5", "C5"].map((n, i) => n && [i * TITLE.step, n, 0.3]).filter(Boolean), { bubble: false, tag: "title" });
line(3.7, "DUCKY", [[0, "G4", 0.18], [0.24, "G4", 0.18], [0.5, "C5", 0.6]], { tag: "welcome" });

// ---- 1. The dance squad arrives, one by one, each with its move
export const INTRO = { t0: 3.0, t1: 24.6 };                     // (the what's-new demo's opening)
line(5.8, "WOBBLE", [[0, "C4", 0.2], [0.26, "C4", 0.2], [0.52, "G3", 0.2], [0.78, "C4", 0.5]], { tag: "intro" });
line(9.7, "QUEEN_BUTTERFLY", even(["E5", "G5", "E5", "C5", "G5"], 0.18, 0.3), { tag: "intro" });
line(13.4, "BOOMBOX", [[0, "C4", 0.15], [0.27, "F#4", 0.1], [0.54, "D4", 0.15], [0.81, "F#4", 0.1], [1.08, "C4", 0.15], [1.22, "C4", 0.15], [1.35, "D4", 0.2]], { tag: "intro" });
line(17.3, "POM_POM", even(["C5", "E5", "G5", "E5", "C5"], 0.36, 0.3), { tag: "intro" });
line(21.0, "STRETCH", [[0, "G4", 0.4], [0.5, "C5", 0.4], [1.0, "G5", 0.7], [1.9, "F3", 0.8]], { tag: "intro" });
export const SQUAD_AT = 23.9;                                    // all five together: a jump, and their name
// the arrivals have a sound too: Wobble whistles as it falls, the Queen Butterfly twinkles in and waves the disco ball down,
// Boombox drops in on a hi-hat roll, Pom-Pom boings, Stretch pops up on its spring; and a "hey!" from all five as they jump
line(5.05, "WOBBLE", even(["G4", "E4", "C4"], 0.2, 0.16), { tag: "enter", bubble: false });
line(8.3, "QUEEN_BUTTERFLY", even(["G5", "E5", "G5", "E5", "C5", "E5", "G5"], 0.14, 0.1), { tag: "enter", bubble: false });
line(11.1, "QUEEN_BUTTERFLY", even(["G5", "E5", "C5", "G4"], 0.2, 0.3), { tag: "intro" });
line(12.65, "BOOMBOX", even(["F#4", "F#4", "F#4", "F#4", "C4"], 0.16, 0.1), { tag: "enter" });
line(15.3, "BOOMBOX", [[0, "C4", 0.15], [0.18, "D4", 0.15], [0.36, "D4", 0.15], [0.54, "C4", 0.15], [0.72, "F#4", 0.3]], { tag: "intro" });
line(16.8, "POM_POM", [[0, "G4", 0.12]], { tag: "enter", bubble: false });
line(20.25, "STRETCH", even(["C4", "E4", "G4"], 0.14, 0.12), { tag: "enter", bubble: false });
for (const [who, n] of [["WOBBLE", "C4"], ["QUEEN_BUTTERFLY", "G5"], ["BOOMBOX", "C4"], ["POM_POM", "E5"], ["STRETCH", "C5"]])
  line(SQUAD_AT, who, [[0, n, 0.35]], { tag: "hey", bubble: false });

// ---- 2. The party: everyone takes a turn on the DANCE beat (all original tunes, in C)
{
  const at = (bar) => beatAt(bar * 4);
  line(at(2), "WOBBLE", tune([["C4", .5], ["C4", .5], ["G3", .5], ["C4", .5], ["E4", 1], ["C4", 1],
    ["F4", .5], ["E4", .5], ["D4", .5], ["C4", .5], ["G3", 2]], SPB), { tag: "solo" });
  line(at(4), "QUEEN_BUTTERFLY", tune([["E5", .5], ["G5", .5], ["C5", .5], ["E5", .5], ["D5", .5], ["G5", .5], ["B4", .5], ["D5", .5],
    ["C5", .5], ["E5", .5], ["A4", .5], ["C5", .5], ["G4", 2]], SPB), { tag: "solo" });
  line(at(6), "POM_POM", tune([["C5", .5], ["G4", .5], ["C5", .5], ["E5", .5], ["D5", 1], ["C5", 1]], SPB), { tag: "solo" });
  line(at(7), "STRETCH", tune([["C4", 1], ["G4", 1], ["C5", 1], ["G5", 1]], SPB), { tag: "solo" });
  line(at(8), "BOOMBOX", tune([["C4", .25], ["F#4", .25], ["D4", .25], ["F#4", .25], ["C4", .25], ["C4", .25], ["D4", .5],
    ["C4", .25], ["F#4", .25], ["D4", .25], ["D4", .25], ["D4", .25], ["D4", .25], ["D4", .5]], SPB), { tag: "solo" });
  line(at(9), "WOBBLE", tune([["C4", 1], ["G3", 1], ["A3", 1], ["E4", 1]], SPB), { tag: "solo", bubble: false });
  line(at(9), "STRETCH", tune([["G4", 1], ["G5", 1], ["E5", 1], ["C5", 1]], SPB), { tag: "solo" });
  // bars 11 and 12: all together, and the last chord on the downbeat of bar 13
  const mel = [["E5", .5], ["D5", .5], ["C5", .5], ["D5", .5], ["E5", 1], ["G5", 1], ["E5", .5], ["D5", .5], ["C5", .5], ["A4", .5],
    ["G4", 1], ["C5", 1], ["C5", 3]];
  line(at(10), "DUCKY", tune(mel, SPB), { tag: "all" });
  line(at(10), "QUEEN_BUTTERFLY", tune(mel, SPB), { tag: "all", bubble: false });
  line(at(10), "POM_POM", tune(mel, SPB), { tag: "all", bubble: false });
  line(at(10), "WOBBLE", tune([["C4", 2], ["E4", 2], ["F4", 2], ["G3", 2], ["C4", 3]], SPB), { tag: "all", bubble: false });
  line(at(12), "STRETCH", [[0, "G5", 1.4]], { tag: "end", bubble: false });
  line(at(12), "KITTY", [[0, "E5", 1.2]], { tag: "end", bubble: false });
  line(at(12), "BOOMBOX", [[0, "C4", 0.2], [0.02, "D4", 0.2]], { tag: "end" });
}
export const BIGEND = PARTY.t1;

// ---- 3. The dance squad, by name, and goodnight
export const NAME = { t0: 53.0, text: "DANCE SQUAD" };
line(52.6, "DUCKY", [[0, "C5", 0.3], [0.36, "G4", 0.3], [0.72, "C5", 0.7]], { tag: "bye" });
line(53.4, "KITTY", even(["E5", "D5", "E5", "D5", "C5"], 0.11, 0.1), { tag: "giggle" });

export const LINES = lines.sort((a, b) => a.t - b.t);

// the words in the toy's band
const G = ["#60c85a", "#389c42"], P = ["#966ee6", "#7854c8"];
export const BANDS = [
  [3.6, 1.6, "DUCKY", G], [5.4, 3.2, "WOBBLE", G], [9.2, 3.2, "QUEEN BUTTERFLY", G], [13.0, 3.2, "BOOMBOX", G],
  [16.8, 3.2, "POM-POM", G], [20.6, 3.2, "STRETCH", G], [SQUAD_AT, 1.6, "THE DANCE SQUAD", P], [PARTY.t0 - 0.2, 2.2, "DANCE", P],
].map(([t, len, text, col]) => ({ t, len, text, col }));

// the camera: [time, position, where it looks]; the party goes once round (party.js)
export const CAM = [
  [0, [0, 11, 27], [0, 7, 0]],
  [2.6, [0, 10, 25], [0, 6.6, 0]],
  [3.6, [-5, 4.6, 9.5], [-8, 2.4, -0.6]],
  [4.9, [-3, 4.8, 11], [-4, 2.4, 1.6]],
  [8.4, [-3, 4.8, 11], [-4, 2.4, 1.6]],
  [9.4, [-1.5, 5.8, 11.5], [-2.4, 3.6, 2.8]],
  [12.2, [-1.5, 5.8, 11.5], [-2.4, 3.6, 2.8]],
  [13.0, [0.6, 4.2, 11], [0, 1.8, 3.4]],
  [16.0, [0.6, 4.2, 11], [0, 1.8, 3.4]],
  [16.8, [2.8, 5.6, 12], [2.4, 3.4, 2.8]],
  [19.8, [2.8, 5.6, 12], [2.4, 3.4, 2.8]],
  [20.6, [4.6, 5.5, 11.8], [4.9, 3.45, 2.0]],
  [23.0, [4.6, 5.5, 11.8], [4.9, 3.45, 2.0]],
  [23.9, [0, 6.6, 17.5], [0, 2.6, 1.0]],
  [25.0, [0, 6.4, 17.5], [0, 1.8, 1.0]],
  // (the party: party.js goes once round the island)
  [52.0, [0, 6.4, 18], [0, 2.0, 1.0]],
  [54.0, [0, 8, 22.5], [0, 5.2, -2]],
  [58.0, [0, 9, 25], [0, 6, -3]],
];
