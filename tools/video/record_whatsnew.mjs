// Rainbow mode, what is new (November 2026): the dance squad's arrival from the Dance Party film (tools/video/island) in
// the screen's place, then the new things played on the toy. Writes what record_short.mjs writes (frames.rgb, audio.wav,
// captions.json), plus the film's part: its frames are read from FILM_DIR by compose_tour.py.
//   node tools/video/record_whatsnew.mjs build OUT_DIR FILM_DIR FILM_WAV
// FILM_DIR: the film's opening drawn square, 864 px, with no band (render.mjs with Q="&band=0&fade=0", frames INTRO);
// FILM_WAV: the film's soundtrack (island/party.wav).
import fs from "fs";
import path from "path";
import * as S from "./island/party.mjs";
const [build, out, filmDir, filmWav] = process.argv.slice(2);
const B = { SCL: 1, LFO: 3, EDIT: 4, HOME: 6, SAVE: 7, SEQ: 9, PLAY: 10 }, EN = { SELECT: 0, ALGO: 1, PRESETS: 2 };
const K = { F3: 0, G3: 2, A3: 4, B3: 6, C: 7, D: 9, E: 11, Fs: 13, F: 12, G: 14, A: 16, B: 18, C2: 19, D2: 21, E2: 23, G2: 26 };
const FR = { KITTY: 16, PEACOCK: 94, WOBBLE: 95, QUEEN_BUTTERFLY: 96, BOOMBOX: 97, POM_POM: 98, STRETCH: 99 };
const FPS = 30, SPF = 1470;
const raw = fs.openSync(`${out}/frames.rgb`, "w"), pcm = [], keys = [], cap = [];
let T = 0;

// ---- the film's part: its frames (in FILM_DIR), its sound, the keys its friends play, and the captions
const F0 = Math.round(S.INTRO.t0 * FPS), FN = Math.round((S.INTRO.t1 - S.INTRO.t0) * FPS);
const film = { dir: path.resolve(filmDir), first: F0, frames: FN };
for (let f = 0; f < FN; f++) if (!fs.existsSync(`${film.dir}/f${String(F0 + f).padStart(5, "0")}.jpg`)) throw new Error(`no film frame ${F0 + f}`);
{
  const notes = [];
  for (const l of S.LINES) for (const [d, n, len] of l.notes) notes.push([l.t + d, S.midi(n) - 53, Math.min(len, 0.4)]);
  for (let f = 0; f < FN; f++) {
    const t = S.INTRO.t0 + f / FPS;
    let m = 0;
    for (const [t0, k, len] of notes) if (t >= t0 && t < t0 + Math.max(len, 0.1) && k >= 0 && k < 27) m |= 1 << k;
    keys.push([m, 0]);
  }
  const at = (t) => (t - S.INTRO.t0) * 1000;
  cap.push([0, "Meet the dance squad", "five new friends, and a short film about them"]);
  cap.push([at(5.4), "Wobble", "a deep bass, and a wobble after every note"]);
  cap.push([at(9.2), "Queen Butterfly", "bells, and a magic wand"]);
  cap.push([at(13.0), "Boombox", "a whole drum kit on the keys"]);
  cap.push([at(16.8), "Pom-Pom", "a plucky sound with a bounce"]);
  cap.push([at(20.6), "Stretch", "a swoopy lead. The higher the note, the taller"]);
}
// its sound: the soundtrack's slice, a short fade at each end, set to the toy's loudness below
const filmPcm = (() => {
  const b = fs.readFileSync(filmWav);
  let o = 12, data = null, ch = 2;
  while (o < b.length) {
    const id = b.toString("ascii", o, o + 4), len = b.readUInt32LE(o + 4);
    if (id === "fmt ") ch = b.readUInt16LE(o + 10);
    if (id === "data") { data = b.subarray(o + 8, o + 8 + len); break; }
    o += 8 + len;
  }
  const s0 = Math.round(S.INTRO.t0 * 44100), n = FN * SPF, outp = new Float32Array(n * 2);
  for (let i = 0; i < n; i++) {
    const g = Math.min(1, i / 2205, (n - i) / 13230);           // (50 ms in, 300 ms out)
    for (let c = 0; c < 2; c++) outp[i * 2 + c] = (data.readInt16LE(((s0 + i) * ch + Math.min(c, ch - 1)) * 2) / 32768) * g;
  }
  return outp;
})();
T = FN * 1000 / FPS;

