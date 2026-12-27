// The places in the bridge films (bridge.js): the Storybook pack's big book, whose pages the friends pop up from, the
// Prairie pack's grassland, and Rainbow Island by day. Each builder fills a group and returns what to do each frame.
import * as THREE from "three";
import { FONT } from "./pics.js";
import { clamp, smooth, ease, backOut, rng, voxGeometry, colorOf, drawLetters } from "./common.js";

export const matVox = new THREE.MeshLambertMaterial({ vertexColors: true });
export const matCloud = new THREE.MeshLambertMaterial({ vertexColors: true, emissive: "#dfeaf8", emissiveIntensity: 0.22 });
export function cloudGeo(r, seed, s, hi = "#ffffff", lo = "#dbe8f8") {
  const R = rng(seed), m = new Map(), balls = [];
  for (let i = 0; i < 5; i++) balls.push([(R() - 0.5) * r * 2.2, (R() - 0.3) * r * 0.5, (R() - 0.5) * r * 0.8, r * (0.55 + R() * 0.45)]);
  for (let x = -r * 3; x <= r * 3; x++) for (let y = -r; y <= r * 1.5; y++) for (let z = -r * 1.5; z <= r * 1.5; z++)
    if (balls.some(([bx, by, bz, br]) => (x - bx) ** 2 + ((y - by) * 1.3) ** 2 + (z - bz) ** 2 < br * br)) m.set(`${x},${y},${z}`, colorOf(y < -r * 0.2 ? lo : hi));
  return voxGeometry(m, s);
}
const solid = (geo, x = 0, y = 0, z = 0) => { const m = new THREE.Mesh(geo, matVox); m.position.set(x, y, z); m.castShadow = m.receiveShadow = true; return m; };

// a round piece of land in the air: height(x, z) in steps of 0.4, color(i, y, j, top, x, z) for each block
const CELL = 0.8;
function land(seed, RAD, height, color) {
  const R = rng(seed), m = new Map(), n = Math.ceil(RAD / CELL);
  for (let i = -n; i <= n; i++) for (let j = -n; j <= n; j++) {
    const x = i * CELL, z = j * CELL, r = Math.hypot(x, z * 1.08);
    if (r > RAD) continue;
    const top = Math.round(height(x, z, r) / 0.4), bottom = -Math.round(3 + 9 * Math.pow(1 - r / RAD, 1.4) + R() * 2);
    for (let y = bottom; y <= top; y++) m.set(`${i},${y},${j}`, colorOf(color(i, y, j, top, x, z)));
  }
  const g = voxGeometry(m, 0.4);
  g.scale(CELL / 0.4, 1, CELL / 0.4);
  g.translate(-CELL / 2, -0.4, -CELL / 2);
  return solid(g);
}
const earth = (i, y, j, top) => (y >= top - 2 ? ((i + j + y) & 1 ? "#9a744c" : "#8a6640") : ((i + y) & 1 ? "#a08fae" : "#8f7f9e"));
const mod = (a, n) => ((a % n) + n) % n;

