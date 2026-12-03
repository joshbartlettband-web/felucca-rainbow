/* SPDX-License-Identifier: GPL-3.0-only
 * Rainbow Waves: the wavetable engine (wt.h). Built at -O2 (fm1.toml o2).
 *
 * A table is WT_FRAMES waves of WT_LEN samples. wt_build samples the friend's shape (or spectrum) at each frame,
 * takes its first WT_HARM harmonics, then adds them back up at six widths (64 harmonics down to 2), so each note
 * reads the widest table whose top harmonic stays under the Nyquist line. A voice reads two neighbouring waves and
 * blends them by its place in the table, which its envelope and the wiggle move.
 *
 * The render: wt_begin takes the queued notes and sets each voice's block; wt_voices_a and wt_voices_b render four
 * voices each into their own buffer (one on each core, app.c); wt_end mixes them. Nothing the two halves write is
 * shared. */
#include "wt.h"
#include "plat.h"
#include "fastmath.h"

#define SR 44100.0f
#define BLOCK_MAX 256u
#define NQ 32u                           /* the note queue */
#define SHAPE_N 512u                     /* a wave sampled this finely before its harmonics are taken */

static int16_t tab[WT_MIPS][WT_FRAMES][WT_LEN + 1u] PLAT_POOL;   /* + 1: the first sample again, for the blend */
static float sin_t[SHAPE_N];
static volatile int ready;
static const wt_sound_t *snd;

static float k_shape = 0.5f, k_swoosh = 0.5f, k_wiggle = 0.5f, k_ring = 0.5f;

typedef struct {
    int32_t note;                        /* -1: free */
    uint32_t ph, inc;                    /* phase, 32 bits a cycle */
    uint32_t mip;
    float vel, env, pos;
    uint8_t stage;                       /* ENV_* */
    float lfo;                           /* the wiggle's phase, 0..1 */
    uint32_t age;                        /* when it started: the oldest is taken first */
} voice_t;
enum { ENV_OFF, ENV_ATT, ENV_DEC, ENV_SUS, ENV_REL };

static voice_t vo[WT_VOICES];
static uint32_t age_now, blk_n;
static float buf_a[BLOCK_MAX], buf_b[BLOCK_MAX];   /* (mono halves; the pan is in wt_end) */
static float att_k, dec_k, sus_l, rel_k;           /* per sample, from the friend and RING */
static float lvl_smooth;

/* the queues: one the main loop fills, one the render (MIDI in), each with a single writer; the render takes both at
 * wt_begin */
static volatile uint32_t q_ev[2][NQ];
static volatile uint32_t q_w[2], q_r[2];
static void q_put(uint32_t q, uint32_t ev)
{
    uint32_t w = q_w[q];
    if (w - q_r[q] >= NQ)
        return;                          /* full: dropped (32 notes within one 6 ms block) */
    q_ev[q][w % NQ] = ev;
    q_w[q] = w + 1u;
}

void wt_note_on(int32_t note, uint32_t vel) { q_put(0, 1u << 24 | (uint32_t)(note & 127) << 8 | (vel & 127u)); }
void wt_note_off(int32_t note) { q_put(0, 2u << 24 | (uint32_t)(note & 127) << 8); }
void wt_all_off(void) { q_put(0, 3u << 24); }
void wt_midi_on(int32_t note, uint32_t vel) { q_put(1, 1u << 24 | (uint32_t)(note & 127) << 8 | (vel & 127u)); }
void wt_midi_off(int32_t note) { q_put(1, 2u << 24 | (uint32_t)(note & 127) << 8); }

void wt_panic(void)
{
    uint32_t v;
    for (v = 0; v < WT_VOICES; v++) {
        vo[v].note = -1;
        vo[v].stage = ENV_OFF;
        vo[v].env = 0.0f;
    }
}

