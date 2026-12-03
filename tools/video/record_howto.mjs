// Rainbow mode, how to play (a narrated video for a child and a grown-up together): raw RGB frames (30 fps), a WAV,
// captions, and on each frame the keys held and lit, the buttons held and the knobs just turned, so compose_howto.py
// can light each control as it is used.
//   node tools/video/record_howto.mjs build/emu/felucca.wasm OUT_DIR [NARRATION_DIR]   then compose_howto.py in OUT_DIR
// With NARRATION_DIR (tools/video/narrate.py's output), a scene shorter than its spoken line is stretched to fit it,
// and the narration's start times go into captions.json for mix_narration.py.
// Played on the browser build, as a child would (after record_tour.mjs): GUESS is answered, FOLLOW followed and COPY ME
// copied by pressing the keys the firmware asks for, so the screen shows what the firmware did. The FM-1 is switched on
// in the first chapter, so the hello is seen; before that the screen is dark and quiet.
import fs from "fs";
const [wasmPath, out, narrDir] = process.argv.slice(2);
const SAID = narrDir ? JSON.parse(fs.readFileSync(`${narrDir}/narration.json`, "utf8")).lengths_ms : [];
const SAY_AT = 400, SAY_TAIL = 1300;                                // a line starts this long into its scene, and the
                                                                    // scene lasts at least this long after it ends
const B = { FX: 0, SCL: 1, ENV: 2, LFO: 3, EDIT: 4, GLO: 5, HOME: 6, SAVE: 7, ARP: 8, SEQ: 9, PLAY: 10, REC: 11, OCTDN: 12, OCTUP: 13 };
const EN = { SELECT: 0, ALGO: 1, PRESETS: 2, K1: 3, K2: 4, K3: 5, K4: 6 };
const K = { F3: 0, G3: 2, A3: 4, B3: 6, C: 7, D: 9, E: 11, F: 12, G: 14, A: 16, B: 18, C2: 19, D2: 21, E2: 23, F2: 24, G2: 26 };
const BK = { Cs: 8, Ds: 10, Fs: 13, Gs: 15, As: 17 };
const { instance } = await WebAssembly.instantiate(fs.readFileSync(wasmPath), {});
const ex = instance.exports, mem = ex.memory;
ex._initialize(); ex.web_nor_erase(); ex.web_master(1023);
let keysNow = 0, btnNow = 0, nowMs = 0, booted = false;
const turned = {};                                                  // encoder role -> when it last moved (ms)
const setKeys = (m) => { keysNow = m; ex.web_keys(m); };
const setBtn = (m) => { btnNow = m; ex.web_buttons(m); };
const down = (b) => setBtn(btnNow | 1 << b), up = (b) => setBtn(btnNow & ~(1 << b));
const enc = (r, d) => { turned[r] = nowMs; ex.web_enc(r, d); };
const ev = [], watchers = [], cap = [], cues = [], arrows = [];
const at = (t, f) => ev.push([t, f]);
const C = (t, chapter, title, sub) => cap.push([t, chapter, title, sub]);
const CUE = 1100;                                                   // a control glows this long before it is used
const note = (t, k, len) => { at(t, () => setKeys(1 << k)); at(t + len, () => setKeys(0)); };
const hold = (t, keys, len) => { at(t, () => setKeys(keys.reduce((a, k) => a | (1 << k), 0))); at(t + len, () => setKeys(0)); };
const tap = (t, b, len = 220) => { cues.push([t - CUE, t + len + 500, "b", b, "PRESS"]); at(t, () => down(b)); at(t + len, () => up(b)); };
const press = (t, b, len) => { cues.push([t - CUE, t + len + 300, "b", b, "HOLD"]); at(t, () => down(b)); at(t + len, () => up(b)); };
const tapq = (t, b, len = 160) => { at(t, () => down(b)); at(t + len, () => up(b)); };   // (no cue: a quick repeat)
// a knob turned n detents (+ to the right, clockwise), gap ms apart; its rainbow arrow shows from the cue to just after
const turn = (t, r, n, gap = 260) => {
  arrows.push([t - CUE, t + (Math.abs(n) - 1) * gap + 900, r, Math.sign(n)]);
  for (let i = 0; i < Math.abs(n); i++) at(t + i * gap, () => enc(r, Math.sign(n)));
};
const turnq = (t, r, n, gap = 60) => { for (let i = 0; i < Math.abs(n); i++) at(t + i * gap, () => enc(r, Math.sign(n))); };
const tune = (t, keys, step) => keys.forEach((k, i) => k !== null && note(t + i * step, k, step - 60));
const watch = (t, f) => at(t, () => watchers.push(f));
// GUESS: the right key (the one the friend sang), pressed now; a wrong one first, if asked
const guess = (t, wrongFirst) => {
  if (wrongFirst) at(t, () => { const k = ex.web_kid_guess() === K.C ? K.A : K.C; note(nowMs, k, 300); });
  at(t + (wrongFirst ? 3200 : 0), () => note(nowMs, ex.web_kid_guess(), 320));
};
// FOLLOW: the lit key pressed, n times, a step apart
const follow = (t, n, step) => { let done = 0, next = 0; watch(t, (ms) => {
  if (ms < next) return false;
  const lit = ex.web_lit_keys() & 0x7FFFFFF;
  if (lit) { const k = 31 - Math.clz32(lit & -lit); note(ms, k, step - 90); done++; }
  next = ms + step; return done >= n; }); };
