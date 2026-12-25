// Rainbow Island: The Christmas Sack. Two sets, one at a time: the North Pole (Santa's workshop, his sack, the Christmas
// pack's friends sneaking into it), then, up the rainbow and down it, the island on a snowy night, where he leaves an FM-1
// by each sleeping friend and the Christmas friends spin out of the empty sack and sing. Then a short credit reel.
// renderAt(t) draws the frame at time t from holiday.mjs alone.
import * as THREE from "three";
import * as S from "./holiday.mjs";
import { PICS } from "./pics.js";
import { clamp, lerp, smooth, ease, backOut, bump, rng, RAINBOW, voxGeometry, colorOf, plump, voxLetter, noteMesh,
  bubbleSystem, bandSystem, drawLetters } from "./common.js";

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
scene.fog = new THREE.Fog("#1a2350", 40, 140);
const camera = new THREE.PerspectiveCamera(40, W / H, 0.1, 400);
const V3 = (a) => new THREE.Vector3(...a);
const matVox = new THREE.MeshLambertMaterial({ vertexColors: true });
const glowU = { uT: { value: 0 } };
const matGlow = new THREE.MeshLambertMaterial({ vertexColors: true });   // (the Tree's lights: they twinkle)
matGlow.onBeforeCompile = (sh) => {
  Object.assign(sh.uniforms, glowU);
  sh.vertexShader = sh.vertexShader.replace("#include <common>", "#include <common>\nvarying vec3 vLp;")
    .replace("#include <begin_vertex>", "#include <begin_vertex>\nvLp = position;");
  sh.fragmentShader = sh.fragmentShader.replace("#include <common>", "#include <common>\nvarying vec3 vLp;\nuniform float uT;")
    .replace("#include <emissivemap_fragment>", "#include <emissivemap_fragment>\ntotalEmissiveRadiance += vColor.rgb * (0.6 + 0.6 * sin(uT * 5.0 + vLp.x * 9.0 + vLp.y * 7.0));");
};
const cloudVox = (r, seed, s) => {
  const R = rng(seed), m = new Map(), balls = [];
  for (let i = 0; i < 5; i++) balls.push([(R() - 0.5) * r * 2.2, (R() - 0.3) * r * 0.5, (R() - 0.5) * r * 0.8, r * (0.55 + R() * 0.45)]);
  for (let x = -r * 3; x <= r * 3; x++) for (let y = -r; y <= r * 1.5; y++) for (let z = -r * 1.5; z <= r * 1.5; z++)
    if (balls.some(([bx, by, bz, br]) => (x - bx) ** 2 + ((y - by) * 1.3) ** 2 + (z - bz) ** 2 < br * br))
      m.set(`${x},${y},${z}`, colorOf(y < -r * 0.2 ? "#8c96c8" : "#b4bce0"));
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
    const mesh = new THREE.Mesh(voxGeometry(m, VS, -(w / 2) * VS, 0, 0), which === "1" ? matGlow : matVox);
    mesh.castShadow = mesh.receiveShadow = true;
    body.add(mesh);
  }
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
friends.SANTA.body.scale.setScalar(1.25);
friends.SANTA.height *= 1.25;

// ------------------------------------------------------------------ the island, under snow
const island = new THREE.Group(), pole = new THREE.Group();     // (the two sets: renderAt shows one)
scene.add(island, pole);
const HILL = (x, z) => 1.6 * Math.exp(-((x) ** 2 / 30 + (z + 9.6) ** 2 / 8));
for (const set of [island, pole]) {
  const ice = set === pole, R = rng(ice ? 12 : 11), CELL = 0.8, RAD = 17, m = new Map();
  const n = Math.ceil(RAD / CELL);
  for (let i = -n; i <= n; i++) for (let j = -n; j <= n; j++) {
    const x = i * CELL, z = j * CELL, r = Math.hypot(x, z * 1.08);
    if (r > RAD) continue;
    const wob = Math.sin(x * 0.7) * Math.cos(z * 0.6) * 0.5 + R() * 0.25;
    let top = 0;
    if (z < -6.5 && !ice) top = Math.round((HILL(x, z) + (r > 11 ? wob * 0.8 : 0)) / 0.4);
    if (r > 14) top = Math.max(top, Math.round(wob));
    const bottom = -Math.round(3 + 9 * Math.pow(1 - r / RAD, 1.4) + R() * 2);
    for (let y = bottom; y <= top; y++) {
      const snow = y === top, dirt = y >= top - 2;
      const c = snow ? ["#f4f8ff", "#eaf1ff", "#ffffff", "#e2ebfb"][(i * 7 + j * 3 + y) & 3] : ice ? ["#9fd4f2", "#86c2ea", "#b6e2f8"][(i + j * 2 + y * 3 + 90) % 3] : dirt ? ((i + j + y) & 1 ? "#8a6a4a" : "#7a5c40") : ((i + y) & 1 ? "#8d7fa0" : "#7d708f");
      m.set(`${i},${y},${j}`, colorOf(c));
    }
  }
  const g = voxGeometry(m, 0.4, 0, 0, 0);
  g.scale(CELL / 0.4, 1, CELL / 0.4);
  g.translate(-CELL / 2, -0.4, -CELL / 2);
  const mesh = new THREE.Mesh(g, matVox);
  mesh.receiveShadow = true;
  mesh.castShadow = true;
  set.add(mesh);
}
// pine trees in snow, with coloured lights; and snowy bushes
const bulbs = [], poleBulbs = [];
{
  const pine = (x, z, hgt, seed, set = island) => {
    const Rp = rng(seed), m = new Map(), s = 0.3, top = Math.round(hgt / s), gy = set === pole ? 0 : groundY(x, z);
    for (let y = 0; y < 4; y++) for (let i = -1; i <= 1; i++) for (let k = -1; k <= 1; k++) if (Math.abs(i) + Math.abs(k) < 2) m.set(`${i},${y},${k}`, colorOf("#6a4428"));
    for (let y = 3; y <= top; y++) {
      const u = (y - 3) / (top - 3), tier = (u * 4) % 1, r = (1 - u) * (hgt * 0.42) * (0.6 + 0.4 * (1 - tier));
      const rr = Math.round(r / s);
      for (let i = -rr; i <= rr; i++) for (let k = -rr; k <= rr; k++) {
        const d = Math.hypot(i, k);
        if (d > rr + 0.3) continue;
        const edge = d > rr - 1.2, snowy = edge && tier > 0.75;
        m.set(`${i},${y},${k}`, colorOf(snowy ? "#f2f6ff" : (i + k + y) & 1 ? "#24804a" : "#2c9456"));
        if (edge && !snowy && Rp() < 0.07) (set === pole ? poleBulbs : bulbs).push([x + i * s, gy + y * s, z + k * s, Math.floor(Rp() * 7), Rp() * 6]);
      }
    }
    m.set(`0,${top + 1},0`, colorOf("#ffd84a"));
    const t = new THREE.Mesh(voxGeometry(m, s, 0, 0, 0), matVox);
    t.position.set(x, gy, z);
    t.castShadow = t.receiveShadow = true;
    set.add(t);
  };
  [[-12.5, -6, 6, 1], [-14.5, -1, 4.6, 2], [12.5, -5.5, 6.4, 3], [14.6, 0, 4.4, 4], [4.6, -11.8, 5.4, 5], [-4.4, -11.5, 5.8, 6],
    [9.5, -9.5, 4.8, 7], [-9.6, -10, 4.4, 8], [0.4, -13.5, 4.2, 9]].forEach(([x, z, h, s]) => pine(x, z, h, s));
  [[-11.5, -3.5, 5.6, 21], [-13.5, 1.5, 4.2, 22], [12.6, -4.5, 6.2, 23], [13.6, 1.0, 4.4, 24], [-0.2, -9.6, 5.2, 25], [10.6, -10.2, 5.0, 26]]
    .forEach(([x, z, h, s]) => pine(x, z, h, s, pole));
  const bush = (x, z, r, seed) => {
    const Rb = rng(seed), bm = new Map(), s = 0.3;
    for (let i = -r; i <= r; i++) for (let j = 0; j <= r * 1.4; j++) for (let k = -r; k <= r; k++) {
      const d = i * i + (j - r * 0.5) ** 2 * 1.6 + k * k;
      if (d < r * r + Rb() * 2) bm.set(`${i},${j},${k}`, colorOf(j > r * 0.8 ? "#f4f8ff" : (i + j + k) & 1 ? "#2f8e45" : "#3aa050"));
    }
    const b = new THREE.Mesh(voxGeometry(bm, s), matVox);
    b.position.set(x, groundY(x, z), z);
    b.castShadow = b.receiveShadow = true;
    island.add(b);
  };
  bush(-1.4, -6.2, 4, 1);
  bush(12, 4, 3, 3);
  bush(-12.4, 4.6, 3, 4);
}
function groundY(x, z) { return z < -6.5 ? Math.round(HILL(x, z) / 0.4) * 0.4 : 0; }

