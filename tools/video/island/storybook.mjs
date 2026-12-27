// Rainbow Island: The Seven-Note Bridge. A big book opens and the Storybook pack's seven friends pop up from its pages. Ducky
// calls from Rainbow Island, too far away to reach. So the seven sing C D E F G A B, one note each, and each note lays a
// stripe of a rainbow in its colour. They cross it to London Bridge (traditional). Humpty Dumpty has a great fall, and the
// Swan catches him; the Hare, who napped, dashes over last. On the island each one meets a friend who knows the story.
// One timeline for the sound (audio.mjs) and the picture (bridge.js). Times in seconds.
import { PACK_FRIENDS } from "./pics.js";
import { FPS, midi, home, isle, BRIDGE, SCALE, score, even, tune, noteBand, bands, move, G, R, P, B } from "./bridge.mjs";
export { FPS, midi };
export const PACK = "storybook", SET = "book";

const [HUMPTY, RED, GOLDI, HARE, PRINCE, CAT, SWAN] = PACK_FRIENDS[PACK].map((f) => f.key);
export const VISITORS = [HUMPTY, RED, GOLDI, HARE, PRINCE, CAT, SWAN];
export const NAMES = Object.fromEntries(PACK_FRIENDS[PACK].map((f) => [f.key, f.name]));
// who waits for each of them on the island: the ones from their stories
export const HOSTS = ["CHICK", "WOLF", "BEAR", "TURTLE", "FROG", "COW", "DUCKY"];
const N = VISITORS.length;
const spotX = (i) => -10.2 + i * 3.4, spotZ = (i) => 2.2 - Math.abs(i - 3) * 0.35;      // (on the pages)
const meetX = (i) => (i - 3) * 3.8 - 0.9, meetZ = (i) => 5.2 - Math.abs(i - 3) * 0.55;  // (on the island: a visitor ..)
const hostX = (i) => meetX(i) + 1.9, hostZ = (i) => meetZ(i) - 2.3;                      // (.. and its host, just behind)
export const CAST = {
  CHICK: { fr: 22, name: "CHICK" }, WOLF: { fr: 56, name: "WOLF" }, BEAR: { fr: 53, name: "BEAR" }, TURTLE: { fr: 34, name: "TURTLE" },
  FROG: { fr: 17, name: "FROG" }, COW: { fr: 76, name: "COW" }, DUCKY: { fr: 0, name: "DUCKY" },
};
HOSTS.forEach((k, i) => { CAST[k].pos = isle(hostX(i), 0, hostZ(i)); });
VISITORS.forEach((k, i) => { CAST[k] = { pk: i, pos: home(spotX(i), 0, spotZ(i)), name: NAMES[k], hidden: true }; });

// ---- the story's times
export const TITLE = { t0: 0.5, step: 0.14, text: "STORYBOOK PACK", out: 3.0, x: 8 };
export const OPEN = { t0: 3.3, t1: 5.1 };                       // the book opens
export const INTRO = { t0: 7.0, step: 2.2 };
export const introAt = (i) => INTRO.t0 + i * INTRO.step;
export const CALL = introAt(N) + 0.3;                           // Ducky calls, over on the island
export const WISH = CALL + 2.7;                                 // it's a long way
export const BUILD = { t0: WISH + 2.6, step: 1.2 };             // a note each, a stripe each
export const buildAt = (i) => BUILD.t0 + i * BUILD.step;
export const DONE = buildAt(7);
export const CROSS = { t0: DONE + 1.7, q: 0.36, len: 10.5, gap: 0.8 };
export const FALL = CROSS.t0 + 24 * CROSS.q;                    // "my fair lady"
export const RESCUE = FALL + 0.85;
export const WAKE = RESCUE + 4.3;                 // the Hare wakes up ..
export const ZIP = { t0: WAKE + 1.0, t1: WAKE + 3.3 };          // .. and dashes over
export const MEET = { t0: ZIP.t1 + 1.0, step: 2.35 };
export const meetAt = (i) => MEET.t0 + i * MEET.step;
export const SONG = { t0: meetAt(N) + 0.3, q: 0.34 };
export const SONG_END = SONG.t0 + 16 * SONG.q;
export const ENDING = { t0: SONG_END + 0.3, text: "THE END" };
export const CREDITS = { t0: ENDING.t0 + 5.0 };
export const DUR = CREDITS.t0 + 10.0;

