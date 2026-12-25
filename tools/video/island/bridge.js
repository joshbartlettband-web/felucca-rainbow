// The two bridge films' picture (bridge.html?ep=storybook or ?ep=prairie): a pack's home, Rainbow Island, and the rainbow
// the pack's friends sing between them. The story, the moves and the camera are the episode's (storybook.mjs, prairie.mjs);
// the places are homes.js's. renderAt(t) draws the frame at time t from those alone.
import * as THREE from "three";
import { PICS } from "./pics.js";
import { clamp, lerp, smooth, ease, backOut, bump, rng, RAINBOW, NOTE_COL, voxGeometry, colorOf, plump, voxLetter, noteMesh,
  bubbleSystem, bandSystem, drawLetters } from "./common.js";
import { HOME_X, ISLE_X, BRIDGE, bridgeY } from "./bridge.mjs";
import { matVox, matCloud, cloudGeo, islandSet, bookSet, prairieSet, setTime } from "./homes.js";

const Q = new URLSearchParams(location.search);
const S = await import(`./${Q.get("ep") === "prairie" ? "prairie" : "storybook"}.mjs`);
const W = +(Q.get("w") || 1920), H = +(Q.get("h") || 1080);
const renderer = new THREE.WebGLRenderer({ antialias: true, preserveDrawingBuffer: true });
renderer.setPixelRatio(1);
renderer.setSize(W, H);
renderer.shadowMap.enabled = true;
renderer.shadowMap.type = THREE.PCFSoftShadowMap;
renderer.outputColorSpace = THREE.SRGBColorSpace;
renderer.autoClear = false;
document.body.appendChild(renderer.domElement);
const scene = new THREE.Scene();
scene.fog = new THREE.Fog("#cfe8fa", 90, 330);
const camera = new THREE.PerspectiveCamera(40, W / H, 0.1, 700);
const V3 = (a) => new THREE.Vector3(...a);
const along = (K, t) => { let i = 0; while (i < K.length - 2 && t >= K[i + 1][0]) i++; return lerp(K[i][1], K[i + 1][1], smooth((t - K[i][0]) / (K[i + 1][0] - K[i][0]))); };

// ------------------------------------------------------------------ the friends, with faces that blink and sing
const VS = 0.062, OUTLINE = "#341a3a";
const friends = {};
for (const [key, c] of Object.entries(S.CAST)) {
  const p = PICS[key], w = p.w || 48, h = p.h || 48;
  const at = (x, y) => (x < 0 || y < 0 || x >= w || y >= h ? null : (p.px.charCodeAt(y * w + x) - 48 ? p.pal[p.px.charCodeAt(y * w + x) - 49] : null));
  const sets = plump(w, h, at), root = new THREE.Group(), body = new THREE.Group();
  root.add(body);
  let y0 = h, y1 = 0;
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) if (at(x, y)) { y0 = Math.min(y0, y); y1 = Math.max(y1, y); }
  const foot = -(h - 1 - y1) * VS;                 // (its feet on the ground)
  const mesh = new THREE.Mesh(voxGeometry(sets[0], VS, -(w / 2) * VS, foot, 0), matVox);
  mesh.castShadow = mesh.receiveShadow = true;
  body.add(mesh);
  const patch = (fill) => {
    const m = new Map();
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
      const col = fill(x, y);
      if (!col) continue;
      const half = sets.half(x, y) || 1;
      m.set(`${x},${h - 1 - y},${half}`, colorOf(col));
      m.set(`${x},${h - 1 - y},${-half - 1}`, colorOf(col));
    }
    const pm = new THREE.Mesh(voxGeometry(m, VS, -(w / 2) * VS, foot, 0), matVox);
    pm.visible = false;
    body.add(pm);
    return pm;
  };
  const lids = patch((x, y) => {
    for (const [ex, ey, rx, ry, lid] of p.eyes || []) {
      const ax = 2 * rx + 1, ay = 2 * ry + 1, dx = 2 * (x - ex), dy = 2 * (y - ey);
      if (dx * dx * ay * ay + dy * dy * ax * ax <= ax * ax * ay * ay) return y === ey + 1 && dx > 2 - ax && dx < ax - 2 ? OUTLINE : p.pal[lid - 1];
    }
    return null;
  });
  const mouths = [3, 4].map((o) => patch((x, y) => {
    if (!p.mouth) return null;
    const [mx, my, mw] = p.mouth, ax = 2 * mw - 1, ay = o + 1, dx = 2 * (x - mx), dy = 2 * y - (2 * my + o);
    if (dx * dx * ay * ay + dy * dy * ax * ax > ax * ax * ay * ay) return null;
    return o >= 3 && (y - my) * 3 >= o * 2 ? "#ec5482" : "#3c1224";
  }));
  scene.add(root);
  const size = c.size || 1;
  friends[key] = { root, body, c, size, lids, mouths, height: (y1 + 1 - y0) * VS * size, blinkPer: 3.1 + ((key.length * 37) % 19) / 10, blinkPh: (key.charCodeAt(0) % 7) / 3,
    ph: (key.charCodeAt(5 % key.length) * 0.37 + key.length) % 6 };
}