// grass blades and flowers, swaying
const swayU = { uT: { value: 0 } };
function blades(list, geo) {                       // list: [x, y, z, height, colour]
  const mat = new THREE.MeshLambertMaterial();
  mat.onBeforeCompile = (sh) => {
    Object.assign(sh.uniforms, swayU);
    sh.vertexShader = sh.vertexShader.replace("#include <common>", "#include <common>\nuniform float uT;")
      .replace("#include <begin_vertex>", "#include <begin_vertex>\nfloat w = position.y * position.y;\ntransformed.x += w * 0.42 * (0.35 + sin(uT * 1.7 + instanceMatrix[3].x * 0.45 + instanceMatrix[3].z * 0.3));");
  };
  const mesh = new THREE.InstancedMesh(geo, mat, list.length), M = new THREE.Matrix4(), Q = new THREE.Quaternion();
  list.forEach(([x, y, z, h, c], i) => { M.compose(new THREE.Vector3(x, y, z), Q, new THREE.Vector3(1, h, 1)); mesh.setMatrixAt(i, M); mesh.setColorAt(i, colorOf(c)); });
  mesh.castShadow = false; mesh.receiveShadow = true;
  return mesh;
}
const bladeGeo = new THREE.BoxGeometry(0.11, 1, 0.11, 1, 3, 1).translate(0, 0.5, 0);
const headGeo = new THREE.BoxGeometry(0.3, 0.26, 0.3).translate(0, 1, 0);
const stems = (group, list) => {                   // flowers: a green stem and a head in its colour
  group.add(blades(list.map(([x, y, z, h]) => [x, y, z, h, "#4c9a3c"]), bladeGeo));
  const heads = new THREE.InstancedMesh(new THREE.BoxGeometry(0.34, 0.28, 0.34), new THREE.MeshLambertMaterial(), list.length), M = new THREE.Matrix4();
  list.forEach(([x, y, z, h, c], i) => { M.makeTranslation(x, y + h, z); heads.setMatrixAt(i, M); heads.setColorAt(i, colorOf(c)); });
  heads.castShadow = true;
  group.add(heads);
  return (t) => { list.forEach(([x, y, z, h], i) => { M.makeTranslation(x + 0.42 * (0.35 + Math.sin(t * 1.7 + x * 0.45 + z * 0.3)), y + h, z); heads.setMatrixAt(i, M); }); heads.instanceMatrix.needsUpdate = true; };
};
function tree(seed, trunk, r, a, b, s = 0.3) {     // a round one
  const R = rng(seed), m = new Map();
  for (let y = 0; y < trunk + 2; y++) for (let i = -1; i <= 1; i++) for (let k = -1; k <= 1; k++) if (Math.abs(i) + Math.abs(k) < 2) m.set(`${i},${y},${k}`, colorOf(y & 1 ? "#8a5a34" : "#7c4e2c"));
  const balls = [[0, trunk + r, 0, r], [r * 0.6, trunk + r * 0.7, 0, r * 0.7], [-r * 0.6, trunk + r * 0.8, r * 0.2, r * 0.7]];
  for (let i = -2 * r; i <= 2 * r; i++) for (let y = trunk - 1; y <= trunk + 2 * r + 1; y++) for (let k = -2 * r; k <= 2 * r; k++)
    if (balls.some(([bx, by, bz, br]) => (i - bx) ** 2 + (y - by) ** 2 + (k - bz) ** 2 < br * br + R() * 3)) m.set(`${i},${y},${k}`, colorOf((i + y + k) & 1 ? a : b));
  return voxGeometry(m, s);
}
function board(text, w, h, fill) {                 // a plank with the toy's letters on it
  const cv = document.createElement("canvas");
  cv.width = 768; cv.height = Math.round(768 * h / w);
  const g = cv.getContext("2d");
  g.fillStyle = "#341a3a"; g.fillRect(0, 0, cv.width, cv.height);
  g.fillStyle = "#a8683c"; g.fillRect(12, 12, cv.width - 24, cv.height - 24);
  g.fillStyle = "#bc7a48"; g.fillRect(12, 12, cv.width - 24, (cv.height - 24) * 0.45);
  const s = Math.floor(Math.min(cv.width * 0.88 / (text.length * 6), cv.height * 0.62 / 7));
  drawLetters(g, text, (cv.width - (text.length * 6 - 1) * s) / 2, (cv.height - 7 * s) / 2, s, fill);
  const tex = new THREE.CanvasTexture(cv);
  tex.colorSpace = THREE.SRGBColorSpace; tex.anisotropy = 4;
  const wood = new THREE.MeshLambertMaterial({ color: "#7a4a2a" }), face = new THREE.MeshLambertMaterial({ map: tex });
  const m = new THREE.Mesh(new THREE.BoxGeometry(w, h, 0.2), [wood, wood, wood, wood, face, wood]);
  m.castShadow = true;
  return m;
}

