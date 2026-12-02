/* SPDX-License-Identifier: GPL-3.0-only
 * Rainbow Waves: the crew's sounds. Each friend is a wavetable: a wave that changes shape from its first frame
 * (t = 0) to its last (t = 1), and how a note moves through it. Some are drawn as a wave, some as a spectrum (the
 * voices: a vowel's formants over the harmonics of a note near G3). */
#include "crew.h"
#include "fastmath.h"

#define PI2 6.2831853f

static float saw(float x) { return 1.0f - 2.0f * x; }
static float tri(float x) { return x < 0.5f ? 4.0f * x - 1.0f : 3.0f - 4.0f * x; }
static float sq(float x, float w) { return x < w ? 1.0f : -1.0f; }
static float fold(float v)                  /* a wave folded back on itself past +-1 */
{
    while (v > 1.0f || v < -1.0f)
        v = v > 1.0f ? 2.0f - v : -2.0f - v;
    return v;
}
static float frac(float x) { return x - fm_floorf(x); }

/* a vowel's formants at harmonic h of a note at 196 Hz: f1, f2, f3 (Hz) and how wide */
static float formants(uint32_t h, float f1, float f2, float f3, float bw)
{
    float f = 196.0f * (float)h, a = 0.0f, d;
    d = (f - f1) / bw;
    a += 1.0f / (1.0f + d * d);
    d = (f - f2) / (bw * 1.3f);
    a += 0.6f / (1.0f + d * d);
    d = (f - f3) / (bw * 1.8f);
    a += 0.25f / (1.0f + d * d);
    return a / fm_sqrtf((float)h);
}
static float lerp(float a, float b, float t) { return a + (b - a) * t; }

/* DUCKY: a pulse that narrows, nasal: "quack" */
static float ducky(float x, float t) { return sq(x, lerp(0.5f, 0.1f, t)) * 0.8f + tri(x) * 0.2f; }
/* KITTY: "mee-ow": the vowel ee opening to ow */
static float kitty(uint32_t h, float t)
{
    return formants(h, lerp(300.0f, 700.0f, t), lerp(2300.0f, 1000.0f, t), lerp(3000.0f, 2500.0f, t), 160.0f);
}
/* POM-POM: fluffy: a triangle folding into fuzz */
static float pompom(float x, float t) { return fold(tri(x) * (1.0f + 3.0f * t)); }
/* WOBBLE: a sine folding over and over, wobbly-bright */
static float wobble(float x, float t) { return fold(fm_sin_turns(x) * (1.0f + 4.0f * t)); }
/* STRETCH: a saw synced higher and higher: the swoop */
static float stretch(float x, float t) { return saw(frac(x * (1.0f + 4.0f * t))) * (1.0f - 0.3f * x); }
/* QUEEN BUTTERFLY: glassy, the sparkle moving up the harmonics */
static float queen(uint32_t h, float t)
{
    float c = lerp(3.0f, 14.0f, t), d = ((float)h - c) / 2.5f;
    return (h == 1 ? 0.7f : 0.0f) + ((h & 1u) || h > 8 ? 0.8f / (1.0f + d * d) : 0.2f / (1.0f + d * d));
}
/* PEACOCK: a comb sweeping across the harmonics, a shimmer */
static float peacock(uint32_t h, float t)
{
    return (0.55f + 0.45f * fm_cosf(PI2 * (float)h * lerp(0.04f, 0.3f, t))) / (float)h;
}
/* AXOLOTL: soft, bubbling: a sine gaining its second and third */
static float axolotl(float x, float t)
{
    return fm_sin_turns(x) + 0.5f * t * fm_sin_turns(2.0f * x + 0.25f) + 0.3f * t * t * fm_sin_turns(3.0f * x);
}
/* COOL DUCKY: a saw turning into a square, a lead */
static float coolducky(float x, float t) { return lerp(saw(x), sq(x, 0.5f), t); }
/* UNICORN: a choir, ooh to aah */
static float unicorn(uint32_t h, float t)
{
    return formants(h, lerp(320.0f, 750.0f, t), lerp(800.0f, 1200.0f, t), lerp(2500.0f, 2700.0f, t), 120.0f);
}
/* APRIL: a dog's "woof": oo to uh, the low harmonics strong */
static float april(uint32_t h, float t)
{
    return formants(h, lerp(350.0f, 650.0f, t), lerp(700.0f, 1100.0f, t), 2400.0f, 140.0f) * (h < 4 ? 1.3f : 1.0f);
}
/* FLYTRAP: chomp: a saw ringing against a faster sine, crunchier as it closes */
static float flytrap(float x, float t)
{
    return saw(x) * (1.0f - t) + saw(x) * fm_sin_turns(x * (2.0f + 5.0f * t)) * t * 1.4f;
}
/* NIGHT LIGHT: a soft glow: a sine with an octave and a fifth glowing in */
static float nightlight(uint32_t h, float t)
{
    static const float G[9] = {0, 1.0f, 0.45f, 0.3f, 0.18f, 0.0f, 0.1f, 0.0f, 0.06f};
    return h == 1 ? 1.0f : h < 9 ? G[h] * t : 0.0f;
}
/* BOOMBOX: a bass, a round square opening to a buzzy saw */
static float boombox(uint32_t h, float t)
{
    float soft = fm_expf(-(float)h * lerp(0.45f, 0.08f, t));
    return ((h & 1u) ? 1.0f : t) / (float)h * soft * (h == 1 ? 1.4f : 1.0f);
}