// ------------------------------------------------------------------ the North Pole: the workshop, and the striped pole with its sign
const board = (text, w, h, fill) => {              // a plank with the toy's letters on it
  const cv = document.createElement("canvas");
  cv.width = 768; cv.height = Math.round(768 * h / w);
  const g = cv.getContext("2d");
  g.fillStyle = OUTLINE; g.fillRect(0, 0, cv.width, cv.height);
  g.fillStyle = "#a8683c"; g.fillRect(12, 12, cv.width - 24, cv.height - 24);
  g.fillStyle = "#bc7a48"; g.fillRect(12, 12, cv.width - 24, (cv.height - 24) * 0.45);
  const s = Math.floor(Math.min(cv.width * 0.88 / (text.length * 6), cv.height * 0.62 / 7));
  drawLetters(g, text, (cv.width - (text.length * 6 - 1) * s) / 2, (cv.height - 7 * s) / 2, s, fill);
  const tex = new THREE.CanvasTexture(cv);
  tex.colorSpace = THREE.SRGBColorSpace;
  tex.anisotropy = 4;
  const wood = new THREE.MeshLambertMaterial({ color: "#7a4a2a" }), face = new THREE.MeshLambertMaterial({ map: tex, emissiveMap: tex, emissive: "#ffffff", emissiveIntensity: 0.35 });
  const m = new THREE.Mesh(new THREE.BoxGeometry(w, h, 0.2), [wood, wood, wood, wood, face, wood]);
  m.castShadow = true;
  return m;
};
const SHOP = { x: S.POLE.door[0], z: S.POLE.door[2] - 1.0 };   // (its front wall)
const smoke = [];
{
  const s = 0.3, m = new Map(), glow = new Map(), HW = 12, D = 14, WH = 12, gable = (i) => WH + Math.round((HW - Math.abs(i)) * 0.8);
  const door = (i, y) => Math.abs(i) <= 3 && y < 8, win = (i, y) => Math.abs(Math.abs(i) - 8) <= 2 && y >= 4 && y <= 8;
  for (let i = -HW; i <= HW; i++) for (let y = 0; y <= gable(i); y++) for (let k = 0; k <= D; k++) {
    if (k > 1 && k < D && Math.abs(i) < HW - 1) continue;      // (hollow)
    if (y > WH && k > 1 && k < D) continue;
    if (k <= 1 && (door(i, y) || win(i, y))) {
      const bar = !door(i, y) && (Math.abs(i) === 8 || y === 6);
      if (k === 1) glow.set(`${i},${y},${-k}`, colorOf(door(i, y) ? "#ffb84e" : "#ffdc78"));
      else if (bar) m.set(`${i},${y},${-k}`, colorOf("#f4ecdc"));
      continue;
    }
    const frame = k === 0 && ((Math.abs(i) === 4 && y < 9) || (y === 8 && Math.abs(i) <= 4));
    m.set(`${i},${y},${-k}`, colorOf(frame ? "#d83a40" : y % 3 === 0 ? "#7c4a2c" : (i + k) & 1 ? "#a2643a" : "#96592f"));
  }
  for (let i = -HW - 2; i <= HW + 2; i++) for (let k = -2; k <= D + 2; k++) {   // the roof, deep in snow, with a red edge
    const y = WH + Math.round((HW - Math.abs(i)) * 0.8) + 1;
    m.set(`${i},${y},${-k}`, colorOf("#c8323a"));
    for (let u = 1; u <= 2; u++) m.set(`${i},${y + u},${-k}`, colorOf((i + k + u) & 1 ? "#f4f8ff" : "#e6eefc"));
    if (k === -2 && (i * 5 + 40) % 3 === 0) m.set(`${i},${y - 1},${-k}`, colorOf("#dff0ff"));
  }
  for (let i = 5; i <= 8; i++) for (let k = 6; k <= 9; k++) for (let y = WH + 3; y <= WH + 14; y++) m.set(`${i},${y},${-k}`, colorOf(y > WH + 12 ? "#f4f8ff" : (y + i) & 1 ? "#b04a40" : "#9a3c36"));
  const house = new THREE.Mesh(voxGeometry(m, s, SHOP.x, 0, SHOP.z), matVox);
  house.castShadow = house.receiveShadow = true;
  pole.add(house, new THREE.Mesh(voxGeometry(glow, s, SHOP.x, 0, SHOP.z), new THREE.MeshBasicMaterial({ vertexColors: true })));
  for (let i = -HW - 2; i <= HW + 2; i += 2) poleBulbs.push([SHOP.x + i * s, (gable(i) + 0.4) * s, SHOP.z + 0.95, ((i + 14) / 2) % 7, i]);
  const sign = board("SANTA'S WORKSHOP", 4.9, 0.8, "#ffd84a");
  sign.position.set(SHOP.x, 3.35, SHOP.z + 0.35);
  pole.add(sign);
  const lamp = new THREE.PointLight("#ffb050", 30, 12, 1.6);   // the light from the open door
  lamp.position.set(SHOP.x, 1.8, SHOP.z + 1.6);
  pole.add(lamp);
  for (let i = 0; i < 6; i++) {
    const puff = new THREE.Mesh(cloudVox(2, 60 + i, 0.16), matVox);
    pole.add(puff); smoke.push(puff);
  }
  // the North Pole itself: red and white stripes, a gold ball, and its sign
  const pm = new Map(), ps = 0.2;
  for (let y = 0; y < 26; y++) for (let i = -2; i <= 2; i++) for (let k = -2; k <= 2; k++) if (Math.hypot(i, k) < 2.4) {
    const a = Math.atan2(k, i) / (Math.PI * 2);
    pm.set(`${i},${y},${k}`, colorOf(((y / 8 + a) % 1 + 1) % 1 < 0.5 ? "#e2343c" : "#ffffff"));
  }
  for (let y = 26; y < 33; y++) for (let i = -3; i <= 3; i++) for (let k = -3; k <= 3; k++) if (Math.hypot(i, y - 29, k) < 3.4) pm.set(`${i},${y},${k}`, colorOf("#ffd84a"));
  const stick = new THREE.Mesh(voxGeometry(pm, ps), matVox);
  stick.position.set(-7.0, 0, -2.4);
  stick.castShadow = true;
  const ns = board("NORTH POLE", 3.9, 0.95, "#ffffff");
  ns.position.set(-7.0, 3.5, -1.8);
  ns.rotation.z = 0.05;
  pole.add(stick, ns);
}
const lightsOn = (list, set) => {
  const mesh = new THREE.InstancedMesh(new THREE.BoxGeometry(0.2, 0.2, 0.2), new THREE.MeshBasicMaterial(), list.length), m = new THREE.Matrix4();
  list.forEach(([x, y, z], i) => { m.makeTranslation(x, y, z); mesh.setMatrixAt(i, m); mesh.setColorAt(i, colorOf(RAINBOW[0])); });
  set.add(mesh);
  return { list, mesh };
};
const twinkling = [lightsOn(bulbs, island), lightsOn(poleBulbs, pole)];