// ------------------------------------------------------------------ Rainbow Island by day
export function islandSet(group) {
  const hill = (x, z) => (z < -6.5 ? 1.6 * Math.exp(-(x * x / 30 + (z + 9.6) ** 2 / 8)) : 0);
  group.add(land(11, 17, (x, z, r) => (r > 14 ? Math.max(hill(x, z), 0.4 * Math.sin(x * 0.7) * Math.cos(z * 0.6)) : hill(x, z)),
    (i, y, j, top) => (y === top ? ["#7ed058", "#74c650", "#88d862", "#6cbc4a"][mod(i * 7 + j * 3, 4)] : earth(i, y, j, top))));
  [[-12.6, -8.2, 4, 7, 1], [15.2, -8.6, 4, 6, 2], [9.4, -10.4, 4, 7, 3], [-7.8, -11.4, 5, 7, 4], [15.2, -2.4, 3, 4, 5], [0.6, -13.2, 4, 7, 6]].forEach(([x, z, tr, r, s]) =>
    group.add(solid(tree(s, tr, r, ...(s % 3 === 1 ? ["#ff9ecb", "#f588bb"] : ["#46b45a", "#3aa450"])), x, Math.round(hill(x, z) / 0.4) * 0.4, z)));
  const sign = board("RAINBOW ISLAND", 6.8, 1.25, "#ffd84a");
  sign.position.set(8.8, 2.9, -5.2); sign.rotation.y = -0.18;
  const post = new Map();
  for (let y = 0; y < 8; y++) post.set(`0,${y},0`, colorOf("#7a4a2a"));
  group.add(sign, solid(voxGeometry(post, 0.3), 7.4, 0, -5.4), solid(voxGeometry(post, 0.3), 10.6, 0, -5.1));
  const R = rng(5), fl = [], gr = [], cols = ["#ff5a78", "#ffd23c", "#ffffff", "#b07cf0", "#ff9a3c", "#ff8cc8"];
  for (let i = 0; i < 900 && fl.length < 150; i++) {
    const a = R() * 6.283, r = 6 + R() * 10, x = Math.cos(a) * r, z = Math.sin(a) * r * 0.9;
    if ((z > -6 && z < 8.6 && Math.abs(x) < 12.4) || (x < -8 && z > -6 && z < 0)) continue;
    const y = Math.round(hill(x, z) / 0.4) * 0.4;
    fl.push([x, y, z, 0.45 + R() * 0.4, cols[Math.floor(R() * 6)]]);
    for (let k = 0; k < 3; k++) gr.push([x + R() - 0.5, y, z + R() - 0.5, 0.3 + R() * 0.35, k & 1 ? "#5cb844" : "#6cc84e"]);
  }
  const sway = stems(group, fl);
  group.add(blades(gr, bladeGeo));
  return (t) => sway(t);
}