// ------------------------------------------------------------------ the two places, and the clouds under and over them
const homeSet = new THREE.Group(), isleSet = new THREE.Group();
homeSet.position.x = HOME_X; isleSet.position.x = ISLE_X;
scene.add(homeSet, isleSet);
const ticks = [S.SET === "book" ? bookSet(homeSet, S) : prairieSet(homeSet, S), islandSet(isleSet)];
const clouds = [];
{
  const geos = [0, 1, 2, 3].map((i) => cloudGeo(4 + (i % 3), 20 + i, 1.0)), R = rng(9);
  const put = (x, y, z, k, g) => { const m = new THREE.Mesh(geos[g % 4], matCloud); m.scale.setScalar(k); scene.add(m); clouds.push({ m, x, y, z, v: 0.25 + R() * 0.35 }); };
  for (let i = 0; i < 16; i++) put(-105 + i * 14 + R() * 5, -15 - R() * 5, -30 + R() * 42, 1.3 + R() * 0.7, i);      // (a sea of them below)
  for (let i = 0; i < 12; i++) put(-120 + i * 21 + R() * 8, 13 + R() * 17, -55 - R() * 40, 0.9 + R() * 0.6, i + 1);
}

// ------------------------------------------------------------------ the bridge: a stripe for each note, in the note's colour, laid from the pack's side
const stripes = [0, 2, 4, 5, 7, 9, 11].map((pc, b) => {
  const s = 0.4, m = new Map(), n = Math.round(BRIDGE.half / s), th = 2;
  for (let i = -n; i < n; i++) {
    const top = Math.round(BRIDGE.h * (1 - ((i + 0.5) * s / BRIDGE.half) ** 2) / s) - b * th;
    for (let y = top - th; y < top; y++) for (let k = -4; k < 4; k++) m.set(`${i},${y},${k}`, colorOf(NOTE_COL[pc]));
  }
  const u = { uX: { value: -99 }, uE: { value: 0 } };
  const mat = new THREE.MeshLambertMaterial({ vertexColors: true });
  mat.onBeforeCompile = (sh) => {
    Object.assign(sh.uniforms, u);
    sh.vertexShader = sh.vertexShader.replace("#include <common>", "#include <common>\nvarying float vX;").replace("#include <begin_vertex>", "#include <begin_vertex>\nvX = position.x;");
    sh.fragmentShader = sh.fragmentShader.replace("#include <common>", "#include <common>\nvarying float vX;\nuniform float uX, uE;")
      .replace("void main() {", "void main() {\n if (vX > uX) discard;")
      .replace("#include <emissivemap_fragment>", "#include <emissivemap_fragment>\ntotalEmissiveRadiance += vColor.rgb * (0.3 + uE) + vec3(0.9) * smoothstep(3.5, 0.0, uX - vX) * step(vX, uX) * step(uX, 32.5);");
  };
  const mesh = new THREE.Mesh(voxGeometry(m, s, 0, 0, BRIDGE.z), mat);
  mesh.castShadow = mesh.receiveShadow = true;
  scene.add(mesh);
  return { mesh, u };
});