const { lines, line, done } = score(CAST);
// ---- 0. the title, on Goldilocks' harp
line(TITLE.t0, GOLDI, even(["C4", "E4", "G4", "C5", "E5", "G5", "E5", "C5", "G4", null, "A4", "B4", "C5", "G5"], TITLE.step, 0.3), { bubble: false, tag: "title" });
// ---- 1. up they pop, each with a line of its own
const HELLOS = {
  [HUMPTY]: even(["E4", "G4", "F4", "A4", "G4"], 0.2),
  [RED]: even(["C5", "D5", "E5", "C5"], 0.24),
  [GOLDI]: [[0, "G5", 0.3], [0.42, "C4", 0.3], [0.84, "G4", 0.5]],                       // (too high, too low, just right)
  [HARE]: even(["G4", "C5", "G4", "C5", "E5", "G5"], 0.13),
  [PRINCE]: [[0, "C4", 0.18], [0.24, "G4", 0.18], [0.48, "C5", 0.5]],
  [CAT]: even(["G4", "A4", "B4", "C5", "D5", "E5"], 0.15),
  [SWAN]: [[0, "E5", 0.35], [0.4, "C5", 0.35], [0.8, "G4", 0.5]],
};
VISITORS.forEach((k, i) => line(introAt(i) + 0.75, k, HELLOS[k], { tag: "hello" }));
// ---- 2. Ducky calls; it's a long way
line(CALL + 0.4, "DUCKY", [[0, "G4", 0.25], [0.32, "E4", 0.35], [0.95, "G4", 0.25], [1.27, "E4", 0.45]], { tag: "hello" });
line(WISH + 0.5, HUMPTY, [[0, "E4", 0.35], [0.45, "C4", 0.6]], { tag: "hmm" });
line(BUILD.t0 - 0.75, CAT, even(["C4", "E4", "G4"], 0.13), { tag: "idea" });
// ---- 3. a note each: C D E F G A B, a stripe each; then all of them, and the harp runs along it
VISITORS.forEach((k, i) => line(buildAt(i), k, [[0, SCALE[i], BUILD.step * 0.85]], { tag: "stripe" }));
line(DONE, GOLDI, even(["C4", "D4", "E4", "F4", "G4", "A4", "B4", "C5"], 0.08, 0.3), { bubble: false, tag: "enter" });
[HUMPTY, RED, PRINCE].forEach((k, i) => line(DONE + 0.62, k, [[0, ["C4", "E4", "G4"][i], 0.7]], { bubble: false, tag: "all" }));
// ---- 4. over the bridge, to London Bridge: the Cat fiddles all of it, and the others come in by turns
export const LONDON = [["G4", 1.5], ["A4", 0.5], ["G4", 1], ["F4", 1], ["E4", 1], ["F4", 1], ["G4", 2], ["D4", 1], ["E4", 1], ["F4", 2], ["E4", 1], ["F4", 1], ["G4", 2],
  ["G4", 1.5], ["A4", 0.5], ["G4", 1], ["F4", 1], ["E4", 1], ["F4", 1], ["G4", 2], ["D4", 2], ["G4", 2], ["E4", 1], ["C4", 3]];
const Q = CROSS.q, at = (b) => CROSS.t0 + b * Q;
line(at(0), CAT, tune(LONDON, Q, 0, 8), { tag: "song" });
line(at(8), CAT, tune(LONDON, Q, 8), { bubble: false, tag: "song2" });
line(at(0), PRINCE, tune(LONDON, Q, 0, 8), { bubble: false, tag: "song2" });
line(at(8), GOLDI, tune(LONDON, Q, 8, 16), { tag: "song" });
line(at(16), RED, tune(LONDON, Q, 16, 23), { tag: "song" });
line(FALL, HUMPTY, even(["G5", "F5", "E5", "D5", "C5", "B4", "A4"], 0.11, 0.1), { bubble: false, tag: "whoops" });
line(RESCUE + 0.05, SWAN, [[0, "C4", 0.2], [0.2, "E4", 0.2], [0.4, "G4", 0.6]], { bubble: false, tag: "song2" });
line(RESCUE + 1.5, HUMPTY, [[0, "G4", 0.2], [0.24, "C5", 0.4]], { tag: "hello" });
line(WAKE + 0.25, HARE, [[0, "C5", 0.12], [0.16, "G5", 0.35]], { tag: "hello" });
line(ZIP.t0, HARE, even(["C4", "D4", "E4", "F4", "G4", "A4", "B4", "C5", "D5", "E5", "F5", "G5"], 0.16, 0.12), { bubble: false, tag: "enter" });
// ---- 5. each one meets a friend from its story: a line, and the same line back
const MEETS = [["C5", "E5", "G5"], ["E4", "G4", "C5"], ["G4", "E4", "C4"], ["C4", "G4", "C4"], ["C4", "C4", "G4"], ["G4", "B4", "D5"], ["C5", "E5", "C5"]];
VISITORS.forEach((k, i) => {
  line(meetAt(i) + 0.3, k, even(MEETS[i], 0.2, 0.18), { tag: "hello" });
  line(meetAt(i) + 1.15, HOSTS[i], even(MEETS[i], 0.2, 0.18), { bubble: HOSTS[i] !== "COW", tag: "hello" });   // (the Cow sings it in the air: a bubble would hide the jump)
});
// ---- 6. all together: the last line of London Bridge
const TAIL = [...LONDON.slice(0, 7), ["D4", 2], ["G4", 2], ["E4", 1], ["C4", 3]];
[...VISITORS, "DUCKY", "BEAR", "CHICK"].forEach((k) => line(SONG.t0, k, tune(TAIL, SONG.q), { tag: "all", bubble: k === HARE }));
line(ENDING.t0 + 0.1, GOLDI, even(["C4", "E4", "G4", "C5", "E5", "G5"], 0.16, 0.5), { bubble: false, tag: "title" });
export const LINES = done();
export const PARTY = null;