// ------------------------------------------------------------------ the Storybook pack's home: a book on a cloud
// Pop-ups are cut-out paper: a picture two blocks thick with a white edge, which swings up from the page
class Paper {
  constructor() { this.px = new Map(); }
  dot(x, y, c) { this.px.set(`${x},${y}`, c); return this; }
  rect(x0, y0, x1, y1, c) { for (let x = x0; x <= x1; x++) for (let y = y0; y <= y1; y++) this.dot(x, y, c); return this; }
  roof(cx, y0, half, h, c, d) { for (let y = 0; y <= h; y++) { const w = Math.round(half * (1 - y / h)); for (let x = -w; x <= w; x++) this.dot(cx + x, y0 + y, x > w * 0.35 ? d : c); } return this; }
  ball(cx, cy, r, c, d) { for (let x = -r; x <= r; x++) for (let y = -r; y <= r; y++) if (x * x + y * y <= r * r + 1) this.dot(cx + x, cy + y, x + -y * 0.6 > r * 0.4 ? d : c); return this; }
  mesh(s) {
    const m = new Map();
    for (const [k, c] of this.px) {
      const [x, y] = k.split(",").map(Number);
      for (let dx = -1; dx <= 1; dx++) for (let dy = -1; dy <= 1; dy++) if (y + dy >= 0 && !this.px.has(`${x + dx},${y + dy}`)) for (const z of [0, 1]) m.set(`${x + dx},${y + dy},${z}`, colorOf("#fffaf0"));
      m.set(`${x},${y},1`, colorOf(c)); m.set(`${x},${y},0`, colorOf("#f4ead2"));
    }
    return solid(voxGeometry(m, s));
  }
}
export function bookSet(group, S) {
  const s = 0.3, PW = 56, K0 = -36, K1 = 32, ink = "#5b4a70";
  const letters = new Set();                       // ONCE UPON A TIME, printed on the pages (a block wide, two deep)
  const print = (text, i0, k0) => [...text].forEach((ch, n) => { const g = FONT[ch]; if (g) for (let y = 0; y < 7; y++) for (let x = 0; x < 5; x++) if ((g[y] >> (4 - x)) & 1) { letters.add(`${i0 + n * 6 + x},${k0 + y * 2}`); letters.add(`${i0 + n * 6 + x},${k0 + y * 2 + 1}`); } });
  print("ONCE UPON", -PW + 2, 13); print("A TIME", 10, 13);
  const half = (side) => {                         // side -1: the left pages and the front cover; 1: the right pages and the back
    const m = new Map(), lo = side < 0 ? -PW : 0, hi = side < 0 ? -1 : PW - 1;
    for (let i = lo; i <= hi; i++) for (let k = K0; k <= K1; k++) for (let y = -4; y <= -1; y++) {
      const top = y === -1, d = Math.min(Math.abs(i), Math.abs(i + 1));
      let c = top ? ((i + k) & 1 ? "#fdf6e4" : "#faf1da") : y & 1 ? "#efe3c6" : "#d8c8a2";
      if (top && d < 2) c = "#e6d8b8";
      if (top && letters.has(`${i},${k}`)) c = ink;
      if (top && (k === 30 || k === 31) && d > 4 && d < 52 && (i * 7 + 400) % 11 > 1 && k === 30) c = "#b8a88c";
      m.set(`${i},${y},${k}`, colorOf(c));
    }
    const cl = side < 0 ? -PW - 2 : 0, ch = side < 0 ? -1 : PW + 1;
    for (let i = cl; i <= ch; i++) for (let k = K0 - 2; k <= K1 + 2; k++) for (const y of [-6, -5]) {
      const e = Math.min(side < 0 ? i - cl : ch - i, k - K0 + 2, K1 + 2 - k), a = Math.abs(i + 0.5) - PW / 2, b = k + 2;
      const th = Math.atan2(a, -b) + Math.PI * 2, seg = Math.PI * 2 / 5, q = Math.abs(((th + seg / 2) % seg) - seg / 2) / (seg / 2);
      const star = Math.hypot(a, b) < 15 * 0.42 / (0.42 + 0.58 * Math.sin(q * Math.PI / 2));   // (five points)
      m.set(`${i},${y},${k}`, colorOf(y === -6 && (e === 3 || e === 4 || star) ? "#ffd04a" : (i + k) & 1 ? "#c4323e" : "#ba2c38"));
    }
    return solid(voxGeometry(m, s));
  };
  const front = new THREE.Group();
  front.add(half(-1));
  group.add(front, half(1));
  for (let i = 0; i < 7; i++) group.add(new THREE.Mesh(cloudGeo(4 + (i % 2), 40 + i, 0.75), matCloud)), group.children.at(-1).position.set(-15 + i * 5, -4.6 - (i % 3) * 0.7, (i % 2 ? 3 : -4));
  // the castle, trees and a cottage
  const castle = new Paper(), W = "#c6bfe6", D = "#a9a0d2", w = "#5a4a86";
  castle.rect(6, 0, 46, 16, W).rect(30, 0, 46, 16, D);
  for (let x = 6; x <= 46; x += 5) castle.rect(x, 17, x + 2, 19, x > 28 ? D : W);
  for (const [cx, h, r] of [[6, 26, 5], [46, 26, 5], [26, 32, 8]]) castle.rect(cx - r, 0, cx + r, h, "#d6d0f0").rect(cx + Math.round(r * 0.4), 0, cx + r, h, "#b6aede").roof(cx, h + 1, r + 2, r === 8 ? 16 : 13, "#f0707c", "#cc4a60").rect(cx - 1, h - 9, cx + 1, h - 5, "#ffdc6c");
  castle.rect(21, 0, 31, 9, w).ball(26, 9, 5, w, w).rect(22, 0, 30, 8, "#8a5a34").rect(26, 0, 26, 12, w);
  for (const cx of [6, 46]) castle.rect(cx, 40, cx, 46, w).rect(cx + 1, 43, cx + 5, 46, "#4a90e0");
  castle.rect(26, 49, 26, 56, w).rect(27, 52, 33, 56, "#ffd04a");
  const cottage = new Paper().rect(2, 0, 24, 13, "#f6dca6").rect(16, 0, 24, 13, "#e4c48a").rect(18, 20, 21, 27, "#b0584a").roof(13, 14, 15, 13, "#c87a3c", "#a8602c").rect(10, 0, 15, 8, "#7a4a2a").rect(4, 5, 7, 9, "#7cc8f0").rect(18, 5, 21, 9, "#7cc8f0");
  const wood = (c, d) => new Paper().rect(8, 0, 11, 12, "#8a5a34").ball(9, 18, 9, c, d).ball(9, 26, 6, c, d);
  const ups = [[castle, -6.2, -8.4, 0.24, 0], [cottage, 8.2, -8.9, 0.24, 0.25], [wood("#58b85c", "#3f9a4a"), -13.4, -8.0, 0.2, 0.1], [wood("#7ac850", "#5aa83c"), -16.2, -5.4, 0.18, 0.3], [wood("#46a864", "#348a50"), 14.4, -9.4, 0.2, 0.4], [wood("#58b85c", "#3f9a4a"), 6.2, -9.8, 0.17, 0.2]]
    .map(([p, x, z, sc, d]) => { const m = p.mesh(sc); m.position.set(x, 0, z); group.add(m); return { m, d }; });
  return (t) => {
    front.rotation.z = -Math.PI * (1 - smooth((t - S.OPEN.t0) / (S.OPEN.t1 - S.OPEN.t0)));
    ups.forEach(({ m, d }) => { const u = (t - S.OPEN.t1 + 0.15 - d) / 0.8; m.visible = u > 0; m.rotation.x = -Math.PI / 2 * (1 - backOut(u)); });
  };
}

