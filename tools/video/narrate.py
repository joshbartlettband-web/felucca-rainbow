#!/usr/bin/env python3
"""The how-to video's narration: each line of tools/video/howto_narration.json spoken by Gemini's text-to-speech
(generativelanguage.googleapis.com; the key comes from the environment's proxy or GEMINI_API_KEY), then checked by
having a Gemini model transcribe it back: a take whose words differ from the script (a slip, or the direction read
aloud) is thrown away and spoken again, three times at most, and so is a take far longer than its words need.
  python3 tools/video/narrate.py OUT_DIR [LINES.json]   (howto_narration.json if none)   -> OUT_DIR/voice_NN.wav (24 kHz mono) and OUT_DIR/narration.json
narration.json holds each line's length in ms; record_howto.mjs stretches a scene that is shorter than its line.
Takes already in OUT_DIR for the same text and voice are kept (a .txt beside each says what it says)."""
import base64, json, os, re, subprocess, sys, wave
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
API = "https://generativelanguage.googleapis.com/v1beta/models/"
CHECKER = "gemini-3.5-flash"


def call(model, body):
    url = API + model + ":generateContent"
    key = os.environ.get("GEMINI_API_KEY")
    cmd = ["curl", "-sS", "-X", "POST", url, "-H", "Content-Type: application/json", "-d", "@-"]
    if key:
        cmd[4:4] = ["-H", f"x-goog-api-key: {key}"]
    r = subprocess.run(cmd, input=json.dumps(body), capture_output=True, text=True)
    return json.loads(r.stdout or "{}")


def speak(cfg, text, out):
    body = {"contents": [{"parts": [{"text": text}]}],                 # (no direction: it would be read aloud)
            "generationConfig": {"responseModalities": ["AUDIO"],
                                 "speechConfig": {"voiceConfig": {"prebuiltVoiceConfig": {"voiceName": cfg["voice"]}}}}}
    d = call(cfg["model"], body)
    part = d["candidates"][0]["content"]["parts"][0]["inlineData"]
    raw = base64.b64decode(part["data"])
    while raw[:4] == b"RIFF" and raw[44:48] == b"RIFF":      # (a WAV inside a WAV: the inner one)
        raw = raw[44:]
    if raw[:4] == b"RIFF":
        out.write_bytes(raw)
    else:
        rate = int(re.search(r"rate=(\d+)", part["mimeType"]).group(1)) if "rate=" in part["mimeType"] else 24000
        with wave.open(str(out), "wb") as w:
            w.setnchannels(1); w.setsampwidth(2); w.setframerate(rate); w.writeframes(raw)


def heard(f):
    body = {"contents": [{"parts": [{"text": "Transcribe this audio exactly, word for word. Reply with the words only."},
                                    {"inlineData": {"mimeType": "audio/wav", "data": base64.b64encode(f.read_bytes()).decode()}}]}]}
    d = call(CHECKER, body)
    return d["candidates"][0]["content"]["parts"][0]["text"]


def words(s):
    s = s.lower().replace("-", " ")
    s = re.sub(r"\b1978\b", "nineteen seventy eight", s)
    return re.findall(r"[a-z0-9']+", s)


def close(script, got):
    """the share of the script's words heard, in order (a longest common subsequence), and no extra words up front"""
    a, b = words(script), words(got)
    if not a or not b:
        return 0.0
    prev = [0] * (len(b) + 1)
    for x in a:
        cur = [0]
        for j, y in enumerate(b):
            cur.append(prev[j] + 1 if x == y else max(prev[j + 1], cur[-1]))
        prev = cur
    lcs = prev[-1]
    return min(lcs / len(a), lcs / len(b))


def one(cfg, i, text, out_dir):
    out = out_dir / f"voice_{i:02d}.wav"
    tag = out.with_suffix(".txt")
    key = cfg["voice"] + "|" + cfg["model"] + "|" + text
    if out.exists() and tag.exists() and tag.read_text() == key:
        return i, out, 1.0, 0
    best = (0.0, None)
    for tries in range(1, 4):
        tmp = out_dir / f"take_{i:02d}_{tries}.wav"
        speak(cfg, text, tmp)
        with wave.open(str(tmp)) as w:
            secs = w.getnframes() / w.getframerate()
        n_words = len(words(text))
        # (a take far longer than its words need has something else in it, which the transcription can miss)
        score = close(text, heard(tmp)) if secs <= 1.5 + n_words / 1.7 else 0.0
        if score > best[0]:
            best = (score, tmp)
        if score >= 0.9:
            break
    best[1].replace(out)
    tag.write_text(key)
    for t in out_dir.glob(f"take_{i:02d}_*.wav"):
        t.unlink()
    return i, out, best[0], tries


def main():
    out_dir = Path(sys.argv[1]); out_dir.mkdir(parents=True, exist_ok=True)
    cfg = json.loads((Path(sys.argv[2]) if len(sys.argv) > 2 else HERE / "howto_narration.json").read_text())
    lines = cfg["lines"]
    with ThreadPoolExecutor(4) as ex:
        res = list(ex.map(lambda a: one(cfg, a[0], a[1], out_dir), enumerate(lines)))
    lengths = []
    for i, f, score, tries in res:
        with wave.open(str(f)) as w:
            ms = round(w.getnframes() / w.getframerate() * 1000)
        lengths.append(ms)
        flag = "" if score >= 0.9 else "   CHECK BY EAR"
        print(f"line {i:2d}: {ms / 1000:5.1f} s, words heard {score:.0%} ({tries} take{'s' if tries > 1 else ''}){flag}")
    (out_dir / "narration.json").write_text(json.dumps({"lengths_ms": lengths}))
    print(f"narration: {len(lines)} lines, {sum(lengths) / 1000:.0f} s -> {out_dir}")


if __name__ == "__main__":
    main()
