#!/usr/bin/env python3
"""The wide videos' pictures (1920 x 1080), from record_wide.mjs and capture_pages.js. In the recording's folder:
  python3 compose_wide.py still DEVICE.png SECONDS OUT.png
  python3 compose_wide.py video DEVICE.png OUT.mp4 [FROM_S TO_S]     (sound: audio_mixed.wav)
  python3 compose_wide.py credits OUT.mp4 SECONDS TITLE LINE ...     (a silent credit reel; a line of its own per LINE)
DEVICE.png: the browser version's FM-1, wide and switched on (web/emu/index.html's #device, at 2x)."""
import json, math, subprocess, sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "web")]
W, H = 1920, 1080
BG, PANEL, INK, SOFT, DIM, GOLD, TEAL = (36, 24, 48), (47, 32, 64), (255, 255, 255), (214, 196, 236), (176, 156, 203), (255, 216, 46), (63, 224, 197)
BOW = [(236, 52, 64), (255, 140, 30), (255, 216, 46), (80, 200, 90), (56, 128, 244), (150, 88, 226)]
SITE = "joshbartlettband-web.github.io/felucca-rainbow"


def font(size, w=b"Bold"):
    f = ImageFont.truetype(str(ROOT / "assets" / "fonts" / "InterTight[wght].ttf"), size); f.set_variation_by_name(w); return f


T0, T1, T2, T3, TB = font(110, b"ExtraBold"), font(62, b"ExtraBold"), font(38, b"Medium"), font(28, b"SemiBold"), font(30, b"ExtraBold")
DX, DY, K = 60, 290, 1.0                                          # the FM-1, in web/emu/index.html's units (1000 x 624)
SX, SY = 1130, 220                                                # its screen again, at 3x
GX, GY, GDX, GDY = 582, 174, 63, 62
OCT = {12: (60, 258, 90, 34), 13: (170, 258, 90, 34)}
KNOB = {2: (105, 205, 24), 3: (610, 100, 22)}
NAME = {2: "PRESETS", 3: "KNOB 1", 12: "OCT-", 13: "OCT+"}
WHITE = [0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26]
BLACK, AFTER = [1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25], [0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14]
PITCH = (928 - 24) / 16
KW, KH = PITCH * 0.78, 256 * 0.425
KEYS = {k: (48 + (i + 0.5) * PITCH, 332 + 192) for i, k in enumerate(WHITE)} | {k: (48 + (a + 1) * PITCH, 332 + 64) for k, a in zip(BLACK, AFTER)}
P = lambda x, y: (DX + x * K, DY + y * K)
smooth = lambda u: (lambda v: v * v * (3 - 2 * v))(max(0.0, min(1.0, u)))
mix = lambda a, b, u: tuple(round(a[i] + (b[i] - a[i]) * u) for i in range(3))


