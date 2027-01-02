// SPDX-License-Identifier: GPL-3.0-only
// Rainbow mode's library (firmware/src/kid.c kl_*) in the browser build, in Node.
//   node web/emu/kid_library_test.mjs build/emu/felucca.wasm [OUT_DIR]
import fs from "fs";
const wasm = fs.readFileSync(process.argv[2] || "build/emu/felucca.wasm"), out = process.argv[3];
const B = { HOME: 6, SAVE: 7, SEQ: 9, PLAY: 10, REC: 11, OCTDN: 12, OCTUP: 13 }, EN = { SELECT: 0, PRESETS: 2 };
let fails = 0;
const check = (w, ok) => { console.log(`library: ${w.padEnd(76)} ${ok ? "ok" : "FAIL"}`); if (!ok) fails++; };
const boot = async (nor) => {
  const e = (await WebAssembly.instantiate(wasm, {})).instance.exports;
  e._initialize();
  if (nor) new Uint8Array(e.memory.buffer, e.web_nor(), e.web_nor_size()).set(nor); else e.web_nor_erase();
  e.web_boot(); e.web_master(1023);
  const o = { e, peak: 0 };
  o.run = (ms) => { for (let k = 0; k < Math.round(ms * 44.1); k += 128) { e.web_render(128); for (const v of new Float32Array(e.memory.buffer, e.web_out_l(), 128)) o.peak = Math.max(o.peak, Math.abs(v)); } };
  o.tap = (b, ms = 60) => { e.web_buttons(1 << b); o.run(ms); e.web_buttons(0); o.run(300); };
  o.key = (k, ms = 120) => { e.web_keys(1 << k); o.run(ms); e.web_keys(0); o.run(200); };
  o.lib = () => { const v = e.web_kid_lib() >>> 0; return { on: v & 15, sel: v >> 4 & 15, n: v >> 8 & 255, pos: v >> 16 & 255, cur: v >>> 24 }; };
  o.books = () => [...Array(8).keys()].map((i) => e.web_kid_book(i)).join("");
  o.notes = () => { const r = []; for (let c = 0; c < 32; c++) for (let j = 0; j < 2; j++) { const v = e.web_kid_wnote(c, j); if (v) r.push(v & 31); } return r.join(); };
  o.txt = () => { let s = ""; for (let i = 0; i < 40; i++) { const c = e.web_kid_txt(i); if (!c) break; s += String.fromCharCode(c); } return s; };
  o.nor = () => new Uint8Array(e.memory.buffer, e.web_nor(), e.web_nor_size()).slice();
  o.shot = (n) => { if (!out) return; const fb = new Uint16Array(e.memory.buffer, e.web_screen(), 57600), b = Buffer.alloc(172800);
    fb.forEach((p, i) => { const v = (p & 255) << 8 | p >> 8; b[i * 3] = v >> 11 << 3; b[i * 3 + 1] = (v >> 5 & 63) << 2; b[i * 3 + 2] = (v & 31) << 3; });
    fs.writeFileSync(`${out}/lib_${n}.ppm`, Buffer.concat([Buffer.from("P6 240 240 255\n"), b])); };
  o.run(1500); o.key(12); o.run(1500);
  return o;
};

const a = await boot(), SONGS = [[7, 9, 11, 7], [14, 14, 16, 14, 19, 18], [11, 9, 7, 9]];
const shelf = (o) => o.tap(B.SAVE, 2200);
a.tap(B.SAVE, 1400); check("SAVE let go after 1.4 s: nothing", a.lib().on === 0 && (a.e.web_lit_buttons() >> B.SAVE & 1) === 0);
{ const f = a.e.web_kid_friend(), t = new Set(); a.e.web_buttons(1 << B.SAVE); for (let i = 0; i < 19; i++) { a.run(100); t.add(a.txt().slice(-2)); if (i === 12) a.shot("count"); }
  check("SAVE held: the band counts down", [" 2", " 1"].every((x) => t.has(x)) && a.lib().on === 0);
  a.run(300); a.e.web_buttons(0); a.run(300); check("..the friend stays the same", a.e.web_kid_friend() === f); }