// COPY ME: each round, the friend's pattern played back on YOUR TURN, n rounds
const copyMe = (t, n, step = 600) => { let done = 0, busy = false; watch(t, (ms) => {
  if (busy) return false;
  if (ex.web_kid_copy_state() !== 2) return done >= n;
  const ks = [...Array(ex.web_kid_copy_len()).keys()].map((i) => ex.web_kid_copy_key(i));
  busy = true;
  ks.forEach((k, i) => note(ms + 700 + i * step, k, step - 150));
  at(ms + 700 + ks.length * step + 200, () => { busy = false; done++; });
  return false; }); };

// The scenes, slow enough for a small child to watch each one happen while a grown-up reads: a caption, then the
// control glows (CUE), then it is used, then a moment to listen. S(...) starts a scene and returns its start.
let t = 0;
const said = [];                                                    // [when each line starts, its index]
const fit = (ms) => { const i = said.length; said.push([t + SAY_AT, i]); return Math.max(ms, SAID[i] ? SAY_AT + SAID[i] + SAY_TAIL : 0); };
const S = (ch, title, sub, ms) => { C(t, ch, title, sub); const s0 = t; t += fit(ms); return s0; };
const twinkle = [K.C, K.C, K.G, K.G, K.A, K.A, K.G, null, K.F, K.F, K.E, K.E, K.D, K.D, K.C];
let s;
s = S(0, "How to play Rainbow mode", "on the M-VAVE FM-1, for little hands and their grown-ups", 5000);

// 1. hello (Ducky)
s = S(1, "Say hello", "Switch it on. Rainbow mode says hello", 7000);
at(s + 1500, () => { ex.web_boot(); booted = true; });
s = S(1, "Say hello", "This is Ducky. Press any key and Ducky sings it", 8000);
tune(s + 2000, [K.C, K.E, K.G, K.E, K.C], 700);
s = S(1, "Say hello", "Every note has its own letter and its own color", 9000);
tune(s + 1500, [K.C, K.D, K.E, K.F, K.G, K.A, K.B, K.C2], 800);
s = S(1, "Say hello", "Up top, the notes are written on a music staff", 9000);
tune(s + 1200, [K.E, K.D, K.C, K.D, K.E, K.E], 650); note(s + 1200 + 6 * 650, K.E, 1900);
s = S(1, "Say hello", "Hold a key longer, and the note grows longer too", 8000);
note(s + 1500, K.G, 400); note(s + 2400, K.G, 2600);

