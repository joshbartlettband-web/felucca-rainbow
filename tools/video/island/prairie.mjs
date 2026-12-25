// Rainbow Island: Home on the Range. Morning on the Nebraska prairie: the Prairie pack's eight friends wake up one by one. A
// rain shower rolls over, they huddle by the Bison, and when the sun comes out they sing C D E F G A B, one note each; every
// note lays a stripe of a rainbow in its colour, and the Meadowlark's high C lights it up. It comes down on Rainbow Island.
// They cross it to Home on the Range (words Brewster Higley, 1872; tune Daniel E. Kelley), and there the Crane shows everyone
// a dance, to the toy's own HOEDOWN beat and Skip to My Lou (traditional).
// One timeline for the sound (audio.mjs) and the picture (bridge.js). Times in seconds.
import { PACK_FRIENDS } from "./pics.js";
import { FPS, midi, home, isle, BRIDGE, SCALE, score, even, tune, noteBand, bands, move, G, R, P, B, Y } from "./bridge.mjs";
export { FPS, midi };
export const PACK = "prairie", SET = "prairie";

const [CRANE, BISON, LARK, DOG, HEN, PRONG, BADGER, CONE] = PACK_FRIENDS[PACK].map((f) => f.key);
export const VISITORS = [CRANE, BISON, LARK, DOG, HEN, PRONG, BADGER, CONE];
export const NAMES = Object.fromEntries(PACK_FRIENDS[PACK].map((f) => [f.key, f.name]));
export const HOSTS = ["DUCKY", "COW", "FLUTE_BIRD", "APRIL", "CHICK", "UNICORN", "PANDA", "BEE"];
export const CAST = {
  DUCKY: { fr: 0, name: "DUCKY" }, COW: { fr: 76, name: "COW" }, FLUTE_BIRD: { fr: 74, name: "FLUTE BIRD" }, APRIL: { fr: 11, name: "APRIL" },
  CHICK: { fr: 22, name: "CHICK" }, UNICORN: { fr: 4, name: "UNICORN" }, PANDA: { fr: 25, name: "PANDA" }, BEE: { fr: 28, name: "BEE" },
};
// where they stand at home, and by the Bison in the rain
const SPOTS = { [LARK]: home(-10.8, 1.75, -0.6), [DOG]: home(-7.6, 0, 2.4), [CONE]: home(-4.7, 0, 3.6), [HEN]: home(-1.6, 0, 2.6), [CRANE]: home(3.8, 0, 1.6),
  [PRONG]: home(6.9, 0, 2.6), [BADGER]: home(9.8, 0, 3.4), [BISON]: home(1.0, 0, -3.8) };
const HUDDLE = { [DOG]: home(-3.0, 0, -1.2), [HEN]: home(-1.0, 0, 0.2), [CRANE]: home(5.2, 0, -2.4), [PRONG]: home(4.0, 0, -0.4), [BADGER]: home(1.6, 0, 0.6) };
VISITORS.forEach((k, i) => { CAST[k] = { pk: i, pos: SPOTS[k], name: NAMES[k], hidden: true, size: k === BISON ? 1.4 : 1 }; });
// on the island: the Crane in front with Ducky, the rest in two rows behind, each by a host
const DANCE = { [CRANE]: isle(-1.7, 0, 7.4), DUCKY: isle(1.9, 0, 7.0),
  [LARK]: isle(-11.2, 0, 3.0), FLUTE_BIRD: isle(-9.3, 0, 0.2), [DOG]: isle(-7.4, 0, 3.8), APRIL: isle(-5.5, 0, 0.6), [HEN]: isle(-3.6, 0, 3.4), CHICK: isle(-1.7, 0, 0.6),
  [CONE]: isle(0.3, 0, 3.0), BEE: isle(2.0, 1.4, 0.8), [PRONG]: isle(4.0, 0, 3.4), UNICORN: isle(5.9, 0, 0.6), [BADGER]: isle(7.8, 0, 3.8), PANDA: isle(9.6, 0, 0.6),
  [BISON]: isle(-0.2, 0, -3.4), COW: isle(4.4, 0, -3.2) };
HOSTS.forEach((k) => { CAST[k].pos = DANCE[k]; });

