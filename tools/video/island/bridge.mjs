// What the two bridge films share (storybook.mjs, prairie.mjs): the pack's home at the left, Rainbow Island at the right,
// and the rainbow bridge between them, a stripe for each note of C D E F G A B in that note's colour on the toy. Also the
// helpers their timelines are written with. Units: a friend is about 3 tall. Times in seconds.
export const FPS = 30;
const NOTE = { C: 0, D: 2, E: 4, F: 5, G: 7, A: 9, B: 11 };
export const midi = (s) => {
  const m = /^([A-G])(#?)(\d)$/.exec(s);
  return 12 * (+m[3] + 1) + NOTE[m[1]] + (m[2] ? 1 : 0);
};

// ---- the places: home(x, y, z) and isle(x, y, z) are measured from the middle of each
export const HOME_X = -44, ISLE_X = 44;
export const home = (x, y, z) => [x + HOME_X, y, z];
export const isle = (x, y, z) => [x + ISLE_X, y, z];
export const BRIDGE = { half: 32, h: 12, z: -3, from: -31, to: 31 };
export const bridgeY = (x) => Math.max(0, BRIDGE.h * (1 - (x / BRIDGE.half) ** 2));
export const SCALE = ["C4", "D4", "E4", "F4", "G4", "A4", "B4"];
export const COLOR_NAMES = ["RED", "ORANGE", "YELLOW", "GREEN", "TEAL", "PURPLE", "PINK"];
// the band in a note's colour, [face, its shade] (common.js NOTE_COL's white keys, a little deeper so white letters read)
const NOTE_BANDS = [["#e02632", "#a81822"], ["#f07c10", "#b85a08"], ["#dba408", "#a87c04"], ["#5cae22", "#408014"], ["#189a80", "#0e6e5c"], ["#8246d0", "#5e2ea0"], ["#e0469c", "#a82e72"]];

// ---- a timeline's notes: line(when, who, [[after, note, length] ..], { bubble, oct, tag })
export function score(CAST) {
  const lines = [];
  const line = (t, who, notes, o = {}) => lines.push({ t, who, notes, bubble: o.bubble !== false, oct: o.oct ?? CAST[who].oct ?? 0, tag: o.tag });
  return { lines, line, done: () => lines.sort((a, b) => a.t - b.t) };
}
export const even = (ns, step, len = step * 0.9) => ns.map((n, i) => n && [i * step, n, len]).filter(Boolean);
// a tune as [note, beats] pairs (a null note rests); from, to: only the beats in between, counted from `from`
export const tune = (list, spb, from = 0, to = Infinity) => {
  const out = [];
  let at = 0;
  for (const [n, d] of list) { if (n && at >= from - 1e-6 && at < to - 1e-6) out.push([(at - from) * spb, n, d * spb * 0.92]); at += d; }
  return out;
};
export const noteBand = (i, t, len, text) => ({ t, len, text: text ?? `${SCALE[i][0]} IS ${COLOR_NAMES[i]}`, col: NOTE_BANDS[i] });
export const G = ["#60c85a", "#389c42"], R = ["#e2414c", "#b02a36"], P = ["#966ee6", "#7854c8"], B = ["#4a90e0", "#2f68b0"], Y = ["#e0a010", "#a87408"];
export const bands = (list) => list.map((b) => (Array.isArray(b) ? { t: b[0], len: b[1], text: b[2], col: b[3] } : b));

// ---- moves. Each friend has a list, in order: { t0, t1, to, how, ... }; between moves it stays where the last one left it.
//   walk (little steps), hop (n hops, h high), fly (an arc h high), zip (a dash), pop (up out of the page, on a hinge),
//   rise (up out of the ground), drop (from above), bridge (to: [x, z] along the rainbow, in step), fall, ride (on: who, off),
//   leap (h high, on the spot), spin, bow
export const move = (t0, t1, how, to, o = {}) => ({ t0, t1, how, to, ...o });