// ------------------------------------------------------------------ the rainbow arch, a band a colour (Santa's slide)
const bands = [];
const ARCH = { cx: 0, cy: -3, z: -18, r: 22.5 };
for (let b = 0; b < 7; b++) {
  const m = new Map(), r0 = 23 - b;
  for (let x = -24; x <= 24; x++) for (let y = 0; y <= 24; y++) {
    const r = Math.hypot(x, y);
    if (r >= r0 - 1 && r < r0) for (let z = 0; z < 2; z++) m.set(`${x},${y},${z}`, colorOf(RAINBOW[b]));
  }
  // snow on its top band
  if (b === 0) for (let x = -24; x <= 24; x++) for (let y = 0; y <= 24; y++) { const r = Math.hypot(x, y); if (r >= 23 && r < 23.6 && (x * 7 + y) % 3) m.set(`${x},${y + 0},${0}`, colorOf("#ffffff")); }
  const mat = new THREE.MeshLambertMaterial({ vertexColors: true, emissive: new THREE.Color(RAINBOW[b]), emissiveIntensity: 0.35 });
  const mesh = new THREE.Mesh(voxGeometry(m, 1, -0.5, ARCH.cy, ARCH.z - 1), mat);
  island.add(mesh);
  bands.push(mat);
}
// .. and the end of it that comes down at the North Pole (he rides up this one, to the left, and down the island's)
const poleBands = [], PARCH = { cx: S.POLE.foot[0] - 22.9, cy: -3, z: S.POLE.foot[2] };
for (let b = 0; b < 7; b++) {
  const m = new Map(), r0 = 23 - b;
  for (let x = -8; x <= 24; x++) for (let y = 3; y <= 24; y++) { const r = Math.hypot(x, y); if (r >= r0 - 1 && r < r0) for (let z = 0; z < 2; z++) m.set(`${x},${y},${z}`, colorOf(RAINBOW[b])); }
  const mat = new THREE.MeshLambertMaterial({ vertexColors: true, emissive: new THREE.Color(RAINBOW[b]), emissiveIntensity: 0.35, transparent: true, opacity: 0 });
  pole.add(new THREE.Mesh(voxGeometry(m, 1, PARCH.cx - 0.5, PARCH.cy, PARCH.z - 1), mat));
  poleBands.push(mat);
}
const archAt = (th, a = ARCH) => new THREE.Vector3(a.cx + Math.cos(th) * (ARCH.r + 0.6), a.cy + Math.sin(th) * (ARCH.r + 0.6), a.z);

// ------------------------------------------------------------------ the night sky, the moon, stars, clouds, falling snow
const skyU = { uT: { value: 0 }, uA: { value: 0 } };           // (uA: the northern lights, at the Pole)
const sky = new THREE.Mesh(new THREE.SphereGeometry(300, 32, 16), new THREE.ShaderMaterial({
  uniforms: skyU,
  side: THREE.BackSide, depthWrite: false, fog: false,
  vertexShader: "varying vec3 vP; void main(){ vP = normalize(position); gl_Position = projectionMatrix * modelViewMatrix * vec4(position,1.0); }",
  fragmentShader: `varying vec3 vP;
    uniform float uT, uA;
    vec3 curtain(float a, float y, float base, float ph, vec3 lo, vec3 hi){
      float d = y - base - 0.05 * sin(a * 3.0 + ph + uT * 0.25) - 0.025 * sin(a * 8.0 - ph - uT * 0.4);
      float ray = 0.6 + 0.4 * sin(a * 46.0 + 3.0 * sin(a * 7.0 + uT * 0.5) + ph);
      return mix(lo, hi, clamp(d * 4.5, 0.0, 1.0)) * smoothstep(-0.015, 0.02, d) * exp(-max(d, 0.0) * 7.0) * ray;
    }
    void main(){
      float h = clamp(vP.y * 1.6 + 0.15, 0.0, 1.0);
      vec3 c = mix(vec3(0.16,0.2,0.46), vec3(0.03,0.05,0.18), pow(h, 0.7));
      if (uA > 0.0) {
        float a = atan(vP.x, -vP.z);
        c += uA * (curtain(a, vP.y, 0.16, 0.0, vec3(0.2,0.85,0.55), vec3(0.5,0.25,0.8)) * 1.3 + curtain(a, vP.y, 0.30, 2.4, vec3(0.15,0.7,0.7), vec3(0.6,0.25,0.7)) * 0.9);
      }
      gl_FragColor = vec4(pow(c, vec3(2.2)), 1.0);
    }`,
}));
scene.add(sky);
const moon = new THREE.Mesh(new THREE.SphereGeometry(6, 20, 14), new THREE.MeshBasicMaterial({ color: "#fff6dc", fog: false }));
moon.position.set(48, 62, -170);
scene.add(moon);
{
  const R = rng(3), p = [];
  for (let i = 0; i < 900; i++) {
    const a = R() * Math.PI * 2, e = 0.08 + R() * 1.3, r = 250;
    p.push(Math.cos(a) * Math.cos(e) * r, Math.sin(e) * r, Math.sin(a) * Math.cos(e) * r);
  }
  const g = new THREE.BufferGeometry();
  g.setAttribute("position", new THREE.Float32BufferAttribute(p, 3));
  scene.add(new THREE.Points(g, new THREE.PointsMaterial({ color: "#ffffff", size: 2.4, sizeAttenuation: false, transparent: true, opacity: 0.85, depthWrite: false, fog: false })));
}
const clouds = [];
for (let i = 0; i < 7; i++) {
  const c = new THREE.Mesh(cloudVox(4 + (i % 3), 20 + i, 0.6), matVox);
  scene.add(c);
  clouds.push({ m: c, a: (i / 7) * Math.PI * 2 + 0.3, r: 40 + (i % 4) * 6, y: 16 + (i % 3) * 4 });
}
const FLAKES = 1400, flakeBase = [];
const flakes = (() => {
  const R = rng(77), p = new Float32Array(FLAKES * 3);
  for (let i = 0; i < FLAKES; i++) flakeBase.push([(R() - 0.5) * 46, R() * 24, (R() - 0.5) * 40 + 2, 0.6 + R() * 0.6, R() * 6]);
  const g = new THREE.BufferGeometry();
  g.setAttribute("position", new THREE.BufferAttribute(p, 3));
  const pts = new THREE.Points(g, new THREE.PointsMaterial({ color: "#ffffff", size: 0.14, transparent: true, opacity: 0.9, depthWrite: false }));
  scene.add(pts);
  return g;
})();

