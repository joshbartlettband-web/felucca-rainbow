/* SPDX-License-Identifier: GPL-3.0-only
 * Rainbow Waves: a wavetable synth for kids on the FM-1, with Rainbow mode's friends. Built on fm1-base (Charles
 * Vestal, MPL-2.0): this file follows its template's app.c. Part of the unity build (device/unity.c,
 * host/plat_host.c), after the platform: gfx.c and announce.c are in scope.
 *
 * The keys play the friend; PRESET (or SELECT) picks another; K1..K4 are SHAPE, SWOOSH, WIGGLE and RING; OCT- and
 * OCT+ move an octave; SAVE keeps it all; HOME held shows the grown-ups' numbers. The screen is the friend's band
 * and its wavetable as a rainbow landscape, the line that plays lit white. The second core plays four of the eight
 * voices (Album's way: fm1-base's plat_cpu2_*). */
#include "fastmath.h"
#include "wt.h"
#include "crew.h"
#include "crew_art.h"
#include "kidfont.h"

#define WAVES_VERSION "0.1"
#define SET_MAGIC 0x52575631u            /* "RWV1" */
#define KNOB_STEPS 32
typedef struct {
    uint32_t magic;
    uint8_t friend;
    int8_t octave;                       /* -2 .. +2 */
    uint8_t knob[4];                     /* SHAPE, SWOOSH, WIGGLE, RING: 0 .. KNOB_STEPS, KNOB_STEPS / 2 the friend's own */
    uint8_t one_core;                    /* the second core left off (it failed at a start) */
    uint8_t rsv[1];
} settings_t;
static settings_t set;
static uint8_t set_dirty;

static const char *const KNOB_NAME[4] = {"SHAPE", "SWOOSH", "WIGGLE", "RING"};

/* ------------------------------------------------------------------ cores --- */
static volatile uint8_t c2_lost;         /* the render: the second core was given up */

static void c2_job(uint32_t arg)         /* on the second core: voices 4..7 */
{
    (void)arg;
    wt_voices_b();
}

static void midi_in(void)                /* audio interrupt: notes from USB and TRS */
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = (pkt >> 8) & 0xFFu, d1 = (pkt >> 16) & 0x7Fu, d2 = pkt >> 24;
        if ((st & 0xF0u) == 0x90u && d2)
            wt_midi_on((int32_t)d1, d2);
        else if ((st & 0xF0u) == 0x80u || (st & 0xF0u) == 0x90u)
            wt_midi_off((int32_t)d1);
    }
}

static float gain_now;
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    float gain = (float)master_q12 / 4096.0f;
    midi_in();
    gain_now += (gain - gain_now) * 0.5f;    /* MASTER eases over a few blocks: no step */
    wt_begin(n);
    if (plat_cpu2_on() && plat_cpu2_run(c2_job, 0)) {   /* the second core takes its half while this one works */
        wt_voices_a();
        if (plat_cpu2_wait() != 0) {     /* given up (a misread, a fault, late): its half of this block dropped */
            wt_drop_b();
            c2_lost = 1;
        }
    } else {
        wt_voices_a();
        wt_voices_b();
    }
    wt_end(lr, n, gain_now);
}

void app_panic(void) { wt_panic(); }

/* --------------------------------------------------------------- settings --- */
static void settings_defaults(void)
{
    uint32_t i;
    set.magic = SET_MAGIC;
    set.friend = 0;
    set.octave = 0;
    for (i = 0; i < 4u; i++)
        set.knob[i] = KNOB_STEPS / 2;
    set.one_core = 0;
}

static void settings_load(void)
{
    uint32_t i, bad = 0;
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || set.magic != SET_MAGIC)
        bad = 1;
    for (i = 0; i < 4u; i++)
        bad |= set.knob[i] > KNOB_STEPS;
    if (bad || set.friend >= CREW_N || set.octave < -2 || set.octave > 2 || set.one_core > 1u)
        settings_defaults();
}

static void knobs_to_engine(void)
{
    wt_knobs((float)set.knob[0] / KNOB_STEPS, (float)set.knob[1] / KNOB_STEPS, (float)set.knob[2] / KNOB_STEPS,
             (float)set.knob[3] / KNOB_STEPS);
}