// ---- the story's times
export const TITLE = { t0: 0.5, step: 0.14, text: "PRAIRIE PACK", out: 3.0 };
export const ORDER = [LARK, DOG, CONE, HEN, CRANE, PRONG, BADGER, BISON];     // (who wakes when)
export const INTRO = { t0: 4.0, step: 2.1 };
export const introAt = (i) => INTRO.t0 + i * INTRO.step;
export const SHOWER = { t0: introAt(8) + 0.2 };
SHOWER.t1 = SHOWER.t0 + 6.4;
export const SUN = SHOWER.t1;
export const SINGERS = [BISON, BADGER, DOG, HEN, PRONG, CRANE, CONE];         // C D E F G A B; then the Meadowlark's high C
export const BUILD = { t0: SUN + 1.9, step: 1.15 };
export const buildAt = (i) => BUILD.t0 + i * BUILD.step;
export const DONE = buildAt(7);                                 // the Meadowlark's high C
export const CALL = DONE + 2.0;                                 // Ducky sees it come down
export const CROSS = { t0: CALL + 3.0, q: 0.32, len: 12.0, gap: 0.95 };
export const CROSS_END = CROSS.t0 + 49 * CROSS.q;
export const LESSON = { t0: CROSS_END + 2.6, step: 2.5 };       // the Crane's three steps: a bow, a leap, a spin
export const lessonAt = (i) => LESSON.t0 + i * LESSON.step;
const BEAT = 60 / 126;                                          // (HOEDOWN's tempo, kid.c KID_BEATS)
export const PARTY = { t0: lessonAt(3) + 0.3 };
PARTY.t1 = PARTY.t0 + 32 * BEAT;
export const ENDING = { t0: PARTY.t1 + 0.5, text: "COME AND PLAY" };
export const CREDITS = { t0: ENDING.t0 + 5.2 };
export const DUR = CREDITS.t0 + 10.5;
export const BEAT_FRIEND = "COW";                               // (her favourite is HOEDOWN)

const { lines, line, done } = score(CAST);
// ---- 0. the title, on the Coneflower's pluck
line(TITLE.t0, CONE, even(["C4", "E4", "G4", "C5", "D5", "E5", "G5", null, "E5", "D5", "C5", "G5"], TITLE.step, 0.3), { bubble: false, tag: "title" });
// ---- 1. morning: one by one
const HELLOS = {
  [LARK]: even(["G5", "E5", "F5", "D5", "C5"], 0.18), [DOG]: even(["C5", "C5", "G4"], 0.2), [CONE]: even(["C4", "E4", "G4", "C5"], 0.2),
  [HEN]: [[0, "C4", 0.4], [0.5, "G4", 0.5]], [CRANE]: even(["G4", "C5", "G4", "C5"], 0.2), [PRONG]: even(["C4", "E4", "G4", "C5", "E5", "G5"], 0.1),
  [BADGER]: even(["C4", "D4", "E4", "C4"], 0.2), [BISON]: [[0, "C4", 0.4], [0.5, "G3", 0.6]],
};
ORDER.forEach((k, i) => line(introAt(i) + 0.75, k, HELLOS[k], { tag: "hello" }));
// ---- 2. rain: drops on the Coneflower's pluck, and the Bison rumbles
{
  const drops = ["G5", "C5", "E5", "D5", "A4", "G4", "E5", "C5", "D5", "G5", "A4", "E5"], ns = [];
  for (let i = 0, t = 0; t < SUN - SHOWER.t0 - 1.0; i++, t += [0.21, 0.13, 0.27, 0.16, 0.19][i % 5]) ns.push([t, drops[(i * 5) % 12], 0.1]);
  line(SHOWER.t0 + 0.7, CONE, ns, { bubble: false, tag: "rain" });
}
line(SHOWER.t0 + 2.5, BISON, [[0, "C4", 0.5], [0.6, "G3", 0.8]], { tag: "hmm", oct: -1 });
line(SUN + 0.4, LARK, even(["C5", "E5", "G5"], 0.2), { tag: "hello" });
// ---- 3. a note each, a stripe each, and the high C
SINGERS.forEach((k, i) => line(buildAt(i), k, [[0, SCALE[i], BUILD.step * 0.85]], { tag: "stripe" }));
line(DONE, LARK, [[0, "C5", 1.2]], { tag: "stripe" });
[BISON, CRANE, PRONG].forEach((k, i) => line(DONE + 0.35, k, [[0, ["C4", "E4", "G4"][i], 1.0]], { bubble: false, tag: "all" }));
line(CALL + 0.6, "DUCKY", [[0, "G4", 0.25], [0.32, "E4", 0.35], [0.95, "G4", 0.25], [1.27, "C5", 0.5]], { tag: "hello" });
// ---- 4. over the bridge: Home on the Range, a line each, over the Bison's bass
export const RANGE = [["G4", 1],
  ["G4", 1], ["C5", 1], ["D5", 1], ["E5", 2], ["C5", 0.5], ["B4", 0.5], ["A4", 1], ["F5", 1], ["F5", 1], ["F5", 2], ["E5", 0.5], ["F5", 0.5],
  ["G5", 1], ["C5", 1], ["C5", 1], ["C5", 1.5], ["B4", 0.5], ["C5", 1], ["D5", 3], [null, 2], ["G4", 1],
  ["G4", 1], ["C5", 1], ["D5", 1], ["E5", 2], ["C5", 0.5], ["B4", 0.5], ["A4", 1], ["F5", 1], ["F5", 1], ["F5", 2], ["F5", 0.5], ["F5", 0.5],
  ["E5", 1], ["D5", 1], ["C5", 1], ["B4", 1.5], ["C5", 0.5], ["D5", 1], ["C5", 4]];
