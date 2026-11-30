// Rainbow Island: Dance Party. The island at dusk with a dance floor that lights up in the notes' colours, a disco ball,
// coloured party lights, and the dance squad's own moves (Wobble jiggles, the Queen Butterfly flutters and sparkles, Boombox
// thumps, Pom-Pom bounces, Stretch stretches); everyone blinks and sings with an open mouth, as on the toy.
// renderAt(t) draws the frame at time t from party.mjs alone. ?w=&h= sets the size (the demo's opening is square).
import * as THREE from "three";
import * as S from "./party.mjs";
import { PICS } from "./pics.js";
import { clamp, lerp, smooth, ease, backOut, bump, rng, NOTE_COL, RAINBOW, voxGeometry, colorOf, plump, voxLetter, noteMesh,
  bubbleSystem, bandSystem } from "./common.js";

const Q = new URLSearchParams(location.search);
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
const camera = new THREE.PerspectiveCamera(W / H < 1.2 ? 60 : 40, W / H, 0.1, 400);   // (square: a little wider)
const V3 = (a) => new THREE.Vector3(...a);
const matVox = new THREE.MeshLambertMaterial({ vertexColors: true });
const shimU = { uT: { value: 0 }, uGain: { value: 0.9 } };
const matShim = new THREE.MeshLambertMaterial({ vertexColors: true });
matShim.onBeforeCompile = (sh) => {
  Object.assign(sh.uniforms, shimU);
  sh.vertexShader = sh.vertexShader.replace("#include <common>", "#include <common>\nvarying vec3 vLp;")
    .replace("#include <begin_vertex>", "#include <begin_vertex>\nvLp = position;");
  sh.fragmentShader = sh.fragmentShader.replace("#include <common>", "#include <common>\nvarying vec3 vLp;\nuniform float uT;\nuniform float uGain;")
    .replace("#include <emissivemap_fragment>", "#include <emissivemap_fragment>\nfloat band = exp(-pow(vLp.x * 0.7 + vLp.y * 0.5 - uT, 2.0) * 5.0);\ntotalEmissiveRadiance += vColor.rgb * (0.25 + 1.6 * band) * uGain;");
};
const cloudVox = (r, seed, s) => {
  const R = rng(seed), m = new Map(), balls = [];
  for (let i = 0; i < 5; i++) balls.push([(R() - 0.5) * r * 2.2, (R() - 0.3) * r * 0.5, (R() - 0.5) * r * 0.8, r * (0.55 + R() * 0.45)]);
  for (let x = -r * 3; x <= r * 3; x++) for (let y = -r; y <= r * 1.5; y++) for (let z = -r * 1.5; z <= r * 1.5; z++)
    if (balls.some(([bx, by, bz, br]) => (x - bx) ** 2 + ((y - by) * 1.3) ** 2 + (z - bz) ** 2 < br * br))
      m.set(`${x},${y},${z}`, colorOf(y < -r * 0.2 ? "#e6ecff" : "#ffffff"));
  return voxGeometry(m, s);
};

// ------------------------------------------------------------------ the friends, with faces that blink and sing
const VS = 0.062, OUTLINE = "#341a3a";
const friends = {};
for (const [key, c] of Object.entries(S.CAST)) {
  const p = PICS[key], w = p.w || 48, h = p.h || 48;
  const at = (x, y) => (x < 0 || y < 0 || x >= w || y >= h ? null : (p.px.charCodeAt(y * w + x) - 48 ? p.pal[p.px.charCodeAt(y * w + x) - 49] : null));
  const shim = new Set(p.shim || []);
  const sets = plump(w, h, at, { split: shim.size ? (x, y) => (shim.has(p.px.charCodeAt(y * w + x) - 48) ? 1 : 0) : null });
  const root = new THREE.Group(), body = new THREE.Group();
  root.add(body);
  for (const [which, m] of Object.entries(sets)) {
    const mesh = new THREE.Mesh(voxGeometry(m, VS, -(w / 2) * VS, 0, 0), which === "1" ? matShim : matVox);
    mesh.castShadow = mesh.receiveShadow = true;
    body.add(mesh);
  }
  // the eyelids (front and back) and the open mouth: little voxel patches, shown when it blinks or sings
  const patch = (fill) => {
    const m = new Map();
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
      const col = fill(x, y);
      if (!col) continue;
      const half = sets.half(x, y) || 1;
      m.set(`${x},${h - 1 - y},${half}`, colorOf(col));
      m.set(`${x},${h - 1 - y},${-half - 1}`, colorOf(col));
    }
    const mesh = new THREE.Mesh(voxGeometry(m, VS, -(w / 2) * VS, 0, 0), matVox);
    mesh.visible = false;
    body.add(mesh);
    return mesh;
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
  let y0 = h;
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) if (at(x, y)) y0 = Math.min(y0, y);
  scene.add(root);
  friends[key] = { root, body, c, lids, mouths, height: (h - y0) * VS, blinkPer: 3.1 + ((key.length * 37) % 19) / 10, blinkPh: (key.charCodeAt(0) % 7) / 3 };
}