static uint8_t c2_runs;
void app_init(void)
{
    settings_load();
    wt_init();
    knobs_to_engine();
    wt_build(&CREW[set.friend].sound);
    if (!set.one_core && plat_cpu2_barred()) {   /* the last start crashed with two: one from now on, kept */
        set.one_core = 1;
        plat_store_save(OBJ_SETTINGS, &set, sizeof set);
    }
    c2_runs = !set.one_core && plat_cpu2_set(1) == 0;
}

/* --------------------------------------------------------------------- UI --- */
static struct {
    char msg[2][24];
    uint32_t msg_until;
    uint32_t keys, btn;
    uint32_t boot_at;                    /* app_ui_init: the lights' roll starts */
    uint32_t played_at;                  /* the last key: the idle sparkle waits a while after it */
    uint32_t frames, fps, fps_at;
    float flow;                          /* the landscape's drift */
    uint8_t redraw_band;
} ui;

static void text_cat(char *d, const char *s)
{
    while (*d)
        d++;
    while (*s)
        *d++ = *s++;
    *d = 0;
}

static void int_text(int32_t v, char *b)
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    if (v < 0)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
}

void app_say(const char *a, const char *b)
{
    uint32_t i;
    char t[48];
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1300u;
    ui.redraw_band = 1;
    if (ann_on()) {
        t[0] = 0;
        text_cat(t, ui.msg[0]);
        if (ui.msg[1][0]) {
            text_cat(t, " ");
            text_cat(t, ui.msg[1]);
        }
        ann_say(t, 0, ANN_NOW);
    }
}

static void speak(void)
{
    if (ann_on() && ann_where())
        ann_say(CREW[set.friend].name, 0, ANN_NOW);
    ann_tick(plat_ms());
}

static uint16_t c565(uint32_t rgb)
{
    return (uint16_t)(((rgb >> 19) & 31u) << 11 | ((rgb >> 10) & 63u) << 5 | ((rgb >> 3) & 31u));
}
static uint32_t rgb_mix(uint32_t a, uint32_t b, float t)   /* a toward b */
{
    uint32_t r = 0, s;
    for (s = 0; s < 24u; s += 8u) {
        float x = (float)((a >> s) & 255u), y = (float)((b >> s) & 255u);
        r |= (uint32_t)(x + (y - x) * t + 0.5f) << s;
    }
    return r;
}

static void friend_set(int32_t d)
{
    int32_t f = ((int32_t)set.friend + d) % (int32_t)CREW_N;
    if (f < 0)
        f += CREW_N;
    set.friend = (uint8_t)f;
    set_dirty = 1;
    wt_build(&CREW[f].sound);            /* (notes stop: the new friend starts quiet) */
    ui.redraw_band = 1;
    ui.msg_until = 0;
    if (ann_on())
        ann_say(CREW[f].name, 0, ANN_NOW);
}

static void octave_step(int32_t d)
{
    int32_t o = clamp(set.octave + d, -2, 2);
    char t[4];
    if (o == set.octave)
        return;
    wt_all_off();                        /* a key held across the change would not find its note off */
    set.octave = (int8_t)o;
    set_dirty = 1;
    t[0] = o < 0 ? '-' : '+';
    t[1] = (char)('0' + (o < 0 ? -o : o));
    t[2] = 0;
    app_say("OCTAVE", t);
}

