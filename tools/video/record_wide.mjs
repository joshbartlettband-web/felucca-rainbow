// Rainbow mode's wide videos (16:9, narrated): what's new, and the expansion packs. The toy's screen as raw RGB frames
// (30 fps), a WAV, and captions.json with each scene, the keys, buttons and knobs in use, and where each line is spoken.
//   node tools/video/record_wide.mjs build/emu/felucca.wasm news|packs OUT_DIR VOICE_DIR PACKS_DIR
// Then capture_pages.js (the scenes on the website), mix_narration.py and compose_wide.py, all in OUT_DIR.
// VOICE_DIR: narrate.py's output for news_narration.json or packs_narration.json. PACKS_DIR: make_pack.py's .rbpk files.
import fs from "fs";
const [wasmPath, part, out, voice, packDir] = process.argv.slice(2);
const SAID = JSON.parse(fs.readFileSync(`${voice}/narration.json`, "utf8")).lengths_ms;
const SAY_AT = 350, TAIL = 900;
const B = { OCTDN: 12, OCTUP: 13 }, EN = { PRESETS: 2, K1: 3 };
const K = { G3: 2, A3: 4, B3: 6, C: 7, D: 9, E: 11, F: 12, G: 14, A: 16, B: 18, C2: 19, D2: 21, E2: 23 };
const { instance } = await WebAssembly.instantiate(fs.readFileSync(wasmPath), {});
const ex = instance.exports, mem = ex.memory;
ex._initialize(); ex.web_nor_erase(); ex.web_master(1023); ex.web_boot();
for (let i = 0; i < 700; i++) ex.web_render(441);                                 // (the hello, unseen)
const OWN = ex.web_kid_nf();
let keysNow = 0, btnNow = 0, nowMs = 0;
const turned = {}, ev = [], scenes = [], cues = [], arrows = [], said = [];
const at = (t, f) => ev.push([t, f]);
const note = (t, k, len = 300) => { at(t, () => ex.web_keys(keysNow = 1 << k)); at(t + len, () => ex.web_keys(keysNow = 0)); };
const tune = (t, keys, step) => keys.forEach((k, i) => k !== null && note(t + i * step, k, step - 70));
const hold = (t, t1, b) => { cues.push([t - 900, t1, "b", b, "HOLD"]); at(t, () => ex.web_buttons(btnNow |= 1 << b)); at(t1, () => ex.web_buttons(btnNow &= ~(1 << b))); };
const turn = (t, r, n, gap = 220) => { arrows.push([t - 900, t + (Math.abs(n) - 1) * gap + 700, r, Math.sign(n)]);
  for (let i = 0; i < Math.abs(n); i++) at(t + i * gap, () => { turned[r] = nowMs; ex.web_enc(r, Math.sign(n)); }); };
const friend = (t, i) => at(t, () => ex.web_kid_friend_set(i));
const pack = (t, id) => at(t, () => {
  const nor = new Uint8Array(mem.buffer, ex.web_nor(), ex.web_nor_size()), p = ex.web_kid_pack_at(2);
  nor.fill(0xFF, p, p + 0x14000); nor.set(new Uint8Array(fs.readFileSync(`${packDir}/${id}.rbpk`)), p); ex.web_kid_pack_scan(); });
const quiet = (t, s) => at(t, () => { for (let i = 0; i < s * 100; i++) ex.web_render(441); });   // (time nobody sees)

let t = 0;
// a scene: how it's drawn (kind), its title and words, and at least ms long; it lasts as long as its line
const S = (kind, title, sub, ms = 0, more = {}) => { const i = said.length, s0 = t; said.push([t + SAY_AT, i]);
  t += Math.max(ms, SAY_AT + SAID[i] + TAIL); scenes.push({ t0: s0, t1: t, kind, title, sub, ...more }); return s0; };