// ------------------------------------------------------------------ the island
const island = new THREE.Group();
scene.add(island);
const HILL = (x, z) => 1.6 * Math.exp(-((x) ** 2 / 30 + (z + 7.6) ** 2 / 10));
{
  const R = rng(11), CELL = 0.8, RAD = 17, m = new Map();
  const n = Math.ceil(RAD / CELL);
  for (let i = -n; i <= n; i++) for (let j = -n; j <= n; j++) {
    const x = i * CELL, z = j * CELL, r = Math.hypot(x, z * 1.08);
    if (r > RAD) continue;
    const wob = Math.sin(x * 0.7) * Math.cos(z * 0.6) * 0.5 + R() * 0.25;
    let top = 0;
    if (z < -4.5) top = Math.round((HILL(x, z) + (r > 11 ? wob * 0.8 : 0)) / 0.4);
    if (r > 14) top = Math.max(top, Math.round(wob));
    const bottom = -Math.round(3 + 9 * Math.pow(1 - r / RAD, 1.4) + R() * 2);
    for (let y = bottom; y <= top; y++) {
      const grass = y === top, dirt = y >= top - 2;
      const c = grass ? ["#7ed957", "#74d04e", "#8ae262", "#6cc84a"][(i * 7 + j * 3 + y) & 3] : dirt ? ((i + j + y) & 1 ? "#b07a4a" : "#a06c40") : ((i + y) & 1 ? "#8d7fa0" : "#7d708f");
      m.set(`${i},${y},${j}`, colorOf(c));
    }
  }
  const g = voxGeometry(m, 0.4, 0, 0, 0);
  // (cells are 0.8 wide and 0.4 tall: stretch x and z)
  g.scale(CELL / 0.4, 1, CELL / 0.4);
  g.translate(-CELL / 2, -0.4, -CELL / 2);
  const mesh = new THREE.Mesh(g, matVox);
  mesh.receiveShadow = true;
  mesh.castShadow = true;
  island.add(mesh);
}
const groundY = (x, z) => (z < -4.5 ? Math.round(HILL(x, z) / 0.4) * 0.4 : 0);
// flowers, bushes, trees
{
  const R = rng(5), m = new Map(), S2 = 0.18;
  const spots = Object.values(S.CAST).map((c) => c.pos);
  let n = 0;
  while (n < 170) {
    const a = R() * Math.PI * 2, r = 2 + R() * 13.5, x = Math.cos(a) * r, z = Math.sin(a) * r * 0.92;
    if (spots.some((p) => Math.hypot(p[0] - x, p[2] - z) < 1.6)) continue;
    if (Math.hypot(x - 9.5, z + 7) < 1.5) continue;
    if (Math.abs(x) < 7.6 && z > -1.4 && z < 6.0) continue;               // (the dance floor)
    n++;
    const gx = Math.round(x / S2), gz = Math.round(z / S2), gy = Math.round(groundY(x, z) / S2);
    const hgt = 2 + Math.floor(R() * 2), col = ["#ff5c8a", "#ffd23e", "#ffffff", "#b07cff", "#ff8c3a", "#6fb8ff"][Math.floor(R() * 6)];
    for (let y = 0; y < hgt; y++) m.set(`${gx},${gy + y},${gz}`, colorOf("#3e9e48"));
    for (const [dx, dz] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) m.set(`${gx + dx},${gy + hgt},${gz + dz}`, colorOf(col));
    m.set(`${gx},${gy + hgt},${gz}`, colorOf("#ffe066"));
  }
  const fl = new THREE.Mesh(voxGeometry(m, S2), matVox);
  fl.castShadow = true;
  island.add(fl);
  // bushes: the duck's (it hides behind it), and a few more
  const bush = (x, z, r, seed) => {
    const Rb = rng(seed), bm = new Map(), s = 0.3;
    for (let i = -r; i <= r; i++) for (let j = 0; j <= r * 1.4; j++) for (let k = -r; k <= r; k++)
      if (i * i + (j - r * 0.5) ** 2 * 1.6 + k * k < r * r + Rb() * 2) bm.set(`${i},${j},${k}`, colorOf(Rb() < 0.08 ? "#ff6f9a" : (i + j + k) & 1 ? "#3fae4f" : "#4cbf5a"));
    const b = new THREE.Mesh(voxGeometry(bm, s), matVox);
    b.position.set(x, groundY(x, z), z);
    b.castShadow = b.receiveShadow = true;
    island.add(b);
  };
  bush(-6.0, -2.6, 5, 1);
  bush(-11, -6, 4, 2);
  bush(12.5, 2, 3, 3);
  bush(-13, 3, 3, 4);
  // the owl's tree, with a branch for its perch
  const tm = new Map(), s = 0.3, tx = 9.5, tz = -7;
  for (let y = 0; y < 26; y++) for (let i = -1; i <= 1; i++) for (let k = -1; k <= 1; k++) if (Math.abs(i) + Math.abs(k) < 2 || y < 2) tm.set(`${i},${y},${k}`, colorOf((y + i) & 1 ? "#8a5a32" : "#7a4e2a"));
  for (let u = 0; u <= 8; u++) { const bx = Math.round(-u * 0.8), bz = Math.round(u * 0.36); tm.set(`${bx},16,${bz}`, colorOf("#8a5a32")); tm.set(`${bx},15,${bz}`, colorOf("#7a4e2a")); }
  const Rt = rng(9);
  for (let i = -9; i <= 9; i++) for (let j = 24; j <= 40; j++) for (let k = -9; k <= 9; k++) {
    const d = i * i + ((j - 32) * 1.15) ** 2 + k * k;
    if (d < 70 + Rt() * 14) tm.set(`${i},${j},${k}`, colorOf(Rt() < 0.05 ? "#ff8fb0" : (i + j + k) & 1 ? "#4cbf5a" : "#5ccf68"));
  }
  const tree = new THREE.Mesh(voxGeometry(tm, s), matVox);
  tree.position.set(tx, groundY(tx, tz), tz);
  tree.castShadow = tree.receiveShadow = true;
  island.add(tree);
}