def base():
    im = Image.new("RGB", (W, H), BG); d = ImageDraw.Draw(im)
    for i, c in enumerate(BOW):
        d.rectangle([i * W // 6, 0, (i + 1) * W // 6, 13], fill=c)
    return im


def cursor(d, x, y, down):
    if down:
        d.ellipse([x - 34, y - 34, x + 34, y + 34], outline=GOLD, width=7)
    pts = [(0, 0), (0, 40), (10, 31), (17, 47), (25, 43), (18, 28), (31, 28)]
    d.polygon([(x + a * 1.15, y + b * 1.15) for a, b in pts], fill=(255, 255, 255), outline=(20, 12, 28), width=3)


class Film:
    def __init__(self, device):
        import make_friends_pages as mp
        self.m = json.load(open("captions.json"))
        self.spots = json.load(open("pages.json")) if Path("pages.json").exists() else {}
        dev = Image.open(device).convert("RGB").resize((round(1000 * K), round(624 * K)), Image.LANCZOS)
        mask = Image.new("L", (dev.width * 2, dev.height * 2), 0)
        ImageDraw.Draw(mask).rounded_rectangle([0, 0, mask.width - 1, mask.height - 1], 84, fill=255)
        self.dev, self.mask = dev, mask.resize(dev.size, Image.LANCZOS)
        fr, _, _ = mp.friends()
        self.pack_pics, self.own = {}, [f["im"] for f in fr if not f["pack"]]
        for f in fr:
            if f["pack"]:
                self.pack_pics.setdefault(f["pack"], []).append((f["show"], f["im"].resize((192, 192), Image.NEAREST)))
        self.raw = open("frames.rgb", "rb")

    def at(self, f):
        m, t = self.m, f * 1000 / self.m["fps"]
        sc = [s for s in m["scenes"] if s["t0"] <= t][-1]
        n, a = m["scenes"].index(sc), smooth((t - sc["t0"]) / 300)
        im = base(); d = ImageDraw.Draw(im)
        self.raw.seek(f * 172800); scr = Image.frombytes("RGB", (240, 240), self.raw.read(172800))
        if sc["kind"] in ("toy", "pack", "page"):
            d.text((W // 2, 82), sc["title"], font=T1, fill=mix(BG, GOLD, a), anchor="mm")
            d.text((W // 2, 150), sc["sub"], font=T2, fill=mix(BG, SOFT, a), anchor="mm")
        getattr(self, sc["kind"])(im, d, sc, n, f, t, scr, a)
        return im

    def screen(self, im, d, scr):
        d.rounded_rectangle([SX - 18, SY - 18, SX + 738, SY + 738], 34, fill=(11, 11, 12))
        im.paste(scr.resize((720, 720), Image.NEAREST), (SX, SY))

    def toy(self, im, d, sc, n, f, t, scr, a):
        im.paste(self.dev, (DX, DY), self.mask); self.screen(im, d, scr)
        im.paste(scr, tuple(round(v) for v in P(300, 52)))
        d = ImageDraw.Draw(im, "RGBA"); held, lit, btn = self.m["state"][f]
        for k, (x, y) in KEYS.items():
            if (held >> k) & 1:
                d.rounded_rectangle([*P(x - KW / 2, y - KH / 2), *P(x + KW / 2, y + KH / 2)], KW / 2, fill=(255, 216, 46, 170), outline=GOLD, width=5)
        say = None
        for t0, t1, _, b, verb in self.m["cues"]:
            if t0 <= t < t1:
                x, y, w, h = OCT[b]; on = (btn >> b) & 1
                d.rounded_rectangle([*P(x - 5, y - 5), *P(x + w + 5, y + h + 5)], 12, fill=(255, 216, 46, 110 if on else 0), outline=GOLD if on else (255, 255, 255, 150 + round(100 * math.sin(t / 90))), width=5)
                say = f"{verb} {NAME[b]}"
        for t0, t1, r, way in self.m["arrows"]:
            if t0 <= t < t1:
                x, y, rr = KNOB[r]; cx, cy = P(x, y); R, spin = rr + 17, t * 0.2 * way
                for i, c in enumerate(BOW):
                    d.arc([cx - R, cy - R, cx + R, cy + R], spin + i * 45, spin + i * 45 + 46, fill=c, width=8)
                say = f"{say + ', ' if say else ''}TURN {NAME[r]}"
        if say:
            w = d.textlength(say, font=TB) + 56; cx = DX + 500
            d.rounded_rectangle([cx - w / 2, 936, cx + w / 2, 996], 30, fill=GOLD); d.text((cx, 967), say, font=TB, fill=BG, anchor="mm")
        if sc.get("doze") and sc["doze"] <= t - sc["t0"]:
            d.text((SX + 360, 990), "a minute later", font=T3, fill=SOFT, anchor="mm")

    def pack(self, im, d, sc, n, f, t, scr, a):
        self.screen(im, d, scr)
        fr, k = self.pack_pics[sc["pack"]], [k for q, k in sc["hops"] if q <= t]
        for i, (name, pic) in enumerate(fr):
            row, col = divmod(i, 4); cols = min(4, len(fr) - row * 4)
            x, y, on = 90 + col * 245 + (4 - cols) * 122, 250 + row * 350, bool(k) and k[-1] == i
            hop = abs(math.sin(t / 1000 * math.pi * 1.7)) * 22 if on else 0
            d.rounded_rectangle([x, y, x + 230, y + 310], 26, fill=(74, 52, 102) if on else PANEL, outline=GOLD if on else None, width=5)
            im.paste(pic, (x + 19, round(y + 34 - hop)), pic)
            size = 26
            while d.textlength(name, font=font(size, b"SemiBold")) > 214: size -= 1
            d.text((x + 115, y + 272), name, font=font(size, b"SemiBold"), fill=INK, anchor="mm")

    def page(self, im, d, sc, n, f, t, scr, a):
        spots = self.spots[str(n)]; i = min(f - round(sc["t0"] * self.m["fps"] / 1000), len(spots) - 1); i = max(0, i)
        d.rounded_rectangle([150, 194, 1770, 1064], 26, fill=(11, 8, 16))
        pic = Image.open(f"pages/{n}_{i:04d}.jpg").convert("RGB"); m = Image.new("L", pic.size, 0)
        ImageDraw.Draw(m).rounded_rectangle([0, 0, pic.width - 1, pic.height - 1], 20, fill=255)
        im.paste(pic, (160, 199), m)
        x, y, down = spots[i]; cursor(d, 160 + x, 199 + y, down)

    def title(self, im, d, sc, n, f, t, scr, a):
        d.text((W // 2, 420), sc["title"], font=T0, fill=mix(BG, GOLD, a), anchor="mm")
        d.text((W // 2, 520), sc["sub"], font=font(48, b"Medium"), fill=mix(BG, SOFT, a), anchor="mm")
        pics = [p for q in self.pack_pics.values() for _, p in q] if sc["title"] == "Expansion packs" else [p.resize((192, 192), Image.NEAREST) for p in self.own]
        go = t / 1000 * 150
        for row, (y, way) in enumerate([(120, -1), (650, 1), (850, -1)]):
            for i in range(11):
                j = i + int(go // 200); x = i * 200 - go % 200
                x = x if way < 0 else W - 192 - x
                p = pics[(j * 3 + row * 7) % len(pics)] if len(pics) % 3 else pics[(j * 2 + row * 7) % len(pics)]
                im.paste(p, (round(x), round(y - abs(math.sin(t / 1000 * 5.3 + i)) * 12)), p)

    def end(self, im, d, sc, n, f, t, scr, a):
        from gen_kid_art import CODE
        q = 14; s = len(CODE) * q; x, y = 180, (H - s) // 2 + 6
        d.rounded_rectangle([x - 56, y - 56, x + s + 56, y + s + 56], 34, fill=(255, 255, 255))
        for r, line in enumerate(CODE):
            for c, v in enumerate(line):
                if v in "#1X":
                    d.rectangle([x + c * q, y + r * q, x + c * q + q - 1, y + r * q + q - 1], fill=(20, 12, 28))
        d.text((960, 330), "Rainbow mode", font=T0, fill=mix(BG, GOLD, a), anchor="lm")
        for i, (txt, c) in enumerate([("The packs, how to add them,", INK), ("and all the friends in them", INK), ("Free, for the M-VAVE FM-1 and SMK-37", SOFT), ("Or play it in your browser", SOFT)]):
            d.text((960, 450 + i * 62 + (20 if i > 1 else 0)), txt, font=font(44, b"Medium"), fill=mix(BG, c, a), anchor="lm")
        d.text((960, 760), SITE, font=font(36, b"SemiBold"), fill=mix(BG, TEAL, a), anchor="lm")


def pipe(out, sound, extra=()):
    return subprocess.Popen(["ffmpeg", "-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}", "-r", "30", "-i", "-", *sound,
                             "-c:v", "libx264", "-preset", "medium", "-crf", "18", "-pix_fmt", "yuv420p", "-c:a", "aac", "-ar", "44100", "-ac", "2", "-b:a", "192k", *extra,
                             "-shortest", "-movflags", "+faststart", out], stdin=subprocess.PIPE)


def credits(out, secs, title, lines):
    n = round(float(secs) * 30); im = base(); d = ImageDraw.Draw(im)
    d.text((W // 2, 130), title, font=T1, fill=GOLD, anchor="mm")
    y = 225
    for s in lines:                                                # (a line that starts with "- " is small)
        small = s.startswith("- "); d.text((W // 2, y), s.removeprefix("- "), font=T3 if small else T2, fill=SOFT if small else INK, anchor="mm")
        y += 44 if small else 62 if s else 26
    for i, c in enumerate(BOW):
        d.rectangle([660 + i * 100, min(y + 16, 1030), 760 + i * 100, min(y + 26, 1040)], fill=c)
    black = Image.new("RGB", (W, H), BG); ff = pipe(out, ["-f", "lavfi", "-i", "anullsrc=r=44100:cl=stereo"])
    for f in range(n):
        ff.stdin.write(Image.blend(black, im, smooth(min(f / 15, (n - 1 - f) / 20))).tobytes())
    ff.stdin.close(); ff.wait()


def main():
    mode = sys.argv[1]
    if mode == "credits":
        return credits(sys.argv[2], sys.argv[3], sys.argv[4], sys.argv[5:])
    film = Film(sys.argv[2])
    if mode == "still":
        return film.at(round(float(sys.argv[3]) * 30)).save(sys.argv[4])
    a, z = (round(float(v) * 30) for v in sys.argv[4:6]) if len(sys.argv) > 5 else (0, film.m["frames"])
    z = min(z, film.m["frames"])
    ff = pipe(sys.argv[3], ["-ss", f"{a / 30}", "-t", f"{(z - a) / 30}", "-i", "audio_mixed.wav"])
    for f in range(a, z):
        ff.stdin.write(film.at(f).tobytes())
    ff.stdin.close(); ff.wait()


if __name__ == "__main__":
    main()