/* ------------------------------------------------------------------ the table --- */
void wt_init(void)
{
    uint32_t i;
    for (i = 0; i < SHAPE_N; i++)
        sin_t[i] = fm_sin_turns((float)i / (float)SHAPE_N);
    wt_panic();
}

int wt_ready(void) { return ready; }
const int16_t *wt_frame(uint32_t f) { return tab[0][f % WT_FRAMES]; }

void wt_build(const wt_sound_t *s)
{
    static float phs_c[WT_HARM + 1u], phs_s[WT_HARM + 1u], w[SHAPE_N], acc[WT_LEN];
    uint32_t f, h, i, m;
    ready = 0;                           /* the render plays nothing until the new table is whole */
    wt_panic();
    snd = s;
    for (f = 0; f < WT_FRAMES; f++) {
        float t = (float)f / (float)(WT_FRAMES - 1u), peak = 0.0f, scale = 0.0f;
        if (s->shape) {                  /* the shape's harmonics: a plain DFT, WT_HARM of them */
            for (i = 0; i < SHAPE_N; i++)
                w[i] = s->shape((float)i / (float)SHAPE_N, t);
            for (h = 1; h <= WT_HARM; h++) {
                float re = 0.0f, im = 0.0f;
                uint32_t k = 0;
                for (i = 0; i < SHAPE_N; i++) {
                    im += w[i] * sin_t[k];
                    re += w[i] * sin_t[(k + SHAPE_N / 4u) % SHAPE_N];
                    k = (k + h) % SHAPE_N;
                }
                phs_s[h] = im * (2.0f / SHAPE_N);
                phs_c[h] = re * (2.0f / SHAPE_N);
            }
        } else {
            for (h = 1; h <= WT_HARM; h++) {
                phs_s[h] = s->spec(h, t);
                phs_c[h] = 0.0f;
            }
        }
        for (m = 0; m < WT_MIPS; m++) {  /* the widths: 64 >> m harmonics */
            uint32_t top = WT_HARM >> m;
            for (i = 0; i < WT_LEN; i++) {
                float v = 0.0f;
                uint32_t k = 0, step = SHAPE_N / WT_LEN;
                for (h = 1; h <= top; h++) {
                    k = (h * i * step) % SHAPE_N;
                    v += phs_s[h] * sin_t[k] + phs_c[h] * sin_t[(k + SHAPE_N / 4u) % SHAPE_N];
                }
                acc[i] = v;
                if (m == 0 && fm_fabsf(v) > peak)
                    peak = fm_fabsf(v);
            }
            if (m == 0)                  /* each wave as loud at its peak as the next (the narrow ones scaled alike) */
                scale = peak > 1e-6f ? 32000.0f / peak : 0.0f;
            for (i = 0; i < WT_LEN; i++)
                tab[m][f][i] = (int16_t)fm_clampf(acc[i] * scale, -32767.0f, 32767.0f);
            tab[m][f][WT_LEN] = tab[m][f][0];
        }
    }
    wt_knobs(k_shape, k_swoosh, k_wiggle, k_ring);
    ready = 1;
}

/* ------------------------------------------------------------------- voices --- */
static float sec_k(float s) { return s <= 0.0005f ? 1.0f : 1.0f / (s * SR); }

void wt_knobs(float shape, float swoosh, float wiggle, float ring)
{
    float r;
    k_shape = shape;
    k_swoosh = swoosh;
    k_wiggle = wiggle;
    k_ring = ring;
    if (!snd)
        return;
    r = fm_exp2f((ring - 0.5f) * 4.0f);  /* RING: a quarter to four times the friend's own release */
    att_k = sec_k(snd->attack);
    dec_k = sec_k(snd->decay);
    sus_l = snd->sustain;
    rel_k = sec_k(snd->release * r);
}