// ------------------------------------------------------------------ the rainbow arch, a band a colour
const bands = [];
{
  for (let b = 0; b < 7; b++) {
    const m = new Map(), r0 = 23 - b, s = 1;
    for (let x = -24; x <= 24; x++) for (let y = 0; y <= 24; y++) {
      const r = Math.hypot(x, y);
      if (r >= r0 - 1 && r < r0) for (let z = 0; z < 2; z++) m.set(`${x},${y},${z}`, colorOf(RAINBOW[b]));
    }
    const mat = new THREE.MeshLambertMaterial({ vertexColors: true, emissive: new THREE.Color(RAINBOW[b]), emissiveIntensity: 0.15 });
    const mesh = new THREE.Mesh(voxGeometry(m, s, -0.5, -3, -19), mat);
    scene.add(mesh);
    bands.push(mat);
  }
}

// ------------------------------------------------------------------ sky, sun, moon, stars, clouds
const skyU = { uDay: { value: 1 }, uGlow: { value: 0 } };
const sky = new THREE.Mesh(new THREE.SphereGeometry(300, 32, 16), new THREE.ShaderMaterial({
  side: THREE.BackSide, depthWrite: false, uniforms: skyU,
  vertexShader: "varying vec3 vP; void main(){ vP = normalize(position); gl_Position = projectionMatrix * modelViewMatrix * vec4(position,1.0); }",
  fragmentShader: `varying vec3 vP; uniform float uDay; uniform float uGlow;
    vec3 pick(vec3 n, vec3 d, vec3 y, float t){ return t < 0.5 ? mix(n, d, t * 2.0) : mix(d, y, t * 2.0 - 1.0); }
    void main(){
      float h = clamp(vP.y * 1.6 + 0.15, 0.0, 1.0);
      vec3 top = pick(vec3(0.04,0.06,0.2), vec3(0.42,0.36,0.78), vec3(0.36,0.66,1.0), uDay);
      vec3 hor = pick(vec3(0.16,0.17,0.42), vec3(1.0,0.68,0.55), vec3(0.82,0.93,1.0), uDay);
      vec3 c = mix(hor, top, pow(h, 0.8));
      c = mix(c, vec3(1.0,0.86,0.45), uGlow * 0.35 * (1.0 - h));
      gl_FragColor = vec4(pow(c, vec3(2.2)), 1.0);
    }`,
}));
scene.add(sky);
const sun = new THREE.Mesh(new THREE.SphereGeometry(7, 16, 12), new THREE.MeshBasicMaterial({ color: "#fff1a8" }));
scene.add(sun);
const moon = new THREE.Mesh(new THREE.SphereGeometry(4.5, 16, 12), new THREE.MeshBasicMaterial({ color: "#fff6dc" }));
scene.add(moon);
const starPts = (() => {
  const R = rng(3), p = [];
  for (let i = 0; i < 700; i++) {
    const a = R() * Math.PI * 2, e = 0.08 + R() * 1.3, r = 250;
    p.push(Math.cos(a) * Math.cos(e) * r, Math.sin(e) * r, Math.sin(a) * Math.cos(e) * r);
  }
  const g = new THREE.BufferGeometry();
  g.setAttribute("position", new THREE.Float32BufferAttribute(p, 3));
  const m = new THREE.PointsMaterial({ color: "#ffffff", size: 2.4, sizeAttenuation: false, transparent: true, opacity: 0, depthWrite: false });
  const pts = new THREE.Points(g, m);
  scene.add(pts);
  return m;
})();
const clouds = [];
for (let i = 0; i < 9; i++) {
  const c = new THREE.Mesh(cloudVox(4 + (i % 3), 20 + i, 0.6), matVox);
  scene.add(c);
  clouds.push({ m: c, a: (i / 9) * Math.PI * 2 + 0.3, r: 34 + (i % 4) * 6, y: 11 + (i % 3) * 4 });
}

