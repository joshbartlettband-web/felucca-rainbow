/* kid_talk.c: Robot says the note's letter (Rainbow mode, English).
 *
 * A fixed-point C port of Mutable Instruments Plaits' LPC speech synthesizer (lpc_speech_synth.cc and the word
 * decoder in lpc_speech_synth_controller.cc), Copyright 2016 Emilie Gillet, MIT license (LICENSES/MIT-Plaits.txt), as
 * Aaron Grando ported it to the FM-1 in JamesOS. Changes from the original: integers only (Felucca has no float); one
 * word decoded a frame at a time as it plays, so the whole RAM is this struct; the pitch is the note's (no prosody);
 * linear interpolation up to the output rate in place of the band-limited steps.
 *
 * voice.c calls kt_start when a voice starts on the friend's part and kt_render in place of the engine for that voice,
 * while kid.c has kt.talk set. The word plays once at the note's pitch, under the voice's envelope. */

#include "kid_talk_words.h"

#define KT_FRAME_SAMPLES (FS / 40)                      /* TI LPC: 40 frames a second */
#define KT_STEP ((uint32_t)(8000ull * 65536u / FS))     /* the 8 kHz LPC clock in 1/65536 output samples */

static const uint8_t KT_ENERGY[16] = {0, 2, 3, 4, 5, 7, 10, 15, 20, 32, 41, 57, 81, 114, 161, 255};
static const uint8_t KT_PERIOD[64] = {
    0, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43,
    45, 47, 49, 51, 53, 54, 57, 59, 61, 63, 66, 69, 71, 73, 77, 79, 81, 85, 87, 92, 95, 99, 102, 106, 110, 115, 119,
    123, 128, 133, 138, 143, 149, 154, 160};
static const int16_t KT_K0[32] = {
    -32064, -31872, -31808, -31680, -31552, -31424, -31232, -30848, -30592, -30336, -30016, -29696, -29376, -28928,
    -28480, -27968, -26368, -24256, -21632, -18368, -14528, -10048, -5184, 0, 5184, 10048, 14528, 18368, 21632, 24256,
    26368, 27968};
static const int16_t KT_K1[32] = {
    -20992, -19328, -17536, -15552, -13440, -11200, -8768, -6272, -3712, -1088, 1536, 4160, 6720, 9216, 11584, 13824,
    15936, 17856, 19648, 21248, 22656, 24000, 25152, 26176, 27072, 27840, 28544, 29120, 29632, 30080, 30464, 32384};
static const int8_t KT_K2_9[8][16] = {                  /* k2..k9 in 1/128 (k7..k9 have 8 values) */
    {-110, -97, -83, -70, -56, -43, -29, -16, -2, 11, 25, 38, 52, 65, 79, 92},
    {-82, -68, -54, -40, -26, -12, 1, 15, 29, 43, 57, 71, 85, 99, 113, 126},
    {-82, -70, -59, -47, -35, -24, -12, -1, 11, 23, 34, 46, 57, 69, 81, 92},
    {-64, -53, -42, -31, -20, -9, 3, 14, 25, 36, 47, 58, 69, 80, 91, 102},
    {-77, -65, -53, -41, -29, -17, -5, 7, 19, 31, 43, 55, 67, 79, 90, 102},
    {-64, -40, -16, 7, 31, 55, 79, 102},
    {-64, -44, -24, -4, 16, 37, 57, 77},
    {-51, -33, -15, 4, 22, 32, 59, 77}};

static struct {
    uint8_t talk;                /* kid.c: the friend on part 1 talks */
    uint8_t energy, period;      /* the frame playing (energy 0..255, period in 8 kHz samples, 0 = unvoiced) */
    uint8_t on, w;               /* a word is playing; which (0 C .. 6 B) */
    const uint8_t *p;            /* the word's next frame */
    uint32_t bits;
    int32_t avail, left;         /* bits waiting; output samples left in this frame */
    const voice_t *v;            /* the voice that says it */
    int16_t k[10];               /* the frame's reflection coefficients, Q15 */
    int32_t s[11];               /* the lattice, Q12 */
    uint32_t ph, clk, rng;       /* excitation phase (Q32), the 8 kHz clock (Q16), noise */
    int32_t pulse_i, y0, y1;     /* in the excitation pulse; the last two LPC samples */
} kt;