// ------------------------------------------------------------------ lights: moonlight, and a warm glow
const hemi = new THREE.HemisphereLight("#b8c8ff", "#5a6aa0", 1.25);
scene.add(hemi);
const moonL = new THREE.DirectionalLight("#dfe6ff", 1.7);
moonL.castShadow = true;
moonL.shadow.mapSize.set(2048, 2048);
Object.assign(moonL.shadow.camera, { left: -24, right: 24, top: 24, bottom: -24, near: 1, far: 120 });
moonL.shadow.bias = -0.0006;
moonL.shadow.normalBias = 0.02;
moonL.position.set(16, 30, 20);
scene.add(moonL, moonL.target);
const warm = new THREE.PointLight("#ffc07a", 40, 30, 1.6);
warm.position.set(0, 6, 6);
scene.add(warm);

// ------------------------------------------------------------------ the sack: full and lumpy, tied at the top (open while they sneak in)
const sack = new THREE.Group();
{
  const m = new Map(), s = 0.088, R = rng(4);
  for (let x = -10; x <= 10; x++) for (let y = 0; y <= 20; y++) for (let z = -10; z <= 10; z++) {
    const yy = (y - 8.5) / 9, r = 10 * Math.sqrt(Math.max(0, 1 - yy * yy)) * (y > 14 ? 0.85 : 1);
    if (Math.hypot(x, z) <= r + R() * 0.5) m.set(`${x},${y},${z}`, colorOf((x + y + z) & 1 ? "#b8322e" : "#c43a34"));
  }
  for (let x = -3; x <= 3; x++) for (let z = -3; z <= 3; z++) for (let y = 18; y <= 22; y++) if (Math.hypot(x, z) < 3.2 - (y - 18) * 0.3 + (y > 20 ? 1.4 : 0)) m.set(`${x},${y},${z}`, colorOf(y === 19 ? "#ffd84a" : "#a82a26"));
  const body = new THREE.Mesh(voxGeometry(m, s, -s / 2, 0, -s / 2), matVox);
  body.castShadow = body.receiveShadow = true;
  sack.add(body);
  const mouth = new THREE.Mesh(new THREE.CircleGeometry(0.5, 20), new THREE.MeshBasicMaterial({ color: "#2a0c12" }));
  mouth.rotation.x = -Math.PI / 2;
  mouth.position.y = 1.86;
  sack.add(mouth);
  sack.userData = { body, mouth };
  scene.add(sack);
}

// ------------------------------------------------------------------ the list Santa reads: the writing is on his side, and we see
// the plain back of it, with a red edge. It hangs to the snow, and the rest rolls out along it
const LIST_W = 1.0;
const list = new THREE.Group();
{
  const paint = (writing) => {
    const cv = document.createElement("canvas");
    cv.width = 64; cv.height = 256;
    const g = cv.getContext("2d");
    g.fillStyle = "#fff8e6"; g.fillRect(0, 0, 64, 256);
    g.fillStyle = "#d8434a"; g.fillRect(0, 0, 4, 256); g.fillRect(60, 0, 4, 256);
    g.fillStyle = "#6a5a86";
    if (writing) for (let y = 14; y < 256; y += 14) g.fillRect(10, y, 20 + ((y * 37) % 26), 4);
    const tex = new THREE.CanvasTexture(cv);
    tex.colorSpace = THREE.SRGBColorSpace;
    return new THREE.MeshLambertMaterial({ map: tex, emissiveMap: tex, emissive: "#ffffff", emissiveIntensity: 0.12 });
  };
  const back = paint(false), front = paint(true);
  const strip = () => {                            // hangs down from its top edge; +z (ours) is plain, -z (Santa's) has the writing
    const g = new THREE.Group(), ours = new THREE.Mesh(new THREE.PlaneGeometry(LIST_W, 1).translate(0, -0.5, 0), back);
    const his = new THREE.Mesh(new THREE.PlaneGeometry(LIST_W, 1).rotateY(Math.PI).translate(0, -0.5, -0.004), front);
    ours.castShadow = true;
    g.add(ours, his);
    return g;
  };
  const roll = () => { const m = new THREE.Mesh(new THREE.CylinderGeometry(0.11, 0.11, LIST_W + 0.12, 12), new THREE.MeshLambertMaterial({ color: "#efe2c4" })); m.rotation.z = Math.PI / 2; m.castShadow = true; return m; };
  const hang = strip(), floor = strip(), top = roll(), end = roll();
  floor.rotation.x = -Math.PI / 2;                 // (its -y runs out toward us, along the snow)
  list.add(hang, floor, top, end);
  list.userData = { hang, floor, end };
  scene.add(list);
}

// ------------------------------------------------------------------ the FM-1s: grey, six knobs, a screen with the friend on it, keys
function fm1Top(friend) {
  const cv = document.createElement("canvas");
  cv.width = 480; cv.height = 268;
  const g = cv.getContext("2d");
  const rr = (x, y, w, h, r, c) => { g.beginPath(); g.roundRect(x, y, w, h, r); g.fillStyle = c; g.fill(); };
  rr(0, 0, 480, 268, 18, "#5c5862");
  for (const [x, y] of [[34, 34], [78, 34], [34, 82], [78, 82], [318, 34], [362, 34], [406, 34], [450, 34]]) {
    g.beginPath(); g.arc(x, y, 15, 0, Math.PI * 2); g.fillStyle = "#2c2a30"; g.fill();
    g.beginPath(); g.arc(x, y, 11, 0, Math.PI * 2); g.fillStyle = "#77737e"; g.fill();
    g.fillStyle = "#e8e4ec"; g.fillRect(x - 1.5, y - 11, 3, 8);
  }
  rr(150, 8, 136, 120, 10, "#18161c");
  // the friend on the screen, as Rainbow mode shows it
  const p = PICS[friend], s = 2.2, ox = 218 - 24 * s, oy = 70 - 24 * s;
  rr(158, 16, 120, 104, 6, "#20304e");
  for (let y = 0; y < 48; y++) for (let x = 0; x < 48; x++) {
    const i = p.px.charCodeAt(y * 48 + x) - 48;
    if (!i) continue;
    g.fillStyle = p.pal[i - 1]; g.fillRect(ox + x * s, oy + y * s, s + 0.4, s + 0.4);
  }
  for (let k = 0; k < 6; k++) { g.fillStyle = RAINBOW[k]; g.fillRect(160 + k * 19.3, 112, 19.3, 6); }
  for (let i = 0; i < 6; i++) rr(306 + i * 29, 70, 24, 22, 5, "#4a4650");
  for (let i = 0; i < 6; i++) rr(306 + i * 29, 98, 24, 22, 5, i === 4 ? "#3a9a50" : "#4a4650");
  rr(16, 140, 448, 118, 14, "#4a3c46");
  for (let i = 0; i < 16; i++) rr(22 + i * 27.6, 196, 22, 56, 9, "#6a5864");
  [0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14].forEach((i) => rr(36 + i * 27.6, 146, 20, 44, 8, "#6a5864"));
  const tex = new THREE.CanvasTexture(cv);
  tex.colorSpace = THREE.SRGBColorSpace;
  tex.anisotropy = 4;
  return tex;
}
const fm1s = S.SLEEPERS.map((who) => {
  const top = fm1Top(who), side = new THREE.MeshLambertMaterial({ color: "#4e4a54" });
  const mats = [side, side, new THREE.MeshLambertMaterial({ map: top, emissiveMap: top, emissive: "#ffffff", emissiveIntensity: 0.22 }), side, side, side];
  const m = new THREE.Mesh(new THREE.BoxGeometry(2.3, 0.24, 1.28), mats);
  m.castShadow = true;
  m.visible = false;
  scene.add(m);
  return m;
});