// ------------------------------------------------------------------ lights
const hemi = new THREE.HemisphereLight("#ffffff", "#5a7a4a", 1.2);
scene.add(hemi);
const sunL = new THREE.DirectionalLight("#fff4e0", 2.2);
sunL.castShadow = true;
sunL.shadow.mapSize.set(2048, 2048);
Object.assign(sunL.shadow.camera, { left: -24, right: 24, top: 24, bottom: -24, near: 1, far: 120 });
sunL.shadow.bias = -0.0006;
sunL.shadow.normalBias = 0.02;
scene.add(sunL, sunL.target);
const glowL = new THREE.PointLight("#ffd36b", 0, 30, 1.5);
glowL.position.set(0, 6, -5);
scene.add(glowL);


// ------------------------------------------------------------------ the dance floor: tiles that light in the notes' colours
const FLOOR = { x0: -6.3, z0: -0.2, nx: 7, nz: 4, s: 1.8 };
const tiles = new THREE.InstancedMesh(new THREE.BoxGeometry(FLOOR.s - 0.08, 0.24, FLOOR.s - 0.08), new THREE.MeshBasicMaterial(), FLOOR.nx * FLOOR.nz);   // (lit from inside)
{
  const m = new THREE.Matrix4();
  for (let i = 0; i < FLOOR.nx; i++) for (let j = 0; j < FLOOR.nz; j++) {
    m.makeTranslation(FLOOR.x0 + i * FLOOR.s, 0.12, FLOOR.z0 + j * FLOOR.s);
    tiles.setMatrixAt(i * FLOOR.nz + j, m);
  }
  tiles.receiveShadow = true;
  scene.add(tiles);
  const rim = new THREE.Mesh(new THREE.BoxGeometry(FLOOR.nx * FLOOR.s + 0.4, 0.2, FLOOR.nz * FLOOR.s + 0.4), new THREE.MeshLambertMaterial({ color: "#2a2040" }));
  rim.position.set(FLOOR.x0 + (FLOOR.nx - 1) * FLOOR.s / 2, 0.08, FLOOR.z0 + (FLOOR.nz - 1) * FLOOR.s / 2);
  rim.receiveShadow = true;
  scene.add(rim);
}
// the disco ball: mirror tiles that turn, on a string, and spots of light it throws
const ball = new THREE.Group();
{
  const m = new Map(), r = 6;
  for (let x = -r; x <= r; x++) for (let y = -r; y <= r; y++) for (let z = -r; z <= r; z++) {
    const d = Math.hypot(x, y, z);
    if (d <= r + 0.3 && d > r - 1.3) m.set(`${x},${y},${z}`, colorOf((x + y + z) & 1 ? "#dce6ff" : (x * 3 + z) % 5 === 0 ? "#ffd8f0" : "#a8b8e0"));
  }
  ball.add(new THREE.Mesh(voxGeometry(m, 0.22, -0.11, -0.11, -0.11), new THREE.MeshLambertMaterial({ vertexColors: true, emissive: "#ffffff", emissiveIntensity: 0.18 })));
  const str = new THREE.Mesh(new THREE.BoxGeometry(0.05, 8, 0.05), new THREE.MeshBasicMaterial({ color: "#c8c0e0" }));
  str.position.y = 5.4;
  ball.add(str);
  ball.position.set(0, 9.2, 1.0);
  scene.add(ball);
}
const spots = [];
{
  const cv = document.createElement("canvas");
  cv.width = cv.height = 64;
  const g = cv.getContext("2d"), gr = g.createRadialGradient(32, 32, 2, 32, 32, 32);
  gr.addColorStop(0, "rgba(255,255,255,1)"); gr.addColorStop(1, "rgba(255,255,255,0)");
  g.fillStyle = gr; g.fillRect(0, 0, 64, 64);
  const tex = new THREE.CanvasTexture(cv);
  for (let i = 0; i < 26; i++) {
    const s = new THREE.Mesh(new THREE.PlaneGeometry(1, 1), new THREE.MeshBasicMaterial({ map: tex, transparent: true, depthWrite: false, blending: THREE.AdditiveBlending, color: RAINBOW[i % 7] }));
    s.rotation.x = -Math.PI / 2;
    scene.add(s);
    spots.push(s);
  }
}
const party = [0, 1, 2].map((i) => {                              // three coloured lights that swing round
  const l = new THREE.PointLight(["#ff5cc8", "#5cc8ff", "#ffd84a"][i], 0, 26, 1.4);
  scene.add(l);
  return l;
});

