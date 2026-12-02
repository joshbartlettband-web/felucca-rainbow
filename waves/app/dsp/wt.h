/* SPDX-License-Identifier: GPL-3.0-only
 * Rainbow Waves: the wavetable engine. Each friend is a table of WT_FRAMES single-cycle waves that a voice glides
 * through (its SHAPE). Every table is built band-limited at WT_MIPS widths, so a high note never aliases. */
#pragma once
#include <stdint.h>

#define WT_LEN 256u                      /* samples per wave */
#define WT_FRAMES 8u                     /* waves per table */
#define WT_MIPS 6u                       /* the same table with 64, 32, 16, 8, 4 and 2 harmonics */
#define WT_HARM 64u
#define WT_VOICES 8u                     /* four on each core */

/* a friend's sound: a wave shape or a spectrum, moved by t (0 the first wave, 1 the last), and how it plays */
typedef struct {
    float (*shape)(float x, float t);    /* one cycle, x in [0, 1): -1 .. 1 (or 0: spec) */
    float (*spec)(uint32_t h, float t);  /* harmonic h's level (1 = the fundamental), sine phase */
    float attack, decay, sustain, release;   /* seconds, seconds, 0..1, seconds */
    float shape0;                        /* where a note starts in the table, 0..1 */
    float sweep;                         /* how far the envelope moves it (+ or -) */
    float wiggle_hz, wiggle;             /* a slow wobble through the table */
    int8_t octave;                       /* the friend's register */
} wt_sound_t;

void wt_init(void);
void wt_build(const wt_sound_t *s);      /* main loop: the table for a friend (notes stop meanwhile) */
const int16_t *wt_frame(uint32_t f);     /* main loop: wave f of the table at its widest (for the screen) */
int wt_ready(void);

/* the player's hands on it (main loop): SHAPE, SWOOSH, WIGGLE, RING; each 0..1, 0.5 the friend's own */
void wt_knobs(float shape, float swoosh, float wiggle, float ring);

/* notes, queued and taken at the start of each block: from the main loop, and from the render (MIDI in) */
void wt_note_on(int32_t note, uint32_t vel);
void wt_note_off(int32_t note);
void wt_all_off(void);
void wt_midi_on(int32_t note, uint32_t vel);
void wt_midi_off(int32_t note);
void wt_panic(void);

/* the render: begin, the two halves (any core each), then the mix into the output */
void wt_begin(uint32_t n);
void wt_voices_a(void);                  /* voices 0..3 */
void wt_voices_b(void);                  /* voices 4..7 */
void wt_drop_b(void);                    /* the second half lost: silence it for this block */
void wt_end(int32_t *lr, uint32_t n, float gain);

/* for the screen and the lights */
uint32_t wt_sounding(void);              /* bit v: voice v sounds */
float wt_pos(void);                      /* the newest voice's place in the table, 0..1 (-1: none) */
int32_t wt_voice_note(uint32_t v);       /* -1: free */
float wt_level(void);                    /* the output's level, 0..1, smoothed */