// ------------------------------------------------------------------ sky, sun, a moon by day for the Cow, and light
const skyU = { uG: { value: 0 }, uW: { value: 0 } };
const sky = new THREE.Mesh(new THREE.SphereGeometry(500, 32, 24), new THREE.ShaderMaterial({
  uniforms: skyU, side: THREE.BackSide, depthWrite: false, fog: false,
  vertexShader: "varying vec3 vP; void main(){ vP = normalize(position); gl_Position = projectionMatrix * modelViewMatrix * vec4(position,1.0); }",
  fragmentShader: `varying vec3 vP; uniform float uG, uW;
    void main(){
      float h = clamp(vP.y * 1.9 + 0.12, 0.0, 1.0);
      vec3 lo = mix(vec3(0.80,0.92,1.0), vec3(1.0,0.80,0.50), uW), hi = mix(vec3(0.28,0.62,0.95), vec3(0.42,0.60,0.90), uW);
      vec3 c = mix(lo, hi, pow(h, 0.65));
      c = mix(c, vec3(0.76,0.88,0.98), smoothstep(-0.02, -0.4, vP.y) * 0.7);
      c = mix(c, mix(vec3(0.66,0.72,0.82), vec3(0.42,0.48,0.62), h), uG);
      gl_FragColor = vec4(pow(c, vec3(2.2)), 1.0);
      #include <colorspace_fragment>
    }`,
}));
scene.add(sky);
const sunBall = new THREE.Group();
{
  const m = new Map(), r = 8;
  for (let x = -r; x <= r; x++) for (let y = -r; y <= r; y++) { const d = Math.hypot(x, y); if (d < r + 0.3) m.set(`${x},${y},0`, colorOf(d > r - 1.2 ? "#ffb52e" : x - y > 5 ? "#ffcf3e" : "#ffe15a")); }
  const disc = new THREE.Mesh(voxGeometry(m, 2), new THREE.MeshBasicMaterial({ vertexColors: true, transparent: true, fog: false }));
  const rm = new Map();
  for (let k = 0; k < 12; k++) { const a = k / 12 * Math.PI * 2; for (let d = r + 3; d <= r + (k & 1 ? 5 : 7); d++) for (const e of [0, 1]) rm.set(`${Math.round(Math.cos(a) * d) + (Math.abs(Math.sin(a)) > 0.7 ? e : 0)},${Math.round(Math.sin(a) * d) + (Math.abs(Math.sin(a)) > 0.7 ? 0 : e)},0`, colorOf("#ffc83a")); }
  const rays = new THREE.Mesh(voxGeometry(rm, 2), disc.material);
  sunBall.add(disc, rays); sunBall.userData = { rays, mat: disc.material };
  scene.add(sunBall);
}
let moon = null;
if (S.MOON) {
  const m = new Map(), r = 7;
  for (let x = -r; x <= r; x++) for (let y = -r; y <= r; y++) if (Math.hypot(x, y) < r + 0.3 && Math.hypot(x - 4, y - 2) > r - 1) for (const z of [0, 1]) m.set(`${x},${y},${z}`, colorOf((x + y) & 1 ? "#fff3b8" : "#ffeca0"));
  moon = new THREE.Mesh(voxGeometry(m, 0.2), new THREE.MeshLambertMaterial({ vertexColors: true, emissive: "#fff0b0", emissiveIntensity: 0.35 }));
  scene.add(moon);
}
const hemi = new THREE.HemisphereLight("#e6f3ff", "#a8b890", 1.75);
const sun = new THREE.DirectionalLight("#fff4de", 2.1);
sun.castShadow = true;
sun.shadow.mapSize.set(4096, 4096);
sun.shadow.bias = -0.0006; sun.shadow.normalBias = 0.03;
Object.assign(sun.shadow.camera, { near: 1, far: 260 });
scene.add(hemi, sun, sun.target);