// ---- the toy's part, as record_short.mjs plays it
async function part(wasm, len, script, pre = 2600) {   // (pre: ms played before it is recorded, past the start-up screen)
  const { instance } = await WebAssembly.instantiate(fs.readFileSync(wasm), {});
  const ex = instance.exports, mem = ex.memory;
  ex._initialize(); ex.web_nor_erase(); ex.web_boot(); ex.web_master(1023);
  let keysNow = 0;
  const ev = [];
  const at = (t, f) => ev.push([t, f]);
  const setKeys = (m) => { keysNow = m; ex.web_keys(m); };
  const a = {
    ex, at, setKeys,
    C: (t, x, y, ring) => cap.push(ring ? [T + t, x, y, ring] : [T + t, x, y]),   // (ring: a box on the screen to point at)
    note: (t, k, l) => { at(t, () => setKeys(1 << k)); at(t + l, () => setKeys(0)); },
    hold: (t, ks, l) => { at(t, () => setKeys(ks.reduce((m, k) => m | (1 << k), 0))); at(t + l, () => setKeys(0)); },
    tap: (t, b) => { at(t, () => ex.web_buttons(1 << b)); at(t + 80, () => ex.web_buttons(0)); },
    turn: (t, r, n, gap = 90) => { for (let i = 0; i < Math.abs(n); i++) at(t + i * gap, () => ex.web_enc(r, Math.sign(n))); },
    friend: (t, f) => at(t, () => ex.web_kid_friend_set(f)),
  };
  a.tune = (t, ks, step) => ks.forEach((k, i) => k !== null && a.note(t + i * step, k, step - 60));
  a.follow = (t, n, step) => { for (let i = 0; i < n; i++) {             // FOLLOW: press the key that is lit
    at(t + i * step, () => { const m = ex.web_lit_keys() & 0x7FFFFFF; if (m) setKeys(m & -m); });
    at(t + i * step + step - 110, () => setKeys(0)); } };
  a.chord = (t, l) => at(t, () => { const m = ex.web_lit_keys() & 0x7FFFFFF; setKeys(m); at(t + l, () => setKeys(0)); });   // CHORDS
  script(a);
  const roll = (ms) => { for (let k = 0; k < Math.round(ms * 44.1); k += 147) ex.web_render(147); };
  roll(800); ex.web_keys(1 << K.C); roll(100); ex.web_keys(0); roll(pre - 900);   // (a key clears the HI! screen)
  const frames = Math.round(len / 1000 * FPS);
  for (let f = 0; f < frames; f++) {
    const now = f * 1000 / FPS;
    ev.sort((p, q) => p[0] - q[0]);
    while (ev.length && ev[0][0] <= now) ev.shift()[1]();
    for (let k = 0; k < SPF; k += 147) {
      ex.web_render(147);
      const l = new Float32Array(mem.buffer, ex.web_out_l(), 147), r = new Float32Array(mem.buffer, ex.web_out_r(), 147);
      for (let i = 0; i < 147; i++) pcm.push(l[i], r[i]);
    }
    keys.push([keysNow, ex.web_lit_keys()]);
    const fb = new Uint16Array(mem.buffer, ex.web_screen(), 240 * 240), b = Buffer.alloc(240 * 240 * 3);
    for (let i = 0; i < fb.length; i++) {
      const v = ((fb[i] & 255) << 8) | (fb[i] >> 8);
      b[i * 3] = ((v >> 11) << 3) | (v >> 13); b[i * 3 + 1] = (((v >> 5) & 63) << 2) | ((v >> 9) & 3); b[i * 3 + 2] = ((v & 31) << 3) | ((v >> 2) & 7);
    }
    fs.writeSync(raw, b);
  }
  T += frames * 1000 / FPS;
}