static void voice_start(voice_t *v, int32_t note, uint32_t vel)
{
    int32_t n = note + 12 * snd->octave;
    float hz = 440.0f * fm_exp2f((float)(n - 69) / 12.0f);
    uint32_t m = 0, top = WT_HARM;
    float inc = hz / SR * 4294967296.0f;
    while (m + 1u < WT_MIPS && (float)top * hz > 18000.0f) {   /* the widest table under the line */
        m++;
        top >>= 1;
    }
    v->note = note;
    v->inc = (uint32_t)fm_clampf(inc, 1.0f, 1.0e9f);
    v->mip = m;
    v->vel = 0.25f + 0.75f * (float)vel / 127.0f;
    v->stage = ENV_ATT;
    v->age = ++age_now;
    if (v->env < 0.001f) {               /* a fresh voice starts at the top of its wave; a taken one goes on */
        v->ph = 0;
        v->lfo = 0.0f;
    }
}

static voice_t *voice_for(int32_t note)
{
    uint32_t i, best = 0, best_age = 0xFFFFFFFFu;
    for (i = 0; i < WT_VOICES; i++)      /* the same note again: its own voice */
        if (vo[i].note == note)
            return &vo[i];
    for (i = 0; i < WT_VOICES; i++)
        if (vo[i].stage == ENV_OFF)
            return &vo[i];
    for (i = 0; i < WT_VOICES; i++)      /* the oldest let go of, else the oldest */
        if (vo[i].stage == ENV_REL && vo[i].age < best_age) {
            best = i;
            best_age = vo[i].age;
        }
    if (best_age != 0xFFFFFFFFu)
        return &vo[best];
    for (i = 0; i < WT_VOICES; i++)
        if (vo[i].age < best_age) {
            best = i;
            best_age = vo[i].age;
        }
    return &vo[best];
}

void wt_begin(uint32_t n)
{
    uint32_t i, q;
    blk_n = n > BLOCK_MAX ? BLOCK_MAX : n;
    for (q = 0; q < 2u; q++)
        while (q_r[q] != q_w[q]) {
            uint32_t ev = q_ev[q][q_r[q] % NQ];
            int32_t note = (int32_t)((ev >> 8) & 127u);
            q_r[q]++;
            if (!ready || !snd)
                continue;
            switch (ev >> 24) {
            case 1:
                voice_start(voice_for(note), note, ev & 127u);
                break;
            case 2:
                for (i = 0; i < WT_VOICES; i++)
                    if (vo[i].note == note && vo[i].stage != ENV_REL && vo[i].stage != ENV_OFF)
                        vo[i].stage = ENV_REL;
                break;
            default:
                for (i = 0; i < WT_VOICES; i++)
                    if (vo[i].stage != ENV_OFF)
                        vo[i].stage = ENV_REL;
                break;
            }
        }
}