/* name, picture, colour, sound: shape or spectrum; attack, decay, sustain, release; shape0, sweep, wiggle Hz and
 * depth; octave */
const crew_t CREW[CREW_N] = {
    {"DUCKY", 0xFFD82Eu, {ducky, 0, 0.005f, 0.25f, 0.6f, 0.25f, 0.1f, 0.6f, 5.0f, 0.04f, 0}},
    {"KITTY", 0xFF9CC8u, {0, kitty, 0.04f, 0.4f, 0.7f, 0.35f, 0.0f, 0.9f, 4.5f, 0.05f, 0}},
    {"POM-POM", 0xFF6EB4u, {pompom, 0, 0.01f, 0.3f, 0.5f, 0.3f, 0.15f, 0.5f, 3.0f, 0.06f, 0}},
    {"WOBBLE", 0x50C85Au, {wobble, 0, 0.02f, 0.5f, 0.7f, 0.4f, 0.2f, 0.2f, 2.5f, 0.3f, 0}},
    {"STRETCH", 0xFF8C1Eu, {stretch, 0, 0.01f, 0.6f, 0.5f, 0.4f, 0.05f, 0.85f, 1.5f, 0.05f, 0}},
    {"QUEEN BUTTERFLY", 0x3CB4DCu, {0, queen, 0.003f, 1.2f, 0.2f, 1.2f, 0.2f, 0.6f, 6.0f, 0.08f, 1}},
    {"PEACOCK", 0x2EB8A6u, {0, peacock, 0.05f, 0.6f, 0.8f, 0.6f, 0.2f, 0.3f, 0.7f, 0.35f, 0}},
    {"AXOLOTL", 0xFF9CB8u, {axolotl, 0, 0.02f, 0.3f, 0.6f, 0.3f, 0.0f, 0.7f, 7.0f, 0.1f, 0}},
    {"COOL DUCKY", 0x3880F4u, {coolducky, 0, 0.005f, 0.4f, 0.7f, 0.3f, 0.6f, -0.4f, 5.5f, 0.05f, 0}},
    {"UNICORN", 0xC88CFFu, {0, unicorn, 0.25f, 0.8f, 0.85f, 0.9f, 0.1f, 0.5f, 0.4f, 0.25f, 0}},
    {"APRIL", 0xC88C50u, {0, april, 0.004f, 0.18f, 0.3f, 0.15f, 0.0f, 0.9f, 3.0f, 0.0f, -1}},
    {"FLYTRAP", 0x8CDC3Cu, {flytrap, 0, 0.003f, 0.2f, 0.5f, 0.2f, 0.0f, 0.95f, 8.0f, 0.05f, -1}},
    {"NIGHT LIGHT", 0x9658E2u, {0, nightlight, 0.3f, 1.0f, 0.9f, 1.4f, 0.0f, 0.8f, 0.3f, 0.15f, 0}},
    {"BOOMBOX", 0xEC3440u, {0, boombox, 0.003f, 0.25f, 0.5f, 0.15f, 0.1f, 0.7f, 2.0f, 0.04f, -1}},
};
