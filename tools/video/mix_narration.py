#!/usr/bin/env python3
"""The how-to video's sound: the FM-1's own audio (audio.wav, from record_howto.mjs) with the narration over it
(tools/video/narrate.py's voice_NN.wav, placed where captions.json's "said" puts them). The FM-1 is turned down while
the voice speaks and comes back up between lines, with quarter-second fades, so every word is clear and the music
still carries the gaps.
  python3 mix_narration.py VOICE_DIR        (in the recording's folder) -> audio_mixed.wav, which compose_howto.py uses"""
import json, sys, wave
import numpy as np

VOICE_DB, GAME, GAME_UNDER, FADE = -16.0, 0.70, 0.22, 0.25    # the voice's RMS (dBFS), the FM-1's level alone and under it


def read(f):
    with wave.open(f) as w:
        x = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16).astype(np.float32) / 32768
        return x.reshape(-1, w.getnchannels()), w.getframerate()


def main():
    vdir = sys.argv[1]
    game, rate = read("audio.wav")
    said = json.load(open("captions.json"))["said"]
    try:                                                     # (a sound played on a filmed page: capture_pages.js)
        s = json.load(open("pages.json")).get("sound")
    except FileNotFoundError:
        s = None
    if s:
        x, a = np.fromfile(s["file"], dtype=np.float32), int(s["t"] * rate)
        n = min(len(x), len(game) - a)
        game = game.copy(); game[a:a + n] += x[:n, None]
    voice = np.zeros(len(game), dtype=np.float32)
    talking = np.zeros(len(game), dtype=np.float32)
    for at_ms, i in said:
        v, vr = read(f"{vdir}/voice_{i:02d}.wav")
        v = v.mean(axis=1)
        v = np.interp(np.arange(0, len(v), vr / rate), np.arange(len(v)), v).astype(np.float32)   # to 44.1 kHz
        rms = np.sqrt(np.mean(v[np.abs(v) > 0.01] ** 2)) or 1.0
        v *= 10 ** (VOICE_DB / 20) / rms
        a = int(at_ms / 1000 * rate)
        n = min(len(v), len(voice) - a)
        if n <= 0:
            continue
        voice[a:a + n] += v[:n]
        talking[a:a + n] = 1
    k = int(FADE * rate)                                     # the ducking, smoothed both ways
    c = np.concatenate([np.zeros(k // 2 + 1), np.cumsum(talking, dtype=np.float64), np.full(k - k // 2 - 1, talking.sum())])
    env = ((c[k:] - c[:-k]) / k).astype(np.float32)          # (a moving average; np.convolve takes minutes)
    env = np.clip(env * 2, 0, 1)
    gain = GAME - (GAME - GAME_UNDER) * env
    mix = game * gain[:, None] + voice[:, None]
    peak = np.max(np.abs(mix))
    if peak > 0.98:
        mix *= 0.98 / peak
    out = (mix * 32767).astype(np.int16)
    with wave.open("audio_mixed.wav", "wb") as w:
        w.setnchannels(game.shape[1]); w.setsampwidth(2); w.setframerate(rate); w.writeframes(out.tobytes())
    print(f"mixed: {len(said)} lines over {len(game) / rate:.0f} s, peak {peak:.2f}")


if __name__ == "__main__":
    main()