/* The TI bitstream: each field most significant bit first, the first bit at the low end of a byte. */
static uint32_t kt_bits(uint32_t w)
{
    uint32_t v = 0, i;
    while (kt.avail < (int32_t)w) {
        kt.bits |= (uint32_t)*kt.p++ << kt.avail;
        kt.avail += 8;
    }
    for (i = 0; i < w; i++)                             /* (reversed: the tables are in value order) */
        v = v << 1 | ((kt.bits >> i) & 1u);
    kt.bits >>= w;
    kt.avail -= (int32_t)w;
    return v;
}

/* The next frame into kt (a repeat keeps the coefficients); 0 at the word's end. */
static int kt_frame(void)
{
    uint32_t e = kt_bits(4), i;
    if (e == 15)
        return 0;
    if (!e) {
        kt.energy = 0;
        return 1;
    }
    {
        uint32_t repeat = kt_bits(1), period = kt_bits(6);
        kt.energy = KT_ENERGY[e];
        kt.period = KT_PERIOD[period];
        if (repeat)
            return 1;
        kt.k[0] = KT_K0[kt_bits(5)];
        kt.k[1] = KT_K1[kt_bits(5)];
        for (i = 0; i < 2u; i++)
            kt.k[2 + i] = (int16_t)(KT_K2_9[i][kt_bits(4)] * 256);
        if (!period)                                    /* unvoiced: k4..k9 stay as they were */
            return 1;
        for (i = 2; i < 8u; i++)
            kt.k[2 + i] = (int16_t)(KT_K2_9[i][kt_bits(i < 5u ? 4u : 3u)] * 256);
    }
    return 1;
}

static void kt_start(const voice_t *v)
{
    static const uint8_t WHITE[12] = {0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6};   /* a black key: its flat's letter (Db: D) */
    uint32_t w = WHITE[v->note % 12u];
    kt.v = v;
    kt.w = (uint8_t)w;
    kt.p = KT_DATA + KT_WORD[w];
    kt.bits = 0;
    kt.avail = 0;
    kt.energy = kt.period = 0;
    memset(kt.k, 0, sizeof kt.k);
    kt.on = (uint8_t)kt_frame();
    kt.left = KT_FRAME_SAMPLES;
}

/* One 8 kHz sample, Q12 (Plaits' LPCSpeechSynth::GenerateSample). inc: the excitation's phase step. */
static int32_t kt_sample(uint32_t inc)
{
    int32_t e = (int32_t)kt.energy << 4, in, err;
    int i;
    uint32_t ph = kt.ph + inc;
    if (ph < kt.ph)                                     /* a new pitch period: the pulse again, at its offset */
        kt.pulse_i = (int32_t)(((uint64_t)ph * 32u / (inc | 1u)));
    kt.ph = ph;
    kt.rng = kt.rng * 1664525u + 1013904223u;
    in = !kt.period ? ((int32_t)kt.rng < 0 ? -e : e) : 0;
    if (kt.period && kt.pulse_i < 640) {
        in += (KT_PULSE[kt.pulse_i] * e) >> 7;
        kt.pulse_i += 32;
    }
    in += in >> 1;                                      /* x 1.5 */
    err = in - ((kt.k[9] * kt.s[9]) >> 15);
    for (i = 8; i > 0; i--) {
        int32_t b;
        err -= (kt.k[i] * kt.s[i]) >> 15;
        b = kt.s[i] + ((kt.k[i] * err) >> 15);
        kt.s[i + 1] = clamp(b, -65535, 65535);
    }
    err -= (kt.k[0] * kt.s[0]) >> 15;
    err = clamp(err, -8192, 8192);
    kt.s[1] = clamp(kt.s[0] + ((kt.k[0] * err) >> 15), -65535, 65535);
    kt.s[0] = err;
    return err;
}

/* The word in place of the engine's sound, at the voice's pitch and under its envelope. */
static void kt_render(const voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    uint32_t i, inc = (uint32_t)(((uint64_t)m->inc * FS) / 8000u);
    if (v != kt.v || !kt.on)
        return;
    for (i = 0; i < n; i++) {
        int32_t s;
        kt.clk += KT_STEP;
        if (kt.clk >= 65536u) {
            kt.clk -= 65536u;
            kt.y0 = kt.y1;
            kt.y1 = kt_sample(inc);
        }
        s = kt.y0 + (((kt.y1 - kt.y0) * (int32_t)(kt.clk >> 4)) >> 12);
        out[i] += voice_amp(s << 2, m, i) << 2;        /* (as loud as the other friends: kid_test.mjs) */
        if (!--kt.left) {
            kt.left = KT_FRAME_SAMPLES;
            if (!kt_frame()) {
                kt.on = 0;
                return;
            }
        }
    }
}
