/* SPDX-License-Identifier: GPL-3.0-only
 * Rainbow Waves: the crew, in the order PRESET turns through them (their pictures: crew_art.h, made by
 * tools/crew_art.py from Rainbow mode's own art) */
#pragma once
#include "wt.h"

#define CREW_N 14u
typedef struct {
    const char *name;
    uint32_t rgb;                        /* the friend's colour, 0xRRGGBB */
    wt_sound_t sound;
} crew_t;
extern const crew_t CREW[CREW_N];