// ------------------------------------------------------------------ the Prairie pack's home: tall grass, sandhills, a river
export function prairieSet(group, S) {
  const river = (x) => 9.4 + Math.sin(x * 0.35) * 1.3;
  const wet = (x, z) => Math.abs(z - river(x)) < 1.1;
  const height = (x, z) => (wet(x, z) ? -0.4 : z < -6 ? 2.6 * Math.exp(-((x + 7) ** 2 / 34 + (z + 12) ** 2 / 14)) + 2.0 * Math.exp(-((x - 9) ** 2 / 26 + (z + 11) ** 2 / 12)) + 1.0 * Math.exp(-((x - 1) ** 2 / 14 + (z + 10.5) ** 2 / 7)) : 0);
  const gy = (x, z) => Math.round(height(x, z) / 0.4) * 0.4;
  group.add(land(31, 17, height, (i, y, j, top, x, z) => (y !== top ? earth(i, y, j, top) : wet(x, z) ? ["#58b4ec", "#6cc2f2", "#4ea8e2"][mod(i * 5 + j, 3)]
    : Math.abs(z - river(x)) < 1.9 ? "#e8d29a" : ["#c2c252", "#b4bc4c", "#cfc65c", "#a8b848"][mod(i * 7 + j * 3, 4)])));
  const R = rng(8), gr = [], fl = [], tall = ["#c8a040", "#b88a38", "#d4b450", "#a8a444", "#c07848", "#8fae44"];
  for (let i = 0; i < 9000 && gr.length < 3400; i++) {
    const a = R() * 6.283, r = Math.sqrt(R()) * 16.4, x = Math.cos(a) * r, z = Math.sin(a) * r * 0.92;
    if (Math.abs(z - river(x)) < 1.8) continue;
    const stage = z > -5.6 && z < 7.4 && Math.abs(x) < 12.6, path = x > 9 && z > -5.4 && z < 2;
    if (path || (stage && R() < 0.8)) continue;
    gr.push([x, gy(x, z), z, stage ? 0.22 + R() * 0.2 : z > 6 ? 0.4 + R() * 0.4 : 0.8 + R() * 0.9, tall[Math.floor(R() * 6)]]);
    if (!stage && R() < 0.05) fl.push([x, gy(x, z), z, 0.7 + R() * 0.6, ["#ffd23c", "#e070c8", "#ff9a3c", "#b07cf0"][Math.floor(R() * 4)]]);
  }
  group.add(blades(gr, bladeGeo));
  const sway = stems(group, fl);
  [[-13.2, -5.4, 6, 8, 1], [-10.6, -9.6, 5, 7, 2], [13.4, -8.6, 6, 8, 3]].forEach(([x, z, tr, r, sd]) => group.add(solid(tree(sd, tr, r, "#a8c444", "#94b238"), x, gy(x, z), z)));   // cottonwoods
  const post = new Map();                          // a fence, for the Meadowlark to sing from
  for (let y = 0; y < 7; y++) for (const i of [0, 1]) for (const k of [0, 1]) post.set(`${i},${y},${k}`, colorOf((y + i) & 1 ? "#8c6a4a" : "#7c5c3e"));
  for (const x of [-15.4, -13.1, -10.8]) group.add(solid(voxGeometry(post, 0.25, -0.25, 0, -0.25), x, 0, -0.8));
  for (const y of [0.65, 1.25]) { const w = new THREE.Mesh(new THREE.BoxGeometry(4.7, 0.07, 0.07), new THREE.MeshLambertMaterial({ color: "#8c8890" })); w.position.set(-13.1, y, -0.8); group.add(w); }
  // rain clouds that roll in from the left and off to the right, and the rain
  const dark = [];
  for (let i = 0; i < 9; i++) { const m = new THREE.Mesh(cloudGeo(4 + (i % 3), 70 + i, 0.72, "#8e9ab8", "#6c7898"), matVox); m.castShadow = false; group.add(m); dark.push({ m, x: -13 + (i % 5) * 6.6 + (i > 4 ? 3 : 0), y: 12.6 + (i % 3) * 0.8, z: i > 4 ? -9 : -3 }); }
  const N = 620, drops = new THREE.InstancedMesh(new THREE.BoxGeometry(0.05, 0.8, 0.05), new THREE.MeshBasicMaterial({ color: "#bfe0ff", transparent: true, opacity: 0.75 }), N), base = [], M = new THREE.Matrix4();
  const Rr = rng(15);
  for (let i = 0; i < N; i++) base.push([(Rr() - 0.5) * 31, Rr() * 13, (Rr() - 0.5) * 24 - 1, 15 + Rr() * 5]);
  group.add(drops);
  return (t) => {
    sway(t);
    const come = ease(S.RAIN.t0 - 0.3, S.RAIN.t0 + 1.5, t), go = ease(S.RAIN.t1 - 0.5, S.RAIN.t1 + 2.2, t);
    dark.forEach(({ m, x, y, z }, i) => { m.visible = come > 0 && go < 1; m.position.set(x - (1 - come) * (46 + i) + go * (60 + i * 2) + Math.sin(t * 0.5 + i) * 0.4, y + go * 3, z); });
    const wet01 = ease(S.RAIN.t0 + 0.9, S.RAIN.t0 + 1.9, t) * (1 - ease(S.RAIN.t1 - 0.5, S.RAIN.t1 + 0.5, t));
    drops.visible = wet01 > 0.01; drops.count = Math.round(N * wet01);
    base.forEach(([x, y, z, v], i) => { M.makeTranslation(x, mod(y - t * v, 13) + gy(x, z) * 0.2, z); drops.setMatrixAt(i, M); });
    drops.instanceMatrix.needsUpdate = true;
  };
}
export const setTime = (t) => { swayU.uT.value = t; };