// ------------------------------------------------------------------ titles, notes, Zs, confetti, bubbles, the band, credits
const matSign = new THREE.MeshLambertMaterial({ vertexColors: true });
matSign.onBeforeCompile = (sh) => {
  sh.fragmentShader = sh.fragmentShader.replace("#include <emissivemap_fragment>", "#include <emissivemap_fragment>\ntotalEmissiveRadiance += vColor.rgb * 0.55;");
};
const lettersOf = (text, s) => [...text].map((ch, i) => {
  if (ch === " ") return null;
  const m = voxLetter(ch, RAINBOW[[...text].slice(0, i).filter((c) => c !== " ").length % 7], s, matSign);
  scene.add(m);
  return m;
});
const title = lettersOf(S.TITLE.text, 0.32), merry = lettersOf(S.MERRY.text, 0.32);
const zs = S.SLEEPERS.map(() => [0, 1].map(() => { const m = voxLetter("Z", "#cfe0ff", 0.055, matSign); scene.add(m); return m; }));
const lineEnd = (l) => l.t + Math.max(...l.notes.map(([d, , len]) => d + len));
const NOTES = [];
for (const l of S.LINES) for (const [d, n, len] of l.notes) NOTES.push({ t: l.t + d, len, who: l.who, m: S.midi(n), tag: l.tag, bubble: l.bubble });
NOTES.sort((a, b) => a.t - b.t);
const QUIET = new Set(["title", "enter", "hop", "pop", "out"]);   // (sounds, not singing: no notes float up, no open mouth)
const notePool = [];
for (let i = 0; i < 48; i++) {
  const m = new THREE.Mesh(noteMesh(0), new THREE.MeshLambertMaterial({ vertexColors: true, transparent: true, emissive: "#ffffff", emissiveIntensity: 0.25 }));
  m.visible = false; scene.add(m); notePool.push(m);
}
const CONF_N = 360;
const confetti = new THREE.InstancedMesh(new THREE.BoxGeometry(0.16, 0.16, 0.03), new THREE.MeshLambertMaterial({ emissive: "#ffffff", emissiveIntensity: 0.3 }), CONF_N);
confetti.instanceMatrix.setUsage(THREE.DynamicDrawUsage);
for (let i = 0; i < CONF_N; i++) confetti.setColorAt(i, colorOf(RAINBOW[i % 7]));
scene.add(confetti);
const BURSTS = [{ t: S.SPIN + 0.1, at: [6.6, 2.4, -1.0], n: 100, seed: 1, k: 0.6 }, { t: S.SONG_END - 4 * S.SONG.q, at: [0, 3, 6], n: 220, seed: 2 }];
const bubbles = bubbleSystem(scene, { midi: S.midi, lineEnd });
const hud = new THREE.Scene(), hudCam = new THREE.OrthographicCamera(0, W, H, 0, -1, 1);
const fadeMat = new THREE.MeshBasicMaterial({ color: "#000000", transparent: true, opacity: 0 });
const fader = new THREE.Mesh(new THREE.PlaneGeometry(W, H), fadeMat);
fader.position.set(W / 2, H / 2, 0.6);
const band = bandSystem(hud, W, H);
// the credit reel: plum, the toy's letters, a rainbow stripe, and the Christmas friends along the bottom
const credits = (() => {
  const cv = document.createElement("canvas");
  cv.width = W; cv.height = H;
  const g = cv.getContext("2d");
  g.fillStyle = "#241830"; g.fillRect(0, 0, W, H);
  const unit = H / 100;
  let y = H * 0.12;
  for (const [size, text] of S.CREDIT_LINES) {
    const s = Math.max(2, Math.round(size * unit * 0.62)), tw = (text.length * 6 - 1) * s;
    if (text) drawLetters(g, text, (W - tw) / 2, y, s, size > 1 ? "#ffd84a" : "#ffffff");
    y += 7 * s + size * unit * 1.6 + unit * 1.2;
  }
  RAINBOW.slice(0, 6).forEach((c, i) => { g.fillStyle = c; g.fillRect(W * 0.3 + i * W * 0.4 / 6, y, W * 0.4 / 6 + 1, unit * 0.9); });
  const ps = Math.max(2, Math.floor(H / 260)), row = S.HOLIDAY.length, top = Math.min(H - 54 * ps, y + unit * 5);
  S.HOLIDAY.forEach((k, i) => {
    const p = PICS[k], ox = W / 2 + (i - (row - 1) / 2) * 56 * ps - 24 * ps, oy = top;
    for (let yy = 0; yy < 48; yy++) for (let xx = 0; xx < 48; xx++) {
      const c = p.px.charCodeAt(yy * 48 + xx) - 48;
      if (c) { g.fillStyle = p.pal[c - 1]; g.fillRect(ox + xx * ps, oy + yy * ps, ps, ps); }
    }
  });
  const tex = new THREE.CanvasTexture(cv);
  tex.colorSpace = THREE.SRGBColorSpace;
  const mat = new THREE.MeshBasicMaterial({ map: tex, transparent: true, opacity: 0 });
  const m = new THREE.Mesh(new THREE.PlaneGeometry(W, H), mat);
  m.position.set(W / 2, H / 2, 0.5);
  hud.add(m);
  return mat;
})();
hud.add(fader);

// ------------------------------------------------------------------ where each one is, and how it moves
const sounding = (who, t) => NOTES.some((e) => e.who === who && !QUIET.has(e.tag) && t >= e.t && t < e.t + e.len);
function kick(who, t, len = 0.26) { let k = 0; for (const e of NOTES) { if (e.t > t) break; if (e.who === who && !QUIET.has(e.tag)) k = Math.max(k, bump(t - e.t, len)); } return k; }
const SLEEP_SPOT = (i) => V3(S.CAST[S.SLEEPERS[i]].pos).add(V3([0.9, 0, -2.0]));
const SACK_DOWN2 = V3([6.4, 0, -1.2]);            // where the empty sack goes down
const SANTA_SONG = V3([0, 0, -1.6]);