// ------------------------------------------------------------------ titles, notes, confetti, bubbles, the band
const matSign = new THREE.MeshLambertMaterial({ vertexColors: true });   // the sign's letters glow a little in their own colours
matSign.onBeforeCompile = (sh) => {
  sh.fragmentShader = sh.fragmentShader.replace("#include <emissivemap_fragment>", "#include <emissivemap_fragment>\ntotalEmissiveRadiance += vColor.rgb * 0.55;");
};
const lettersOf = (text, s) => [...text].map((ch, i) => {
  if (ch === " ") return null;
  const m = voxLetter(ch, RAINBOW[[...text].slice(0, i).filter((c) => c !== " ").length % 7], s, matSign);
  scene.add(m);
  return m;
});
const title = lettersOf(S.TITLE.text, 0.36), squadName = lettersOf(S.NAME.text, 0.36);
const lineEnd = (l) => l.t + Math.max(...l.notes.map(([d, , len]) => d + len));
const NOTES = [];
for (const l of S.LINES) for (const [d, n, len] of l.notes) NOTES.push({ t: l.t + d, len, who: l.who, m: S.midi(n), title: l.tag === "title", drums: !!S.CAST[l.who].drums });
NOTES.sort((a, b) => a.t - b.t);
const notePool = [];
for (let i = 0; i < 40; i++) {
  const m = new THREE.Mesh(noteMesh(0), new THREE.MeshLambertMaterial({ vertexColors: true, transparent: true, emissive: "#ffffff", emissiveIntensity: 0.15 }));
  m.visible = false; scene.add(m); notePool.push(m);
}
const CONF_N = 360;
const confetti = new THREE.InstancedMesh(new THREE.BoxGeometry(0.16, 0.16, 0.03), new THREE.MeshLambertMaterial({ emissive: "#ffffff", emissiveIntensity: 0.2 }), CONF_N);
confetti.instanceMatrix.setUsage(THREE.DynamicDrawUsage);
for (let i = 0; i < CONF_N; i++) confetti.setColorAt(i, colorOf(RAINBOW[i % 7]));
scene.add(confetti);
const BURSTS = [{ t: S.SQUAD_AT, at: [0, 3, 3], n: 140, seed: 1 }, { t: S.BIGEND, at: [0, 3, 2], n: 220, seed: 2 },
  { t: S.ENTER.QUEEN_BUTTERFLY.t + 0.8, at: [-1.5, 3.6, 3.1], n: 60, seed: 3, k: 0.3 }];   // (the Queen's wand: a little sparkle)
const bubbles = bubbleSystem(scene, { midi: S.midi, lineEnd });
const hud = new THREE.Scene(), hudCam = new THREE.OrthographicCamera(0, W, H, 0, -1, 1);
const fadeMat = new THREE.MeshBasicMaterial({ color: "#000000", transparent: true, opacity: 0 });
const fader = new THREE.Mesh(new THREE.PlaneGeometry(W, H), fadeMat);
fader.position.set(W / 2, H / 2, 0.5);
hud.add(fader);
const band = Q.get("band") === "0" ? () => {} : bandSystem(hud, W, H);   // (the demo has its own captions)