// 2. the friends
s = S(2, "Meet the friends", "Turn PRESETS to the right to meet the next friend", 8000);
turn(s + 2200, EN.PRESETS, 3, 500); tune(s + 4400, [K.C, K.E, K.G], 450);    // (Axolotl)
s = S(2, "Meet the friends", "Once more to the right. Each friend has its own sound", 8000);
turn(s + 2000, EN.PRESETS, 1); tune(s + 3400, [K.G, K.E, K.C2, K.G], 500);   // (Unicorn)
s = S(2, "Meet the friends", "There are 100 friends, and the knob goes round and round", 7500);
tune(s + 1200, [K.C, K.D, K.E, K.G, K.E, K.D, K.C], 600);

// 3. the four knobs (Unicorn)
const doodle = (s0, times) => { for (let r = 0; r < times; r++) tune(s0 + r * 2000, [K.C, K.E, K.G, K.E], 500); };
s = S(3, "The four knobs", "KNOB 1 makes the friend big or small", 10000);
doodle(s + 1200, 4); turn(s + 2400, EN.K1, -4, 300); turn(s + 5400, EN.K1, 8, 300); turnq(s + 8800, EN.K1, -4, 120);   // (two detents an octave)
s = S(3, "The four knobs", "KNOB 2 turns day into night", 9000);
doodle(s + 1200, 4); turn(s + 2400, EN.K2, 12, 200);
s = S(3, "The four knobs", "Turn it back to the left, and the sun comes up", 7000);
turn(s + 2000, EN.K2, -12, 160); doodle(s + 2000, 2);
s = S(3, "The four knobs", "KNOB 3 is an echo. Friends follow the sound around", 10000);
turn(s + 2000, EN.K3, 10, 180); tune(s + 4200, [K.C, null, K.G, null, K.E, null, K.C2], 500);
s = S(3, "The four knobs", "KNOB 4 is a wiggle. The sound wobbles, and so does the friend", 10000);
turnq(s + 600, EN.K3, -10, 60); turn(s + 2000, EN.K4, 10, 180); note(s + 4400, K.G, 1600); note(s + 6400, K.C2, 1600);
turnq(s + 9000, EN.K4, -10, 60);

// 4. silly buttons
s = S(4, "Silly sounds", "Press FX. Now the friend has the hiccups", 9000);
tap(s + 2000, B.FX); doodle(s + 3200, 2); note(s + 7200, K.G, 1200);
s = S(4, "Silly sounds", "Press it again for BUZZ. A third press turns it off", 10000);
tap(s + 2000, B.FX); note(s + 3200, K.E, 1400); note(s + 4900, K.C, 1400); tap(s + 7200, B.FX);
s = S(4, "Silly sounds", "Press LFO twice for MAGIC. The friend turns into a rainbow", 11000);
tap(s + 2000, B.LFO); tapq(s + 3400, B.LFO); tune(s + 4400, [K.C, K.E, K.G, K.C2], 700); note(s + 7300, K.G, 1500);
s = S(4, "Silly sounds", "Every top button has two sillies. Press a third time for off", 9000);
tap(s + 2000, B.LFO); doodle(s + 3000, 2);

// 5. beats, skies and surprises
s = S(5, "Beats and skies", "Press PLAY for a beat. The friend dances", 9000);
tap(s + 2000, B.PLAY); tune(s + 4500, [K.C, null, K.E, null, K.G, null, K.E], 500);
s = S(5, "Beats and skies", "Play along. On a beat, every note fits", 7500);
tune(s + 400, [K.C, K.E, K.G, K.A, K.G, K.E, K.D, K.C, K.E, K.G, K.C2, K.G], 500);
s = S(5, "Beats and skies", "Press SEQ for the next beat. There are 21", 9000);
tap(s + 2000, B.SEQ); tune(s + 3600, [K.E, K.G, K.A, K.G, K.E, K.D, K.C], 600);
s = S(5, "Beats and skies", "Turn SELECT for slower or faster", 8000);
turn(s + 2000, EN.SELECT, -1); turn(s + 4800, EN.SELECT, 1);
s = S(5, "Beats and skies", "Press PLAY again to stop", 5000);
tap(s + 2000, B.PLAY);
s = S(5, "Beats and skies", "Press REC for a new sky", 8000);
tap(s + 2000, B.REC); tapq(s + 4800, B.REC); tune(s + 5800, [K.G, K.E, K.C], 500);
s = S(5, "Beats and skies", "Press HOME for a surprise friend", 8000);
tap(s + 2000, B.HOME); tune(s + 4200, [K.C, K.E, K.G, K.C2], 500);