static void input(void)
{
    uint32_t keys, btn = plat_buttons(), k;
    int32_t e;
    touch_poll();
    keys = touch_keys();
    for (k = 0; k < NKEYS; k++) {        /* key 0 is F3 (MIDI 53) */
        uint32_t bit = 1u << k;
        int32_t note = 53 + (int32_t)k + 12 * set.octave;
        if ((keys & bit) && !(ui.keys & bit)) {
            uint32_t v = touch_vel(k);
            wt_note_on(note, v);
            ui.played_at = plat_ms();
            plat_midi_send(0x09u | 0x90u << 8 | (uint32_t)note << 16 | v << 24, TO_USB);
        } else if (!(keys & bit) && (ui.keys & bit)) {
            wt_note_off(note);
            plat_midi_send(0x08u | 0x80u << 8 | (uint32_t)note << 16, TO_USB);
        }
    }
    for (k = 0; k < NB; k++) {
        uint32_t bit = 1u << k;
        if (!(btn & bit) || (ui.btn & bit))
            continue;
        if (k == B_OCTDN)
            octave_step(-1);
        else if (k == B_OCTUP)
            octave_step(1);
        else if (k == B_SAVE) {
            if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0) {
                set_dirty = 0;
                app_say("SAVED", "");
            } else {
                app_say("SAVE", "FAILED");
            }
        } else if (k == B_HOME) {
            ui.redraw_band = 1;
        }
    }
    if ((ui.btn ^ btn) >> B_HOME & 1u)   /* HOME let go: the band as it was */
        ui.redraw_band = 1;
    for (k = 0; k < NE; k++) {
        if ((e = plat_enc((int)k)) == 0)
            continue;
        if (k == EN_PRESET || k == EN_SELECT) {
            friend_set(e > 0 ? 1 : -1);
        } else if (k >= EN_K1) {
            uint32_t i = k - EN_K1;
            char t[8];
            set.knob[i] = (uint8_t)clamp((int32_t)set.knob[i] + e, 0, KNOB_STEPS);
            set_dirty = 1;
            knobs_to_engine();
            int_text((int32_t)set.knob[i], t);
            app_say(KNOB_NAME[i], t);
        }
    }
    ui.keys = keys;
    ui.btn = btn;
}

void app_input_only(void) { input(); }

/* ----------------------------------------------------------------- lights --- */
/* At the start the light rolls along the keys, left to right and back, a tail behind it, and round the buttons.
 * Then: the keys held lit, the notes still ringing half lit, PLAY's green blinking with the wiggle, OCT- or OCT+
 * lit while the octave is moved, SAVE lit while there is something to keep. After half a minute with nothing
 * played, a slow wave of light rolls across the keys now and then. */
#define BOOT_MS 1600u
static const uint8_t RING_ORDER[NB] = {B_FX, B_SEL, B_ENV, B_LFO, B_EDIT, B_GLO, B_HOME, B_SAVE, B_ARP, B_SEQ,
                                       B_PLAY, B_REC, B_OCTDN, B_OCTUP};

static int boot_rolling(void) { return plat_ms() - ui.boot_at < BOOT_MS; }

static void lights(void)
{
    uint32_t now = plat_ms(), t = now - ui.boot_at, k, lit = 0, mid = 0, b_lit = 0, b_mid = 0, v;
    if (t < BOOT_MS) {
        /* there (0..800 ms) and back (800..1600 ms), the head a key wide, three keys of tail */
        float p = t < BOOT_MS / 2u ? (float)t / (BOOT_MS / 2u) * (NKEYS + 3) - 1.5f
                                   : (float)(BOOT_MS - t) / (BOOT_MS / 2u) * (NKEYS + 3) - 1.5f;
        int up = t < BOOT_MS / 2u;
        for (k = 0; k < NKEYS; k++) {
            float d = up ? p - (float)k : (float)k - p;
            if (d >= -0.5f && d < 0.5f)
                lit |= 1u << k;
            else if (d >= 0.5f && d < 3.5f)
                mid |= 1u << k;
        }
        v = t * NB / (BOOT_MS / 2u) % NB;  /* the buttons: round twice */
        b_lit = 1u << RING_ORDER[v];
        b_mid = 1u << RING_ORDER[(v + NB - 1u) % NB] | 1u << RING_ORDER[(v + NB - 2u) % NB];
        plat_lights(b_lit, lit, 0, 0, 0);
        plat_lights_mid(b_mid, mid);
        return;
    }
    lit = ui.keys;
    for (v = 0; v < WT_VOICES; v++) {    /* the notes still ringing */
        int32_t n = wt_voice_note(v), k2 = n - 53 - 12 * set.octave;
        if (n >= 0 && k2 >= 0 && k2 < (int32_t)NKEYS)
            mid |= 1u << k2;
    }
    if (now - ui.played_at > 30000u && !wt_sounding()) {   /* idle: a slow wave every four seconds */
        uint32_t ph = (now - ui.played_at) % 4000u;
        if (ph < 1400u) {
            float p = (float)ph / 1400.0f * (NKEYS + 4) - 2.0f;
            for (k = 0; k < NKEYS; k++)
                if (fm_fabsf(p - (float)k) < 1.5f)
                    mid |= 1u << k;
        }
    }
    if (set.knob[2] > 0) {               /* PLAY's green: the wiggle's pace */
        const wt_sound_t *s = &CREW[set.friend].sound;
        float hz = s->wiggle_hz * (0.5f + (float)set.knob[2] / KNOB_STEPS);
        if (s->wiggle > 0.0f && fm_sin_turns((float)now * 0.001f * hz) > 0.0f)
            b_lit |= LED_PLAY_GREEN;
    }
    if (set.octave < 0)
        b_lit |= 1u << B_OCTDN;
    if (set.octave > 0)
        b_lit |= 1u << B_OCTUP;
    if (set_dirty)
        b_lit |= 1u << B_SAVE;
    b_lit |= ui.btn;
    plat_lights(b_lit, lit, 0, 0, 1);
    plat_lights_mid(b_mid, mid & ~lit);
}