// ------------------------------------------------------------------ titles, notes, Zs, confetti, bubbles, the band, credits
const matSign = new THREE.MeshLambertMaterial({ vertexColors: true });
matSign.onBeforeCompile = (sh) => { sh.fragmentShader = sh.fragmentShader.replace("#include <emissivemap_fragment>", "#include <emissivemap_fragment>\ntotalEmissiveRadiance += vColor.rgb * 0.3;"); };
const lettersOf = (text, s) => [...text].map((ch, i) => {
  if (ch === " ") return null;
  const m = voxLetter(ch, RAINBOW[[...text].slice(0, i).filter((c) => c !== " ").length % 7], s, matSign);
  scene.add(m);
  return m;
});
const title = lettersOf(S.TITLE.text, 0.32), ending = lettersOf(S.ENDING.text, 0.36);
const sleepers = Object.keys(S.SLEEP), zs = sleepers.map(() => [0, 1].map(() => { const m = voxLetter("Z", "#8fb8ff", 0.06, matSign); scene.add(m); return m; }));
const lineEnd = (l) => l.t + Math.max(...l.notes.map(([d, , len]) => d + len));
const NOTES = [];
for (const l of S.LINES) for (const [d, n, len] of l.notes) NOTES.push({ t: l.t + d, len, who: l.who, m: S.midi(n), tag: l.tag, bubble: l.bubble });
NOTES.sort((a, b) => a.t - b.t);
const QUIET = new Set(["title", "enter", "rain", "whoops"]);      // (sounds, not singing: no notes float up, no open mouth)
const notePool = [];
for (let i = 0; i < 48; i++) {
  const m = new THREE.Mesh(noteMesh(0), new THREE.MeshLambertMaterial({ vertexColors: true, transparent: true, emissive: "#ffffff", emissiveIntensity: 0.12 }));
  m.visible = false; scene.add(m); notePool.push(m);
}
const CONF_N = 400;
const confetti = new THREE.InstancedMesh(new THREE.BoxGeometry(0.17, 0.17, 0.03), new THREE.MeshLambertMaterial({ emissive: "#ffffff", emissiveIntensity: 0.1 }), CONF_N);
for (let i = 0; i < CONF_N; i++) confetti.setColorAt(i, colorOf(RAINBOW[i % 7]));
confetti.frustumCulled = false;
scene.add(confetti);
const bubbles = bubbleSystem(scene, { midi: S.midi, lineEnd });
const hud = new THREE.Scene(), hudCam = new THREE.OrthographicCamera(0, W, H, 0, -1, 1);
const fadeMat = new THREE.MeshBasicMaterial({ color: "#000000", transparent: true, opacity: 0 });
const fader = new THREE.Mesh(new THREE.PlaneGeometry(W, H), fadeMat);
fader.position.set(W / 2, H / 2, 0.6);
const band = bandSystem(hud, W, H);
const credits = (() => {                           // the credit reel: plum, the toy's letters, a rainbow stripe, and the pack's friends
  const cv = document.createElement("canvas");
  cv.width = W; cv.height = H;
  const g = cv.getContext("2d");
  g.fillStyle = "#241830"; g.fillRect(0, 0, W, H);
  const unit = H / 100;
  let y = H * 0.1;
  for (const [size, text] of S.CREDIT_LINES) {
    const s = Math.max(2, Math.round(size * unit * 0.62)), tw = (text.length * 6 - 1) * s;
    if (text) drawLetters(g, text, (W - tw) / 2, y, s, size > 1 ? "#ffd84a" : "#ffffff");
    y += 7 * s + size * unit * 1.6 + unit * 1.1;
  }
  RAINBOW.slice(0, 6).forEach((c, i) => { g.fillStyle = c; g.fillRect(W * 0.3 + i * W * 0.4 / 6, y, W * 0.4 / 6 + 1, unit * 0.9); });
  const ps = Math.max(2, Math.floor(H / 260)), row = S.VISITORS.length, top = Math.min(H - 54 * ps, y + unit * 5);
  S.VISITORS.forEach((k, i) => {
    const p = PICS[k], ox = W / 2 + (i - (row - 1) / 2) * 56 * ps - 24 * ps;
    for (let yy = 0; yy < 48; yy++) for (let xx = 0; xx < 48; xx++) { const c = p.px.charCodeAt(yy * 48 + xx) - 48; if (c) { g.fillStyle = p.pal[c - 1]; g.fillRect(ox + xx * ps, top + yy * ps, ps, ps); } }
  });
  const tex = new THREE.CanvasTexture(cv);
  tex.colorSpace = THREE.SRGBColorSpace;
  const mat = new THREE.MeshBasicMaterial({ map: tex, transparent: true, opacity: 0 }), m = new THREE.Mesh(new THREE.PlaneGeometry(W, H), mat);
  m.position.set(W / 2, H / 2, 0.5);
  hud.add(m);
  return mat;
})();
hud.add(fader);