// ------------------------------------------------------------------ where each friend is, and how it moves
const sounding = (who, t) => NOTES.some((e) => e.who === who && !e.title && t >= e.t && t < e.t + e.len);
function kick(who, t, len = 0.26) { let k = 0; for (const e of NOTES) { if (e.t > t) break; if (e.who === who && !e.title) k = Math.max(k, bump(t - e.t, len)); } return k; }
function lastNote(who, t) { let n = null; for (const e of NOTES) { if (e.t > t) break; if (e.who === who && !e.title) n = e; } return n; }
function pose(key, t) {
  const f = friends[key], c = f.c, e = S.ENTER[key];
  const pos = V3(c.pos);
  let rotY = 0, rotZ = 0, sx = 1, sy = 1, mid = false;
  const age = t - e.t;
  if (age < 0) return { vis: false };
  const from = V3(e.from || c.pos), ph = (key.charCodeAt(0) * 0.37 + key.length) % 6;
  switch (e.kind) {
    case "drop": {
      const u = clamp(age / 0.7, 0, 1);
      pos.y = lerp(from.y, c.pos[1], u * u);
      const k = bump(age - 0.7, 0.4); sy *= 1 - 0.35 * k; sx *= 1 + 0.3 * k;
      break;
    }
    case "flutter": {
      const u = clamp(age / 1.6, 0, 1);
      pos.lerpVectors(from, pos, smooth(u)); pos.y += Math.sin(u * Math.PI * 3) * 0.8 * (1 - u);
      break;
    }
    case "bounce": {
      const u = clamp(age / 1.6, 0, 1);
      pos.lerpVectors(from, pos, smooth(u)); pos.y += Math.abs(Math.sin(u * Math.PI * 4)) * 2.4 * (1 - u * 0.5);
      break;
    }
    case "rise": { const u = clamp(age / 1.0, 0, 1); pos.y = lerp(from.y, c.pos[1], backOut(u)); break; }
    case "pop": {                                                   // up on a spring from nothing, past its height and back
      const u = clamp(age / 0.55, 0, 1);
      sy *= Math.max(0.02, backOut(u) + Math.sin(age * 22) * Math.exp(-age * 5) * 0.12);
      sx *= 1 + 0.25 * (1 - u);
      break;
    }
  }
  sy *= 1 + Math.sin(t * 2.2 + ph) * 0.018;
  // each one's move
  const k = kick(key, t);
  if (key === "WOBBLE") {                                           // jiggles after each note
    const n = lastNote(key, t), a = n ? t - n.t : 9;
    const j = Math.sin(a * 26) * Math.exp(-a * 3.2) * 0.16;
    sx *= 1 + j; sy *= 1 - j; rotZ += j * 0.6;
  } else if (key === "QUEEN_BUTTERFLY") {                                // flutters, hovering
    sx *= 1 - 0.16 * Math.abs(Math.sin(t * 13));
    pos.y += Math.sin(t * 2.6) * 0.25;
  } else if (key === "BOOMBOX") {                                   // thumps on each hit, and on each beat of the party
    let p = bump(t - (lastNote(key, t)?.t ?? -9), 0.18);
    if (t > S.PARTY.t0 && t < S.PARTY.t1) { const b = (t - S.PARTY.t0) / S.SPB; p = Math.max(p, Math.exp(-(b - Math.floor(b)) * 9)); }
    sx *= 1 + 0.16 * p; sy *= 1 - 0.16 * p;
  } else if (key === "POM_POM") {                                   // a big bounce on each note
    pos.y += k * 1.3;
  } else if (key === "STRETCH") {                                   // tall for a high note, short for a low one
    const n = lastNote(key, t), on = n && t < n.t + n.len + 0.25;
    const want = on ? clamp((n.m - 66) / 13, -1, 1) * 0.42 : 0, a = n ? clamp((t - n.t) / 0.15, 0, 1) : 1;
    const was = on ? 0 : clamp((n ? n.m - 66 : 0) / 13, -1, 1) * 0.42 * (1 - clamp((t - (n ? n.t + n.len + 0.25 : 0)) / 0.3, 0, 1));
    const st = on ? want * a : was;
    sy *= 1 + st; sx *= 1 - st / 3;
  }
  if (key !== "POM_POM") { pos.y += k * 0.3; sy *= 1 + k * 0.08; }
  // the arrival jump of the whole squad, and the end
  if (S.SQUAD.includes(key)) pos.y += bump(t - S.SQUAD_AT, 0.5) * 1.2;
  pos.y += bump(t - S.BIGEND, 0.6) * 1.4;
  // the others turn a little to whoever sings
  const singers = S.LINES.filter((l) => l.tag !== "title" && l.who !== key && t >= l.t - 0.1 && t <= lineEnd(l) + 0.1);
  const partyOn = ease(S.PARTY.t0 - 0.6, S.PARTY.t0 + 0.4, t) * (1 - ease(S.PARTY.t1 + 1.0, S.PARTY.t1 + 2.0, t));
  if (singers.length && !sounding(key, t) && age > 2) rotY += clamp(Math.atan2(S.CAST[singers[singers.length - 1].who].pos[0] - pos.x, 6) * 0.6, -0.5, 0.5) * (1 - partyOn * 0.6);
  // in the party the camera swings to the side, so everyone keeps turned to it (flat friends look thin side-on)
  if (partyOn > 0) { const c = camAt(t); rotY += Math.atan2(c.p.x - pos.x, c.p.z - pos.z) * 0.85 * partyOn; }
  // the party: a bounce on each beat, a sway each two
  if (t >= S.PARTY.t0 && t < S.PARTY.t1 + 0.4) {
    const b = (t - S.PARTY.t0) / S.SPB, fb = b - Math.floor(b);
    const intro = ease(S.PARTY.t0, S.PARTY.t0 + 0.4, t) * (1 - ease(S.PARTY.t1, S.PARTY.t1 + 0.4, t));
    pos.y += Math.pow(Math.sin(fb * Math.PI), 1.5) * (key === "POM_POM" ? 0.6 : 0.26) * intro;
    rotZ += Math.sin(b * Math.PI / 2 + ph) * 0.12 * intro;
    rotY += Math.sin(b * Math.PI / 4 + ph) * 0.12 * intro;
  }
  return { vis: true, pos, rotY, rotZ, sx, sy, mid };
}

// ------------------------------------------------------------------ the camera
function camAt(t) {
  const K = S.CAM, P0 = S.PARTY.t0, P1 = S.PARTY.t1 + 0.6;
  if (t > P0 && t < P1) {
    const u = smooth((t - P0) / (P1 - P0)), a = Math.sin(u * Math.PI * 2) * 0.5;
    const r = 17.5 + 0.5 * u - Math.sin(u * Math.PI) * 2.5, y = 6.4 + Math.sin(u * Math.PI) * 1.6;
    return { p: new THREE.Vector3(Math.sin(a) * r, y, Math.cos(a) * r + 1), l: new THREE.Vector3(0, 1.8, 1.2) };
  }
  let i = 0;
  while (i < K.length - 2 && t >= K[i + 1][0]) i++;
  const u = smooth((t - K[i][0]) / (K[i + 1][0] - K[i][0])), a = K[i], b = K[i + 1];
  return { p: new THREE.Vector3().lerpVectors(V3(a[1]), V3(b[1]), u), l: new THREE.Vector3().lerpVectors(V3(a[2]), V3(b[2]), u) };
}