const Q = CROSS.q, at = (b) => CROSS.t0 + b * Q;
line(at(0), PRONG, tune(RANGE, Q, 0, 12), { tag: "song" });
line(at(12), CRANE, tune(RANGE, Q, 12, 24), { tag: "song" });
line(at(24), CONE, tune(RANGE, Q, 24, 36), { tag: "song" });
line(at(36), PRONG, tune(RANGE, Q, 36, 49), { tag: "song" });
line(at(36), CRANE, tune(RANGE, Q, 36, 49), { bubble: false, tag: "song2" });
line(at(1), BISON, ["C4", "C4", "F4", "F4", "C4", "D4", "G3", "G3", "C4", "C4", "F4", "F4", "C4", "G3", "C4"].map((n, i) => [i * 3 * Q, n, 2.4 * Q]), { bubble: false, tag: "song2", oct: -1 });
line(CROSS_END + 0.9, "DUCKY", even(["C5", "E5", "G5"], 0.18), { tag: "hello" });
// ---- 5. the Crane's dance: each step, and everyone does it back
const STEPS = [[["E5", 0.3], ["C5", 0.45]], [["C4", 0.2], ["C5", 0.5]], [["C5", 0.15], ["D5", 0.15], ["E5", 0.15], ["G5", 0.35]]];
STEPS.forEach((st, i) => {
  let d = 0;
  const ns = st.map(([n, len]) => { const r = [d, n, len * 0.92]; d += len; return r; });
  line(lessonAt(i) + 0.15, CRANE, ns, { tag: "hello" });
  ["DUCKY", PRONG, CONE].forEach((k, j) => line(lessonAt(i) + 1.35, k, ns, { tag: "all", bubble: j === 0 }));
});
// .. and the hoedown: Skip to My Lou, by turns and then together
const LOU = [["E4", 1], ["C4", 1], ["E4", 0.5], ["E4", 0.5], ["G4", 1], ["D4", 1], ["B3", 1], ["D4", 0.5], ["D4", 0.5], ["F4", 1],
  ["E4", 1], ["C4", 1], ["E4", 0.5], ["E4", 0.5], ["G4", 1], ["D4", 0.5], ["E4", 0.5], ["F4", 0.5], ["E4", 0.5], ["D4", 1], ["C4", 1]];
