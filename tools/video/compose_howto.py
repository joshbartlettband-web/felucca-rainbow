# The how-to video's compositor: run in the folder record_howto.mjs wrote to (frames.rgb, audio.wav, captions.json).
#   python3 compose_howto.py video DEVICE.png OUT.mp4        the video (ffmpeg)
#   python3 compose_howto.py still DEVICE.png FRAME OUT.png   one frame, to check
# DEVICE.png: the browser version's FM-1 (web/emu/index.html, wide, switched on, 2x), taken with
# Playwright from build/emu/index.html. The FM-1's live screen goes in its screen, and again at 2x above it. A control glows a moment before it is
# used (the recorder's cues) and lights up gold while it is; a knob being turned gets a rainbow arrow round it that
# spins the way to turn it, and beside the big screen a big copy of that knob or button says what to do ("TURN RIGHT",
# "PRESS", "HOLD"). The keys held glow; the keys the firmware lights (FOLLOW, COPY ME, GUESS's hint) get a teal ring.
import json, math, pathlib, subprocess, sys
from PIL import Image, ImageDraw, ImageFont
FONT = str(pathlib.Path(__file__).resolve().parents[2] / "assets" / "fonts" / "InterTight[wght].ttf")
def font(size, w):
    f = ImageFont.truetype(FONT, size); f.set_variation_by_name(w); return f
W, H = 1080, 1350
BG, PANEL, INK, SOFT, DIM = (16, 11, 34), (38, 26, 62), (246, 234, 210), (210, 196, 226), (156, 140, 184)
GOLD, TEAL = (255, 205, 96), (63, 224, 197)
BOW = [(160, 112, 230), (100, 150, 236), (120, 206, 140), (240, 214, 120), (240, 160, 96), (232, 96, 104)]
T1, T2, T3, TK = font(60, b"ExtraBold"), font(36, b"Medium"), font(28, b"SemiBold"), font(26, b"Bold")
TB = font(30, b"ExtraBold")
KNOB_NAME = {0: "SELECT", 1: "ALGORITHM", 2: "PRESETS", 3: "KNOB 1", 4: "KNOB 2", 5: "KNOB 3", 6: "KNOB 4"}
BTN_NAME = {0: "FX", 1: "SCL", 2: "ENV", 3: "LFO", 4: "EDIT", 5: "GLO", 6: "HOME", 7: "SAVE", 8: "ARP", 9: "SEQ", 10: "PLAY", 11: "REC", 12: "OCT-", 13: "OCT+"}
CHAPTERS = ["", "Say hello", "Meet the friends", "The four knobs", "Silly sounds", "Beats and skies", "Games",
            "Write a song", "For grown-ups", ""]
NCH = len(CHAPTERS) - 2
GUIDE = "joshbartlettband-web.github.io/felucca-rainbow"

# the panel, in web/emu/index.html's units (LAYOUTS.wide, 1000 x 624)
DX0, DY0, K = 100, 762, 0.88                   # where the FM-1 sits in the frame, and its scale
SCR_Y = 262                                    # the screen at 2x above it, big enough to read on a phone
GX, GY, GW, GH, GDX, GDY = 582, 174, 54, 48, 63, 62
BTN = {0: (GX, GY), 1: (GX + GDX, GY), 2: (GX + 2 * GDX, GY), 3: (GX + 3 * GDX, GY), 4: (GX + 4 * GDX, GY), 5: (GX + 5 * GDX, GY), 6: (GX, GY + GDY), 7: (GX + GDX, GY + GDY),
       8: (GX + 2 * GDX, GY + GDY), 9: (GX + 3 * GDX, GY + GDY), 10: (GX + 4 * GDX, GY + GDY), 11: (GX + 5 * GDX, GY + GDY)}
OCT = {12: (60, 258, 90, 34), 13: (170, 258, 90, 34)}
KNOB = {0: (215, 100, 24), 1: (215, 205, 24), 2: (105, 205, 24), 3: (610, 100, 22), 4: (714, 100, 22), 5: (818, 100, 22),
        6: (922, 100, 22)}
WHITE = [0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26]
BLACK = [1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25]
BLACK_AFTER = [0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14]
PITCH, KW, KH = (928 - 24) / 16, (928 - 24) / 16 * 0.78, 256 * 0.425
KEYS = {k: (36 + 12 + (i + 0.5) * PITCH, 332 + 256 * 0.75) for i, k in enumerate(WHITE)}
KEYS.update({k: (36 + 12 + (a + 1) * PITCH, 332 + 256 * 0.25) for k, a in zip(BLACK, BLACK_AFTER)})

def P(x, y): return DX0 + x * K, DY0 + y * K

meta = json.load(open("captions.json")); caps = meta["captions"]; fps = meta["fps"]; n = meta["frames"]; ST = meta["state"]
CUES, ARROWS = meta.get("cues", []), meta.get("arrows", [])