function santaPos(t) {
  const home = V3(S.CAST.SANTA.pos);
  let rotY = 0, rotZ = 0, walk = 0;
  if (t < S.CUT) {                                  // the North Pole
    const at = V3(S.POLE.santa), foot = archAt(0.14, PARCH);
    if (t < S.RIDE.t0) return { vis: true, pos: at, rotY: -0.35 * ease(S.LIST.t0, S.LIST.t0 + 0.5, t) * (1 - ease(S.LIFT - 0.3, S.LIFT, t)), rotZ: 0, walk: 0 };
    if (t < S.RIDE.up) {                            // to the rainbow's foot, and a hop onto it
      const u = (t - S.RIDE.t0) / (S.RIDE.up - S.RIDE.t0), pos = new THREE.Vector3().lerpVectors(at, foot, smooth(u));
      pos.y = foot.y * smooth((u - 0.75) / 0.25) + bump(u - 0.75, 0.25) * 1.0;
      return { vis: true, pos, rotY: -0.3, rotZ: 0, walk: u < 0.75 ? 1 : 0 };
    }
    const u = (t - S.RIDE.up) / (S.CUT - S.RIDE.up), th = lerp(0.14, 1.2, u * u * (1.6 - 0.6 * u));   // up it, faster and faster
    return { vis: true, pos: archAt(th, PARCH), rotY: -0.3, rotZ: -(Math.PI / 2 - th) * 0.35, walk: 0, slide: true };
  }
  const sl = S.SLIDE.t0, a0 = Math.PI / 2 + 0.02, a1 = 0.55;
  const end = archAt(Math.PI - a1);
  if (t < sl + 2.0) {                               // down the left of the rainbow, faster and faster
    const u = (t - sl) / 2.0, th = Math.PI - lerp(a0, a1, u * u);
    return { vis: true, pos: archAt(th), rotY: 0.3, rotZ: -(Math.PI / 2 - (Math.PI - th)) * 0.8, walk: 0, slide: true };
  }
  if (t < S.SLIDE.t1) {                             // off the end, a jump, and down onto the snow
    const u = (t - sl - 2.0) / (S.SLIDE.t1 - sl - 2.0), pos = new THREE.Vector3().lerpVectors(end, home, smooth(u));
    pos.y += Math.sin(u * Math.PI) * 4;
    return { vis: true, pos, rotY: 0, rotZ: (1 - u) * 0.6 - Math.sin(u * Math.PI * 2) * 0.2, walk: 0, land: S.SLIDE.t1 };
  }
  let pos = home.clone();
  if (t < S.DELIVER.t0) {
    return { vis: true, pos, rotY, rotZ, walk, land: S.SLIDE.t1 };
  }
  // the deliveries: to each sleeper in turn
  const n = S.SLEEPERS.length;
  for (let i = 0; i <= n; i++) {
    const t0 = i < n ? S.deliverAt(i) : S.EMPTY - 0.9, from = i === 0 ? home : SLEEP_SPOT(i - 1), to = i < n ? SLEEP_SPOT(i) : V3([8.0, 0, -2.6]);
    const nxt = i < n - 1 ? S.deliverAt(i + 1) : i === n - 1 ? S.EMPTY - 0.9 : Infinity;
    if (t >= t0 && t < nxt) {
      const u = clamp((t - t0) / 0.9, 0, 1);
      pos = new THREE.Vector3().lerpVectors(from, to, smooth(u));
      walk = u > 0 && u < 1 ? 1 : 0;
      rotY = walk ? Math.sign(to.x - from.x) * 0.5 : 0;
      break;
    }
  }
  if (t >= S.SPIN + 0.9) {                          // to the middle, behind everyone, for the song
    const from = V3([8.0, 0, -2.6]), u = clamp((t - S.SPIN - 0.9) / 1.6, 0, 1);
    pos = new THREE.Vector3().lerpVectors(from, SANTA_SONG, smooth(u));
    walk = u > 0 && u < 1 ? 1 : 0;
    rotY = walk ? -0.5 : 0;
  }
  if (t > S.EMPTY && t < S.SPIN + 0.6) rotZ = -0.3 * ease(S.EMPTY, S.EMPTY + 0.4, t) * (1 - ease(S.SPIN - 0.2, S.SPIN + 0.3, t));   // (he peers in)
  return { vis: true, pos, rotY, rotZ, walk };
}

const packAt = (i) => S.PACKING.t0 + i * S.PACKING.step, PACK_FLY = 0.75;
// how many are in the sack: friends and FM-1s
function sackState(t, sp) {
  let friendsIn = 0;
  S.HOLIDAY.forEach((k, i) => { if (t > S.sneakAt(i) + 1.85 && t < S.SPIN + i * 0.16) friendsIn++; });
  let out = 0;
  S.SLEEPERS.forEach((k, i) => { if (t > S.deliverAt(i) + 1.05) out++; });
  const packed = S.SLEEPERS.filter((k, i) => t > packAt(i) + PACK_FLY).length;   // (the FM-1s in it so far)
  const full = (0.85 + 0.03 * friendsIn + 0.05 * (packed - out) * (t < S.SPIN + 1.2 ? 1 : 0)) * (t > S.SPIN + 0.4 ? 0.8 : 1);
  // where: down by him at the Pole, on his shoulder for the ride and the deliveries, then down again
  const back = sp.pos.clone().add(new THREE.Vector3(1.0, 1.4, -0.9)), down1 = V3(S.POLE.sack);
  let pos;
  if (t < S.LIFT) pos = down1;
  else if (t < S.EMPTY) pos = new THREE.Vector3().lerpVectors(down1, back, smooth((t - S.LIFT - 0.4) / 0.7));
  else pos = new THREE.Vector3().lerpVectors(back, SACK_DOWN2, smooth((t - S.EMPTY) / 0.4));
  if (t >= S.SPIN + 0.9) pos = SACK_DOWN2.clone();
  let wig = 0;
  S.HOLIDAY.forEach((k, i) => { wig += bump(t - S.sneakAt(i) - 1.85, 0.5) * 0.18; });
  wig += (t > S.EMPTY + 0.8 && t < S.SPIN + 1.2 ? Math.sin(t * 30) * 0.12 : 0);
  S.SLEEPERS.forEach((k, i) => { wig += bump(t - packAt(i) - PACK_FLY, 0.3) * 0.1; });
  if (t > S.LIFT && t < S.LIFT + 1.4) wig += Math.sin(t * 18) * 0.06 * (1 - (t - S.LIFT) / 1.4);   // (heavy!)
  return { pos, full, wig, open: t < S.LIFT + 0.2 || t > S.EMPTY + 0.2 };
}