const turn = (b, k, from, to, o = {}) => line(PARTY.t0 + b * BEAT, k, tune(LOU, BEAT, from, to), { tag: "song", ...o });
turn(0, PRONG, 0, 4); turn(4, "FLUTE_BIRD", 4, 8); turn(8, CONE, 8, 12); turn(12, "UNICORN", 12, 16);
[CRANE, PRONG, CONE, "DUCKY", "FLUTE_BIRD", BADGER].forEach((k) => turn(16, k, 0, 16, { tag: "all", bubble: k === CRANE }));
line(ENDING.t0 + 0.1, CONE, even(["C4", "E4", "G4", "C5", "E5", "G5"], 0.16, 0.5), { bubble: false, tag: "title" });
export const LINES = done();

// ---- who goes where
export const MOVES = {};
const introHow = { [LARK]: "fly", [DOG]: "rise", [CONE]: "rise", [HEN]: "hop", [CRANE]: "fly", [PRONG]: "zip", [BADGER]: "rise", [BISON]: "walk" };
const introFrom = { [LARK]: home(-20, 11, -8), [HEN]: home(-2.5, 0, -4.5), [CRANE]: home(19, 13, -10), [PRONG]: home(-18, 0, 5.5), [BISON]: home(1, 1.4, -14) };
ORDER.forEach((k, i) => {
  const t = introAt(i);
  MOVES[k] = [move(t - (k === BISON ? 0.9 : 0), t + (k === BISON ? 0.8 : 0.8), introHow[k], SPOTS[k], { from: introFrom[k] ?? SPOTS[k], n: 3, h: 1.0 })];
});
MOVES[CRANE].push(move(introAt(4) + 0.85, introAt(4) + 1.6, "leap", null, { h: 1.8, turn: 1 }));
Object.entries(HUDDLE).forEach(([k, to], i) => MOVES[k].push(move(SHOWER.t0 + 1.1 + i * 0.12, SHOWER.t0 + 2.0 + i * 0.12, "walk", to)));
MOVES[LARK].push(move(SHOWER.t0 + 1.0, SHOWER.t0 + 1.8, "fly", home(0.6, 3.9, -3.4), { h: 1.5 }));
const walkers = [HEN, BADGER, CONE, BISON];                     // (the Pronghorn runs ahead and back; the Crane and the lark fly)
MOVES[CONE].push(move(SUN + 0.6, SUN + 1.2, "leap", null, { h: 1.0 }));
MOVES[PRONG].push(move(CROSS.t0 - 1.0, CROSS.t0, "zip", [BRIDGE.from, 0, BRIDGE.z]),
  move(CROSS.t0, CROSS.t0 + 2.6, "bridge", [14, 0, BRIDGE.z], { dash: true }),
  move(CROSS.t0 + 3.6, CROSS.t0 + 5.6, "bridge", [-3, 0, BRIDGE.z + 0.9], { dash: true }),
  move(CROSS.t0 + 5.6, CROSS.t0 + 13.4, "bridge", [BRIDGE.to, 0, BRIDGE.z], { q: Q * 1.5 }));
walkers.forEach((k, i) => {
  const t0 = CROSS.t0 + 0.4 + i * CROSS.gap * (k === BISON ? 1.15 : 1);
  MOVES[k].push(move(t0 - 1.6, t0, "walk", [BRIDGE.from, 0, BRIDGE.z]));
  MOVES[k].push(move(t0, t0 + CROSS.len, "bridge", [BRIDGE.to, 0, BRIDGE.z], { q: Q * 1.5 }));
});
const bisonOn = CROSS.t0 + 0.4 + 3 * CROSS.gap * 1.15, bisonOff = bisonOn + CROSS.len;
MOVES[DOG].push(move(bisonOn - 2.6, bisonOn - 1.9, "hop", home(0.8, 3.7, -3.6), { n: 1, h: 1.6 }));   // (the Prairie Dog gets a ride)
MOVES[DOG].push(move(bisonOn - 1.9, bisonOff + 1.6, "ride", null, { on: BISON, off: [0, 3.7, 0.15] }));
MOVES[LARK].push(move(CROSS.t0 - 0.4, CROSS.t0 + 1.4, "fly", [-28, 7.5, 1.5], { h: 1.5 }), move(CROSS.t0 + 1.4, CROSS.t0 + 7, "fly", [-2, 15.4, 0], { h: 1 }),
  move(CROSS.t0 + 7, CROSS.t0 + 13.2, "fly", [30, 7, 1.5], { h: 3 }));