// ------------------------------------------------------------------ one frame
const tmpM = new THREE.Matrix4(), tmpQ = new THREE.Quaternion(), tmpE = new THREE.Euler(), tmpV = new THREE.Vector3(), tmpS = new THREE.Vector3(), tmpC = new THREE.Color();
const DUSK = new THREE.Color("#3a2c5c");
window.renderAt = (t) => {
  const c = camAt(t);
  camera.position.copy(c.p); camera.lookAt(c.l); camera.updateMatrixWorld();
  // dusk: the sky, the sun going down, the lights coming up
  const day = 0.62 - 0.2 * smooth(t / S.DUR);
  skyU.uDay.value = day; skyU.uGlow.value = 0;
  sun.position.set(-40, lerp(-20, 60, smooth((day - 0.35) / 0.65)), -150);
  moon.position.set(30, 30, -150);
  starPts.opacity = 0.35;
  hemi.intensity = 0.95; hemi.color.set("#ffd6f0"); hemi.groundColor.set("#4a3a70");
  sunL.intensity = 1.5; sunL.color.set("#ffb88a"); sunL.position.set(-14, 26, 18); sunL.target.position.set(0, 0, 1);
  glowL.intensity = 0;
  for (const cl of clouds) { const a = cl.a + t * 0.008; cl.m.position.set(Math.cos(a) * cl.r, cl.y, Math.sin(a) * cl.r - 10); }
  const pb = (t - S.PARTY.t0) / S.SPB, inParty = t >= S.PARTY.t0 && t < S.PARTY.t1;
  bands.forEach((m, i) => {
    let e = 0.35;
    if (inParty) e += 0.9 * Math.exp(-((pb - Math.floor(pb)) * 6)) * (Math.floor(pb) % 7 === i ? 1 : 0.15);
    m.emissiveIntensity = e + 1.2 * bump(t - S.BIGEND, 1.5);
  });
  // the dance floor: a tile lights in the colour of each note sung (its own place), and on the beat
  {
    const R = rng(5), base = DUSK;
    const lit = new Float32Array(FLOOR.nx * FLOOR.nz * 3);
    for (const e of NOTES) {
      if (e.t > t) break;
      const a = t - e.t;
      if (a > 0.9 || e.drums) continue;
      const i = (e.m * 7 + Math.round(e.t * 10)) % (FLOOR.nx * FLOOR.nz), k = Math.exp(-a * 3);
      const col = colorOf(NOTE_COL[e.m % 12]);
      lit[i * 3] = Math.max(lit[i * 3], col.r * k); lit[i * 3 + 1] = Math.max(lit[i * 3 + 1], col.g * k); lit[i * 3 + 2] = Math.max(lit[i * 3 + 2], col.b * k);
    }
    for (let i = 0; i < FLOOR.nx * FLOOR.nz; i++) {
      const r = R();
      let br = 0.18;
      if (inParty) { const beat = Math.floor(pb); if ((i * 3 + beat) % 5 === 0) br = Math.max(br, 0.75 * Math.exp(-(pb - beat) * 3)); }
      const nc = colorOf(RAINBOW[Math.floor(r * 7)]);
      tmpC.setRGB(Math.max(base.r + (nc.r - base.r) * br, lit[i * 3]), Math.max(base.g + (nc.g - base.g) * br, lit[i * 3 + 1]), Math.max(base.b + (nc.b - base.b) * br, lit[i * 3 + 2]));
      tiles.setColorAt(i, tmpC);
    }
    tiles.instanceColor.needsUpdate = true;
  }
  // the disco ball comes down when the Queen Butterfly waves her wand; its spots of light sweep the island
  const disco = ease(S.ENTER.QUEEN_BUTTERFLY.t + 0.8, S.ENTER.QUEEN_BUTTERFLY.t + 1.8, t);
  ball.rotation.y = t * 0.8;
  ball.position.y = lerp(16, 9.2, smooth(disco));
  spots.forEach((s, i) => {
    const R = rng(i + 3), a = R() * Math.PI * 2 + t * (0.4 + R() * 0.3) * (i % 2 ? 1 : -1), r = 2 + R() * 9;
    s.position.set(Math.cos(a) * r, 0.3 + (Math.abs(Math.cos(a) * r) < 6.8 && Math.sin(a) * r * 0.7 + 1 > -0.5 && Math.sin(a) * r * 0.7 + 1 < 5.6 ? 0.02 : -0.02), Math.sin(a) * r * 0.7 + 1);
    s.scale.setScalar(1.1 + R() * 0.8);
    s.material.opacity = 0.55 * disco;
  });
  party.forEach((l, i) => {
    const a = t * 0.9 + i * 2.1;
    l.position.set(Math.cos(a) * 7, 5 + Math.sin(t * 1.3 + i) * 1.5, Math.sin(a) * 6 + 1);
    l.intensity = (30 + (inParty ? 30 * Math.exp(-((pb - Math.floor(pb)) * 4)) : 0)) * disco;
  });
  shimU.uT.value = ((t * 1.6) % 5) - 1.5;
  // titles
  title.forEach((m, i) => {
    if (!m) return;
    const n = title.length, age = t - S.TITLE.t0 - i * S.TITLE.step, away = smooth((t - S.TITLE.out - i * 0.03) / 1.2);
    m.visible = age > 0 && away < 1;
    if (!m.visible) return;
    m.position.set((i - (n - 1) / 2) * 2.3, 9.4 - Math.pow((i - (n - 1) / 2) / ((n - 1) / 2), 2) * 1.4 + Math.sin(t * 2 + i) * 0.14 + away * 14, 0);
    m.rotation.set(0, Math.sin(t * 1.3 + i * 0.6) * 0.18, 0);
    m.scale.setScalar(backOut(age / 0.45) * (1 + bump(age, 0.3) * 0.3));
  });
  squadName.forEach((m, i) => {
    if (!m) return;
    const n = squadName.length, age = t - S.NAME.t0 - i * 0.12;
    m.visible = age > 0;
    if (!m.visible) return;
    m.position.set((i - (n - 1) / 2) * 2.05, 9.9 - Math.pow((i - (n - 1) / 2) / ((n - 1) / 2), 2) * 1.2 + Math.sin(t * 1.6 + i) * 0.14, 0);
    m.rotation.set(0, Math.sin(t + i) * 0.15, 0);
    m.scale.setScalar(backOut(age / 0.5));
  });
  // the friends: where, how, and their faces (a blink every few seconds; the mouth open while it sings)
  for (const key of Object.keys(friends)) {
    const f = friends[key], p = pose(key, t);
    f.root.visible = p.vis;
    if (!p.vis) continue;
    f.root.position.copy(p.pos);
    f.root.rotation.set(0, p.rotY, 0);
    f.body.rotation.set(0, 0, p.rotZ);
    f.body.scale.set(p.sx, p.sy, (p.sx + p.sy) / 2);
    f.lids.visible = ((t + f.blinkPh) % f.blinkPer) < 0.14;
    const sing = !S.CAST[key].drums && sounding(key, t), wide = sing && kick(key, t, 0.15) > 0;
    f.mouths[0].visible = sing && !wide;
    f.mouths[1].visible = sing && wide;
  }
  // notes floating up from whoever sings
  let pi = 0;
  for (const e of NOTES) {
    if (e.t > t) break;
    const age = t - e.t;
    if (age > 2 || pi >= notePool.length || e.title) continue;
    const f = friends[e.who];
    if (!f.root.visible) continue;
    const m = notePool[pi++], p = f.root.position, side = (rng(Math.round(e.t * 1000))() - 0.5) * 1.6;
    m.geometry = noteMesh(e.m % 12); m.visible = true;
    m.position.set(p.x + side + Math.sin(age * 3 + side) * 0.3, p.y + f.height * 0.9 + age * 1.5, p.z + 0.4);
    m.rotation.set(0, Math.sin(age * 2) * 0.6, Math.sin(age * 4) * 0.2);
    m.scale.setScalar(backOut(age / 0.25) * 1.1);
    m.material.opacity = 1 - smooth((age - 1.3) / 0.7);
  }
  for (; pi < notePool.length; pi++) notePool[pi].visible = false;
  // confetti
  let ci = 0;
  for (const bst of BURSTS) {
    const age = t - bst.t;
    if (age < 0 || age > 4) continue;
    const R = rng(bst.seed), k = bst.k || 1;
    for (let i = 0; i < bst.n && ci < CONF_N; i++, ci++) {
      const a = R() * Math.PI * 2, up = (7 + R() * 7) * k, out = (2 + R() * 6) * k, spin = R() * 10, drag = (1 - Math.exp(-age * 1.2)) / 1.2;
      tmpV.set(bst.at[0] + Math.cos(a) * out * drag, bst.at[1] + up * drag - (1.1 * age * age + Math.max(0, age - 1) * 0.6) * k, bst.at[2] + Math.sin(a) * out * drag);
      tmpE.set(spin * age, spin * age * 0.7, age * 3 + i); tmpQ.setFromEuler(tmpE);
      tmpS.setScalar(age > 3.4 ? 1 - (age - 3.4) / 0.6 : 1);
      tmpM.compose(tmpV, tmpQ, tmpS);
      confetti.setMatrixAt(ci, tmpM);
    }
  }
  confetti.count = ci;
  confetti.instanceMatrix.needsUpdate = true;
  // speech bubbles
  const active = S.LINES.filter((l) => l.bubble && l.tag !== "title" && friends[l.who].root.visible && t >= l.t - 0.1 && t < lineEnd(l) + 1.0)
    .filter((l, i, a) => !a.some((m) => m !== l && m.who === l.who && m.t > l.t));   // (a friend's newest line only: no bubble on a bubble)
  bubbles(t, active, (l) => ({ pos: friends[l.who].root.position, height: friends[l.who].height * (l.who === "STRETCH" ? 1.4 : 1) }), camera);
  renderer.clear();
  renderer.render(scene, camera);
  band(t, S.BANDS);
  fadeMat.opacity = Q.get("fade") === "0" ? 0 : Math.max(1 - smooth(t / 0.8), smooth((t - (S.DUR - 1.6)) / 1.4));
  fader.visible = fadeMat.opacity > 0.001;
  renderer.clearDepth();
  renderer.render(hud, hudCam);
};
window.ready = true;