// 6. games (Flute Bird)
at(t, () => ex.web_kid_friend_set(74));
s = S(6, "Games", "Turn ALGORITHM to change how the keys play", 8000);
turn(s + 2200, EN.ALGO, 1);
s = S(6, "3 FRIENDS: magic chords", "Every key plays a big chord, and three friends sing", 10000);
hold(s + 1200, [K.C], 900); hold(s + 2400, [K.F], 900); hold(s + 3600, [K.G], 900); hold(s + 4800, [K.C], 1400);
s = S(6, "3 FRIENDS: magic chords", "Some chords sound like magic. Try C, then A#, then C", 9000);
hold(s + 2200, [K.C], 900); hold(s + 3400, [BK.As], 900); hold(s + 4600, [K.C2], 1800);
s = S(6, "Games", "Turn ALGORITHM three more times, to GUESS", 8000);
turn(s + 2000, EN.ALGO, 3, 500);
s = S(6, "GUESS: find the note", "The friend sings a note. Can you find it?", 11000);
guess(s + 3600, true);
s = S(6, "GUESS: find the note", "Get it right and there's a party", 8000);
guess(s + 3000, false);
s = S(6, "Games", "One more turn, to FOLLOW", 7000);
turn(s + 2000, EN.ALGO, 1);
s = S(6, "FOLLOW: learn a song", "The next key lights up. Press it, and the next one lights", 12000);
follow(s + 2200, 7, 900);
s = S(6, "FOLLOW: learn a song", "Take your time. The song waits for you", 10000);
follow(s + 400, 8, 950);
s = S(6, "Games", "Two more turns, to COPY ME", 7000);
turn(s + 2000, EN.ALGO, 2, 500);
s = S(6, "COPY ME", "Listen to the friend, then play it back", 13000);
copyMe(s + 1200, 1);
s = S(6, "COPY ME", "Every game won is a star. Stars open secrets", 9000);
copyMe(s + 200, 1);
s = S(6, "Games", "Turn ALGORITHM all the way left to go back", 8000);
turn(s + 2000, EN.ALGO, -7, 200);

// 7. write a song
s = S(7, "Write a song", "Press SAVE to write your own song", 8000);
tap(s + 2200, B.SAVE);
s = S(7, "Write a song", "Each key writes a note, and the cursor moves on", 11000);
tune(s + 1200, [K.C, null, K.E, null, K.G, null, K.E, null, K.F, null, K.D, null, K.C], 420);
s = S(7, "Write a song", "Press PLAY to hear it", 11000);
tap(s + 2000, B.PLAY);
s = S(7, "Write a song", "Press PLAY to stop, and SAVE to go back to playing", 8000);
tap(s + 1800, B.PLAY); tap(s + 4200, B.SAVE);

// 8. for grown-ups
s = S(8, "For grown-ups", "Hold HOME for a second, then OCT- or OCT+ sets the most volume", 11000);
press(s + 2000, B.HOME, 5200);
cues.push([s + 3600 - CUE, s + 4300, "b", B.OCTDN, "PRESS"]); at(s + 3600, () => down(B.OCTDN)); at(s + 3800, () => up(B.OCTDN));
at(s + 4500, () => down(B.OCTUP)); at(s + 4700, () => up(B.OCTUP));
s = S(8, "For grown-ups", "Hold HOME and SAVE for 3 seconds for the full Felucca", 8000);
tune(s + 1500, [K.C, K.E, K.G], 600);