// ------------------------------------------------------------------ where each one is: the episode's MOVES (bridge.mjs has the list)
const starts = new Map(), ends = new Map();
const memo = (map, key, f) => { if (!map.has(key)) map.set(key, f()); return map.get(key); };
const startOf = (who, i) => memo(starts, S.MOVES[who][i], () => { const m = S.MOVES[who][i]; return V3(m.from ?? (i ? endOf(who, i - 1).toArray() : S.CAST[who].pos)); });
const endOf = (who, i) => memo(ends, S.MOVES[who][i], () => { const m = S.MOVES[who][i]; return m.how === "ride" ? place(m.on, m.t1).pos.clone().add(V3(m.off)) : m.to ? V3(m.to) : startOf(who, i).clone(); });
function place(who, t) {
  const M = S.MOVES[who] || [], o = { vis: true, pos: V3(S.CAST[who].pos), rx: 0, ry: 0, rz: 0, sx: 1, sy: 1 };
  let i = -1;
  while (i + 1 < M.length && t >= M[i + 1].t0) i++;
  if (i < 0) { o.vis = !S.CAST[who].hidden; if (M.length) o.pos.copy(startOf(who, 0)); return o; }
  const m = M[i], a = startOf(who, i), b = endOf(who, i), u = (t - m.t0) / (m.t1 - m.t0), dx = Math.sign(b.x - a.x);
  if (u >= 1) {                                    // there: a little squash as it lands
    o.pos.copy(b);
    const k = ["hop", "fly", "leap", "zip"].includes(m.how) ? bump(t - m.t1, 0.3) : 0;
    o.sy *= 1 - 0.16 * k; o.sx *= 1 + 0.12 * k;
    return o;
  }
  if (m.how === "walk") {
    o.pos.lerpVectors(a, b, smooth(u));
    const n = Math.max(2, Math.round(a.distanceTo(b) / 1.4)), k = Math.sin(u * Math.PI * n);
    o.pos.y += Math.abs(k) * 0.28; o.rz = k * 0.07;
  } else if (m.how === "hop") {
    o.pos.lerpVectors(a, b, u); o.pos.y += Math.abs(Math.sin(u * Math.PI * m.n)) * m.h;
  } else if (m.how === "fly") {
    o.pos.lerpVectors(a, b, smooth(u)); o.pos.y += Math.sin(u * Math.PI) * m.h + Math.sin(t * 9) * 0.12 * Math.sin(u * Math.PI);
    o.rz = -dx * 0.14 * Math.sin(u * Math.PI) + Math.sin(t * 9) * 0.05;
  } else if (m.how === "zip") {
    o.pos.lerpVectors(a, b, 1 - (1 - u) ** 2); o.pos.y += Math.abs(Math.sin(u * Math.PI * 4)) * 0.18; o.rz = -dx * 0.3 * (1 - u); o.sx = 1 + 0.12 * (1 - u);
  } else if (m.how === "pop") {
    o.pos.copy(b); o.rx = -Math.PI / 2 * (1 - backOut(u));
  } else if (m.how === "rise") {
    o.pos.copy(b); o.pos.y += lerp(-friends[who].height - 0.2, 0, backOut(u)); o.rz = Math.sin(u * 16) * 0.08 * (1 - u);
  } else if (m.how === "bridge") {
    const x = lerp(a.x, b.x, u), slope = -2 * BRIDGE.h * x / BRIDGE.half ** 2, k = Math.sin((t - m.t0) / (m.q ? m.q : 0.16) * Math.PI);
    o.pos.set(x, bridgeY(x) + Math.abs(k) * (m.dash ? 0.16 : 0.34), lerp(a.z, b.z, smooth(u * 4)));
    o.rz = slope * 0.3 + (m.dash ? -dx * 0.24 : k * 0.06);
    if (m.wobble) o.rz += Math.sin(t * 11) * 0.42 * clamp((t - m.t1 + m.wobble) / m.wobble, 0, 1);
  } else if (m.how === "fall") {
    o.pos.set(lerp(a.x, b.x, u), lerp(bridgeY(a.x), b.y, u * u), lerp(a.z, b.z, smooth(u * 1.6)));
    o.rz = -u * Math.PI * 2;
  } else if (m.how === "ride") {
    const c = place(m.on, t);
    o.pos.copy(c.pos).add(V3(m.off)); o.rz = c.rz;
  } else {
    o.pos.copy(a);
    if (m.how === "leap") { o.pos.y += 4 * m.h * u * (1 - u); o.ry = (m.turn || 0) * Math.PI * 2 * smooth(u); o.sy = 1 + 0.08 * Math.sin(u * Math.PI); }
    if (m.how === "spin") { o.ry = Math.PI * 2 * smooth(u); o.pos.y += Math.sin(u * Math.PI) * 0.5; }
    if (m.how === "bow") o.rx = Math.sin(u * Math.PI) * 0.62;
  }
  return o;
}
const sounding = (who, t) => NOTES.some((e) => e.who === who && !QUIET.has(e.tag) && t >= e.t && t < e.t + e.len);
function kick(who, t, len = 0.26) { let k = 0; for (const e of NOTES) { if (e.t > t) break; if (e.who === who && !QUIET.has(e.tag)) k = Math.max(k, bump(t - e.t, len)); } return k; }
const asleep = (who, t) => { const s = S.SLEEP[who], a = S.AWAKE[who]; return !!s && t >= s[0] && t < s[1] && !(a && t >= a[0] && t < a[1]); };
function pose(who, t, cam) {
  const f = friends[who], o = place(who, t);
  if (!o.vis) return o;
  o.asleep = asleep(who, t);
  for (const h of S.HOP_BEATS) if (t >= h.t0 && t < h.t1 && h.who.includes(who)) {
    const b = (t - h.t0) / h.q, fb = b - Math.floor(b);
    o.pos.y += Math.pow(Math.sin(fb * Math.PI), 1.5) * 0.3; o.rz += Math.sin(b * Math.PI / 2 + f.ph) * 0.1;
  }
  o.sy *= 1 + Math.sin(t * (o.asleep ? 1.6 : 2.2) + f.ph) * (o.asleep ? 0.035 : 0.018);
  const k = kick(who, t);
  o.pos.y += k * 0.25; o.sy *= 1 + k * 0.06;
  if (who === "BEE") o.pos.y += Math.sin(t * 3) * 0.18;
  o.ry += clamp(Math.atan2(cam.p.x - o.pos.x, cam.p.z - o.pos.z), -0.9, 0.9) * 0.55;   // (toward the camera, so nobody looks thin)
  return o;
}

