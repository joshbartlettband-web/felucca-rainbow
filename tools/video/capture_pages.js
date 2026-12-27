// The scenes of a wide video (record_wide.mjs) that happen on the website: the real pages, a picture a frame.
//   node tools/video/capture_pages.js OUT_DIR SITE_URL      (Playwright; SITE_URL: a copy of the site, served)
// Writes OUT_DIR/pages/SCENE_FRAME.jpg (1600 x 860) and pages.json, where the pointer is. There's no FM-1 on the cable: a
// stand-in answers the installer the way an FM-1 does, a few answers a frame.
const { chromium } = require("playwright"), fs = require("fs");
const [out, url] = process.argv.slice(2), cap = JSON.parse(fs.readFileSync(out + "/captions.json", "utf8"));
fs.mkdirSync(out + "/pages", { recursive: true });
const ease = (u) => { u = Math.max(0, Math.min(1, u)); return u * u * (3 - 2 * u); };
const FM1 = () => {                                                // (runs in the page)
  const queue = [], input = { name: "Rainbow mode", state: "connected", onmidimessage: null };
  let has = "", n = 0;
  const str = (s) => [...s].map((c) => c.charCodeAt(0)).concat(0);
  const output = { name: "Rainbow mode", state: "connected", send(m) {
    const cmd = m[4], head = [0xF0, 0x7D, 0x46, 0x4C, cmd];
    if (cmd === 15) queue.push([...head, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 16, n, 0, 0, 0, 0, n, ...str(has), 0xF7]);
    else if (cmd === 12) queue.push([...head, m[5], m[6], m[7], m[8], 0, 0xF7]);
    else {
      if (cmd === 11) { has = ""; n = 0; }
      if (cmd === 13) {                                            // (the pack's header: its friends and its name)
        const b = []; for (let i = 6; i < m.length - 1; i += 8) for (let j = 1; j < 8 && i + j < m.length - 1; j++) b.push(m[i + j] | ((m[i] >> (j - 1)) & 1) << 7);
        n = b[8]; has = String.fromCharCode(...b.slice(20, 36)).replace(/\0/g, "");
      }
      queue.push([...head, m[5], 0, 0xF7]);
    }
  } };
  navigator.requestMIDIAccess = async () => ({ inputs: new Map([["1", input]]), outputs: new Map([["1", output]]), addEventListener() {} });
  window.__answer = () => { const d = queue.shift(); if (d && input.onmidimessage) input.onmidimessage({ data: Uint8Array.from(d) }); };
};
(async () => {
  const b = await chromium.launch({ args: ["--autoplay-policy=no-user-gesture-required"] }), pointer = {};
  await Promise.all(cap.scenes.map(async (sc, i) => {
    if (sc.kind !== "page") return;
    const p = await b.newPage({ viewport: { width: 800, height: 430 }, deviceScaleFactor: 2 });
    await p.addInitScript(FM1);
    await p.goto(url + (sc.page === "hood" ? "/under-the-hood/" : "/webapp/installer/"));
    await p.addStyleTag({ content: "html{scroll-behavior:auto!important;scrollbar-width:none}*{caret-color:transparent}" });
    await p.waitForTimeout(600);
    const a = Math.round(sc.t0 * cap.fps / 1000), z = Math.round(sc.t1 * cap.fps / 1000), spots = [];
    let y = 0, m = [400, 250];
    const top = (sel) => p.evaluate((q) => { const e = document.querySelector(q); return e.getBoundingClientRect().top + scrollY; }, sel);
    const mid = async (loc) => { const r = await loc.boundingBox(); return [r.x + r.width / 2, r.y + r.height / 2]; };
    const card = (n) => p.locator("#shop > li").nth(n);
    // the moves: [from s, to s, what], in the scene's own time
    const moves = [], scroll = (t0, t1, to) => moves.push({ t0, t1, to }), go = (t0, t1, at) => moves.push({ t0, t1, at }), click = (t0, after) => moves.push({ t0, t1: t0, click: 1, after });
    const btn = (n, k) => async () => mid(card(n).locator("button").nth(k));
    if (sc.page === "hood") {
      const y1 = await top("#groups section:nth-child(2)") - 90;
      scroll(1.2, 2.4, y1); go(2.5, 3.2, () => mid(p.locator('a[href="#noodle"]').first())); click(3.3);
      go(4.4, 5.2, () => mid(p.locator("#d-play"))); click(6.6, async () => {
        await p.waitForFunction(() => cur.tape);
        const t = await p.evaluate(() => Array.from(cur.tape)), w = Float32Array.from(t);
        fs.writeFileSync(out + "/pages/hood.f32", Buffer.from(w.buffer)); pointer.sound = { t: sc.t0 / 1000 + 6.7, file: "pages/hood.f32" };
      });
      moves.push({ t0: 8.6, t1: 10.2, dialog: 190 });
    } else if (sc.page === "install") {
      go(0.4, 1.6, () => [520, 210]); scroll(3.5, 7.5, await p.evaluate(() => Math.min(260, document.body.scrollHeight)));
    } else {
      const n = sc.page === "add" ? 0 : 1, y0 = await top(`#shop > li:nth-child(${n + 1})`);
      const by = await p.evaluate((k) => { const r = document.querySelectorAll("#shop > li")[k].querySelector("button").getBoundingClientRect(); return r.top + scrollY; }, n);
      y = sc.page === "add" ? 260 : y0 - 20;
      const y1 = Math.max(y0 - 20, by - 300);
      if (sc.page === "add") { scroll(0.4, 2.0, y0 - 20); scroll(2.4, 3.2, y1); go(3.3, 4.0, btn(n, 0)); click(4.2); }
      else { scroll(0.2, 0.9, y1); go(0.9, 1.7, btn(n, 0)); click(2.1); go(sc.t1 / 1000 - sc.t0 / 1000 - 2.4, sc.t1 / 1000 - sc.t0 / 1000 - 1.6, btn(n, 1)); }
    }
    await p.evaluate((v) => scrollTo(0, v), y);
    for (let f = a; f < z; f++) {
      const t = (f - a) / cap.fps; let down = 0;
      for (const q of moves) {
        if (t < q.t0) continue;
        if (q.t1 > q.t0 && t > q.t1 + 0.05) continue;
        const u = ease((t - q.t0) / (q.t1 - q.t0 || 1));
        if (q.to !== undefined) { q.from ??= y; y = q.from + (q.to - q.from) * u; await p.evaluate((v) => scrollTo(0, v), y); }
        if (q.at) { q.from ??= m; q.end ??= await q.at(); m = [q.from[0] + (q.end[0] - q.from[0]) * u, q.from[1] + (q.end[1] - q.from[1]) * u]; await p.mouse.move(...m); }
        if (q.dialog) await p.evaluate((v) => { document.querySelector("dialog").scrollTop = v; }, q.dialog * u);
        if (q.click) { if (!q.done) { q.done = 1; await p.mouse.click(...m); if (q.after) await q.after(); await p.waitForTimeout(80); } if (t < q.t0 + 0.35) down = 1; }
      }
      for (let k = 0; k < 2; k++) await p.evaluate(() => __answer());
      await p.screenshot({ path: `${out}/pages/${i}_${String(f - a).padStart(4, "0")}.jpg`, type: "jpeg", quality: 92 });
      spots.push([Math.round(m[0] * 2), Math.round(m[1] * 2), down]);
    }
    pointer[i] = spots; await p.close(); console.log(sc.page, z - a, "frames");
  }));
  fs.writeFileSync(out + "/pages.json", JSON.stringify(pointer)); await b.close();
})();