MOVES[CRANE].push(move(CROSS.t0 - 0.2, CROSS.t0 + 1.8, "fly", [-25, 9.0, -1], { h: 2 }), move(CROSS.t0 + 1.8, CROSS.t0 + 7.4, "fly", [4, 15.8, -2], { h: 1 }),
  move(CROSS.t0 + 7.4, CROSS.t0 + 13.6, "fly", [33, 8, 0.5], { h: 3 }));
const inPlace = { [PRONG]: [CROSS.t0 + 13.4, 1.1, "zip"], [HEN]: [CROSS.t0 + 0.4 + CROSS.len, 1.5, "walk"], [BADGER]: [CROSS.t0 + 0.4 + CROSS.gap + CROSS.len, 1.7, "walk"],
  [CONE]: [CROSS.t0 + 0.4 + 2 * CROSS.gap + CROSS.len, 1.6, "walk"], [BISON]: [bisonOff, 1.6, "walk"], [DOG]: [bisonOff + 1.6, 0.7, "hop"],
  [LARK]: [CROSS.t0 + 13.2, 1.4, "fly"], [CRANE]: [CROSS.t0 + 13.6, 1.8, "fly"] };
for (const [k, [t, d, how]] of Object.entries(inPlace)) MOVES[k].push(move(t, t + d, how, DANCE[k], { n: 1, h: 1.6 }));
// the dance: the Crane, then everyone
const all = [...VISITORS, ...HOSTS];
HOSTS.forEach((k) => { MOVES[k] = []; });
MOVES.DUCKY.push(move(CALL + 0.6, CALL + 1.1, "leap", null, { h: 1.1 }), move(CALL + 1.6, CALL + 2.2, "leap", null, { h: 1.3 }));
["bow", "leap", "spin"].forEach((how, i) => all.forEach((k) => {
  const t = lessonAt(i) + (k === CRANE ? 0.15 : 1.35);
  MOVES[k].push(move(t, t + (how === "bow" ? 0.75 : 0.7), how, null, { h: k === CRANE ? 2.2 : k === BISON ? 0.9 : 1.6 }));
}));
all.forEach((k, j) => [8, 16, 24, 31].forEach((b, i) => {      // in the hoedown: a spin or a leap at the turns of the tune
  const t = PARTY.t0 + b * BEAT + (i < 3 ? (j % 4) * 0.05 : 0);
  MOVES[k].push(move(t - 0.05, t + 0.6, i % 2 ? "leap" : "spin", null, { h: 1.5 }));
}));
export const SLEEP = {}, AWAKE = {}, MOON = null;
export const HOP_BEATS = [{ t0: PARTY.t0, t1: PARTY.t1, q: BEAT, who: all }];
export const CONFETTI = [{ t: DONE + 0.3, at: home(6, 5, -1), n: 120, seed: 1, k: 0.8 }, { t: PARTY.t1 - BEAT, at: isle(0, 3, 6), n: 230, seed: 2 }];
export const RAIN = SHOWER;
export const WARM = [[0, 0.95], [introAt(4), 0.55], [SHOWER.t0, 0.4], [SUN + 1, 0.5], [CROSS_END, 0.55], [PARTY.t0, 0.75], [PARTY.t1, 1], [DUR, 1]];