// ---- who goes where
const walkers = [CAT, PRINCE, GOLDI, RED, HUMPTY];              // (in this order over the bridge; the Swan flies, the Hare naps)
export const stepOn = (k) => CROSS.t0 - 0.2 + walkers.indexOf(k) * CROSS.gap;
const meetSpot = (k) => isle(meetX(VISITORS.indexOf(k)), 0, meetZ(VISITORS.indexOf(k)));
export const MOVES = {};
const introHow = { [HARE]: "zip", [PRINCE]: "hop", [SWAN]: "fly" }, introFrom = { [HARE]: home(16, 0, 5), [PRINCE]: home(2.6, 0, -5.5), [SWAN]: home(17, 10, -9) };
VISITORS.forEach((k, i) => {
  const t = introAt(i), spot = CAST[k].pos, how = introHow[k] ?? "pop";
  MOVES[k] = [move(t, t + (how === "pop" ? 0.7 : 0.85), how, spot, { from: introFrom[k] ?? spot, n: 3, h: 1.6 })];
});
walkers.forEach((k) => {
  const t0 = stepOn(k);
  MOVES[k].push(move(t0 - 1.5, t0, "walk", [BRIDGE.from, 0, BRIDGE.z]));
  if (k === HUMPTY) return;
  MOVES[k].push(move(t0, t0 + CROSS.len, "bridge", [BRIDGE.to, 0, BRIDGE.z], { q: Q }));
  MOVES[k].push(move(t0 + CROSS.len, t0 + CROSS.len + 1.6, "walk", meetSpot(k)));
});
{
  // Humpty: over the top, a wobble, and down he goes, in front of the bridge, onto the Swan's back
  const t0 = stepOn(HUMPTY), x = BRIDGE.from + (BRIDGE.to - BRIDGE.from) * (FALL - t0) / CROSS.len;
  const catchAt = [x + 1.6, 1.6, 2.6];
  MOVES[HUMPTY].push(move(t0, FALL, "bridge", [x, 0, BRIDGE.z], { q: Q, wobble: 1.6 }));
  MOVES[HUMPTY].push(move(FALL, RESCUE, "fall", [catchAt[0], catchAt[1] + 1.7, catchAt[2]]));
  MOVES[HUMPTY].push(move(RESCUE, RESCUE + 4.4, "ride", null, { on: SWAN, off: [0.35, 1.45, 0] }));
  MOVES[HUMPTY].push(move(RESCUE + 4.4, RESCUE + 5.1, "hop", meetSpot(HUMPTY), { n: 1, h: 1.6 }));
  MOVES[SWAN].push(move(CROSS.t0 + 0.6, CROSS.t0 + 2.4, "fly", [-29, 9, 5], { h: 1.5 }));
  MOVES[SWAN].push(move(CROSS.t0 + 2.4, FALL - 0.1, "fly", [x - 7, 9.5, 5.2], { h: 1.2 }));
  MOVES[SWAN].push(move(FALL - 0.1, RESCUE, "fly", catchAt, { h: -1.5 }));
  MOVES[SWAN].push(move(RESCUE, RESCUE + 4.3, "fly", isle(meetX(0) - 0.6, 0.3, 7.6), { h: 7 }));
  MOVES[SWAN].push(move(RESCUE + 5.2, RESCUE + 6.8, "fly", meetSpot(SWAN), { h: 3 }));
  MOVES[HARE].push(move(WAKE, WAKE + 0.5, "leap", null, { h: 1.6 }));
  MOVES[HARE].push(move(ZIP.t0 - 0.45, ZIP.t0, "zip", [BRIDGE.from, 0, BRIDGE.z]));
  MOVES[HARE].push(move(ZIP.t0, ZIP.t1, "bridge", [BRIDGE.to, 0, BRIDGE.z], { dash: true }));
  MOVES[HARE].push(move(ZIP.t1, ZIP.t1 + 0.6, "zip", meetSpot(HARE)));
}
// the hosts: a hop when they are met; the Cow jumps over the moon, and Goldilocks jumps back from the Bear
HOSTS.forEach((k, i) => {
  const [x, y, z] = CAST[k].pos, t = meetAt(i);
  MOVES[k] = k === "COW" ? [move(t + 0.95, t + 2.2, "leap", null, { h: 6.4, turn: 1 })]
    : [move(t + 0.5, t + 1.0, "hop", [x + 0.6, y, z + 3.4], { n: 1, h: 1.3 }), move(t + MEET.step - 0.1, t + MEET.step + 0.45, "hop", CAST[k].pos, { n: 1, h: 1.1 })];   // (out to the front, and back)
});
MOVES.DUCKY.unshift(move(CALL + 0.4, CALL + 0.9, "leap", null, { h: 1.1 }), move(CALL + 1.35, CALL + 1.9, "leap", null, { h: 1.1 }));
MOVES[GOLDI].push(move(meetAt(2) + 0.95, meetAt(2) + 1.35, "leap", null, { h: 1.3 }));
export const SLEEP = { [HARE]: [WISH + 1.2, WAKE] };            // (even through the singing? no: up for his note, bridge.js)
export const AWAKE = { [HARE]: [buildAt(3) - 0.3, buildAt(3) + 1.3] };
export const MOON = isle(hostX(5) + 0.2, 5.4, hostZ(5) - 1.8);
export const HOP_BEATS = [{ t0: SONG.t0, t1: SONG_END, q: SONG.q, who: [...VISITORS, ...HOSTS] }];
export const CONFETTI = [{ t: DONE + 0.6, at: home(6, 5, -1), n: 120, seed: 1, k: 0.8 }, { t: SONG_END - 3 * SONG.q, at: isle(0, 3, 5), n: 220, seed: 2 }];
export const RAIN = null;
export const WARM = [[0, 0.25], [DUR, 0.25]];                   // (how golden the light is)