// the end card, over a beat
tapq(t + 300, B.PLAY);
C(t, 9, "Have fun!", "__END__");
const endLen = fit(10000);
tune(t + 1400, [K.C, null, K.E, null, K.G, null, K.E, null, K.F, null, K.D, null, K.C], 420);
tapq(t + endLen - 1400, B.PLAY);
const END = t + endLen;

ev.sort((a, b) => a[0] - b[0]);
const FPS = 30, SPF = 1470, frames = Math.ceil(END / 1000 * FPS);
const raw = fs.openSync(`${out}/frames.rgb`, "w"), pcm = [], state = [];
let e = 0, sorted = ev.length;
const resort = () => { if (ev.length !== sorted) { const rest = ev.splice(e).sort((a, b) => a[0] - b[0]); ev.push(...rest); sorted = ev.length; } };
const dark = Buffer.alloc(240 * 240 * 3);
for (let f = 0; f < frames; f++) {
  const now = f * 1000 / FPS;
  nowMs = now;
  resort();
  while (e < ev.length && ev[e][0] <= now) { ev[e++][1](); resort(); }
  for (let i = watchers.length - 1; i >= 0; i--) if (watchers[i](now)) watchers.splice(i, 1);
  resort();
  if (!booted) { for (let k = 0; k < SPF; k++) pcm.push(0, 0); state.push([0, 0, 0, []]); fs.writeSync(raw, dark); continue; }
  for (let k = 0; k < SPF; k += 147) {
    ex.web_render(147);
    const l = new Float32Array(mem.buffer, ex.web_out_l(), 147), r = new Float32Array(mem.buffer, ex.web_out_r(), 147);
    for (let i = 0; i < 147; i++) pcm.push(l[i], r[i]);
  }
  const recent = Object.entries(turned).filter(([, ms]) => now - ms < 450).map(([r]) => +r);
  state.push([keysNow, ex.web_lit_keys(), btnNow, recent]);
  const fb = new Uint16Array(mem.buffer, ex.web_screen(), 240 * 240), b = Buffer.alloc(240 * 240 * 3);
  for (let i = 0; i < fb.length; i++) {
    const v = ((fb[i] & 255) << 8) | (fb[i] >> 8);
    b[i * 3] = ((v >> 11) << 3) | (v >> 13); b[i * 3 + 1] = (((v >> 5) & 63) << 2) | ((v >> 9) & 3); b[i * 3 + 2] = ((v & 31) << 3) | ((v >> 2) & 7);
  }
  fs.writeSync(raw, b);
}
fs.closeSync(raw);
let pk = 0; for (const v of pcm) pk = Math.max(pk, Math.abs(v));
const g = 0.89 / pk, wav = Buffer.alloc(44 + pcm.length * 2);
wav.write("RIFF", 0); wav.writeUInt32LE(36 + pcm.length * 2, 4); wav.write("WAVEfmt ", 8); wav.writeUInt32LE(16, 16);
wav.writeUInt16LE(1, 20); wav.writeUInt16LE(2, 22); wav.writeUInt32LE(44100, 24); wav.writeUInt32LE(44100 * 4, 28);
wav.writeUInt16LE(4, 32); wav.writeUInt16LE(16, 34); wav.write("data", 36); wav.writeUInt32LE(pcm.length * 2, 40);
pcm.forEach((v, i) => wav.writeInt16LE(Math.max(-32767, Math.min(32767, Math.round(v * g * 32767))), 44 + i * 2));
fs.writeFileSync(`${out}/audio.wav`, wav);
fs.writeFileSync(`${out}/captions.json`, JSON.stringify({ fps: FPS, frames, captions: cap, state, cues, arrows, said }));
console.log(`frames ${frames}, audio ${(pcm.length / 2 / 44100).toFixed(1)} s, peak ${pk.toFixed(3)} (gain ${g.toFixed(2)}), lines ${said.length}`);
console.log(`friend ${ex.web_kid_friend()}, stars ${ex.web_kid_stars()}, scene ${ex.web_kid_scene()}`);