static void render(voice_t *v0, uint32_t nv, float *out)
{
    uint32_t i, k, n = blk_n;
    const wt_sound_t *s = snd;
    float base = fm_clampf(s->shape0 + (k_shape - 0.5f) * 1.2f, 0.0f, 1.0f);
    float sweep = s->sweep * k_swoosh * 2.0f;
    float wig = s->wiggle * k_wiggle * 2.0f, wig_inc = s->wiggle_hz * (0.5f + k_wiggle) / SR * (float)n;
    for (i = 0; i < n; i++)
        out[i] = 0.0f;
    for (k = 0; k < nv; k++) {
        voice_t *v = &v0[k];
        float pos, fp, ff, env = v->env, vel = v->vel;
        uint32_t f0, ph = v->ph, inc = v->inc;
        const int16_t *a, *b;
        if (v->stage == ENV_OFF)
            continue;
        /* the place in the table, once a block: the envelope's sweep and the wiggle */
        v->lfo += wig_inc;
        if (v->lfo >= 1.0f)
            v->lfo -= 1.0f;
        pos = fm_clampf(base + sweep * env + wig * fm_sin_turns(v->lfo), 0.0f, 1.0f);
        v->pos = pos;
        fp = pos * (float)(WT_FRAMES - 1u);
        f0 = (uint32_t)fp;
        if (f0 >= WT_FRAMES - 1u)
            f0 = WT_FRAMES - 2u;
        ff = fp - (float)f0;
        a = tab[v->mip][f0];
        b = tab[v->mip][f0 + 1u];
        for (i = 0; i < n; i++) {
            uint32_t j = ph >> 24;
            float fr = (float)((ph >> 8) & 0xFFFFu) * (1.0f / 65536.0f);
            float sa = (float)a[j] + ((float)a[j + 1u] - (float)a[j]) * fr;
            float sb = (float)b[j] + ((float)b[j + 1u] - (float)b[j]) * fr;
            switch (v->stage) {
            case ENV_ATT:
                env += att_k;
                if (env >= 1.0f) {
                    env = 1.0f;
                    v->stage = ENV_DEC;
                }
                break;
            case ENV_DEC:
                env += (sus_l - env) * dec_k * 4.0f;
                if (env - sus_l < 0.001f)
                    v->stage = ENV_SUS;
                break;
            case ENV_REL:
                env -= env * rel_k * 4.0f + 0.00001f;
                if (env <= 0.0f) {
                    env = 0.0f;
                    v->stage = ENV_OFF;
                    v->note = -1;
                }
                break;
            default:
                break;
            }
            out[i] += (sa + (sb - sa) * ff) * env * vel;
            ph += inc;
        }
        v->ph = ph;
        v->env = env;
    }
}

void wt_voices_a(void)
{
    if (ready && snd)
        render(&vo[0], WT_VOICES / 2u, buf_a);
    else
        for (uint32_t i = 0; i < blk_n; i++)
            buf_a[i] = 0.0f;
}
void wt_voices_b(void)
{
    if (ready && snd)
        render(&vo[WT_VOICES / 2u], WT_VOICES / 2u, buf_b);
    else
        for (uint32_t i = 0; i < blk_n; i++)
            buf_b[i] = 0.0f;
}
void wt_drop_b(void)
{
    for (uint32_t i = 0; i < blk_n; i++)
        buf_b[i] = 0.0f;
}

void wt_end(int32_t *lr, uint32_t n, float gain)
{
    uint32_t i;
    float g = gain * 8388607.0f / 1.2f, pk = 0.0f;
    if (n > blk_n)
        n = blk_n;
    for (i = 0; i < n; i++) {            /* the halves a little apart, then a soft ceiling: tanh */
        float l = (buf_a[i] * 0.58f + buf_b[i] * 0.42f) * (0.22f / 32768.0f);
        float r = (buf_a[i] * 0.42f + buf_b[i] * 0.58f) * (0.22f / 32768.0f);
        if (fm_fabsf(l) > pk)
            pk = fm_fabsf(l);
        lr[2 * i] = (int32_t)(fm_tanhf(l * 1.2f) * g);
        lr[2 * i + 1] = (int32_t)(fm_tanhf(r * 1.2f) * g);
    }
    lvl_smooth += (fm_minf(pk, 1.0f) - lvl_smooth) * 0.2f;
}

/* ------------------------------------------------------------ for the screen --- */
uint32_t wt_sounding(void)
{
    uint32_t v, m = 0;
    for (v = 0; v < WT_VOICES; v++)
        if (vo[v].stage != ENV_OFF)
            m |= 1u << v;
    return m;
}
float wt_pos(void)
{
    uint32_t v, best_age = 0;
    float p = -1.0f;
    for (v = 0; v < WT_VOICES; v++)
        if (vo[v].stage != ENV_OFF && vo[v].age >= best_age) {
            best_age = vo[v].age;
            p = vo[v].pos;
        }
    return p;
}
int32_t wt_voice_note(uint32_t v) { return v < WT_VOICES && vo[v].stage != ENV_OFF ? vo[v].note : -1; }
float wt_level(void) { return lvl_smooth; }