let t = 0;
await part(`${build}/emu/felucca.wasm`, 41900, (a) => {
  // the dance squad on the toy, each with its move
  a.C(t, "Now on the toy", "the dance squad makes 100 friends");
  const squad = [[FR.WOBBLE, [K.C, K.C, K.G3, K.C]], [FR.QUEEN_BUTTERFLY, [K.E2, K.G2, K.E2, K.C2]], [FR.BOOMBOX, [K.C, K.Fs, K.D, K.Fs]],
                 [FR.POM_POM, [K.C2, K.E2, K.G2, K.E2]], [FR.STRETCH, [K.C, K.G, K.C2, K.G2]]];
  squad.forEach(([f, ks], i) => { a.friend(t + i * 1350, f); a.tune(t + i * 1350 + 200, ks, 260); });
  t += 6750;
  // blinks, and mouths that sing
  a.friend(t, FR.KITTY);
  a.C(t, "Friends blink and sing", "their mouths open on every note");
  a.tune(t + 500, [K.C, K.E, K.G, K.E, K.C2, null, K.G, K.E, K.C], 300);
  t += 3800;
  // the effects: two a button, the friend's sound only (the beat plays on as it was)
  a.friend(t, FR.QUEEN_BUTTERFLY);
  a.C(t, "Twelve effects", "two on each button. Only the friend's sound changes");
  a.tap(t + 150, B.PLAY);
  a.tap(t + 500, B.SCL); a.tap(t + 700, B.SCL);                        // CAVE
  a.tune(t + 700, [K.C, K.E, K.G, K.E, K.C2, K.G, K.E, K.G, K.C2, K.E2, K.C2, K.G, K.E, K.G, K.C2, K.E2, K.G2, K.E2], 300);
  a.tap(t + 2300, B.EDIT); a.tap(t + 2500, B.EDIT);                    // ROBOT
  a.tap(t + 4100, B.LFO); a.tap(t + 4300, B.LFO);                      // MAGIC
  a.tap(t + 6050, B.LFO);                                              // (off)
  a.tap(t + 6200, B.PLAY);
  t += 6600;
  // the Peacock
  a.friend(t, FR.PEACOCK);
  a.C(t, "A Peacock that shimmers", "u/Quaglek's daughter's idea");
  a.tune(t + 400, [K.G, K.C2, K.E2, null, K.D2, K.C2], 300);
  t += 3000;
  // KEY: for grown-ups, HOME held, then SELECT
  a.friend(t, FR.STRETCH);
  a.C(t, "Play in any key", "for grown-ups: hold HOME, then turn SELECT");
  a.tune(t + 200, [K.C, K.E, K.G, K.C2], 230);
  a.at(t + 1100, () => a.ex.web_buttons(1 << B.HOME));
  a.turn(t + 2150, EN.SELECT, 2, 300);
  a.at(t + 2750, () => a.ex.web_buttons(0));
  a.tune(t + 2900, [K.C, K.E, K.G, K.C2], 230);
  t += 4300;
  // FOLLOW: 34 songs, each with a picture
  a.friend(t, FR.POM_POM);
  a.turn(t + 150, EN.ALGO, 5, 60);
  a.C(t, "FOLLOW: 34 songs", "the next key lights up. A picture for each song (u/jrej)");
  a.tap(t + 900, B.SEQ);
  a.follow(t + 1500, 11, 330);
  t += 5600;
  // CHORDS: the whole chord on every friend
  a.friend(t, FR.STRETCH);
  a.turn(t + 150, EN.ALGO, 1);
  a.C(t, "CHORDS plays the whole chord", "on every friend now, thanks to @eyeball226 on YouTube");
  a.chord(t + 1100, 700); a.chord(t + 2100, 700); a.chord(t + 3100, 800);
  t += 4300;
  // the battery, only when it's low
  a.turn(t, EN.ALGO, -6, 40);
  a.friend(t + 300, FR.WOBBLE);
  a.C(t, "A low-battery sign", "it shows up only when it's time to charge");
  a.C(t + 900, "A low-battery sign", "it shows up only when it's time to charge", [206, 186, 238, 201]);
  a.tune(t + 500, [K.C, K.G3, K.C], 280);
  a.at(t + 900, () => a.ex.web_batt(540));
  a.at(t + 2000, () => a.ex.web_batt(500));
  a.tune(t + 2300, [K.G3, K.C, K.E, K.C], 260);
  t += 3500;
  a.at(t, () => a.ex.web_batt(620));
  // the end card
  a.C(t, "What should we add next?", "__END__");
  a.tune(t + 400, [K.E, K.G, K.C2, null, K.G, K.C2], 300);
});

fs.closeSync(raw);
// one loudness for the film and the toy (their RMS over the louder half), then one peak for both
const rms = (a) => { const e = []; for (let i = 0; i + 4410 <= a.length; i += 4410) { let s = 0; for (let j = i; j < i + 4410; j++) s += a[j] * a[j]; e.push(s / 4410); }
  e.sort((x, y) => y - x); const h = e.slice(0, Math.max(1, e.length >> 1)); return Math.sqrt(h.reduce((x, y) => x + y, 0) / h.length); };
const toy = Float32Array.from(pcm), match = rms(toy) / rms(filmPcm);
for (let i = 0; i < filmPcm.length; i++) filmPcm[i] *= match;
const all = new Float32Array(filmPcm.length + toy.length);
all.set(filmPcm); all.set(toy, filmPcm.length);
let pk = 0; for (const v of all) pk = Math.max(pk, Math.abs(v));
const g = 0.89 / pk, wav = Buffer.alloc(44 + all.length * 2);
wav.write("RIFF", 0); wav.writeUInt32LE(36 + all.length * 2, 4); wav.write("WAVEfmt ", 8); wav.writeUInt32LE(16, 16);
wav.writeUInt16LE(1, 20); wav.writeUInt16LE(2, 22); wav.writeUInt32LE(44100, 24); wav.writeUInt32LE(44100 * 4, 28);
wav.writeUInt16LE(4, 32); wav.writeUInt16LE(16, 34); wav.write("data", 36); wav.writeUInt32LE(all.length * 2, 40);
all.forEach((v, i) => wav.writeInt16LE(Math.max(-32767, Math.min(32767, Math.round(v * g * 32767))), 44 + i * 2));
fs.writeFileSync(`${out}/audio.wav`, wav);
fs.writeFileSync(`${out}/captions.json`, JSON.stringify({ fps: FPS, frames: keys.length, captions: cap, keys, film }));
console.log(`frames ${keys.length} (${(keys.length / FPS).toFixed(1)} s): film ${FN}, toy ${keys.length - FN}; film x${match.toFixed(2)}, peak ${pk.toFixed(3)}`);