// ------------------------------------------------------------------ the camera
function camAt(t) {
  const K = S.CAM;
  let i = 0;
  while (i < K.length - 2 && t >= K[i + 1][0]) i++;
  const u = smooth((t - K[i][0]) / Math.max(1e-6, K[i + 1][0] - K[i][0])), a = K[i], b = K[i + 1];
  const cam = { p: V3(a[1]).lerp(V3(b[1]), u), l: V3(a[2]).lerp(V3(b[2]), u) };
  for (const f of S.FOLLOW) {
    const w = ease(f.t0 - f.ease / 2, f.t0 + f.ease / 2, t) * (1 - ease(f.t1 - f.ease / 2, f.t1 + f.ease / 2, t));
    if (w <= 0) continue;
    const m = new THREE.Vector3();
    for (const who of f.who) for (let j = -4; j <= 4; j++) m.add(place(who, t + j * 0.14).pos);
    m.multiplyScalar(1 / (9 * f.who.length));
    cam.p.lerp(m.clone().add(V3(f.off)), w); cam.l.lerp(m.clone().add(V3(f.look)).add(new THREE.Vector3(0, 1.4, 0)), w);
  }
  return cam;
}

// ------------------------------------------------------------------ one frame
const tmpM = new THREE.Matrix4(), tmpQ = new THREE.Quaternion(), tmpE = new THREE.Euler(), tmpV = new THREE.Vector3(), tmpS = new THREE.Vector3();
const cDay = new THREE.Color("#cfe8fa"), cWarm = new THREE.Color("#ffe2b0"), cGrey = new THREE.Color("#98a6bc"), lDay = new THREE.Color("#fff4de"), lWarm = new THREE.Color("#ffd49a");
window.renderAt = (t) => {
  const cam = camAt(t);
  camera.position.copy(cam.p); camera.lookAt(cam.l); camera.updateMatrixWorld();
  setTime(t);
  ticks.forEach((f) => f(t));
  // the light: golden or grey, as the story has it
  const gloom = S.RAIN ? ease(S.RAIN.t0, S.RAIN.t0 + 1.6, t) * (1 - ease(S.RAIN.t1 - 0.4, S.RAIN.t1 + 1.4, t)) : 0, warm = along(S.WARM, t);
  skyU.uG.value = gloom; skyU.uW.value = warm * 0.9;
  sky.position.copy(camera.position);
  scene.fog.color.copy(cDay).lerp(cWarm, warm * 0.7).lerp(cGrey, gloom);
  hemi.intensity = 2.1 - gloom * 0.75; sun.intensity = 2.1 - gloom * 1.7; sun.color.copy(lDay).lerp(lWarm, warm);
  const far = clamp(camera.position.distanceTo(cam.l) * 0.95, 24, 74), sc = sun.shadow.camera;
  sun.target.position.set(cam.l.x, 0, 0); sun.position.set(cam.l.x + 26, 70, 48);
  if (sc.right !== far) { sc.left = -far; sc.right = far; sc.top = far; sc.bottom = -far; sc.updateProjectionMatrix(); }
  {
    const az = 0.27, el = 0.115 - warm * 0.045;    // the sun, low when the light is golden
    sunBall.position.copy(camera.position).add(tmpV.set(Math.sin(az) * 420, Math.sin(el) * 420, -Math.cos(az) * 420));
    sunBall.lookAt(camera.position);
    sunBall.userData.rays.rotation.z = t * 0.12; sunBall.userData.mat.opacity = 1 - gloom; sunBall.visible = gloom < 0.98;
  }
  for (const c of clouds) c.m.position.set(c.x + t * c.v, c.y, c.z);
  if (moon) { moon.position.set(...S.MOON); moon.rotation.set(0, Math.sin(t * 0.8) * 0.2, 0); }
  // the bridge: a stripe a note
  stripes.forEach(({ mesh, u }, i) => {
    const age = t - S.buildAt(i);
    mesh.visible = age > 0;
    u.uX.value = age > S.BUILD.step * 0.95 ? 99 : lerp(-32, 32.4, clamp(age / (S.BUILD.step * 0.95), 0, 1));
    u.uE.value = 0.35 * bump(age, 1.4) + 0.45 * bump(t - S.DONE - i * 0.08, 0.9) + 0.06 * Math.sin(t * 2.2 - i * 0.7);
  });
  // titles
  const letters = (list, cx, y0, t0, step, wide, curve, away) => list.forEach((m, i) => {
    if (!m) return;
    const n = list.length, age = t - t0 - i * step, out = away ? smooth((t - away - i * 0.03) / 1.1) : 0, mid = (n - 1) / 2;
    m.visible = age > 0 && out < 1;
    if (!m.visible) return;
    m.position.set(cx + (i - mid) * wide, y0 - ((i - mid) / mid) ** 2 * curve + Math.sin(t * 1.8 + i) * 0.14 + out * 14, 0);
    m.rotation.set(0, Math.sin(t * 1.2 + i * 0.6) * 0.16, 0);
    m.scale.setScalar(backOut(age / 0.45));
  });
  letters(title, HOME_X + (S.TITLE.x || 0), 10.0, S.TITLE.t0, S.TITLE.step, 2.0, 1.3, S.TITLE.out);
  letters(ending, ISLE_X, 9.9, S.ENDING.t0, 0.1, ending.length > 9 ? 2.1 : 2.5, 1.0, 0);
  // everyone
  for (const who of Object.keys(friends)) {
    const f = friends[who], o = pose(who, t, cam);
    f.root.visible = o.vis;
    if (!o.vis) continue;
    f.root.position.copy(o.pos);
    f.root.rotation.set(0, o.ry, 0);
    f.body.rotation.set(o.rx, 0, o.rz);
    f.body.scale.set(o.sx * f.size, o.sy * f.size, f.size * (o.sx + o.sy) / 2);
    f.lids.visible = o.asleep || ((t + f.blinkPh) % f.blinkPer) < 0.14;
    const sing = sounding(who, t), wide = sing && kick(who, t, 0.15) > 0;
    f.mouths[0].visible = sing && !wide; f.mouths[1].visible = sing && wide;
  }
  zs.forEach((pair, i) => pair.forEach((m, j) => {
    const f = friends[sleepers[i]], a = (t * 0.5 + j * 0.5) % 1;
    m.visible = asleep(sleepers[i], t) && f.root.visible;
    if (!m.visible) return;
    m.position.set(f.root.position.x + 0.7 + a * 0.8 + Math.sin(a * 5) * 0.15, f.root.position.y + f.height + 0.1 + a * 1.3, f.root.position.z + 0.3);
    m.scale.setScalar(Math.sin(a * Math.PI) * (1 + a) + 0.001); m.rotation.set(0, 0, 0.2);
  }));
  // notes floating up from whoever sings
  let pi = 0;
  for (const e of NOTES) {
    if (e.t > t) break;
    const age = t - e.t;
    if (age > 2 || pi >= notePool.length || QUIET.has(e.tag) || (["all", "song2"].includes(e.tag) && !e.bubble)) continue;
    const f = friends[e.who];
    if (!f.root.visible) continue;
    const m = notePool[pi++], p = f.root.position, k = clamp(camera.position.distanceTo(p) / 16, 1, 2.6), side = (rng(Math.round(e.t * 1000) + e.who.length)() - 0.5) * 1.6;
    m.geometry = noteMesh(e.m % 12); m.visible = true;
    m.position.set(p.x + (side + Math.sin(age * 3 + side) * 0.3) * k, p.y + f.height * 0.9 + age * 1.5 * k, p.z + 0.4);
    m.rotation.set(0, Math.sin(age * 2) * 0.6, Math.sin(age * 4) * 0.2);
    m.scale.setScalar(backOut(age / 0.25) * 1.1 * k);
    m.material.opacity = 1 - smooth((age - 1.3) / 0.7);
  }
  for (; pi < notePool.length; pi++) notePool[pi].visible = false;
  let ci = 0;
  for (const bst of S.CONFETTI) {
    const age = t - bst.t;
    if (age < 0 || age > 4) continue;
    const R = rng(bst.seed), k = bst.k || 1;
    for (let i = 0; i < bst.n && ci < CONF_N; i++, ci++) {
      const a = R() * Math.PI * 2, up = (7 + R() * 7) * k, out = (2 + R() * 6) * k, spin = R() * 10, drag = (1 - Math.exp(-age * 1.2)) / 1.2;
      tmpV.set(bst.at[0] + Math.cos(a) * out * drag, bst.at[1] + up * drag - (1.1 * age * age + Math.max(0, age - 1) * 0.6) * k, bst.at[2] + Math.sin(a) * out * drag);
      tmpE.set(spin * age, spin * age * 0.7, age * 3 + i); tmpQ.setFromEuler(tmpE);
      tmpS.setScalar(age > 3.4 ? 1 - (age - 3.4) / 0.6 : 1);
      confetti.setMatrixAt(ci, tmpM.compose(tmpV, tmpQ, tmpS));
    }
  }
  confetti.count = ci; confetti.instanceMatrix.needsUpdate = true;
  const active = S.LINES.filter((l) => l.bubble && !QUIET.has(l.tag) && friends[l.who].root.visible && t >= l.t - 0.1 && t < lineEnd(l) + 0.9)
    .filter((l, i, a) => !a.some((m) => m !== l && m.who === l.who && m.t > l.t));
  bubbles(t, active, (l) => {                      // (over the singer's head, moved in if it would leave the picture)
    const f = friends[l.who], p = f.root.position, dist = camera.position.distanceTo(p), k = clamp(dist / 13, 1, 2.1), h = 1.95 * k, half = Math.tan(Math.PI / 9);
    tmpV.set(p.x + 0.6, p.y + f.height + h + 0.25, p.z + 0.5).project(camera);
    const n = Math.min(6, l.notes.length), wide = (0.45 + n * 0.3) * k / (dist * half * camera.aspect);
    return { pos: p, height: f.height, dy: -clamp((tmpV.y - 0.96) * dist * half, 0, 2.6),
      dx: (clamp(-0.98 + wide - tmpV.x, 0, 0.5) - clamp(tmpV.x + wide - 0.98, 0, 0.5)) * dist * half * camera.aspect / k };
  }, camera);
  renderer.clear();
  renderer.render(scene, camera);
  band(t, t < S.CREDITS.t0 ? S.BANDS : []);
  credits.opacity = ease(S.CREDITS.t0, S.CREDITS.t0 + 0.9, t);
  fadeMat.opacity = Math.max(1 - smooth(t / 0.8), smooth((t - (S.DUR - 1.2)) / 1.0));
  fader.visible = fadeMat.opacity > 0.001;
  renderer.clearDepth();
  renderer.render(hud, hudCam);
};
window.ready = true;