/* ------------------------------------------------------------------ screen --- */
#define BAND_H 56
#define TL 16                            /* the landscape's lines, back to front */
#define TOP BAND_H
static int16_t ty[TL][240];
static uint8_t tx0[TL], tx1[TL];
static uint16_t tcol[TL], tfill[TL];
static const uint32_t RAINBOW[6] = {0xEC3440u, 0xFF8C1Eu, 0xFFD82Eu, 0x50C85Au, 0x3880F4u, 0x9658E2u};

static uint32_t rainbow_at(float u)      /* 0 red .. 1 purple */
{
    float p = fm_clampf(u, 0.0f, 1.0f) * 5.0f;
    uint32_t i = (uint32_t)p;
    if (i >= 5u)
        return RAINBOW[5];
    return rgb_mix(RAINBOW[i], RAINBOW[i + 1u], p - (float)i);
}

/* the table's waves, front (the first) to back (the last), as hills: each line's height at each column */
static void terrain_geom(float pos)
{
    int32_t d, x;
    int hi = pos >= 0.0f ? (int)((1.0f - pos) * (TL - 1) + 0.5f) : -1;
    float base_pos = fm_clampf(CREW[set.friend].sound.shape0 + ((float)set.knob[0] / KNOB_STEPS - 0.5f) * 1.2f, 0.0f, 1.0f);
    int rest = (int)((1.0f - base_pos) * (TL - 1) + 0.5f);
    for (d = 0; d < TL; d++) {
        float z = (float)d / (TL - 1), s = 0.48f + 0.52f * z, w = 224.0f * s, x0 = 120.0f - w * 0.5f;
        float base = (float)TOP + 52.0f + z * z * 0.4f * 128.0f + z * 0.6f * 128.0f, amp = 44.0f * s;
        float fp = (1.0f - z) * (WT_FRAMES - 1u), ff;
        uint32_t f0 = (uint32_t)fp, back;
        const int16_t *a, *b;
        uint32_t c;
        if (f0 >= WT_FRAMES - 1u)
            f0 = WT_FRAMES - 2u;
        ff = fp - (float)f0;
        a = wt_frame(f0);
        b = wt_frame(f0 + 1u);
        tx0[d] = (uint8_t)clamp((int32_t)x0, 0, 239);
        tx1[d] = (uint8_t)clamp((int32_t)(x0 + w), 0, 239);
        for (x = tx0[d]; x <= tx1[d]; x++) {
            float u = ((float)x - x0) / w, taper = fm_sin_turns(u * 0.5f);
            float si = (u + ui.flow) * WT_LEN, fr;
            uint32_t j;
            int32_t jj = (int32_t)si;
            fr = si - (float)jj;
            j = (uint32_t)jj % WT_LEN;
            {
                float sa = a[j] + (a[j + 1u] - a[j]) * fr, sb = b[j] + (b[j + 1u] - b[j]) * fr;
                float v = (sa + (sb - sa) * ff) * (1.0f / 32768.0f);
                ty[d][x] = (int16_t)(base - (v * 0.8f + 0.25f) * amp * fm_sqrtf(taper));
            }
        }
        c = rainbow_at(1.0f - z);        /* the front red, the back purple */
        back = rgb_mix(c, 0x120A24u, 0.85f - 0.25f * z);
        if (d == hi) {                   /* the wave playing now: white, its hill lit with the friend's colour */
            tcol[d] = 0xFFFFu;
            tfill[d] = c565(rgb_mix(CREW[set.friend].rgb, 0x120A24u, 0.55f));
        } else if (hi < 0 && d == rest) {   /* nothing playing: where a note would start, softly */
            tcol[d] = c565(rgb_mix(c, 0xFFFFFFu, 0.5f));
            tfill[d] = c565(back);
        } else {
            tcol[d] = c565(c);
            tfill[d] = c565(back);
        }
    }
}