check("SAVE held 2 s: the library, empty", a.lib().on === 1 && a.books() === "00000000");
a.shot("empty");
a.peak = 0; a.key(7); check("an empty book's key: silence, and no wagon", a.peak < 0.002 && a.lib().n === 0);
a.tap(B.SAVE, 2200); check("SAVE held again: back to playing", a.lib().on === 0);
a.peak = 0; a.key(7); check("the keys sound again", a.peak > 0.02); a.run(1500);
for (let i = 0; i < 3; i++) {
  a.e.web_kid_friend_set([0, 6, 16][i]); a.run(200);
  a.tap(B.SAVE); check(`SAVE tapped: WRITE (song ${i + 1})`, a.lib().on === 0 && (a.e.web_lit_buttons() >> B.SAVE & 1) === 1);
  check("..a clean page", a.notes() === "");                       // (no REC needed: the last song is in its book)
  for (const k of SONGS[i]) a.key(k);
  if (i === 0) { a.e.web_buttons(1 << B.SAVE); a.run(1300); a.shot("countw"); const t = a.txt(); a.e.web_buttons(0); a.run(300);
    check(`..let go while it counts down (${t}): still in WRITE, nothing kept`, / 1$/.test(t) && a.lib().on === 0 && a.books() === "00000000" && (a.e.web_lit_buttons() >> B.SAVE & 1) === 1); }
  if (i === 1) a.tap(B.SEQ);
  a.e.web_enc(EN.SELECT, i === 1 ? 24 : 6); a.run(100);
  a.tap(B.SAVE, 2200);
  check(`SAVE held in WRITE: song ${i + 1} is in book ${i + 1} (${a.txt()})`, a.lib().on === 1 && a.lib().sel === i && a.lib().cur === 0 && a.books() === "11100000".slice(0, i + 1).padEnd(8, "0"));
  if (i === 0) a.shot("saved");
  a.tap(B.SAVE, 2200);
}
// the train
shelf(a);
a.peak = 0; a.key(7);
check("a book's key: a wagon, and its song plays", a.lib().n === 1 && a.e.web_playing() === 1);
a.key(9); a.key(11); a.key(9);
check("more keys while it plays: four wagons", a.lib().n === 4);
a.run(1000); check(`..and it is heard (${a.peak.toFixed(2)})`, a.peak > 0.03);
a.shot("train");
const seen = []; let gap = 0, g = 0, held = 0, lastOn = "";
for (let i = 0; i < 4200; i++) { a.run(5); const p = a.lib().pos; if (a.e.web_playing()) { gap = Math.max(gap, g); g = 0; const s = p + ":" + a.notes(); held = s === lastOn ? held + 1 : 0; lastOn = s; if (held === 20 && seen[seen.length - 1] !== s) seen.push(s); }   /* (100 ms: not the moment of the change) */ else g += 5; }
const want = [0, 1, 2, 1].map((s, i) => i + ":" + SONGS[s].map((k) => k + 1).join());
const at = seen.findIndex((s) => s === want[0]), ord = seen.slice(Math.max(at, 0), Math.max(at, 0) + 5).filter((x, i) => x === want[i % 4]).length;
check(`the songs play one after another, then again from the first (${seen.map((s) => +s[0] + 1).join(" ")})`, at >= 0 && ord >= 4);
check(`..with no gap to speak of between two (${gap} ms)`, gap <= 60);
a.tap(B.PLAY); a.run(300); check("PLAY stops the train", a.e.web_playing() === 0);
a.tap(B.HOME); check("HOME: the last wagon off", a.lib().n === 3);
a.run(1500);
// power off and on
const b = await boot(a.nor());
shelf(b);
check("kept over a power-off: three books and the train", b.books() === "11100000" && b.lib().n === 3);
b.tap(B.PLAY); b.run(400); check("..PLAY plays it", b.e.web_playing() === 1 && b.lib().pos === 0); b.shot("play");
b.tap(B.PLAY); b.run(300);
// open a book, change it, and it is kept
while (b.lib().sel !== 1) b.tap(B.OCTUP);
b.tap(B.SAVE); check("SAVE tapped: the chosen book opens in WRITE, as it was", b.lib().on === 0 && b.lib().cur === 2 && b.notes() === SONGS[1].map((k) => k + 1).join());
b.shot("write");
for (let i = 0; i < 6; i++) b.tap(B.OCTUP);
b.key(7); b.tap(B.SAVE); b.run(600);
shelf(b); while (b.lib().sel !== 0) b.tap(B.OCTDN);
b.tap(B.SAVE); check("another book opens: its own song", b.notes() === SONGS[0].map((k) => k + 1).join());
b.tap(B.SAVE, 2200); while (b.lib().sel !== 1) b.tap(B.OCTUP);
b.tap(B.SAVE); check("..and the changed one kept its change", b.notes() === [...SONGS[1], 7].map((k) => k + 1).join());
b.tap(B.SAVE); b.run(300); b.tap(B.SAVE);
check("a book's song left with a tap is put away: WRITE is a clean page", b.notes() === "" && b.lib().cur === 0);
b.key(18); shelf(b);
check("..and the next song takes a free book, not the one that was open", b.books() === "11110000" && b.lib().sel === 3);
while (b.lib().sel !== 1) b.tap(B.OCTUP);
b.tap(B.SAVE); shelf(b);
check("a book's song put away again: the same book, no copy", b.books() === "11110000" && b.lib().sel === 1);
b.tap(B.SAVE); b.tap(B.REC, 2300); b.key(16); shelf(b);
check("REC held in WRITE: a new song, in a free book; the open one keeps its own", b.books() === "11111000" && b.lib().sel === 4);
while (b.lib().sel !== 1) b.tap(B.OCTUP);
b.tap(B.SAVE); check("..", b.notes() === [...SONGS[1], 7].map((k) => k + 1).join()); b.tap(B.SAVE); b.run(200);
// a song with no book yet: kept in WRITE, and never lost when a book is opened
b.tap(B.SAVE); b.key(9); b.tap(B.SAVE); b.run(200); b.tap(B.SAVE); check("a song with no book yet stays in WRITE", b.notes() === "10"); b.tap(B.SAVE);
shelf(b); while (b.lib().sel !== 0) b.tap(B.OCTDN); b.tap(B.SAVE);
check("..and goes into a free book when another opens", b.books() === "11111100" && b.notes() === SONGS[0].map((k) => k + 1).join());
b.tap(B.SAVE); b.run(200);
for (const k of [14, 16]) { b.tap(B.SAVE); b.key(k); shelf(b); shelf(b); }
check("eight books, in order", b.books() === "11111111");
check("..the friend on a book is the one that plays it", b.e.web_kid_cover(0) === 0 && b.e.web_kid_cover(1) === 6 && b.e.web_kid_cover(2) === 16);
// no room
b.tap(B.SAVE); b.key(12); b.key(19); const mine = b.notes(); shelf(b);
const said = new Set(); for (let i = 0; i < 90; i++) { b.run(100); said.add(b.txt()); if (i === 5) b.shot("full"); if (i === 30) b.shot("full2"); }
check(`a ninth: the band says so for as long as it waits (${[...said].join(" / ")})`, said.size === 2 && b.books() === "11111111");
b.tap(B.SAVE); check("..a book doesn't open over it", b.lib().on === 1);
shelf(b); b.tap(B.SAVE); check("..left: the song is still in WRITE", b.notes() === mine); shelf(b);
while (b.lib().sel !== 3) b.tap(B.OCTUP);
b.tap(B.REC, 2300); check(`REC held: that book emptied, and the song that waited takes its place (${b.txt()})`, b.books() === "11111111" && b.lib().sel === 3 && b.lib().on === 1);
b.run(1600); check("..the band is itself again", !said.has(b.txt()));
b.tap(B.SAVE); check("..it is that song", b.notes() === mine); shelf(b);
while (b.lib().sel !== 0) b.tap(B.OCTUP);
b.tap(B.REC, 2300); check("REC held, nothing waiting: the chosen book emptied, its wagons gone", b.books() === "01111111" && b.lib().n === 2);
shelf(b); b.tap(B.SAVE); b.key(7); shelf(b); check("..the next song takes that place", b.books() === "11111111" && b.lib().sel === 0);
for (let i = 0; i < 14; i++) b.key([7, 9, 11, 12][i % 4], 30);
check(`the train: 12 wagons at most (${b.txt()})`, b.lib().n === 12); b.shot("train12");
b.run(2000); b.e.web_enc(EN.PRESETS, 1); b.run(400); check("PRESETS: out of the library, to another friend, stopped", b.lib().on === 0 && b.e.web_playing() === 0);
b.peak = 0; b.key(14); check("..and the keys play", b.peak > 0.02);
// bad flash: an empty shelf, not a crash
const n = b.nor(); for (let i = 0x9D000; i < 0x9F000; i += 7) n[i] ^= 0x5A;
const c = await boot(n); shelf(c); check("damaged books: an empty shelf", c.lib().on === 1 && c.books() === "00000000");
c.e.web_buttons(1 << B.HOME | 1 << B.SAVE); c.run(3300); c.e.web_buttons(0); c.run(300);
check("HOME + SAVE held 3 s in the library: the full Felucca", c.lib().on === 0);
console.log(fails ? `library: ${fails} FAILED` : "library: all ok"); process.exit(fails ? 1 : 0);