let s;
const FR = { DUCKY: 0 };
const named = (name) => { for (let f = 0; f < OWN; f++) { ex.web_kid_friend_set(f); ex.web_render(441); let n = ""; for (let i = 0, c; i < 24 && (c = ex.web_kid_name(i)); i++) n += String.fromCharCode(c); if (n === name) return f; } throw new Error(name); };
if (part === "news") {
  for (const n of ["PIXEL", "OWL", "KITTY", "UNICORN", "FROG"]) FR[n] = named(n);
  ex.web_kid_friend_set(0); for (let i = 0; i < 300; i++) ex.web_render(441);
  s = S("title", "What's new in Rainbow mode", "December 2026", 5000);
  tune(s + 300, [K.C, K.E, K.G, K.C2, K.G, K.E, K.C, null, K.E, K.G], 420);
  s = S("toy", "New moves", "They hop in, look toward the key and squish on low notes", 9600, { doze: 6900 });
  friend(s, FR.KITTY); at(s + 700, () => ex.web_enc(EN.PRESETS, 1)); arrows.push([s, s + 1300, EN.PRESETS, 1]);
  tune(s + 1900, [K.G3, K.C2, K.G3, K.E2, K.C, K.G, K.C2], 560);
  quiet(s + 6900, 63);
  s = S("toy", "Friends live in families", "Hold OCT+ and turn PRESETS to jump to the next one", 9400);
  friend(s, FR.DUCKY); tune(s + 200, [K.C, K.E, K.G], 350); hold(s + 3000, s + 8300, B.OCTUP);
  for (const d of [3300, 4600, 5900, 7200]) { turn(s + d, EN.PRESETS, 1); tune(s + d + 450, [K.C, K.G], 300); }
  s = S("toy", "KNOB 1 brings a buddy", "It sings a third, a fifth or an octave above", 10500);
  friend(s, FR.UNICORN); tune(s + 400, [K.C, K.E], 450); turn(s + 2000, EN.K1, 4, 160);
  tune(s + 3300, [K.C, K.C, K.G, K.G, K.A, K.A, K.G, null, K.F, K.F, K.E, K.E, K.D, K.D, K.C], 430);
  s = S("toy", "Meet Pixel", "Leave Pixel alone, and it shows a real QR code", 10800);
  for (let i = 1; i < 9; i++) at(s - i * 40, () => ex.web_enc(EN.K1, -1));   // (alone again)
  friend(s, FR.PIXEL); tune(s + 700, [K.C, K.E, K.G, K.C2], 400);
  s = S("page", "Under the hood", "On the website: tap a friend and see what its sound is made of", 11800, { page: "hood" });
} else {
  s = S("title", "Expansion packs", "Extra friends for your FM-1. Free.", 6400);
  tune(s + 300, [K.G3, K.C, K.E, K.G, null, K.E, K.G, null, K.C2, K.G, K.E, K.C], 420);
  const show = (id, list, title, sub, ms) => { const a = S("pack", title, sub, ms, { pack: id, hops: [] }); pack(a, id);
    list.forEach(([k, tn], i) => { const d = a + 100 + i * (ms - 100) / list.length; friend(d, OWN + k); scenes.at(-1).hops.push([d, k]); tune(d + 350, tn, 290); }); };
  show("christmas", [[0, [K.G, K.E, K.C2, K.G]], [2, [K.C2, K.A, K.G]], [6, [K.C, K.E, K.G, K.C2, K.E2]]], "Christmas", "Eight friends for the holidays", 8200);
  show("storybook", [[0, [K.E, K.G, K.C]], [1, [K.C, K.E, K.G]], [2, [K.G, K.E, K.G]], [5, [K.G, K.A, K.B, K.C2, K.D2, K.C2]]], "Storybook", "Seven friends from old rhymes and fairy tales", 9400);
  show("prairie", [[0, [K.C, K.G, K.E]], [6, [K.C, K.E, K.D, K.C]], [2, [K.G, K.C2, K.E2, K.C2, K.D2, K.G]]], "Prairie", "Eight friends from Nebraska", 8400);
  s = S("page", "1. Plug it in, open the installer", "Chrome or Edge, on a computer or an Android phone", 0, { page: "install" });
  s = S("page", "2. Pick a pack and add it", "It goes over USB in a few seconds", 9000, { page: "add" });
  s = S("toy", "3. Turn PRESETS left from Ducky", "The new friends are right there", 7600);
  pack(s, "christmas"); friend(s, FR.DUCKY); tune(s + 300, [K.C, K.E], 400); turn(s + 2300, EN.PRESETS, -1);
  tune(s + 3300, [K.E, K.E, K.E, null, K.E, K.E, K.E, null, K.E, K.G, K.C, K.D, K.E], 300);
  s = S("page", "One pack at a time", "A new pack takes the old one's place. Remove takes it off", 0, { page: "swap" });
  s = S("end", "Find them here", "Look for Pixel, or scan this", 7000); friend(s, 0);
  tune(s + 500, [K.C, K.E, K.G, K.C2, K.G, K.E, K.C, null, K.G3, K.C, K.E, K.C], 440);
}
const END = t;
ev.sort((a, b) => a[0] - b[0]);
const FPS = 30, SPF = 1470, frames = Math.ceil(END / 1000 * FPS), pcm = [], state = [];
const raw = fs.openSync(`${out}/frames.rgb`, "w");
let e = 0;
for (let f = 0; f < frames; f++) {
  nowMs = f * 1000 / FPS;
  while (e < ev.length && ev[e][0] <= nowMs) ev[e++][1]();
  for (let k = 0; k < SPF; k += 147) {
    ex.web_render(147);
    const l = new Float32Array(mem.buffer, ex.web_out_l(), 147), r = new Float32Array(mem.buffer, ex.web_out_r(), 147);
    for (let i = 0; i < 147; i++) pcm.push(l[i], r[i]);
  }
  state.push([keysNow, ex.web_lit_keys(), btnNow]);
  const fb = new Uint16Array(mem.buffer, ex.web_screen(), 57600), b = Buffer.alloc(172800);
  for (let i = 0; i < fb.length; i++) { const v = ((fb[i] & 255) << 8) | (fb[i] >> 8);
    b[i * 3] = ((v >> 11) << 3) | (v >> 13); b[i * 3 + 1] = (((v >> 5) & 63) << 2) | ((v >> 9) & 3); b[i * 3 + 2] = ((v & 31) << 3) | ((v >> 2) & 7); }
  fs.writeSync(raw, b);
}
fs.closeSync(raw);
let pk = 1e-4; for (const v of pcm) pk = Math.max(pk, Math.abs(v));
const g = 0.89 / pk, wav = Buffer.alloc(44 + pcm.length * 2);
wav.write("RIFF", 0); wav.writeUInt32LE(36 + pcm.length * 2, 4); wav.write("WAVEfmt ", 8); wav.writeUInt32LE(16, 16);
wav.writeUInt16LE(1, 20); wav.writeUInt16LE(2, 22); wav.writeUInt32LE(44100, 24); wav.writeUInt32LE(176400, 28);
wav.writeUInt16LE(4, 32); wav.writeUInt16LE(16, 34); wav.write("data", 36); wav.writeUInt32LE(pcm.length * 2, 40);
pcm.forEach((v, i) => wav.writeInt16LE(Math.round(v * g * 32767), 44 + i * 2));
fs.writeFileSync(`${out}/audio.wav`, wav);
fs.writeFileSync(`${out}/captions.json`, JSON.stringify({ fps: FPS, frames, scenes, state, cues, arrows, said }));
console.log(`${part}: ${(END / 1000).toFixed(1)} s, ${scenes.length} scenes, peak ${pk.toFixed(3)}`);
for (const q of scenes) console.log(`  ${(q.t0 / 1000).toFixed(1)} ${q.kind} ${q.title}`);