export const BANDS = bands([
  [1.6, 2.1, "MORNING IN NEBRASKA", Y],
  ...ORDER.map((k, i) => [introAt(i) + 0.3, INTRO.step - 0.3, NAMES[k], G]),
  [SHOWER.t0 + 0.6, 2.8, "RAIN ON THE PRAIRIE", B],
  [SUN + 0.1, 1.7, "AND THEN THE SUN", Y],
  ...SCALE.map((n, i) => noteBand(i, buildAt(i), BUILD.step)),
  noteBand(0, DONE, 1.8, "HIGH C"),
  [CALL + 0.1, 2.6, "RAINBOW ISLAND", P],
  [CROSS.t0 + 0.6, 3.2, "HOME ON THE RANGE", R],
  [CROSS_END + 0.7, 1.7, "HELLO, HELLO", P],
  ...["THE CRANE BOWS", "THE CRANE LEAPS", "THE CRANE SPINS"].map((s, i) => [lessonAt(i), LESSON.step - 0.1, s, [P, G, R][i]]),
  [PARTY.t0 + 0.1, 3.4, "HOEDOWN", R],
  [ENDING.t0 + 1.5, 3.4, "ADD THEM FROM THE INSTALLER PAGE", G],
]);
export const CREDIT_LINES = [
  [1.4, "HOME ON THE RANGE"],
  [0.8, "A RAINBOW ISLAND FILM"],
  [0.5, ""],
  [0.7, "THE SOUNDS ARE RAINBOW MODE ITSELF,"],
  [0.7, "ON FELUCCA BY LEO KUROSHITA"],
  [0.7, "AND HUGELTON INSTRUMENTS"],
  [0.5, ""],
  [0.7, "HOME ON THE RANGE BY BREWSTER HIGLEY"],
  [0.7, "AND DANIEL E. KELLEY, 1870S"],
  [0.7, "SKIP TO MY LOU IS TRADITIONAL"],
  [0.5, ""],
  [0.7, "MADE WITH THREE.JS"],
];

const near = (t, [x, y, z], dx = 0.6, back = 10.6, up = 0) => [t, [x + dx, y + 4.2, z + back], [x, y + 2.35 + up, z]];
const big = (k) => (k === BISON ? [18, 1.3] : k === CRANE ? [13, 0.9] : [11.2, 0]);
export const CAM = [
  [0, home(0, 10, 29), home(0, 5.4, 0)],
  [3.0, home(0, 9, 26), home(0, 4.8, 0)],
  ...ORDER.flatMap((k, i) => [near(introAt(i) + 0.25, SPOTS[k], 1.0, ...big(k)), near(introAt(i) + INTRO.step - 0.35, SPOTS[k], 0.2, big(k)[0] - 0.8, big(k)[1])]),
  [SHOWER.t0 + 0.9, home(1, 7.5, 22), home(0.5, 4.2, -1)],
  [SHOWER.t0 + 2.6, home(1.5, 5.2, 14.5), home(1.0, 2.9, -2)],
  [SUN - 0.4, home(1.2, 5.0, 13.5), home(1.0, 2.9, -2)],
  [buildAt(0) + 0.2, home(2, 7, 20), home(3, 4.2, -2)],
  [buildAt(3), [-24, 12, 47], [-20, 5.0, -2]],
  [buildAt(6), [0, 15, 84], [0, 3.5, -3]],
  [CALL - 0.001, [0, 14, 79], [0, 4, -3]],
  [CALL, isle(1.5, 4.8, 21.5), isle(-0.5, 2.8, 3)],
  [CROSS.t0 - 0.4, isle(1.2, 4.6, 19.5), isle(-0.8, 2.8, 3)],
  [CROSS.t0 - 0.399, [-28, 9.5, 23], [-33, 3.6, -2]],
  [CROSS.t0 + 1.2, [-24, 10.5, 24], [-25, 5.5, -2]],
  [CROSS_END - 2.0, isle(-8, 8.5, 25), isle(-8, 4.0, 0)],
  [CROSS_END + 0.6, isle(-1, 7, 23), isle(-0.8, 3.0, 2)],
  [LESSON.t0, isle(-0.2, 6.2, 21), isle(-0.2, 2.1, 4)],
  [lessonAt(3), isle(0.2, 6.4, 21.5), isle(-0.2, 2.2, 4)],
  [PARTY.t0 + 8 * BEAT, isle(9, 7.5, 23), isle(0.4, 2.8, 2)],
  [PARTY.t0 + 20 * BEAT, isle(-9, 7.5, 23), isle(-0.4, 2.8, 2)],
  [PARTY.t1, isle(0, 7.2, 25), isle(0, 3.0, 2)],
  [ENDING.t0 + 1.4, isle(0, 8.5, 28.5), isle(0, 5.4, 0)],
  [DUR, isle(0, 9, 29.5), isle(0, 5.6, 0)],
];
export const FOLLOW = [{ t0: CROSS.t0 + 2.2, t1: CROSS_END - 3.2, who: [HEN, CONE, BISON], off: [4.5, 5.4, 23], look: [2.0, 2.6, 0], ease: 1.3 }];