function pose(key, t) {
  const f = friends[key], c = f.c, pos = V3(c.pos);
  let rotY = 0, rotZ = 0, sx = 1, sy = 1, asleep = false;
  const ph = (key.charCodeAt(5 % key.length) * 0.37 + key.length) % 6;
  if (key === "SANTA") {
    const sp = santaPos(t);
    if (!sp.vis) return { vis: false };
    pos.copy(sp.pos); rotY = sp.rotY; rotZ = sp.rotZ;
    if (sp.walk) { pos.y += Math.abs(Math.sin(t * 9)) * 0.18; rotZ += Math.sin(t * 9) * 0.06; }
    if (sp.land) { const k = bump(t - sp.land, 0.35); sy *= 1 - 0.25 * k; sx *= 1 + 0.2 * k; }
    if (t > S.LIFT && t < S.LIFT + 0.8) { const k = bump(t - S.LIFT, 0.8); sy *= 1 - 0.12 * k; }
    rotZ += Math.sin(t * 7) * 0.08 * (bump(t - S.SONG_END - 0.6, 1.6));
  } else if (S.SLEEPERS.includes(key)) {
    const i = S.SLEEPERS.indexOf(key), wake = S.deliverAt(i) + 1.8;
    if (t < S.CUT) return { vis: false };           // (on the island)
    asleep = t < wake;
    if (asleep) { sy *= 1 + Math.sin(t * 1.6 + ph) * 0.03; rotZ = 0.12 * Math.sin(ph); }
    else {
      pos.y += bump(t - wake, 0.45) * 0.9;
      if (t > S.SONG.t0 && t < S.SONG_END) { const b = (t - S.SONG.t0) / S.SONG.q; rotZ += Math.sin(b * Math.PI / 2 + ph) * 0.1; }
    }
  } else {                                           // the Christmas friends
    const i = S.HOLIDAY.indexOf(key), t0 = S.sneakAt(i), age = t - t0;
    const sk = V3(S.POLE.sack), start = V3(S.POLE.door), edge = sk.clone().add(V3([1.4, 0, 0.5]));   // (from the workshop's door)
    const outT = S.SPIN + i * 0.16;
    if (age < 0) return { vis: false };
    if (t < outT && age > 1.85) return { vis: false };
    if (age <= 1.85) {
      if (age < 1.3) {                               // tiptoe, little hops
        const u = clamp(age / 1.2, 0, 1);
        pos.lerpVectors(start, edge, smooth(u));
        pos.y = Math.abs(Math.sin(age * Math.PI * 3)) * 0.25 * (u < 1 ? 1 : 0);
        if (key === "XMAS_SNOWY_OWL") pos.y += 0.8 * Math.sin(u * Math.PI) + 0.3;
      } else {                                       // .. and in
        const u = clamp((age - 1.3) / 0.55, 0, 1), top = sk.clone().add(V3([0, 1.8, 0]));
        pos.lerpVectors(edge, top, u);
        pos.y = lerp(0, 1.2, u) + Math.sin(u * Math.PI) * 2.0;
        sx = sy = 1 - 0.75 * u * u;
        rotZ = u * 0.8;
      }
      if (age < 0.3) sx = sy = backOut(age / 0.3);
      return { vis: true, pos, rotY, rotZ, sx, sy };
    }
    // out of the sack, spinning, and into their row
    const ou = clamp((t - outT) / 1.3, 0, 1), from = SACK_DOWN2.clone().add(V3([0, 2.0, 0]));
    if (ou < 1) {
      pos.lerpVectors(from, V3(c.pos), smooth(ou));
      pos.y = lerp(2.0, 0, ou) + Math.sin(ou * Math.PI) * 4.2;
      rotY = smooth(ou) * Math.PI * 6;
      sx = sy = lerp(0.3, 1, Math.min(1, ou * 3));
      return { vis: true, pos, rotY, rotZ, sx, sy };
    }
    const k = bump(t - outT - 1.3, 0.35); sy *= 1 - 0.3 * k; sx *= 1 + 0.25 * k;
    if (t > S.SONG.t0 && t < S.SONG_END + 0.4) {    // a bounce on each beat
      const b = (t - S.SONG.t0) / S.SONG.q, fb = b - Math.floor(b);
      pos.y += Math.pow(Math.sin(fb * Math.PI), 1.5) * 0.28;
      rotZ += Math.sin(b * Math.PI / 2 + ph) * 0.1;
    }
    pos.y += bump(t - S.SONG_END + 4 * S.SONG.q, 0.6) * 1.2;
  }
  sy *= 1 + Math.sin(t * 2.2 + ph) * 0.018;
  const k = kick(key, t);
  pos.y += k * 0.25; sy *= 1 + k * 0.06;
  // face the camera a little, so nobody looks thin from the side
  const cm = camAt(t);
  rotY += clamp(Math.atan2(cm.p.x - pos.x, cm.p.z - pos.z), -0.9, 0.9) * 0.55;
  return { vis: true, pos, rotY, rotZ, sx, sy, asleep };
}

// ------------------------------------------------------------------ the camera
function keyCam(t) {
  const K = S.CAM;
  let i = 0;
  while (i < K.length - 2 && t >= K[i + 1][0]) i++;
  const u = smooth((t - K[i][0]) / (K[i + 1][0] - K[i][0])), a = K[i], b = K[i + 1];
  return { p: new THREE.Vector3().lerpVectors(V3(a[1]), V3(b[1]), u), l: new THREE.Vector3().lerpVectors(V3(a[2]), V3(b[2]), u) };
}
function camAt(t) {
  const k = keyCam(t), w = ease(S.DELIVER.t0 - 1.2, S.DELIVER.t0 + 0.3, t) * (1 - ease(S.EMPTY - 0.4, S.EMPTY + 0.6, t));
  if (w <= 0) return k;
  // the deliveries: along with Santa, a step ahead of him (averaged a little, so it glides)
  const sp = new THREE.Vector3();
  for (let j = -4; j <= 4; j++) { const s = santaPos(t + j * 0.15); sp.add(s.vis ? s.pos : V3(S.CAST.SANTA.pos)); }
  sp.multiplyScalar(1 / 9);
  const p = sp.clone().add(V3([0.6, 6.2, 9.6])), l = sp.clone().add(V3([-0.4, 1.4, 2.0]));
  return { p: k.p.lerp(p, w), l: k.l.lerp(l, w) };
}