def rainbow_arrow(d, cx, cy, r, w, t, direction):
    """a 270-degree arc in the rainbow's six colors, spinning the way to turn (+1 right, clockwise), with an arrowhead
    at its leading end"""
    spin = (t * 0.2 * direction) % 360                     # (degrees: a slow turn, 72 a second)
    for i, c in enumerate(BOW if direction > 0 else BOW[::-1]):
        a0 = spin + i * 45
        d.arc([cx - r, cy - r, cx + r, cy + r], a0, a0 + 46, fill=c, width=w)
    lead = math.radians(spin + (270 if direction > 0 else 0))
    tip = BOW[-1] if direction > 0 else BOW[0]
    tx, ty = cx + r * math.cos(lead), cy + r * math.sin(lead)            # the arc's end, on its circle
    fx, fy = -math.sin(lead) * direction, math.cos(lead) * direction     # the way it is going
    nx, ny = math.cos(lead), math.sin(lead)
    L = w * 1.9
    d.polygon([(tx + fx * L, ty + fy * L), (tx + nx * L * 0.75, ty + ny * L * 0.75), (tx - nx * L * 0.75, ty - ny * L * 0.75)],
              fill=tip)

def chip(d, x, y, text, f, fg, bg):
    w = d.textlength(text, font=f) + 30
    d.rounded_rectangle([x - w / 2, y - 22, x + w / 2, y + 22], 22, fill=bg)
    d.text((x, y + 1), text, font=f, fill=fg, anchor="mm")

def wrap(d, text, f, width):
    words, lines, cur = text.split(), [], ""
    for w in words:
        t = (cur + " " + w).strip()
        if d.textlength(t, font=f) <= width: cur = t
        else: lines.append(cur); cur = w
    return lines + ([cur] if cur else [])