export const BANDS = bands([
  [0.9, 2.3, "A RAINBOW ISLAND STORY", R],
  ...VISITORS.map((k, i) => [introAt(i) + 0.3, INTRO.step - 0.3, NAMES[k], G]),
  [CALL + 0.1, 2.4, "RAINBOW ISLAND", P],
  [WISH + 0.1, 2.0, "IT'S A LONG WAY", B],
  ...SCALE.map((n, i) => noteBand(i, buildAt(i), BUILD.step)),
  [DONE + 0.1, 1.8, "THE SEVEN-NOTE BRIDGE", P],
  [CROSS.t0 + 0.6, 3.0, "LONDON BRIDGE", R],
  [FALL + 0.05, 1.5, "A GREAT FALL", R],
  [RESCUE + 0.75, 2.8, "THE SWAN TO THE RESCUE", B],
  [WAKE + 0.1, 1.6, "THE HARE TOOK A NAP", G],
  ...["AN EGG AND A CHICK", "LITTLE RED AND THE WOLF", "GOLDILOCKS AND THE BEAR", "THE HARE AND THE TURTLE", "TWO FROGS, ONE CROWN", "THE COW JUMPED OVER THE MOON", "DUCKY AND THE SWAN"]
    .map((s, i) => [meetAt(i) + 0.05, MEET.step - 0.1, s, i % 2 ? P : G]),
  [ENDING.t0 + 1.3, 3.4, "ADD THEM FROM THE INSTALLER PAGE", G],
]);
export const CREDIT_LINES = [
  [1.4, "THE SEVEN-NOTE BRIDGE"],
  [0.8, "A RAINBOW ISLAND FILM"],
  [0.5, ""],
  [0.7, "THE SOUNDS ARE RAINBOW MODE ITSELF,"],
  [0.7, "ON FELUCCA BY LEO KUROSHITA"],
  [0.7, "AND HUGELTON INSTRUMENTS"],
  [0.5, ""],
  [0.7, "LONDON BRIDGE IS TRADITIONAL"],
  [0.7, "FRIENDS FROM OLD RHYMES AND FAIRY TALES"],
  [0.5, ""],
  [0.7, "MADE WITH THREE.JS"],
];