// ------------------------------------------------------------------ one frame
const tmpM = new THREE.Matrix4(), tmpQ = new THREE.Quaternion(), tmpE = new THREE.Euler(), tmpV = new THREE.Vector3(), tmpS = new THREE.Vector3(), tmpC = new THREE.Color();
window.renderAt = (t) => {
  const c = camAt(t);
  camera.position.copy(c.p); camera.lookAt(c.l); camera.updateMatrixWorld();
  for (const cl of clouds) { const a = cl.a + t * 0.006; cl.m.position.set(Math.cos(a) * cl.r, cl.y, Math.sin(a) * cl.r - 20); }
  glowU.uT.value = t;
  const north = t < S.CUT;                          // which set
  pole.visible = north; island.visible = !north;
  skyU.uT.value = t; skyU.uA.value = north ? 1 : 0;
  poleBands.forEach((m, i) => {                     // the rainbow comes down as he lifts the sack, a colour at a time
    m.opacity = ease(S.RIDE.t0 - 0.5 + i * 0.1, S.RIDE.t0 + 0.2 + i * 0.1, t);
    m.visible = m.opacity > 0.01;
    m.emissiveIntensity = 0.35 + 0.6 * bump(t - S.RIDE.t0 + 0.4 - i * 0.1, 1.2) + 0.4 * bump(t - S.RIDE.up, 2.2);
  });
  smoke.forEach((m, i) => {
    const a = (t * 0.22 + i / smoke.length) % 1;
    m.position.set(SHOP.x + 1.9 + a * a * 1.6 + Math.sin(a * 5 + i) * 0.2, 8.2 + a * 4.0, SHOP.z - 2.2);
    m.scale.setScalar(Math.sin(Math.min(1, a * 1.15) * Math.PI) * (0.6 + a) + 0.001);
  });
  bands.forEach((m, i) => { m.emissiveIntensity = 0.35 + 0.5 * bump(t - S.SLIDE.t0 - (6 - i) * 0.06, 2.2) + 0.9 * bump(t - S.SONG_END + 4 * S.SONG.q, 2); });
  // the falling snow
  {
    const p = flakes.attributes.position.array;
    flakeBase.forEach(([x, y, z, v, ph], i) => {
      const yy = ((y - t * v) % 24 + 24) % 24;
      p[i * 3] = x + Math.sin(t * 0.7 + ph) * 0.4; p[i * 3 + 1] = yy - 1; p[i * 3 + 2] = z + Math.cos(t * 0.5 + ph) * 0.3;
    });
    flakes.attributes.position.needsUpdate = true;
  }
  // the pines' lights twinkle
  for (const { list: ls, mesh } of twinkling) {
    ls.forEach(([, , , ci, ph], i) => {
      const k = 0.55 + 0.45 * Math.sin(t * 2.4 + ph);
      mesh.setColorAt(i, tmpC.copy(colorOf(RAINBOW[ci])).multiplyScalar(0.5 + 0.7 * k));
    });
    mesh.instanceColor.needsUpdate = true;
  }
  // titles
  title.forEach((m, i) => {
    if (!m) return;
    const n = title.length, age = t - S.TITLE.t0 - i * S.TITLE.step, away = smooth((t - S.TITLE.out - i * 0.03) / 1.2);
    m.visible = age > 0 && away < 1;
    if (!m.visible) return;
    m.position.set((i - (n - 1) / 2) * 2.0, 10.4 - Math.pow((i - (n - 1) / 2) / ((n - 1) / 2), 2) * 1.4 + Math.sin(t * 2 + i) * 0.14 + away * 14, 0);
    m.rotation.set(0, Math.sin(t * 1.3 + i * 0.6) * 0.18, 0);
    m.scale.setScalar(backOut(age / 0.45) * (1 + bump(age, 0.3) * 0.3));
  });
  merry.forEach((m, i) => {
    if (!m) return;
    const n = merry.length, age = t - S.MERRY.t0 - i * 0.1;
    m.visible = age > 0;
    if (!m.visible) return;
    m.position.set((i - (n - 1) / 2) * 1.85, 9.8 - Math.pow((i - (n - 1) / 2) / ((n - 1) / 2), 2) * 1.2 + Math.sin(t * 1.6 + i) * 0.14, 0);
    m.rotation.set(0, Math.sin(t + i) * 0.15, 0);
    m.scale.setScalar(backOut(age / 0.5));
  });
  // Santa, the sack and his list
  const sp = santaPos(t), ss = sackState(t, sp);
  for (const key of Object.keys(friends)) {
    const f = friends[key], p = pose(key, t);
    f.root.visible = p.vis;
    if (!p.vis) continue;
    f.root.position.copy(p.pos);
    f.root.rotation.set(0, p.rotY, 0);
    f.body.rotation.set(0, 0, p.rotZ);
    const base = key === "SANTA" ? 1.25 : 1;
    f.body.scale.set(p.sx * base, p.sy * base, base * (p.sx + p.sy) / 2);
    f.lids.visible = p.asleep || ((t + f.blinkPh) % f.blinkPer) < 0.14;
    const sing = sounding(key, t), wide = sing && kick(key, t, 0.15) > 0;
    f.mouths[0].visible = sing && !wide;
    f.mouths[1].visible = sing && wide;
  }
  sack.position.copy(ss.pos);
  sack.scale.set(ss.full * (1 + ss.wig), ss.full * (1 - ss.wig * 0.6), ss.full * (1 + ss.wig));
  sack.rotation.set(0, 0, Math.sin(t * 23) * ss.wig * 0.6 + (t > S.LIFT + 0.4 && t < S.EMPTY ? 0.35 : 0));
  sack.userData.mouth.visible = ss.open;
  {
    const on = ease(S.LIST.t0, S.LIST.t0 + 0.4, t) * (1 - ease(S.LIFT - 0.5, S.LIFT, t)), f = friends.SANTA;
    list.visible = on > 0.01 && f.root.visible;
    if (list.visible) {
      const ry = f.root.rotation.y, up = f.height * 0.5;
      list.position.copy(f.root.position).add(new THREE.Vector3(-0.1, up, 1.0).applyAxisAngle(new THREE.Vector3(0, 1, 0), ry));
      list.rotation.set(0, ry, 0);
      const { hang, floor, end } = list.userData, len = on * (0.7 + 3.4 * ease(S.LIST.t0 + 0.4, S.LIST.t0 + 3.0, t)), h = Math.min(len, up - 0.06), rest = len - h;
      hang.scale.set(1, h, 1);
      floor.visible = rest > 0.01;
      floor.position.set(0, -h, 0); floor.scale.set(1, Math.max(rest, 0.01), 1);
      end.position.set(0, -h + (rest > 0 ? 0.08 : 0), rest);
      list.scale.setScalar(on);
    }
  }
  // the FM-1s: out of the sack in an arc, down in front of each sleeper
  fm1s.forEach((m, i) => {
    const t0 = S.deliverAt(i) + 1.05, age = t - t0;
    const pu = (t - packAt(i)) / PACK_FLY;           // .. and into it, at the Pole, from the workshop's door
    m.visible = age > 0 || (pu > 0 && pu < 1);
    if (!m.visible) return;
    if (age <= 0) {
      m.position.lerpVectors(V3(S.POLE.door).add(V3([0, 1.0, 0])), V3(S.POLE.sack).add(V3([0, 1.7, 0])), pu);
      m.position.y += Math.sin(pu * Math.PI) * 2.0;
      m.rotation.set(0.95 + Math.sin(pu * 9) * 0.15, 0, 0.35 - pu * 0.7);   // (their screens toward us)
      m.scale.setScalar(Math.min(1, pu * 4) * (1 - 0.6 * smooth((pu - 0.6) / 0.4)));
      return;
    }
    const to = V3(S.CAST[S.SLEEPERS[i]].pos).add(V3([0, 0.12, 1.5])), from = ss.pos.clone().add(V3([0, 1.6, 0]));
    const u = clamp(age / 0.75, 0, 1);
    if (u < 1) {
      m.position.lerpVectors(from, to, u);
      m.position.y += Math.sin(u * Math.PI) * 2.2;
      m.rotation.set((1 - u) * Math.PI * 2, 0, 0);
      m.scale.setScalar(lerp(0.4, 1, Math.min(1, u * 2)));
    } else {
      m.position.copy(to); m.position.y += bump(age - 0.75, 0.25) * 0.15;
      m.rotation.set(-0.12, 0, 0); m.scale.setScalar(1);
    }
  });
  // Zs over the sleepers
  zs.forEach((pair, i) => {
    const f = friends[S.SLEEPERS[i]], here = ease(S.deliverAt(i) - 0.3, S.deliverAt(i), t), awake = here >= 1;   // (they stop as Santa comes)
    pair.forEach((m, j) => {
      const a = ((t * 0.5 + j * 0.5 + i * 0.13) % 1);
      m.visible = !awake && f.root.visible;
      if (!m.visible) return;
      m.position.set(f.root.position.x + Math.sin(a * 5) * 0.2,   // (straight up: Santa stands between two sleepers)
         f.height + 0.3 + a * 1.4, f.root.position.z);
      m.scale.setScalar(Math.sin(a * Math.PI) * (1 + a) * (1 - here) + 0.001);
      m.rotation.set(0, 0, 0.2);
    });
  });
  // notes floating up from whoever sings or plays
  let pi = 0;
  for (const e of NOTES) {
    if (e.t > t) break;
    const age = t - e.t;
    if (age > 2 || pi >= notePool.length || QUIET.has(e.tag) || (e.tag === "all" && !e.bubble)) continue;   // (all together: one singer's notes)
    const f = friends[e.who];
    if (!f.root.visible) continue;
    const m = notePool[pi++], p = f.root.position, side = (rng(Math.round(e.t * 1000) + e.who.length)() - 0.5) * 1.6;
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
  const active = S.LINES.filter((l) => l.bubble && !QUIET.has(l.tag) && friends[l.who].root.visible && t >= l.t - 0.1 && t < lineEnd(l) + 1.0)
    .filter((l, i, a) => !a.some((m) => m !== l && m.who === l.who && m.t > l.t));
  bubbles(t, active, (l) => ({ pos: friends[l.who].root.position, height: friends[l.who].height }), camera);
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