def base(device):
    im = Image.new("RGB", (W, H), BG); d = ImageDraw.Draw(im)
    for i, c in enumerate(BOW):
        d.rectangle([i * W // 6, 0, (i + 1) * W // 6, 12], fill=c)
    dev = Image.open(device).convert("RGB")
    im.paste(dev.resize((round(1000 * K), round(624 * K)), Image.LANCZOS), (DX0, DY0))
    d.rounded_rectangle([W // 2 - 252, SCR_Y - 12, W // 2 + 252, SCR_Y + 492], 22, fill=(11, 11, 12))
    d.text((W // 2, H - 24), "Rainbow mode: " + GUIDE, font=T3, fill=TEAL, anchor="mm")
    return im

def fade(c, a, bg=BG): return tuple(round(bg[i] + (c[i] - bg[i]) * a) for i in range(3))

def frames(device, start=0, stop=None):
    BASE = base(device)
    raw = open("frames.rgb", "rb"); raw.seek(start * 240 * 240 * 3)
    cur = caps[0]
    for f in range(start, stop or n):
        t = f * 1000 / fps
        for c in caps:
            if c[0] <= t: cur = c
        a = min(1.0, (t - cur[0]) / 250)
        im = BASE.copy()
        frame = Image.frombytes("RGB", (240, 240), raw.read(240 * 240 * 3))
        im.paste(frame.resize((480, 480), Image.NEAREST), (W // 2 - 240, SCR_Y))
        im.paste(frame.resize((round(240 * K), round(240 * K)), Image.LANCZOS), tuple(round(v) for v in P(300, 52)))
        d = ImageDraw.Draw(im, "RGBA")
        held, lit, btn, _ = ST[f]
        arrows = [a_ for a_ in ARROWS if a_[0] <= t < a_[1]]
        cues = [c_ for c_ in CUES if c_[0] <= t < c_[1]]
        pulse = 0.55 + 0.45 * math.sin(t / 1000 * 2 * math.pi * 1.6)
        for k, (x, y) in KEYS.items():                          # the keys: held gold, lit by the firmware teal
            x0, y0 = P(x - KW / 2, y - KH / 2); x1, y1 = P(x + KW / 2, y + KH / 2)
            if (held >> k) & 1:
                d.rounded_rectangle([x0, y0, x1, y1], KW * K / 2, fill=(255, 205, 96, 150), outline=GOLD, width=4)
            elif (lit >> k) & 1:
                d.rounded_rectangle([x0, y0, x1, y1], KW * K / 2, outline=TEAL, width=4)
        for b, (x, y) in BTN.items():                           # the buttons held
            if (btn >> b) & 1:
                d.rounded_rectangle([*P(x - 4, y - 4), *P(x + GW + 4, y + GH + 4)], 12, fill=(255, 205, 96, 70), outline=GOLD, width=5)
        for b, (x, y, w, h) in OCT.items():
            if (btn >> b) & 1:
                d.rounded_rectangle([*P(x - 4, y - 4), *P(x + w + 4, y + h + 4)], 12, fill=(255, 205, 96, 70), outline=GOLD, width=5)
        for c_ in cues:                                         # a button about to be used: it glows
            b = c_[3]
            if (btn >> b) & 1:
                continue
            if b in BTN:
                x, y = BTN[b]; box = [*P(x - 5, y - 5), *P(x + GW + 5, y + GH + 5)]
            elif b in OCT:
                x, y, w_, h_ = OCT[b]; box = [*P(x - 5, y - 5), *P(x + w_ + 5, y + h_ + 5)]
            else:
                continue
            d.rounded_rectangle(box, 12, outline=(255, 255, 255, int(255 * pulse)), width=4)
        for _, _, r, direction in arrows:                       # a knob to turn: the rainbow arrow round it
            if r in KNOB:
                x, y, rr = KNOB[r]
                cx, cy = P(x, y)
                d.ellipse([cx - rr * K - 4, cy - rr * K - 4, cx + rr * K + 4, cy + rr * K + 4], fill=(255, 205, 96, 60))
                rainbow_arrow(d, cx, cy, (rr + 16) * K, 8, t, direction)
        # the big copy beside the big screen: the knob or button in play, and what to do with it
        side = None
        if arrows:
            _, _, r, direction = arrows[-1]
            side = ("knob", r, direction)
        elif cues:
            c_ = cues[-1]
            side = ("btn", c_[3], c_[4])
        if side:
            if side[0] == "knob":
                r, direction = side[1], side[2]
                cx = 160 if r <= 2 else W - 160                 # (the side the real knob is on)
                cy = SCR_Y + 260
                d.text((cx, cy - 158), KNOB_NAME[r], font=TB, fill=GOLD, anchor="mm")
                d.ellipse([cx - 62, cy - 62, cx + 62, cy + 62], fill=(46, 46, 50), outline=(90, 90, 96), width=4)
                ang = math.radians(-90 + (t * 0.2 * direction) % 360)
                d.line([cx + 18 * math.cos(ang), cy + 18 * math.sin(ang), cx + 50 * math.cos(ang), cy + 50 * math.sin(ang)],
                       fill=INK, width=8)
                rainbow_arrow(d, cx, cy, 98, 16, t, direction)
                chip(d, cx, cy + 150, "TURN RIGHT" if direction > 0 else "TURN LEFT", TK, BG, GOLD)
            else:
                b, verb = side[1], side[2]
                cx = 160 if b in (12, 13) else W - 160
                cy = SCR_Y + 250
                lit_now = (btn >> b) & 1
                d.rounded_rectangle([cx - 92, cy - 62, cx + 92, cy + 62], 20, fill=(66, 58, 40) if lit_now else (46, 46, 50),
                                    outline=GOLD if lit_now else (255, 255, 255, int(255 * pulse)), width=6)
                d.text((cx, cy), BTN_NAME.get(b, "?"), font=TB, fill=(255, 69, 58) if b == 11 else INK, anchor="mm")
                chip(d, cx, cy + 108, verb, TK, BG, GOLD)
        ch, title, sub = cur[1], cur[2], cur[3]
        if 1 <= ch <= NCH:
            d.text((W // 2, 50), f"{ch} OF {NCH}   ·   {CHAPTERS[ch].upper()}", font=TK, fill=fade(TEAL, a), anchor="mm")
        if sub == "__END__":
            ov = Image.new("RGBA", (W, H - 220), (16, 11, 34, int(225 * a))); im.paste(ov, (0, 220), ov)
            d = ImageDraw.Draw(im)
            d.text((W // 2, 110), title, font=T1, fill=fade(GOLD, a), anchor="mm")
            d.text((W // 2, 176), "100 friends, 21 beats, 101 songs to learn,", font=T2, fill=fade(SOFT, a), anchor="mm")
            d.text((W // 2, 222), "stars, secrets and hats", font=T2, fill=fade(SOFT, a), anchor="mm")
            cy = 640
            d.text((W // 2, cy - 90), "Every control, on one page", font=T1, fill=fade(INK, a), anchor="mm")
            d.text((W // 2, cy - 10), GUIDE + "/readme", font=T3, fill=fade(TEAL, a), anchor="mm")
            d.text((W // 2, cy + 70), "Free, for the M-VAVE FM-1. It runs in your browser too.", font=T3, fill=fade(SOFT, a), anchor="mm")
        else:
            d.text((W // 2, 110), title, font=T1, fill=fade(GOLD, a), anchor="mm")
            for i, line in enumerate(wrap(d, sub, T2, W - 100)[:2]):
                d.text((W // 2, 176 + i * 44), line, font=T2, fill=fade(SOFT, a), anchor="mm")
        yield im

AUDIO = "audio_mixed.wav" if pathlib.Path("audio_mixed.wav").exists() else "audio.wav"   # (with the narration, if mixed)
mode = sys.argv[1]
if mode == "video":
    ff = subprocess.Popen(["ffmpeg", "-y", "-loglevel", "error", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}",
                           "-r", str(fps), "-i", "-", "-i", AUDIO, "-c:v", "libx264", "-preset", "slow", "-crf", "20",
                           "-pix_fmt", "yuv420p", "-c:a", "aac", "-b:a", "160k", "-shortest", "-movflags", "+faststart",
                           sys.argv[3] if len(sys.argv) > 3 else "how-to-play.mp4"], stdin=subprocess.PIPE)
    for im in frames(sys.argv[2]):
        ff.stdin.write(im.tobytes())
    ff.stdin.close(); ff.wait()
elif mode == "still":
    next(frames(sys.argv[2], start=int(sys.argv[3]), stop=int(sys.argv[3]) + 1)).save(sys.argv[4])