static void terrain_draw(void)
{
    int32_t y0, x, d, y;
    for (y0 = TOP; y0 < 240; y0 += 56) {
        int32_t h = 240 - y0 < 56 ? 240 - y0 : 56, r;
        cv_begin(240, (uint32_t)h, 0);
        for (r = 0; r < h; r++) {        /* the sky: night purple, lighter toward the hills */
            uint16_t c = swap16(c565(rgb_mix(0x0E0820u, 0x3A1E5Au, (float)(y0 + r - TOP) / (240.0f - TOP))));
            for (x = 0; x < 240; x++)
                cv_px[r * 240 + x] = c;
        }
        for (x = 0; x < 240; x++) {      /* each column, front to back: what is higher than all in front shows */
            int32_t top = 240;
            for (d = TL - 1; d >= 0; d--) {
                if (x < tx0[d] || x > tx1[d])
                    continue;
                y = ty[d][x];
                if (y >= top)
                    continue;
                {
                    int32_t a = y < y0 ? y0 : y, b = top > y0 + h ? y0 + h : top, yy;
                    uint16_t lc = swap16(tcol[d]), fc = swap16(tfill[d]);   /* (the canvas holds them swapped) */
                    for (yy = a; yy < b; yy++)
                        cv_px[(yy - y0) * 240 + x] = yy - y < 2 ? lc : fc;
                }
                top = y;
            }
        }
        cv_blit(0, (uint32_t)y0);
    }
}

/* Rainbow mode's band letters (kidfont.h), white with a dark outline, sc screen pixels to a font pixel; n letters of s */
#define KID_INK 0x341A3Au
static int32_t kf_w(uint32_t n, int32_t sc) { return n ? (int32_t)n * 6 * sc - sc : 0; }
static void kf_text(int32_t x, int32_t y, const char *s, uint32_t n, int32_t sc)
{
    uint32_t pass, i;
    int32_t gx, gy;
    for (pass = 0; pass < 2u; pass++)   /* the outline under, then the letters */
        for (i = 0; i < n && s[i]; i++) {
            int32_t g = kf_glyph(s[i]);
            if (g < 0)
                continue;
            for (gy = 0; gy < 7; gy++)
                for (gx = 0; gx < 5; gx++)
                    if (KF_FONT[g][gy] >> (4 - gx) & 1u) {
                        int32_t px = x + ((int32_t)i * 6 + gx) * sc, py = y + gy * sc;
                        if (pass == 0)
                            cv_rect(px - 2, py - 2, sc + 4, sc + 4, c565(KID_INK));
                        else
                            cv_rect(px, py, sc, sc, 0xFFFFu);
                    }
        }
}
static uint32_t str_n(const char *s)
{
    uint32_t n = 0;
    while (s[n])
        n++;
    return n;
}
/* a name or a message in the band beside the picture: one line at 3, else two at 3 (split at the last space), else 2 */
#define BAND_X 62
#define BAND_W (240 - BAND_X - 6)
static void band_words(const char *s)
{
    uint32_t n = str_n(s), cut = n, i;
    for (i = 0; i < n; i++)
        if (s[i] == ' ')
            cut = i;
    if (kf_w(n, 3) <= BAND_W) {
        kf_text(BAND_X, (BAND_H - 21) / 2, s, n, 3);
    } else if (cut < n && kf_w(cut, 3) <= BAND_W && kf_w(n - cut - 1u, 3) <= BAND_W) {
        kf_text(BAND_X, 4, s, cut, 3);
        kf_text(BAND_X, 4 + 21 + 6, s + cut + 1, n - cut - 1u, 3);
    } else {
        kf_text(BAND_X, (BAND_H - 14) / 2, s, n, 2);
    }
}

