// Rainbow Island: The Christmas Sack. Santa slides down the rainbow onto the snowy island with his sack of FM-1s. While
// he reads his list, the Christmas pack's friends sneak into the sack one by one. He delivers an FM-1 to each sleeping
// friend, who wakes and plays it; when the sack has no FM-1s left, the Christmas friends spin out and sing the start of
// Jingle Bells (James Lord Pierpont, 1857). Then the pack, where to get it, and a short credit reel.
// One timeline for the sound (audio.mjs) and the picture (holiday.js). Times in seconds.
import { PACK_FRIENDS } from "./pics.js";      // (gen_pics.py: the pack's friends, so a friend added to the pack comes too)
export const FPS = 30;

const NOTE = { C: 0, D: 2, E: 4, F: 5, G: 7, A: 9, B: 11 };
export const midi = (s) => {
  const m = /^([A-G])(#?)(\d)$/.exec(s);
  return 12 * (+m[3] + 1) + NOTE[m[1]] + (m[2] ? 1 : 0);
};

// the expansion pack the Christmas friends come from: audio.mjs copies build/packs/PACK.rbpk into the toy, and a pack
// friend's sound is pk, its place in tools/packs/PACK.json (after the toy's own friends, as on the FM-1)
export const PACK = "christmas";

// fr: the sound (kid.c KID_SOUND); pk: a pack friend's place in the pack; name: the band's word
export const CAST = {
  SANTA:    { fr: 75, pos: [-8.6, 0, -4.0], name: "SANTA", oct: -1 },    // (he sings on Sax Cat's saxophone, an octave down)
  BEAR:     { fr: 53, pos: [-8.2, 0, 1.2], name: "BEAR" },
  DUCKY:    { fr: 0,  pos: [-5.4, 0, 3.2], name: "DUCKY" },
  KITTY:    { fr: 16, pos: [-2.7, 0, 4.4], name: "KITTY" },
  FROG:     { fr: 17, pos: [0, 0, 5.0], name: "FROG" },
  BUNNY:    { fr: 24, pos: [2.7, 0, 4.4], name: "BUNNY" },
  ELEPHANT: { fr: 50, pos: [5.4, 0, 3.2], name: "ELEPHANT" },
  APRIL:    { fr: 11, pos: [8.2, 0, 1.2], name: "APRIL" },
};
// the Rainbow Island friends, asleep in a row, in the order Santa brings their FM-1s
export const SLEEPERS = ["BEAR", "DUCKY", "KITTY", "FROG", "BUNNY", "ELEPHANT", "APRIL"];
// the Christmas pack's friends, in the pack's order (tools/packs/christmas.json, through gen_pics.py), and their names
export const HOLIDAY = PACK_FRIENDS[PACK].map((f) => f.key);
const NAMES = Object.fromEntries(PACK_FRIENDS[PACK].map((f) => [f.key, f.name]));
// where they stand to sing, in a row in front of the sleepers
const NH = HOLIDAY.length;
HOLIDAY.forEach((k, i) => { CAST[k] = { pk: i, pos: [(i - (NH - 1) / 2) * 2.1, 0, 8.2 - Math.abs(i - (NH - 1) / 2) * 0.35], name: NAMES[k] }; });

export const SACK0 = [-6.4, 0, -6.6];             // where Santa puts the sack down

// ---- the story's times
export const TITLE = { t0: 0.6, step: 0.15, text: "CHRISTMAS PACK", out: 3.4 };
export const SLIDE = { t0: 3.6, t1: 6.6 };        // Santa slides down the rainbow and lands by the sack's place
export const HOHO = 7.0;
export const LIST = { t0: 8.4, t1: 9.6 + NH * 2.2 + 0.2 };   // his back turned, reading his long list
export const SNEAK = { t0: 9.6, step: 2.2 };      // each friend: tiptoes in, a quiet line, and a hop into the sack
export const sneakAt = (i) => SNEAK.t0 + i * SNEAK.step;
export const LIFT = LIST.t1 + 0.4;                // he turns round and lifts the sack (heavier than it was)
export const DELIVER = { t0: LIFT + 1.8, step: 3.4 };
export const deliverAt = (i) => DELIVER.t0 + i * DELIVER.step;
export const EMPTY = deliverAt(SLEEPERS.length) + 0.3;       // no FM-1s left: he looks in, the sack wiggles
export const SPIN = EMPTY + 1.6;                  // the Christmas friends spin out
export const SONG = { t0: SPIN + 2.6, q: 0.42 };  // Jingle Bells, the first line
export const SONG_END = SONG.t0 + 16 * SONG.q;
export const MERRY = { t0: SONG_END + 0.4, text: "MERRY CHRISTMAS" };
export const CREDITS = { t0: MERRY.t0 + 6.7 };
export const DUR = CREDITS.t0 + 10.5;
CREDITS.t1 = DUR;

const lines = [];
const line = (t, who, notes, o = {}) => lines.push({ t, who, notes, bubble: o.bubble !== false, oct: o.oct ?? CAST[who].oct ?? 0, tag: o.tag });
const even = (ns, step, len = step * 0.9) => ns.map((n, i) => [i * step, n, len]);
const tune = (list, spb) => {
  const out = [];
  let at = 0;
  for (const [n, d] of list) { if (n) out.push([at * spb, n, d * spb * 0.92]); at += d; }
  return out;
};

// ---- 0. CHRISTMAS PACK, a letter at a time, on the Sleigh's bells
line(TITLE.t0, "XMAS_SLEIGH", [..."CHRISTMAS PACK"].map((ch, i) => ch !== " " && [i * TITLE.step, ["C5", "E5", "G5", "C5", "E5", "G5", "E5", "G5", "C5", null, "D5", "G5", "E5", "C5"][i], 0.3]).filter(Boolean), { bubble: false, tag: "title" });

// ---- 1. Santa slides down the rainbow: a glissando, then HO HO HO
line(SLIDE.t0 + 0.2, "SANTA", even(["G5", "F5", "E5", "D5", "C5", "B4", "A4", "G4", "F4"], 0.24, 0.2), { bubble: false, tag: "enter" });
line(HOHO, "SANTA", [[0, "G4", 0.3], [0.45, "E4", 0.3], [0.9, "C4", 0.6]], { tag: "hoho" });

// ---- 2. The Christmas friends sneak in, each with a quiet line of its own, and hop into the sack
const SNEAKS = [
  ["E5", "G5", "E5"], ["C5", "D5", "E5", "C5"], ["G5", "E5"], ["C5", "E5", "G5"], ["E4", "G4", "C5"], ["G4", "G4", "G4"],
  ["C4", "E4", "G4", "C5"], ["E5", "D5", "C5"],
];
HOLIDAY.forEach((k, i) => {
  line(sneakAt(i) + 0.55, k, even(SNEAKS[i % SNEAKS.length], 0.2, 0.18), { tag: "sneak" });
  line(sneakAt(i) + 1.45, k, [[0, "G5", 0.12]], { tag: "hop", bubble: false });
});

// ---- 3. Santa lifts the sack, a little puzzled by how heavy it is
line(LIFT + 0.5, "SANTA", [[0, "C4", 0.3], [0.4, "G4", 0.5]], { tag: "hmm" });

// ---- 4. An FM-1 for each sleeping friend: it wakes and plays a little tune on its own sound
const TUNES = [
  ["C4", "E4", "G4", "C5"], ["G4", "E4", "C5", "G4"], ["E5", "D5", "C5", "G4"], ["C4", "C4", "G4", "C5"],
  ["C5", "E5", "D5", "G5"], ["G4", "C5", "E5", "C5"], ["E4", "G4", "A4", "G4"],
];
SLEEPERS.forEach((k, i) => {
  line(deliverAt(i) + 1.05, "SANTA", [[0, "C5", 0.1]], { tag: "pop", bubble: false });
  line(deliverAt(i) + 2.0, k, even(TUNES[i], 0.26, 0.24), { tag: "play" });
});

// ---- 5. The sack is empty of FM-1s: Santa looks in, it wiggles, and out they spin
line(EMPTY + 0.4, "SANTA", [[0, "E4", 0.3], [0.35, "A4", 0.45]], { tag: "hmm" });
HOLIDAY.forEach((k, i) => line(SPIN + i * 0.16, k, [[0, ["C5", "E5", "G5"][i % 3], 0.14]], { tag: "out", bubble: false }));

// ---- 6. Jingle Bells (James Lord Pierpont, 1857), the first line, all together; the middle one's bubble shows the notes
const JB = [["E5", 1], ["E5", 1], ["E5", 2], ["E5", 1], ["E5", 1], ["E5", 2], ["E5", 1], ["G5", 1], ["C5", 1.5], ["D5", 0.5], ["E5", 4]];
HOLIDAY.forEach((k, i) => line(SONG.t0, k, tune(JB, SONG.q), { tag: "all", bubble: i === Math.floor(NH / 2) }));
line(SONG.t0 + 12 * SONG.q, "SANTA", [[0, "C4", 1.4]], { tag: "all", bubble: false });
line(SONG_END + 0.6, "SANTA", [[0, "G4", 0.3], [0.45, "E4", 0.3], [0.9, "C4", 0.6]], { tag: "hoho" });

export const LINES = lines.sort((a, b) => a.t - b.t);
export const PARTY = null;                       // (no beat in this one)

// the words in the toy's band
const G = ["#60c85a", "#389c42"], R = ["#e2414c", "#b02a36"], P = ["#966ee6", "#7854c8"];
export const BANDS = [
  [HOHO - 0.3, 1.9, "SANTA", R],
  ...HOLIDAY.map((k, i) => [sneakAt(i) + 0.1, SNEAK.step - 0.1, NAMES[k], G]),
  [LIFT, 1.7, "A HEAVY SACK", R],
  ...SLEEPERS.map((k, i) => [deliverAt(i) + 1.8, DELIVER.step - 1.9, `AN FM-1 FOR ${CAST[k].name}`, P]),
  [SPIN - 0.1, 2.5, "THE CHRISTMAS PACK", G],
  [MERRY.t0 + 1.8, 3.2, "ADD IT FROM THE INSTALLER PAGE", G],
].map(([t, len, text, col]) => ({ t, len, text, col }));

// the credit reel: lines of the toy's letters on plum, each [size, text]
export const CREDIT_LINES = [
  [1.4, "THE CHRISTMAS SACK"],
  [0.8, "A RAINBOW ISLAND FILM"],
  [0.5, ""],
  [0.7, "THE SOUNDS ARE RAINBOW MODE ITSELF,"],
  [0.7, "ON FELUCCA BY LEO KUROSHITA"],
  [0.7, "AND HUGELTON INSTRUMENTS"],
  [0.5, ""],
  [0.7, "JINGLE BELLS BY JAMES LORD PIERPONT, 1857"],
  [0.5, ""],
  ...(HOLIDAY.includes("XMAS_RAINBOW_TREE") ? [[0.7, "THE RAINBOW TREE IS DRAWN FROM JOSH'S PHOTO"], [0.5, ""]] : []),
  [0.7, "MADE WITH THREE.JS"],
];

// the camera: [time, position, where it looks]; the deliveries follow Santa (holiday.js)
export const CAM = [
  [0, [0, 12, 30], [0, 8, 0]],
  [3.2, [0, 11, 28], [0, 7, -2]],
  [4.4, [-2, 9, 12], [-8, 14, -16]],
  [5.6, [-4, 6, 6], [-14, 6, -12]],
  [6.6, [-3.0, 4.6, 2.0], [-8.0, 2.3, -4.6]],
  [8.0, [-3.0, 4.6, 2.0], [-8.0, 2.3, -4.6]],
  [9.2, [-1.4, 4.4, 1.2], [-6.6, 1.9, -5.6]],
  [LIST.t1, [-1.4, 4.4, 1.2], [-6.6, 1.9, -5.6]],
  [LIFT + 1.0, [-3.0, 4.8, 2.0], [-8.0, 2.2, -4.6]],
  // (the deliveries: holiday.js follows Santa along the row)
  [EMPTY, [6.0, 4.6, 10.5], [7.0, 1.6, -0.4]],
  [SPIN + 0.4, [3.0, 6.0, 15.5], [1.0, 2.0, 2.0]],
  [SONG.t0, [0, 7.0, 19.5], [0, 2.4, 4.0]],
  [SONG_END, [0, 6.8, 18.5], [0, 2.4, 4.0]],
  [MERRY.t0 + 1.2, [0, 8, 25], [0, 5.6, 0]],
  [CREDITS.t0, [0, 9, 27], [0, 6, -1]],
  [DUR, [0, 9, 27], [0, 6, -1]],
];