// ---- the camera: [time, position, where it looks]; FOLLOW rides along with a few of them for a while
const near = (t, [x, y, z], dx = 0.6, back = 10.6) => [t, [x + dx, y + 4.2, z + back], [x, y + 2.35, z]];
export const CAM = [
  [0, home(8, 11, 29), home(8, 4.8, 0)],
  [OPEN.t0, home(8, 10.6, 28), home(8, 4.6, 0)],
  [OPEN.t1 + 0.2, home(0, 17, 28), home(0, 2.2, 0.5)],
  [INTRO.t0 - 0.5, home(0, 15.5, 27.5), home(0, 2.4, 0.3)],
  ...VISITORS.flatMap((k, i) => [near(introAt(i) + 0.25, CAST[k].pos, 1.0, 11.2), near(introAt(i) + INTRO.step - 0.35, CAST[k].pos, 0.2, 10.4)]),
  [CALL - 0.001, home(9, 4.6, 12), home(9, 2.6, 1)],
  [CALL, isle(hostX(6) - 1.5, 4.4, 13.5), isle(hostX(6) - 2, 2.3, 2)],
  [WISH - 0.001, isle(hostX(6) - 1.8, 4.2, 12.6), isle(hostX(6) - 2, 2.3, 2)],
  [WISH, home(-19, 8.5, 19), home(3, 3.6, -1)],
  [BUILD.t0 - 0.8, home(-17, 8.2, 20), home(5, 3.8, -1)],
  [buildAt(0) + 0.1, home(-1, 8, 27), home(0.5, 4.2, 0)],
  [buildAt(1), home(0, 8.2, 28), home(1.5, 4.4, 0)],
  [buildAt(3), [-24, 12, 47], [-20, 5.0, -2]],
  [buildAt(6), [0, 15, 84], [0, 3.5, -3]],
  [DONE + 1.0, [0, 14, 80], [0, 3.5, -3]],
  [CROSS.t0 + 0.8, [-26, 10.5, 24], [-28, 6.4, -2]],
  [FALL - 0.9, [6, 15, 20], [5, 11.5, -3]],
  [FALL + 0.1, [3, 13.5, 20], [3, 10.8, -2]],
  [RESCUE, [6, 7.5, 21], [4, 5.4, 1]],
  [RESCUE + 0.9, [9, 8.5, 21], [7, 6.0, 1]],
  [WAKE - 0.001, isle(-8, 8, 24), isle(-8, 3.6, 1)],
  [WAKE, near(0, CAST[HARE].pos, 0.6, 9.6)[1], near(0, CAST[HARE].pos, 0.6, 9.6)[2]],
  [ZIP.t0 - 0.35, near(0, CAST[HARE].pos, 2.0, 10.4)[1], near(0, CAST[HARE].pos, 2.0, 10.4)[2]],
  [ZIP.t0 + 0.4, [-22, 11, 24], [-24, 5.5, -3]],
  [(ZIP.t0 + ZIP.t1) / 2 + 0.2, [6, 15, 26], [6, 9.5, -3]],
  [ZIP.t1 + 0.4, isle(-8, 7, 21), isle(-5, 2.6, 2)],
  ...VISITORS.flatMap((k, i) => { const p = isle(meetX(i) + 0.9, i === 5 ? 1.4 : 0, meetZ(i) - 0.4), b = i === 5 ? 15.5 : 10.4; return [near(meetAt(i) + 0.25, p, 0.7, b + 0.5), near(meetAt(i) + MEET.step - 0.45, p, 0.1, b)]; }),
  [SONG.t0 + 0.4, isle(0, 7.5, 24.5), isle(0, 2.6, 2)],
  [SONG_END, isle(0, 7.2, 23.5), isle(0, 2.8, 2)],
  [ENDING.t0 + 1.4, isle(0, 8.5, 28), isle(0, 5.4, 0)],
  [DUR, isle(0, 9, 29), isle(0, 5.6, 0)],
];
export const FOLLOW = [
  { t0: CROSS.t0 + 1.2, t1: FALL - 1.0, who: [CAT, GOLDI, RED], off: [4.0, 5.0, 21], look: [0.6, 1.4, 0], ease: 1.1 },
  { t0: RESCUE + 1.0, t1: RESCUE + 3.7, who: [SWAN], off: [2.5, 3.0, 15], look: [0.8, 1.3, -1], ease: 0.8 },
];