static void band_draw(void)
{
    const crew_t *c = &CREW[set.friend];
    uint32_t x, y;
    const uint16_t *pic = CREW_ART[set.friend];
    char t[40];
    cv_begin(240, BAND_H, c565(c->rgb));
    for (y = 0; y < CREW_ART_W; y++)
        for (x = 0; x < CREW_ART_W; x++)
            if (pic[y * CREW_ART_W + x] != CREW_ART_KEY)
                cv_pset((int32_t)(4u + x), (int32_t)(4u + y), pic[y * CREW_ART_W + x]);
    if (ui.btn >> B_HOME & 1u) {         /* HOME held: the grown-ups' numbers */
        char n[12];
        t[0] = 0;
        text_cat(t, "V" WAVES_VERSION "  ");
        int_text((int32_t)ui.fps, n);
        text_cat(t, n);
        text_cat(t, " FPS");
        kf_text(BAND_X, 6, t, str_n(t), 2);
        kf_text(BAND_X, 30, plat_cpu2_on() ? "TWO CORES" : c2_lost ? "ONE CORE LOST" : "ONE CORE",
                plat_cpu2_on() ? 9u : c2_lost ? 13u : 8u, 2);
    } else if (plat_ms() < ui.msg_until) {   /* a knob or a button: its word and value, for a moment */
        t[0] = 0;
        text_cat(t, ui.msg[0]);
        if (ui.msg[1][0]) {
            text_cat(t, " ");
            text_cat(t, ui.msg[1]);
        }
        band_words(t);
    } else {
        band_words(c->name);
    }
    cv_blit(0, 0);
}

void app_ui_init(void)
{
    touch_on(1);
    lcd_fill(0, 0, 240, 240, 0);
    ui.boot_at = plat_ms();
    ui.played_at = plat_ms();
    ui.fps_at = plat_ms();
    ui.redraw_band = 1;
    if (!c2_runs && !set.one_core)       /* it did not answer at the start: say so once */
        app_say("ONE CORE", "");
}

void app_frame(void)
{
    static uint32_t msg_shown;
    uint32_t now = plat_ms();
    float pos;
    input();
    speak();
    lights();
    if (ui.msg_until && now >= ui.msg_until) {
        ui.msg_until = 0;
        ui.redraw_band = 1;
    }
    if (ui.msg_until != msg_shown) {
        msg_shown = ui.msg_until;
        ui.redraw_band = 1;
    }
    if (ui.redraw_band || (ui.btn >> B_HOME & 1u && now - ui.fps_at < 20u)) {
        ui.redraw_band = 0;
        band_draw();
    }
    if (!wt_ready())
        return;
    pos = wt_pos();
    ui.flow += pos >= 0.0f ? 0.004f : 0.0008f;   /* the hills drift, faster while something plays */
    if (ui.flow >= 1.0f)
        ui.flow -= 1.0f;
    terrain_geom(pos);
    terrain_draw();
    ui.frames++;
    if (now - ui.fps_at >= 1000u) {
        ui.fps = ui.frames * 1000u / (now - ui.fps_at);
        ui.frames = 0;
        ui.fps_at = now;
    }
}

/* ------------------------------------------------------------ companion --- */
int app_file_busy(void) { return 0; }
void app_file_changed(uint32_t obj)
{
    if (obj != OBJ_SETTINGS)
        return;
    settings_load();
    set_dirty = 0;
    knobs_to_engine();
    wt_build(&CREW[set.friend].sound);
    ui.redraw_band = 1;
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "friend"))
        *got = set.friend;
    else if (!strcmp(what, "octave"))
        *got = set.octave;
    else if (!strcmp(what, "dirty"))
        *got = set_dirty;
    else if (!strcmp(what, "cores"))
        *got = plat_cpu2_on() ? 2 : 1;
    else if (!strcmp(what, "voices"))
        *got = __builtin_popcount(wt_sounding());
    else if (!strcmp(what, "booting"))
        *got = boot_rolling();
    else if (!strncmp(what, "knob", 4))  /* knobN: K(N+1)'s value */
        *got = set.knob[atoi(what + 4) & 3];
    else
        return 0;
    return 1;
}
#endif
