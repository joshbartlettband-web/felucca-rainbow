/* SPDX-License-Identifier: GPL-3.0-only */
/* RAINBOW MODE (FELUCCA_KID): the FM-1 as a toy for a small child. It is on from power-up; holding HOME and SAVE
 * together for 3 s leaves it for the full Felucca until the next power-up.
 *   Keys        play the friend's sound; the band shows the note's letter, big, in its colour (C red, D orange,
 *               E yellow, F green, G teal, A purple, B pink, as the coloured bells and tubes of music classes),
 *               and the friend hops
 *   PRESETS     the next / previous friend (58, each a picture, a sound, a home sky and a favourite beat:
 *               tools/gen_kid_art.py, KID_SOUND)
 *   ALGORITHM   how the keys play, a step a turn, each with a picture: 1 FRIEND, 3 FRIENDS (a key plays the major
 *               chord built on it, black keys too), STRUM (an Omnichord: black keys pick a chord, white keys strum it), ACCORDION (a black key plays
 *               its chord, white keys their own notes), GUESS (an ear game: a friend sings a note,
 *               the child finds it), FOLLOW (songs to learn: the next key lights, SEQ the next song). Keys held together
 *               show their letters in their colours and the chord's name
 *   SELECT      the beat slower / faster
 *               .. with OCT- or OCT+ held: a family at a time (DUCKS, PETS, FARM ..), its first friend, its name in the band
 *   OCT- / OCT+ the keys an octave down / up, two at most: low notes, a big friend; high notes, a small one
 *   KNOB 1      BUDDY: a second, smaller friend sings along, a third, a fifth or an octave above (seq.c kb_bud)
 *   KNOB 2      day / night: the sky, the sun and the moon, and the sound gets darker (fx.c dark_block)
 *   KNOB 3      echo: delay and reverb, and copies of the friend that follow it
 *   KNOB 4      wiggle: vibrato, and the friend wobbles
 *   FX SCL ENV LFO EDIT GLO   two effects a button: a tap, the first (lit); the next tap, the second (blinking); the
 *               next, off. HICCUP / BUZZ (repeats), BACKWARDS / CAVE, SLEEPY (tape stop) / UNDERWATER, SQUEAKY (an
 *               octave up) / MAGIC, GIANT (an octave down) / ROBOT, FREEZE / RADIO: Felucca's performance effects
 *               (perform.c) on the friend's sound only (fx.c fx_fr), on until tapped off or switched off; and the
 *               friend shakes, turns round, droops and dozes, shrinks, grows, turns to ice, and the rest
 *   PLAY        the beat: drums (track 4) and a bass line in key (track 2), the friend dances to it; SEQ: the next
 *               of eleven beats
 *   ARP         sparkle: a held key plays up and down
 *   REC         the next sky (rainbow, stars, hearts, bubbles, flowers, confetti, clouds, snow, leaves, desert), with
 *               confetti
 *   HOME        a surprise friend
 *   SAVE 2 s    THE LIBRARY: eight song books and a train to play them one after another (kl_*, below)
 *   SAVE        WRITE: the child writes a song on a big staff, each note a friend (kw_*, below); SAVE again, back
 *   THE STAFF   a treble clef drops in at the top when the child plays, and writes the notes as coloured noteheads, up to 8,
 *               chords stacked, black keys with a # or a b as the band spells them, ledger lines, 8VA / 8VB over the
 *               staff for the octave (OCT); each note's value by how long it was held against the beat (a sixteenth ..
 *               a whole, growing while held); it goes after 6 s of quiet. The big letter stays in the band
 *   LOW BATTERY a little battery at the band's top right when the battery is low: one red bar, then empty and
 *               blinking red (the full Felucca's reading: kid_batt_setup); nothing otherwise
 *   HOME held 1 s, then OCT- / OCT+   the grown-ups' VOLUME: how loud MASTER can go (8 steps, kept over power-off)
 *   HOME held 1 s, then ALGORITHM the grown-ups' NAME: the name the hello greets (PRESETS a letter, ALGORITHM the next,
 *                                 SAVE keeps it, HOME leaves it as it was), kept over power-off
 *   HOME held 1 s, then SELECT    the grown-ups' KEY: the white keys in C or another key, everything tuned moving
 *               together (kept over power-off)
 *   HOME held 1 s, then PRESETS   the grown-ups' LOOK-ALIKES: left shows original stand-ins for the friends drawn
 *               after TV and film characters (the same sounds), right the originals (kept over power-off)
 *   HOME held 1 s, then SEQ / REC FOLLOW's FAVORITES: SEQ goes through every song, REC puts a heart on it or takes
 *               it off; then SEQ alone goes through the hearted songs only (all of them while none is), kept over power-off
 * MASTER is capped at that level (the default is about half) for small ears, and the output limiter's ceiling
 * follows it, so an effect cannot make the toy louder than a plain note (kid_master). Everything else (USB, MIDI,
 * the editor, the web installer) works as in the full Felucca.
 * The screen has no frame buffer: a changed area is drawn row strip by row strip into the two halves of the
 * canvas (gfx.c cv_px), one strip computed while the other goes to the panel. */
#ifndef FELUCCA_KID
#define FELUCCA_KID 1
#endif
#if FELUCCA_KID
#include "kid_art.h"                    /* KID_N friends: KID_NAME, KID_PAL, KID_RLE (tools/gen_kid_art.py); and
                                         * KID_HELLO_NAME, the child's name in the hello (from the build's environment,
                                         * KID_NAME: kept out of the source; none, a plain HI!) */
#include "rainbow_release.h"            /* RAINBOW_RELEASE and RAINBOW_FRIEND: this release (RELEASES.md, tools/releases.py) */

#define KID_BAND_Y 184u                 /* the band at the bottom (the name, the note, a knob's word) */
#define KID_GROUND 182                  /* the friend stands here */
#define KID_VOL_BYTE (favorites.factory[15][26])   /* the VOLUME level, ^ 6 (0 = 6, the default; settings_persist.c), in
                                                    * bits 0..6; bit 7: the look-alikes' stand-ins shown (kid_art) */
#define KID_HIDE_BIT 0x80u
#define KID_VOL_DEF 6u
#define KID_VOL_HOLD_MS 1000u           /* HOME held this long opens the VOLUME (then OCT- / OCT+) */
#define KID_ABOUT_MS 1600u              /* .. and shows the release this long first (any grown-ups' control: at once) */
#define KID_LIM_X2 30u                  /* the limiter's ceiling is song.master_q12 * 15 (a plain chord over the beat peaks
                                         * at about 0.8 of it, any friend: web/emu/kid_test.mjs); below the full Felucca's
                                         * ceiling it catches every peak at once (fx.c master_out) */
/* MASTER at most this at VOLUME 1 .. 8 (song.master_q12, 4096 = full): steps of about 3 dB; 6 is the old half */
static const uint16_t KID_VOL_CAP[8] = {362, 512, 724, 1024, 1448, 2048, 2896, 4096};
#define KID_EXIT_MS 3000u
#define KID_HELLO_MS 4000u              /* the hello at power-up, at most this long (any key or knob ends it) */

enum { KS_RAINBOW, KS_STARS, KS_HEARTS, KS_BUBBLES, KS_FLOWERS, KS_CONFETTI, KS_CLOUDS, KS_SNOW, KS_LEAVES, KS_DESERT,
       KS_STREET, KS_SEA, KS_RAIN, KS_FIREWORKS, KS_AURORA, KS_COUNT };         /* (KS_AURORA is the secret sky: 25 stars) */
enum { KB_DANCE, KB_MARCH, KB_SPOOKY, KB_ROCK, KB_DISCO, KB_HIPHOP, KB_TRAIN, KB_SAMBA, KB_REGGAE, KB_LULLABY,
       KB_HOEDOWN, KB_LOFI, KB_ACID, KB_POLKA, KB_BOSSA, KB_FUNK, KB_SKA, KB_TRAP, KB_SALSA, KB_SHUFFLE, KB_BREAK, KB_COUNT };

/* each friend's sound, in the order of KID_NAME: an engine and one of its factory presets (by name), its level
 * (P_LEVEL, 1/2 dB steps: the friends measured alike, about 0.14 peak with MASTER up), its home sky and its
 * favourite beat (PLAY) */
typedef struct {
    uint8_t eng;
    const char *preset;
    uint8_t level, sky, beat;
    int8_t vib;                         /* a vibrato of its own (P_LD_PIT, each step about +-19 cents: 1 or 2 is a
                                         * singer's, 3 a theremin's; WIGGLE adds to it), 0 none */
    uint8_t glide;                      /* P_GLIDE in TIME mode: a slide takes about 0.73 ms x (1 + glide^2 / 8), whatever
                                         * the interval, as a 303's does (24: ~50 ms, 30: ~80, 36: ~120), 0 none */
    uint8_t dist;                       /* P_DIST: its own drive (a growl), 0 the preset's */
    uint8_t kit;                        /* DRUM: its KIT + 1 (eng_drum.c DK_*: 5 = 80, 6 = 10, 7 = 66, 8 = 55), 0 STD */
    const int16_t *tw;                  /* its own tweaks on the preset: parameter, value, .., -1; 0 none */
} kid_sound_t;

/* the Prophet-style friends' tweaks: the Sequential Prophet-5's classic sounds (its brass, sync lead, strings, bass,
 * bells, clav and leads), made with Felucca's own engines and presets (Melodee's PROPHET engine was the nudge) */
static const int16_t TW_ELEPHANT[] = {P_E1, 9, P_E4, 36, P_E5, 22, P_ED_FLT, 52, P_ATK, 24, P_DEC, 72, P_SUS, 88, -1};
static const int16_t TW_RACECAR[] = {P_E1, 4, P_ATK, 30, P_DEC, 80, P_SUS, 90,   /* the sync sweep: the envelope */
                                     P_M1SRC, MS_ENV, P_M1DST, MD_E1 + 1, P_M1AMT, 22, -1};   /* raises osc 2 */
static const int16_t TW_JELLYFISH[] = {P_ATK, 50, P_E4, 64, -1};
static const int16_t TW_BEAR[] = {P_E0, 0, P_E1, 7, P_E2, 64, P_E4, 40, P_E5, 40, P_E6, 25, P_ED_FLT, 50,
                                  P_DEC, 58, P_SUS, 45, -1};
static const int16_t TW_SNOWMAN[] = {P_E0, 12, P_E1, 17, P_E4, 0, P_E5, 88, P_DEC, 95, P_REL, 85, -1};
static const int16_t TW_CRAB[] = {P_E0, 1, P_E1, 0, P_E4, 50, P_E5, 45, P_ED_FLT, 55, P_DEC, 72, P_REL, 36, -1};
static const int16_t TW_WOLF[] = {P_E4, 34, P_E5, 55, P_ED_FLT, 40, P_ATK, 55, P_SUS, 110, P_REL, 60, -1};
static const int16_t TW_CAMEL[] = {P_E1, 22, P_E4, 62, P_E5, 18, P_E6, 25, P_ATK, 8, -1};
static const int16_t TW_FAIRY[] = {P_E1, 12, P_E2, 19, P_E3, 14, P_E5, 74, P_E6, 50, P_DEC, 80, -1};   /* (the ring bell higher, an octave
                                                  * and a twelfth up, shimmering: a twinkle, not ICE CREAM's bell) */
/* the sound pass (too sharp on a small speaker, measured: the 2.5 .. 8 kHz band): their brightness down */
static const int16_t TW_LADYBUG[] = {P_E2, 56, P_E5, 72, -1};    /* (PHYS BELL TREE: BRIT, ACC) */
static const int16_t TW_RANCHER[] = {P_E2, 58, -1};               /* (PHYS PLUCK: BRIT) */
static const int16_t TW_ICECREAM[] = {P_E5, 74, -1};             /* (TRIO RING BELL: CUT) */
static const int16_t TW_PRINCESS[] = {P_E6, 50, -1};             /* (TRIO CHIP CHOIR: less RES, its peak) */
static const int16_t TW_ROCKET[] = {P_E0, 3, P_E5, 0, P_E7, 0, P_E2, 88, -1};   /* (NOISE ARCADE: FREQ, its hiss. MODE
                                  * META, LEN 127, CLK 0: the same 127-step buzz, one period a key period. ARCADE's own
                                  * LFSR clocks 7 octaves over the key and stops at the sample rate, so every key above
                                  * F4 sounded F4) */
static const int16_t TW_GOOBERT[] = {P_E0, 1, P_E1, 6, P_E2, 50, P_E4, 26, P_E5, 96, P_E6, 0, P_ED_FLT, 48, P_ATK, 2,
                                     P_DEC, 62, P_SUS, 56, P_REL, 45, P_LD_FLT, 10, -1};   /* (a rubbery bloop: a
                                     * ringing filter that pops open and settles, with a little jelly wobble) */
static const int16_t TW_SPIDERMOM[] = {P_DEC, 85, P_SUS, 80, P_REL, 55, -1};   /* (RESO rings on: a hero holds the notes) */
static const int16_t TW_SWOOP[] = {P_VOICE, V_MONO, -1};   /* (a poly sound's new note starts on a fresh voice, with nothing to
                                                  * slide from: MONO, so every note swoops in from the last) */
/* the acid friends, on ANALOG's ACID (a 303's squelch; their beat is ACID). The Scientist is set as a TD-3 often is: saw,
 * cutoff low, resonance high, a strong envelope, a short decay, notes held over each other slide */
static const int16_t TW_SCIENTIST[] = {P_E4, 38, P_E5, 108, P_ED_FLT, 58, P_DEC, 50, P_SUS, 64, P_REL, 22, -1};
static const int16_t TW_FLYTRAP[] = {P_E0, 1, P_E4, 34, P_E5, 112, P_E6, 70, P_ED_FLT, 60, P_DEC, 42, P_SUS, 64, -1};   /* (square,
                                                  * driven: a chomp) */
static const int16_t TW_SUNFLOWER[] = {P_E4, 58, P_E5, 92, P_ED_FLT, 36, P_DEC, 75, P_SUS, 40, P_REL, 50, P_DLY, 70,
                                       P_VOICE, V_MONO, -1};
/* friends in sets (the farm, the sea, bugs, dinosaurs, food, things that go): where a sound is a plain preset of an engine
 * no friend used, no tweak; the rest are FM6, ANALOG and PHYS patches set apart (their knobs, TW_*) */
static const int16_t TW_SEAHORSE[] = {P_E3, 5, P_E4, 30, -1};                    /* (FM6 BELL: the modulators' ratio up, slower) */
static const int16_t TW_SNAIL[] = {P_ATK, 70, P_REL, 95, P_REV, 60, -1};         /* (a slow, soft sine) */
static const int16_t TW_CATERPILLAR[] = {P_E0, 1, P_E4, 64, P_E5, 40, -1};       /* (ANALOG PLUCK, a square: a boop) */
static const int16_t TW_FIREFLY[] = {P_E2, 18, P_E3, 5, P_E4, -30, -1};          /* (FM6 TINE EP: brighter, a short ping) */
static const int16_t TW_TRICERATOPS[] = {P_E0, 1, P_E4, 38, P_E6, 50, -1};       /* (ANALOG BRASS, a square driven: a tuba's honk) */
static const int16_t TW_STEGO[] = {P_E0, 30, P_E1, 0, P_E2, -8, -1};             /* (FM6 BRASS through another algorithm: a gritty one) */
static const int16_t TW_PIZZA[] = {P_E0, 7, P_E1, 2, P_E3, 2, -1};               /* (FM6 MARIMBA through another algorithm) */
static const int16_t TW_DONUT[] = {P_E3, 3, P_E6, 70, P_E4, -10, -1};            /* (FM6 PAD: a wide, swimming one) */
static const int16_t TW_BANANA[] = {P_E4, 40, P_E2, 10, P_E3, -2, -1};           /* (FM6 PLUCK: a slow, boingy one) */
static const int16_t TW_FIRETRUCK[] = {P_E0, 1, P_E4, 100, P_E5, 20, -1};        /* (ANALOG SAW LEAD as a square, wide vibrato and a glide: a siren) */
static const int16_t TW_PEACOCK[] = {P_REV, 96, P_DLY, 62, P_REL, 88, -1};      /* (PHYS HARP in a great hall: grandeur) */
/* NOODLE (zreese's 9-year-old daughter drew their dog; zreese, PR 3): a giant dog's yawn, every note: a low, breathy
 * groan that opens and slides slowly up into a whine. VOICE's VOX
 * LEAD from a closed OO to a wide-open AH (VOWL, VOWL2 over a slow TALK), its formants down (SHIFT: a big dog's mouth), soft
 * BUZZ and a lot of breath; the envelope pulls the pitch down (ENV PIT and slot 1: about two octaves at its peak) and lets
 * it go as it decays to SUS over about a second, while slot 2 (EXPR: full when no CC11 comes, a constant) lifts it back, so each
 * note starts about an octave low and lands on its key (in tune for GUESS and the staff). Slot 3: a little drive on the
 * groan, most at the start; slot 4: the breath (BRTH) rises as the envelope falls, into the whine */
static const int16_t TW_NOODLE[] = {P_E0, 120, P_E1, 4, P_E2, 96, P_E3, -6, P_E4, 70, P_E5, 90, P_E6, 56,
                                    P_ATK, 10, P_DEC, 94, P_SUS, 63, P_REL, 60, P_ED_PIT, -64,
                                    P_M1SRC, MS_ENV, P_M1DST, MD_PITCH, P_M1AMT, -64, P_M2SRC, MS_EXPR, P_M2DST, MD_PITCH, P_M2AMT, 63,
                                    P_M3SRC, MS_ENV, P_M3DST, MD_DIST, P_M3AMT, 16, P_M4SRC, MS_ENV, P_M4DST, MD_E1 + 5, P_M4AMT, -30, -1};
/* PIXEL: a shop scanner's beep: LOFI's pulse, high and short */
static const int16_t TW_PIXEL[] = {P_ATK, 0, P_DEC, 48, P_SUS, 30, P_REL, 20, -1};
/* MANGO: an eager puppy's yip on every note: ANALOG's PLUCK, the pitch jumping up at the start and dropping onto the
 * key (ENV PIT), short and bouncy */
static const int16_t TW_MANGO[] = {P_ED_PIT, 10, P_DEC, 46, P_SUS, 40, -1};
static const kid_sound_t KID_SOUND[KID_N] = {
    {12, "TINE EP", 97, KS_BUBBLES, KB_DANCE},       /* DUCKY: FM6 */
    {7, "SOFT FLUTE", 104, KS_HEARTS, KB_DISCO},      /* PINK DUCKY: WHEEL */
    {0, "SAW LEAD", 97, KS_CONFETTI, KB_HIPHOP},     /* COOL DUCKY: ANALOG */
    {9, "KALIMBA", 122, KS_BUBBLES, KB_REGGAE},       /* AXOLOTL: PHYS */
    {8, "SHIMMER", 108, KS_RAINBOW, KB_DISCO},        /* UNICORN: GRAIN */
    {12, "MARIMBA", 122, KS_FLOWERS, KB_SAMBA},       /* GIRAFFE */
    {5, "WOW BASS", 94, KS_HEARTS, KB_DANCE},        /* GOO: VOICE */
    {0, "PLUCK", 106, KS_CONFETTI, KB_HIPHOP, 0, 0, 0, 0, TW_GOOBERT},   /* GOOBERT: squishy (asked for at home) */
    {3, "PULSE LD", 95, KS_FLOWERS, KB_ROCK},        /* BLUE PUP: LOFI */
    {5, "VOX LEAD", 89, KS_STREET, KB_MARCH},         /* RED MONSTER */
    {7, "FULL ORGAN", 98, KS_STREET, KB_DISCO},      /* BLUE MONSTER */
    {2, "BRASS", 86, KS_FLOWERS, KB_TRAIN},           /* APRIL: PHASE (the family dog) */
    {10, "DRUM KIT", 104, KS_CONFETTI, KB_ROCK},      /* SCISSORS: DRUM, every key another drum */
    {5, "CHOIR AAH", 84, KS_STARS, KB_SPOOKY},        /* GHOST: oooOOooo, and the spooky beat */
    {6, "SYNC LEAD", 96, KS_STARS, KB_ROCK},         /* WEB HERO */
    {12, "BELL", 107, KS_FLOWERS, KB_LULLABY},        /* BUTTERFLY */
    {9, "HARP", 121, KS_HEARTS, KB_SAMBA},            /* KITTY */
    {3, "WAVE BASS", 110, KS_RAIN, KB_REGGAE},     /* FROG */
    {3, "ARP 8BIT", 96, KS_STARS, KB_HIPHOP},        /* ROBOT */
    {8, "CLOUD PAD", 100, KS_RAINBOW, KB_LULLABY},    /* RAINBOW */
    {6, "CHIP CHOIR", 96, KS_HEARTS, KB_DISCO, 0, 0, 0, 0, TW_PRINCESS},   /* PRINCESS DUCKY: TRIO */
    {3, "STEP LEAD", 99, KS_FLOWERS, KB_ROCK},       /* RED PUP: LOFI */
    {0, "SINE KEY", 107, KS_STREET, KB_MARCH},        /* YELLOW BIRD: ANALOG */
    {8, "GLITCH", 107, KS_STARS, KB_SPOOKY},          /* SLIMY: GRAIN, and the spooky beat */
    {9, "PLUCK", 127, KS_FLOWERS, KB_DANCE},          /* BUNNY: PHYS */
    {12, "PAD", 108, KS_RAINBOW, KB_HIPHOP},          /* PANDA: FM6 */
    {3, "WAVE LEAD", 108, KS_STARS, KB_MARCH},        /* PENGUIN: LOFI */
    {5, "WHISPER", 97, KS_STARS, KB_LULLABY},        /* OWL: VOICE, hoo */
    {6, "ARP LEAD", 96, KS_FLOWERS, KB_SAMBA},       /* BEE: TRIO, bzz */
    {9, "BELL TREE", 105, KS_FLOWERS, KB_DANCE, 0, 0, 0, 0, TW_LADYBUG},   /* LADYBUG: PHYS */
    {0, "ACID", 110, KS_CONFETTI, KB_ROCK},           /* DINO: ANALOG */
    {8, "FROZEN", 117, KS_SEA, KB_LULLABY},       /* WHALE: GRAIN */
    {9, "MARIMBA", 127, KS_SEA, KB_REGGAE},       /* OCTOPUS: PHYS */
    {12, "PLUCK", 118, KS_SEA, KB_REGGAE},        /* FISH: FM6 */
    {9, "HAND DRUM", 113, KS_BUBBLES, KB_LULLABY},    /* TURTLE: PHYS */
    {6, "RING BELL", 110, KS_CONFETTI, KB_DISCO, 0, 0, 0, 0, TW_ICECREAM},   /* ICE CREAM: TRIO */
    {7, "JAZZ PERC", 101, KS_HEARTS, KB_DANCE},       /* CUPCAKE: WHEEL */
    {11, "ARCADE", 119, KS_FIREWORKS, KB_HIPHOP, 0, 0, 0, 0, TW_ROCKET},   /* ROCKET: NOISE */
    {0, "PLUCK", 113, KS_HEARTS, KB_SAMBA},           /* STRAWBERRY: ANALOG */
    {2, "BELL", 108, KS_STARS, KB_LULLABY},           /* STAR: PHASE */
    /* suggested by r/MVaveFM1's u/veecheech (CREDITS.md) */
    {0, "SAW", 92, KS_FLOWERS, KB_ROCK, 0, 0, 80},   /* T-REX: a growly bass: a saw, driven hard (DIST) */
    {0, "SINE KEY", 103, KS_STARS, KB_SPOOKY, 3, 36, 0, 0, TW_SWOOP},  /* SKELETON: a theremin, a wide vibrato and a slide */
    {9, "PLUCK", 127, KS_FLOWERS, KB_HOEDOWN, 0, 0, 0, 0, TW_RANCHER},   /* RANCHER: a twangy string */
    {0, "PLUCK", 113, KS_HEARTS, KB_HOEDOWN},         /* RODEO: a twangy pluck */
    {0, "RAVE", 95, KS_CONFETTI, KB_DANCE},          /* VACUUM: the rave "hoover", a joke for the grown-ups */
    {6, "SAW3", 113, KS_STARS, KB_DISCO, 1, 32, 0, 0, TW_SWOOP},      /* SPACE HERO: buzzy saws that swoop (a glide) and shimmer */
    /* more drum kits: every key another drum, as SCISSORS (Felucca's model kits) */
    {10, "DRUM KIT", 103, KS_CONFETTI, KB_BREAK, 0, 0, 0, 5},    /* BEAT BOT: the 80 kit, a classic drum machine */
    {10, "DRUM KIT", 105, KS_FLOWERS, KB_MARCH, 0, 0, 0, 8},     /* TOY DRUM: the 55 kit, small and tight */
    {10, "DRUM KIT", 101, KS_HEARTS, KB_SALSA, 0, 0, 0, 7},       /* BONGO: the 66 kit, congas */
    {10, "DRUM KIT", 106, KS_STARS, KB_SKA, 0, 0, 0, 6},        /* MONKEY: the 10 kit, a cymbal on the bell */
    /* Prophet-style (TW_*) */
    {0, "BRASS", 100, KS_DESERT, KB_POLKA, 0, 0, 0, 0, TW_ELEPHANT},      /* ELEPHANT: poly brass, a trumpet */
    {6, "SYNC LEAD", 96, KS_CLOUDS, KB_ROCK, 0, 22, 0, 0, TW_RACECAR},    /* RACE CAR: the sync sweep, zoom */
    {0, "STRINGS", 93, KS_SEA, KB_LULLABY, 1, 0, 0, 0, TW_JELLYFISH},   /* JELLYFISH: strings, floating */
    {0, "SQR BASS", 118, KS_LEAVES, KB_TRAP, 0, 0, 0, 0, TW_BEAR},     /* BEAR: a punchy saw bass */
    {6, "RING BELL", 101, KS_SNOW, KB_DISCO, 0, 0, 0, 0, TW_SNOWMAN},    /* SNOWMAN: glassy bells (ring, like poly-mod) */
    {0, "PLUCK", 117, KS_SEA, KB_FUNK, 0, 0, 0, 0, TW_CRAB},       /* CRAB: a snappy clav */
    {0, "SAW LEAD", 97, KS_STARS, KB_SPOOKY, 2, 40, 0, 0, TW_WOLF},     /* WOLF: a howl, swelling and sliding */
    {0, "SAW LEAD", 96, KS_DESERT, KB_TRAIN, 1, 33, 0, 0, TW_CAMEL},     /* CAMEL: a big, loping lead */
    /* acid (TW_*) */
    {0, "ACID", 97, KS_CONFETTI, KB_ACID, 0, 26, 0, 0, TW_SCIENTIST},  /* SCIENTIST: a TD-3's classic squelch: a key held
                                                  * while the next is pressed slides into it (~60 ms), as on a 303 */
    {0, "ACID", 95, KS_FLOWERS, KB_ACID, 0, 24, 0, 0, TW_FLYTRAP},     /* FLYTRAP: a square wave, driven: chomp (slides
                                                  * as the Scientist) */
    {0, "ACID", 103, KS_CLOUDS, KB_ACID, 0, 30, 0, 0, TW_SUNFLOWER},   /* SUNFLOWER: a softer acid line, echoing; every
                                                  * note slides from the last (MONO), no need to hold keys over */
    /* designed at home */
    {2, "RESO", 100, KS_RAINBOW, KB_DISCO, 0, 0, 0, 0, TW_SPIDERMOM},           /* SPIDER MOM: a zappy, resonant hero (a look-alike: RAINBOW MOM) */
    {5, "VOX LEAD", 89, KS_CLOUDS, KB_ROCK, 0, 0, 70},   /* DRAGON DUCK: a quacky vowel with a dragon's growl (DIST) */
    {7, "GOSPEL", 98, KS_STARS, KB_ROCK},            /* SPIDER GRANDMA: a gospel organ (a look-alike: GREEN GRANNY) */
    {0, "SOFT PAD", 95, KS_STARS, KB_LULLABY},       /* NIGHT LIGHT: a soft, glowing pad, after a night light */
    {2, "STRING", 89, KS_RAINBOW, KB_DANCE},         /* GREEN QUEEN: royal strings */
    {12, "BRASS", 104, KS_BUBBLES, KB_MARCH},         /* KING AXOLOTL: a fanfare */
    {6, "RING BELL", 116, KS_STREET, KB_DISCO, 0, 0, 0, 0, TW_FAIRY},     /* FAIRY MONSTER: a twinkly magic bell (a look-alike: PIXIE) */
    {0, "WIND", 89, KS_FLOWERS, KB_REGGAE},          /* MORNING GLORY: a breathy flute, like a morning breeze */
    {6, "FAT BASS", 107, KS_STREET, KB_HIPHOP, 0, 0, 40},   /* GROUCH: a grumpy, growly bass (a look-alike: ALLEY CAT) */
    {2, "ORGAN", 79, KS_LEAVES, KB_TRAIN},           /* TIGER CUB: a bright, reedy organ, and a trolley's beat (a look-alike: LION CUB) */
    {2, "WIRE", 100, KS_STARS, KB_DISCO},             /* RACCOON: a plucky wire, out at night (a look-alike: SQUIRREL) */
    {0, "STRINGS", 93, KS_LEAVES, KB_HOEDOWN},       /* GOLDENROD: prairie strings (a prairie flower) */
    {4, "PIANO", 96, KS_STARS, KB_BOSSA},          /* PIANO PAL: a real piano recording (SAMPLE) */
    {4, "FLUTE", 95, KS_CLOUDS, KB_SAMBA},           /* FLUTE BIRD: a real flute (SAMPLE) */
    {4, "SAX", 93, KS_BUBBLES, KB_SHUFFLE},           /* SAX CAT: a real saxophone (SAMPLE) */
    /* friends in sets */
    {9, "DRONE STRING", 109, KS_LEAVES, KB_HOEDOWN},   /* COW: a low drone string */
    {12, "ORGAN", 109, KS_LEAVES, KB_POLKA},           /* PIG: FM6's organ */
    {0, "PWM STR", 94, KS_CLOUDS, KB_LULLABY},        /* SHEEP: soft, fluffy strings */
    {12, "FM BASS", 111, KS_SEA, KB_FUNK},         /* SHARK: a deep FM bass */
    {12, "BELL", 109, KS_SEA, KB_BOSSA, 0, 0, 0, 0, TW_SEAHORSE},    /* SEAHORSE: a glassy bell */
    {9, "BOWED METAL", 127, KS_SEA, KB_SAMBA},     /* STARFISH: a singing bowl */
    {0, "SINE KEY", 104, KS_LEAVES, KB_REGGAE, 0, 0, 0, 0, TW_SNAIL},     /* SNAIL: slow and soft */
    {0, "PLUCK", 114, KS_FLOWERS, KB_SKA, 0, 0, 0, 0, TW_CATERPILLAR},   /* CATERPILLAR: a boop */
    {12, "TINE EP", 96, KS_STARS, KB_LULLABY, 0, 0, 0, 0, TW_FIREFLY},  /* FIREFLY: a ping */
    {0, "BRASS", 96, KS_DESERT, KB_MARCH, 0, 0, 0, 0, TW_TRICERATOPS},  /* TRICERATOPS: a tuba's honk */
    {12, "BRASS", 101, KS_DESERT, KB_SHUFFLE, 0, 0, 0, 0, TW_STEGO},     /* STEGOSAURUS: a raspy FM brass */
    {12, "MARIMBA", 125, KS_CONFETTI, KB_DISCO, 0, 0, 0, 0, TW_PIZZA},   /* PIZZA: a hard FM marimba */
    {12, "PAD", 107, KS_HEARTS, KB_DANCE, 0, 0, 0, 0, TW_DONUT},         /* DONUT: a wide pad */
    {12, "PLUCK", 118, KS_CONFETTI, KB_SKA, 0, 0, 0, 0, TW_BANANA},      /* BANANA: a boingy pluck */
    {10, "DRUM KIT", 107, KS_LEAVES, KB_TRAIN, 0, 0, 0, 9},              /* TRAIN: the 77 kit, a chug */
    {0, "SAW LEAD", 99, KS_STREET, KB_MARCH, 3, 50, 0, 0, TW_FIRETRUCK},   /* FIRE TRUCK: a siren */
    {9, "TOMS", 110, KS_STREET, KB_HIPHOP},            /* SCHOOL BUS: toms, a marching band */
    {11, "WIND", 116, KS_CLOUDS, KB_FUNK},             /* HELICOPTER: a rotor's whoosh */
    {9, "HARP", 121, KS_FLOWERS, KB_MARCH, 0, 0, 0, 0, TW_PEACOCK},   /* PEACOCK: a harp in a great hall, and a proud strut */
    /* the dance squad (five originals for a dance party; their own moves: kid_moves) */
    {0, "SUB BASS", 106, KS_BUBBLES, KB_DANCE, 2, 0, 40},           /* WOBBLE: a wobbly sub bass, driven so a small speaker has it */
    {2, "BELL", 110, KS_STARS, KB_DISCO, 1},                         /* QUEEN BUTTERFLY: a glittering bell, and the disco */
    {10, "DRUM KIT", 104, KS_CONFETTI, KB_HIPHOP, 0, 0, 50, 0},      /* BOOMBOX: every key a drum, driven like a boombox's */
    {12, "PLUCK", 114, KS_HEARTS, KB_DANCE, 0, 20},                  /* POM-POM: a boingy pluck, each note sliding in */
    {3, "WAVE LEAD", 107, KS_RAINBOW, KB_FUNK, 1, 30, 0, 0, TW_SWOOP},   /* STRETCH: a lead that slides from note to note */
    {5, "VOX LEAD", 89, KS_CONFETTI, KB_POLKA},       /* HOT DOG (a request from Norway): a kazoo-ish voice, and a polka */
    {5, "VOX LEAD", 95, KS_CLOUDS, KB_SHUFFLE, 0, 0, 30, 0, TW_NOODLE},   /* NOODLE: a giant dog yawning */
    {0, "PLUCK", 119, KS_FLOWERS, KB_SKA, 0, 0, 0, 0, TW_MANGO},   /* MANGO: an eager puppy's yip, and a bouncy SKA */
    {3, "PULSE LD", 105, KS_STARS, KB_LOFI, 0, 0, 0, 0, TW_PIXEL},   /* PIXEL: a scanner's beep, and a slow beat to nod to */
    {7, "ROCK DRIVE", 93, KS_AURORA, KB_ROCK},     /* GOLD DUCKY (the secret friend): a rock star's organ */
};

/* the beats: drums on track 4 (DRUM), a bass line on track 2, 16 steps of 1/16. Drums: a string per lane
 * (eng_drum.c: kick, snare, clap, closed hat, open hat, tom, rim, cowbell), 'x' a hit. Bass: MIDI notes, 0 a rest,
 * 1 holds the note before. Every bass line keeps to C major / A minor: the white keys always fit. The friend
 * dances its way (KD_*) at the beat's tempo (PLAY sets it; SELECT changes it) */
enum { KD_HOP, KD_SWAY, KD_BOTH, KD_SLOW };
typedef struct {
    const char *name;
    uint8_t bpm, dance, dlvl, blvl;     /* tempo, the dance, the kit's and the bass's level */
    const char *lane[NLANE];
    uint8_t bass[16];
    uint8_t bfl[16];                    /* its steps' SF_ACCENT (1) and SF_SLIDE (2) */
    uint8_t acid;                       /* the bass plays ANALOG's ACID (a 303's squelch), not SQR BASS */
    uint8_t swing;                      /* G_SWING, 0 straight */
    uint8_t brk;                        /* the drums are Felucca's own break (SLICE's BREAK, its 16 slices in order), not a kit */
} kid_beat_t;
static const kid_beat_t KID_BEATS[KB_COUNT] = {
    {"DANCE", 112, KD_HOP, 92, 100,
     {"x...x...x...x...", "....x.......x...", "............x...", "..x...x...x...x.", "..............x.", 0, 0, 0},
     {36, 0, 48, 0, 36, 0, 48, 0, 36, 0, 48, 0, 43, 0, 48, 0}},
    {"MARCH", 100, KD_HOP, 91, 99,
     {"x.......x.......", "....x.......x.x.", 0, 0, 0, "..............xx", "x...x...x...x...", 0},
     {36, 0, 0, 0, 43, 0, 0, 0, 36, 0, 0, 0, 43, 0, 0, 0}},
    {"SPOOKY", 116, KD_BOTH, 90, 99,                 /* a ghost-hunting funk (in the spirit, not the tune) */
     {"x..x...x..x.....", "....x.......x...", "....x.......x..x", "x.xxx.xxx.xxx.x.", "......x.......x.", 0, 0,
      "x.....x...x....."},
     {33, 0, 0, 45, 0, 33, 0, 0, 36, 0, 38, 0, 40, 0, 38, 36}},
    {"ROCK", 120, KD_HOP, 92, 100,
     {"x.....x.x.......", "....x.......x...", 0, "x.x.x.x.x.x.x.x.", "..............x.", 0, 0, 0},
     {36, 0, 36, 0, 36, 0, 36, 0, 41, 0, 41, 0, 43, 0, 43, 0}},
    {"DISCO", 118, KD_BOTH, 89, 99,
     {"x...x...x...x...", "....x.......x...", "....x.......x...", "x.x.x.x.x.x.x.x.", "..x...x...x...x.", 0, 0, 0},
     {36, 0, 48, 0, 36, 0, 48, 0, 41, 0, 53, 0, 43, 0, 55, 0}},
    {"HIP HOP", 90, KD_SWAY, 97, 109,
     {"x......x..x.....", "....x.......x...", 0, "x.x.x.x.x.x.x.x.", 0, 0, "...........x....", 0},
     {33, 0, 0, 0, 0, 0, 0, 33, 0, 0, 31, 0, 0, 0, 0, 0}},
    {"TRAIN", 132, KD_HOP, 90, 102,                   /* choo choo */
     {"x.......x.......", "..x...x...x...x.", 0, "xxxxxxxxxxxxxxxx", 0, 0, 0, 0},
     {36, 0, 0, 0, 43, 0, 0, 0, 41, 0, 0, 0, 43, 0, 0, 0}},
    {"SAMBA", 100, KD_BOTH, 88, 98,
     {"x..xx..xx..xx..x", 0, 0, "xxxxxxxxxxxxxxxx", 0, 0, "x.x..x.x.x..x.x.", "..x...x...x...x."},
     {36, 0, 0, 43, 36, 0, 0, 43, 36, 0, 0, 43, 36, 0, 0, 43}},
    {"REGGAE", 80, KD_SWAY, 98, 113,
     {"........x.......", 0, 0, "x.x.x.x.x.x.x.x.", 0, 0, "........x.......", 0},
     {0, 0, 33, 0, 36, 0, 0, 0, 40, 0, 0, 0, 38, 0, 36, 0}},
    {"LULLABY", 70, KD_SLOW, 92, 106,
     {"x.......x.......", 0, 0, 0, 0, 0, "....x.......x...", 0},
     {36, 1, 1, 1, 1, 1, 1, 1, 31, 1, 1, 1, 1, 1, 1, 1}},
    {"HOEDOWN", 126, KD_HOP, 93, 105,                 /* boom-chick, a walking bass (RANCHER's and RODEO's) */
     {"x.......x.......", "....x.......x...", 0, "..x...x...x...x.", 0, 0, "..x...x...x...x.", 0},
     {36, 0, 0, 0, 0, 0, 0, 0, 43, 0, 0, 0, 40, 0, 41, 0}},
    {"LOFI", 80, KD_SWAY, 95, 104,                    /* slow and swung (CHORDS: the bass plays each chord's root) */
     {"x.........x.....", "....x.......x...", 0, "x.x.x.x.x.x.x.x.", 0, 0, "..............x.", 0},
     {41, 1, 1, 1, 0, 0, 0, 0, 40, 1, 1, 1, 0, 0, 38, 0}, {0}, 0, 30},
    {"ACID", 124, KD_BOTH, 91, 96,                    /* four on the floor, and Felucca's acid line (engines.c PATTERNS:
                                                  * A minor, accents and slides) on the ACID sound */
     {"x...x...x...x...", 0, "....x.......x...", "x.x.x.x.x.x.x.x.", "..x...x...x...x.", 0, 0, 0},
     {45, 45, 57, 45, 0, 48, 45, 55, 45, 0, 57, 52, 45, 48, 0, 50},
     {1, 0, 2, 0, 0, 0, 1, 2, 0, 0, 1, 0, 0, 2, 0, 1}, 1},
    {"POLKA", 138, KD_HOP, 91, 100,                   /* oom-pah: the bass leaps between the root and the fifth */
     {"x.......x.......", "....x.......x...", 0, "x.x.x.x.x.x.x.x.", 0, 0, 0, 0},
     {36, 0, 43, 0, 36, 0, 43, 0, 36, 0, 43, 0, 36, 0, 43, 0}},
    {"BOSSA", 118, KD_SWAY, 87, 103,                  /* the bossa nova's rim pattern over a soft kick */
     {"x..x..x...x..x..", 0, 0, "x.x.x.x.x.x.x.x.", 0, 0, "x..x..x...x..x..", 0},
     {36, 0, 0, 43, 0, 0, 36, 0, 0, 0, 43, 0, 0, 36, 0, 0}},
    {"FUNK", 106, KD_BOTH, 90, 100,                   /* a tight kick and a snare, sixteenth hats, a bass that jumps */
     {"x..x..x...x..x..", "....x..x.x..x...", 0, "xxxxxxxxxxxxxxxx", 0, 0, 0, 0},
     {36, 0, 0, 36, 0, 0, 38, 0, 36, 0, 0, 41, 0, 43, 0, 0}},
    {"SKA", 138, KD_HOP, 90, 100,                     /* the hats on the off-beats, a walking bass */
     {"x...x...x...x...", "....x.......x...", 0, "..x...x...x...x.", 0, 0, 0, 0},
     {36, 0, 0, 0, 40, 0, 0, 0, 43, 0, 0, 0, 40, 0, 0, 0}},
    {"TRAP", 70, KD_SLOW, 88, 100,                    /* slow and heavy, rolling hats, a long low bass (the richest lows) */
     {"x.....x...x.....", "........x.......", "........x.......", "x.x.x.x.xxxxx.xx", 0, 0, 0, 0},
     {33, 1, 1, 1, 1, 1, 1, 0, 33, 0, 1, 1, 36, 1, 1, 1}},
    {"SALSA", 96, KD_BOTH, 88, 100,                   /* a clave on the rim, a cowbell, a bass that lands before the beat */
     {"x.......x.......", 0, 0, 0, 0, "..x...x...x...x.", "x..x..x...x.x...", "x.x.x.x.x.x.x.x."},
     {36, 0, 0, 43, 0, 0, 0, 36, 0, 0, 43, 0, 36, 0, 0, 0}},
    {"SHUFFLE", 100, KD_SWAY, 92, 102, {"x.....x...x.....", "....x.......x...", 0, "x.x.x.x.x.x.x.x.", 0, 0, 0, 0},   /* swung, a walking bass */
     {36, 0, 0, 0, 36, 0, 40, 0, 43, 0, 0, 0, 45, 0, 43, 0}, {0}, 0, 33},
    {"BREAK", 120, KD_BOTH, 104, 96,                 /* a drum loop, played back as it was made (one bar at 120 BPM) */
     {0}, {36, 0, 0, 36, 0, 0, 43, 0, 36, 0, 0, 36, 0, 41, 43, 0}, {0}, 0, 0, 1},
};

/* the top row: two effects a button. A tap: the button's first effect; the next tap on it: its second; the next: off
 * (a tap on another button: that one's first). One at a time, on until tapped off or the FM-1 is switched off. They are
 * Felucca's performance effects (perform.c) on the friend's sound only (fx.c fx_fr: the beat plays on as it was): a
 * buffer effect (KID_FX_PF), the macros (KID_FX_K), or both; and what the friend does meanwhile (kid_frame_setup) */
enum { KX_HICCUP, KX_BACK, KX_SLEEPY, KX_SQUEAKY, KX_GIANT, KX_FREEZE,        /* a button's first tap */
       KX_BUZZ, KX_CAVE, KX_WATER, KX_MAGIC, KX_ROBOT, KX_RADIO, KX_COUNT };    /* .. its second */
#define KX_BTNS 6u                              /* effect k is on button k % KX_BTNS */
static const uint8_t KID_FX_BTN[KX_BTNS] = {B_FX, B_SCL, B_ENV, B_LFO, B_EDIT, B_GLO};
static const uint8_t KID_FX_PF[KX_COUNT] = {PF_R16, PF_REV, PF_TAPE, PF_OUP, PF_ODN, PF_FRZ,
                                            PF_R32, PF_N, PF_N, PF_OUP, PF_N, PF_N};
static const int8_t KID_FX_K[KX_COUNT][6] = {   /* perf_k FILTER (- LPF, + HPF), CRUSH, THROW, DEPTH; perf_klp; perf_ring */
    {0}, {0}, {0}, {0}, {0}, {0},
    {0},                                        /* BUZZ: REPEAT 1/32, a buzzing stutter */
    {0, 0, 55, 0, 0, 0},                        /* CAVE: the friend thrown into the echo and the reverb */
    {-70, 0, 0, 0, 0, 0},                       /* UNDERWATER: muffled, ~530 Hz (the filter wobbles: kid_fx_poll) */
    {0, 0, 0, 70, 0, 0},                        /* MAGIC: OCT UP fed back into itself: a shimmer that climbs */
    {0, 35, 0, 0, 0, 60},                       /* ROBOT: times a 60 Hz sine, and a little crushed */
    {50, 22, 0, 0, 36, 0},                      /* RADIO: only the middle, ~400 Hz .. ~3.5 kHz, and a little grit */
};
#define KID_FX_LOOPS (1u << KX_HICCUP | 1u << KX_BACK | 1u << KX_SLEEPY | 1u << KX_FREEZE | 1u << KX_BUZZ)
#define KID_FX_STOPS (1u << KX_HICCUP | 1u << KX_BACK | 1u << KX_BUZZ)   /* .. those that let go when the friend is quiet */
#define KID_FX_QUIET 250u                       /* .. after this long */
static const char *const KID_FX_NAME[KX_COUNT] = {"HICCUP", "BACKWARDS", "SLEEPY", "SQUEAKY", "GIANT", "FREEZE",
                                                  "BUZZ", "CAVE", "UNDERWATER", "MAGIC", "ROBOT", "RADIO"};
static uint32_t kid_fx_led(uint32_t b);         /* the top row's button b lit: its first on; its second, blinking */

/* the twelve notes from C: their letters ('b' the flat sign; in a named chord, from its root) and colours */
static const char *const KID_NOTE[12] = {"C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
/* .. or as many countries say them (DO RE MI: the grown-ups' NOTE NAMES, HOME held 1 s, then KNOB 2; an idea from
 * u/Competitive_Tank_150 in Brazil). Kept in a spare settings byte: favorites.factory[13][18] (SLICE's favourites,
 * two presets, never past byte 0): 1 = DO RE MI, 2 = C D E, anything else the build's own (C D E; DO RE MI in a
 * translated build that says so, KID_DOREMI_FIRST) */
static const char *const KID_SOLFA[12] = {"DO", "REb", "RE", "MIb", "MI", "FA", "FA#", "SOL", "LAb", "LA", "SIb", "SI"};
#define KID_DOREMI_BYTE (favorites.factory[13][18])
#ifndef KID_DOREMI_FIRST
#define KID_DOREMI_FIRST 0               /* 1: DO RE MI until the grown-ups pick C D E (a build in another language) */
#endif
#define KID_DOREMI (KID_DOREMI_FIRST ? KID_DOREMI_BYTE != 2u : KID_DOREMI_BYTE == 1u)   /* (2: C D E picked) */
static const char *kid_note_name(uint32_t pc) { return (KID_DOREMI ? KID_SOLFA : KID_NOTE)[pc % 12u]; }
/* a note spelled on a letter (C = 0 .. B = 6): the letter as kid_note_name says it (H, DO RE MI, kana in a translated
 * build), then a '#' or 'b' for each semitone off it; B flat where B is H (German and Nordic builds) */
static const uint8_t KID_LETTER_PC[7] = {0, 2, 4, 5, 7, 9, 11};
static const uint8_t KID_LETTER_OF[12] = {0, 1, 1, 2, 2, 3, 3, 4, 5, 5, 6, 6};   /* KID_NOTE's letters: C Db D Eb E F F# .. */
static int32_t kid_acc(uint32_t letter, uint32_t pc) { return (int32_t)((pc + 18u - KID_LETTER_PC[letter]) % 12u) - 6; }
static void kid_spell(char *b, uint32_t letter, uint32_t pc)   /* -> b (8 bytes) */
{
    const char *l = kid_note_name(KID_LETTER_PC[letter % 7u]);
    int32_t a = kid_acc(letter, pc);
    if (*l == 'H' && a < 0) {
        l = "B";
        a++;
    }
    str_cpy(b, l, 8);
    for (b += str_len(b); a > 0; a--)
        *b++ = '#';
    for (; a < 0; a++)
        *b++ = 'b';
    *b = 0;
}
static const uint16_t KID_NOTE_COL[12] = {
    RGB(236, 40, 52), RGB(246, 92, 40), RGB(255, 140, 26), RGB(255, 184, 30), RGB(255, 218, 36), RGB(130, 214, 56),
    RGB(70, 196, 110), RGB(30, 176, 150), RGB(70, 120, 210), RGB(146, 84, 226), RGB(196, 84, 210), RGB(242, 86, 176),
};
static const uint16_t KID_RAINBOW[7] = {
    RGB(236, 52, 64), RGB(255, 140, 30), RGB(255, 216, 46), RGB(80, 200, 90), RGB(56, 128, 244), RGB(150, 88, 226),
    RGB(255, 120, 190),
};
#define KID_INK RGB(52, 26, 58)          /* outlines (the pictures' too) */
#define KID_WHITE RGB(255, 255, 255)

/* 5 x 7 capitals, the digits, '#', '!', '-', '?', '.' and the flat sign ('b'): a row a byte, bit 4 the left column */
#ifndef KID_ADV
#define KID_ADV 6     /* a letter's step in the band's font: 5 px and a gap (8 in a Japanese build: 7 px kana, KID_KANA) */
#endif
static const uint8_t KID_FONT[][7] = {
    {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}, {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E},   /* A B */
    {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}, {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E},   /* C D */
    {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}, {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10},   /* E F */
    {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}, {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11},   /* G H */
    {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}, {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C},   /* I J */
    {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}, {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F},   /* K L */
    {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}, {0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11},   /* M N */
    {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}, {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10},   /* O P */
    {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}, {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11},   /* Q R */
    {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}, {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04},   /* S T */
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}, {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04},   /* U V */
    {0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0A}, {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11},   /* W X */
    {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04}, {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F},   /* Y Z */
    {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}, {0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E},   /* 1 3 */
    {0x0A, 0x0A, 0x1F, 0x0A, 0x1F, 0x0A, 0x0A}, {0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04},   /* # ! */
    {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}, {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E},   /* 5 8 */
    {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}, {0x0E, 0x11, 0x01, 0x06, 0x04, 0x00, 0x04},   /* - ? */
    {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}, {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C},   /* 7 9 */
    {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02},                                               /* 4 */
    /* accented capitals (a translated build, tools/gen_kid_lang.py: bytes 0x80 .. 0x9A in its strings): the accent on
     * two rows over a five-row letter; the cedilla under a six-row C */
    {0x02, 0x04, 0x0E, 0x11, 0x1F, 0x11, 0x11}, {0x08, 0x04, 0x0E, 0x11, 0x1F, 0x11, 0x11},   /* \x80 A acute, \x81 A grave */
    {0x04, 0x0A, 0x0E, 0x11, 0x1F, 0x11, 0x11}, {0x05, 0x0A, 0x0E, 0x11, 0x1F, 0x11, 0x11},   /* \x82 A circumflex, \x83 A tilde */
    {0x0E, 0x11, 0x10, 0x10, 0x11, 0x0E, 0x04}, {0x02, 0x04, 0x1F, 0x10, 0x1E, 0x10, 0x1F},   /* \x84 C cedilla, \x85 E acute */
    {0x04, 0x0A, 0x1F, 0x10, 0x1E, 0x10, 0x1F}, {0x02, 0x04, 0x0E, 0x04, 0x04, 0x04, 0x0E},   /* \x86 E circumflex, \x87 I acute */
    {0x02, 0x04, 0x0E, 0x11, 0x11, 0x11, 0x0E}, {0x04, 0x0A, 0x0E, 0x11, 0x11, 0x11, 0x0E},   /* \x88 O acute, \x89 O circumflex */
    {0x05, 0x0A, 0x0E, 0x11, 0x11, 0x11, 0x0E}, {0x02, 0x04, 0x11, 0x11, 0x11, 0x11, 0x0E},   /* \x8A O tilde, \x8B U acute */
    {0x08, 0x04, 0x1F, 0x10, 0x1E, 0x10, 0x1F}, {0x0A, 0x00, 0x1F, 0x10, 0x1E, 0x10, 0x1F},   /* \x8C E grave, \x8D E diaeresis */
    {0x04, 0x0A, 0x0E, 0x04, 0x04, 0x04, 0x0E}, {0x0A, 0x00, 0x0E, 0x04, 0x04, 0x04, 0x0E},   /* \x8E I circumflex, \x8F I diaeresis */
    {0x08, 0x04, 0x0E, 0x04, 0x04, 0x04, 0x0E}, {0x05, 0x0A, 0x11, 0x19, 0x15, 0x13, 0x11},   /* \x90 I grave, \x91 N tilde */
    {0x08, 0x04, 0x0E, 0x11, 0x11, 0x11, 0x0E}, {0x08, 0x04, 0x11, 0x11, 0x11, 0x11, 0x0E},   /* \x92 O grave, \x93 U grave */
    {0x04, 0x0A, 0x11, 0x11, 0x11, 0x11, 0x0E}, {0x0A, 0x00, 0x11, 0x11, 0x11, 0x11, 0x0E},   /* \x94 U circumflex, \x95 U diaeresis */
    {0x0A, 0x00, 0x0E, 0x11, 0x1F, 0x11, 0x11}, {0x0A, 0x00, 0x0E, 0x11, 0x11, 0x11, 0x0E},   /* \x96 A diaeresis, \x97 O diaeresis */
    {0x04, 0x0A, 0x04, 0x0A, 0x11, 0x1F, 0x11}, {0x0F, 0x14, 0x14, 0x1F, 0x14, 0x14, 0x17},   /* \x98 A ring, \x99 AE */
    {0x01, 0x0E, 0x13, 0x15, 0x19, 0x0E, 0x10},                                               /* \x9A O slash */
    {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}, {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F},   /* 0 2 (the release's */
    {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}, {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C},   /* 6 . number: 4.1) */
    {0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00},                                               /* + (HIGH OR LOW's OCT+) */
    {0x10, 0x10, 0x10, 0x16, 0x19, 0x12, 0x1C},                                               /* b: the flat sign */
};
#define KID_GLYPH_FLAT 69
#define KID_GLYPH_N ((int32_t)(sizeof KID_FONT / sizeof KID_FONT[0]))
static int32_t kid_glyph_of(char c)
{
    if (c >= 'A' && c <= 'Z')
        return c - 'A';
#ifdef KID_KANA_N
    if ((uint8_t)c >= 0x80u && (uint8_t)c < 0x80u + KID_KANA_N)   /* (a Japanese build: its kana, KID_KANA) */
        return KID_GLYPH_N + ((uint8_t)c - 0x80);
#endif
    if ((uint8_t)c >= 0x80u && (uint8_t)c <= 0x9Au)               /* (an accented capital: a translated build) */
        return 37 + ((uint8_t)c - 0x80);
    if (c == 'b')                                                 /* (the flat sign: a lower-case b, nothing else is) */
        return KID_GLYPH_FLAT;
    return c == '1' ? 26 : c == '3' ? 27 : c == '#' ? 28 : c == '!' ? 29 : c == '5' ? 30 : c == '8' ? 31 : c == '-' ? 32 : c == '?' ? 33 : c == '7' ? 34 : c == '9' ? 35 : c == '4' ? 36 :
           c == '0' ? 64 : c == '2' ? 65 : c == '6' ? 66 : c == '.' ? 67 : c == '+' ? 68 : -1;
}

/* a glyph's row gy: KID_ADV - 1 bits, the left one highest (the 5 px letters centred in a wider step) */
static inline uint32_t kid_glyph_row(int32_t g, int32_t gy)
{
#ifdef KID_KANA_N
    if (g >= KID_GLYPH_N)
        return KID_KANA[g - KID_GLYPH_N][gy];
#endif
    return (uint32_t)KID_FONT[g][gy] << ((KID_ADV - 6) / 2);
}

static const int8_t KID_SIN[32] = {0, 25, 49, 71, 90, 106, 117, 125, 127, 125, 117, 106, 90, 71, 49, 25,
                                   0, -25, -49, -71, -90, -106, -117, -125, -127, -125, -117, -106, -90, -71, -49, -25};

enum { KH_NONE, KH_BUDDY, KH_NIGHT, KH_ECHO, KH_WIGGLE, KH_SPEED, KH_CHORD, KH_SPARKLE, KH_BEAT, KH_VOLUME, KH_NEWSONG, KH_SONG,
       KH_LOOK, KH_HAT, KH_STARS, KH_NEWHAT, KH_NEWFRIEND, KH_NEWSKY, KH_NOTES, KH_STAFF, KH_KEY, KH_ABOUT, KH_FAMILY, KH_SIZE,
       KH_KEPT, KH_FULL /* (kl_hold: no room) */, KH_LONG, KH_EMPTY, KH_ERASED };
enum { KB_NAME, KB_NOTE, KB_HINT, KB_CHORD };
/* ALGORITHM: how the keys play (kid_mode_set). CHOIR: three friends sing a chord; STRUM: an Omnichord (seq.c
 * kb_strum_map); GUESS: an ear game; FOLLOW: songs to learn, the next key lit */
enum { KM_ONE, KM_CHOIR, KM_STRUM, KM_ACCORD, KM_GUESS, KM_FOLLOW, KM_CHORDS, KM_COPY, KM_ECHO, KM_HILO, KM_COUNT };
static const char *const KID_MODE_NAME[KM_COUNT] = {"1 FRIEND", "3 FRIENDS", "STRUM", "ACCORDION", "GUESS", "FOLLOW",
                                                    "CHORDS", "COPY ME", "ECHO BEAT", "HIGH OR LOW"};
/* a few words on how each one plays, for the grown-up to read out: the card in the staff's panel when ALGORITHM turns,
 * for KID_HELP_MS or until a key is pressed. Up to 3 lines of 17, the band's capitals (no punctuation in its font) */
static const char *const KID_HELP[KM_COUNT] = {
    "EVERY KEY PLAYS\nONE NOTE\nTRY THE KNOBS TOO",
    "EVERY KEY PLAYS\nA BIG CHORD\nFIND MAGIC ONES",
    "BLACK KEY CHORDS\nSWEEP THE WHITE\nKEYS TO STRUM",
    "HOLD A BLACK KEY\nPLAY A TUNE ON\nTHE WHITE KEYS",
    "A FRIEND SINGS\nFIND THE NOTE\nPLAY HEARS AGAIN",
    "PLAY THE KEY\nTHAT LIGHTS UP\nSEQ PICKS A SONG",
    "HOLD ALL THE KEYS\nTHAT LIGHT UP\nSEQ PICKS LESSONS",
    "LISTEN TO THE\nFRIEND\nTHEN PLAY IT BACK",
    "LISTEN TO THE\nRHYTHM THEN TAP\nIT ON ANY KEY",
    "TWO NOTES PLAY\nHIGHER PRESS OCT+\nLOWER PRESS OCT-"};
#define KID_HELP_MS 7000u
#define KID_LESSON_LEN 4u                /* CHORDS: chords a lesson (kid_lesson_chord), a bar each with the beat */
static uint32_t kid_lesson_chord(uint32_t lesson, uint32_t i, uint32_t *root, char *name, uint32_t cap);
_Static_assert(KID_ICON_N == KM_COUNT, "a picture for each of ALGORITHM's modes (tools/gen_kid_art.py ICONS)");

/* the staff: what was played, as the heads of one entry (a key, or the keys of a chord pressed together) */
#define KID_ST_N 8                      /* entries on the staff at most */
#define KID_ST_MS 6000u                 /* it goes after this long without a note */
#define KID_ST_X0 9                     /* its panel */
#define KID_ST_X1 231
#define KID_ST_Y0 2
#define KID_ST_Y1 74
#define KID_ST_Y(step) (54 - 3 * (step))   /* a step: a line or a space; C4 is 0, the bottom line (E4) 2, the top (F5) 10 */
typedef struct {
    int8_t step[6];
    uint8_t sharp, flat;                /* bit i: head i has a sharp, a flat */
    uint8_t n;
    uint16_t ms;                        /* how long its keys were held (ms): its note value (KID_ST_TYPE) */
    uint32_t keys;                      /* its keys (a bit a key) */
} kid_st_t;
/* a note's value by how long it was held, against the beat (a quarter note): a sixteenth, an eighth, a quarter, a half,
 * a whole (suggested by r/MVaveFM1's u/theskyisfalling1, CREDITS.md) */
enum { KT_16TH, KT_8TH, KT_4TH, KT_HALF, KT_WHOLE };

static struct {
    uint8_t on, ready, fr, scene, beat, chord, arp, night, echo, wiggle;
    uint8_t mode;                       /* KM_* (chord: mode is CHOIR) */
    uint32_t chord_keys, chord_ms;      /* the keys of the last chord held (2 or more), when */
    uint8_t g_level, g_target, g_wrong, g_streak, g_state, g_again, g_note;   /* GUESS */
    uint32_t g_ms, g_yes_ms, g_try_ms;
    uint8_t f_song, f_pos;              /* FOLLOW: the song, the note the child is on */
    uint8_t m_seq[8], m_len, m_pos, m_i, m_state, m_on, m_wrong, m_stars;   /* COPY ME: the pattern, its length, the child's place,
                                                                             * the friend's place, the state, a note sounding, wrong
                                                                             * tries, rounds won */
    uint32_t m_ms, m_yes_ms, m_try_ms, m_done_ms;   /* .. the next step, the last YES, TRY AGAIN, the last full round */
    uint8_t e_rhythm, e_level, e_streak, e_wrong, e_state, e_i, e_on, e_taps;   /* ECHO BEAT: the rhythm, how hard, right
                                                                             * in a row, wrong, the state, the friend's
                                                                             * note, sounding, the child's taps */
    uint32_t e_ms, e_yes_ms, e_try_ms, e_tap[8];
    uint8_t h_lo, h_hi, h_up, h_level, h_streak, h_wrong, h_state, h_i, h_on, h_new;   /* HIGH OR LOW: the two keys, the
                                                                             * second higher, how hard, right in a row,
                                                                             * wrong, the state, the note, sounding, a
                                                                             * new pair wanted */
    uint32_t h_ms, h_yes_ms, h_try_ms;
    uint32_t f_done_ms;
    uint8_t c_lesson, c_pos, c_ok, c_beat;   /* CHORDS: the lesson, its chord, played this bar, the bass is the lesson's */
    uint32_t c_held, c_yes_ms;          /* .. the keys held when last looked, the last YES */
    uint8_t bud;                        /* BUDDY: 0 alone, 1 a third above, 2 a fifth, 3 an octave */
    uint32_t bud_ms;                    /* .. since it came in (fm1_ms | 1), sliding in from the right; 0 there */
    int8_t big;                         /* % bigger (a low key) or smaller (a high one): eased (kid_moves) */
    int8_t stretch;                     /* STRETCH's height, % more (or less): eased toward the key's (kid_moves) */
    int8_t acc;                         /* KNOB 1: detents toward BUDDY's next step */
    int8_t oct;                         /* OCT- / OCT+: -2 .. 2, song.octave; the friend's size follows */
    int8_t oct0;                        /* .. what it was before the press being held (PRESETS then goes by families) */
    uint8_t oct_held;                   /* .. that press: 1 held, 2 PRESETS turned (the octave put back); 0 none */
    uint8_t hint, home_down;
    uint16_t fx;                        /* the top row's effect that is on (a KX_* bit, or 0) */
    uint8_t fxk;                        /* .. the one tapped last (its word in the band) */
    uint16_t rearm;                     /* the looping effects let go for a new note, to be pressed again (kid_input) */
    uint32_t fx_heard;                  /* the friend last heard (fm1_ms | 1): its looping effects follow it (kid_fx_poll) */
    uint8_t st_n;                       /* the staff's entries (st), oldest first */
    uint16_t st_pos0;                   /* where the oldest entry starts, in sixteenths since the staff began (measures) */
    kid_st_t st[KID_ST_N];
    uint32_t st_ms, st_t0, st_sig;      /* the last note; the last entry's start; what the panel last showed */
    uint8_t vol_open, vol_hold;         /* the VOLUME is open (HOME held 1 s); HOME is down, since vol_ms */
    uint32_t vol_ms;
    uint8_t zz_was;                     /* SLEEPY's Z was drawn last frame, at zx0, zy0 */
    uint8_t sang, nt_i, nt_was;         /* the NOTES: the friend was singing, the next slot, drawn last frame (nx0 ..) */
    uint32_t nt_ms, nt_t[4];            /* .. the last one sent up, and when each slot's went up (0: none) */
    int8_t nt_side[4];                  /* .. which side of the head it rises on */
    int16_t nx0, ny0, nx1, ny1;
    int16_t zx0, zy0;
    uint8_t bass_ready;
    int8_t key;                         /* the key whose letter shows, -1 none */
    uint8_t rev0, dly0;                 /* the friend's sound's own sends (the echo adds to them) */
    uint8_t acc_fr;                     /* the friend whose sound track 3 has (ACCORDION's chords apart), 0xFF none */
    uint8_t sub_ready;                  /* track 3 has the sub octave's sound (kid_sub) */
    uint8_t voice0;                     /* the friend's sound's own voice mode (a mono friend: LEGATO) */
    uint8_t full;                       /* draw everything next frame */
    uint32_t hint_ms, key_ms, hop_ms, party_ms, exit_ms, play_ms, bg_ms;
    uint32_t arr_ms;                    /* a new friend arriving (PRESETS): since (fm1_ms | 1), sliding in from arr_dir */
    int8_t arr_dir;                     /* .. 1 from the right, -1 from the left */
    uint32_t act_ms;                    /* the last key, button or knob: a minute after it, with nothing playing, the friend dozes */
    uint32_t shake_ms;                  /* a wrong answer: a head shake since (fm1_ms | 1), 0 none */
    uint32_t win_ms;                    /* a game won: a double hop and a spin since (fm1_ms | 1), 0 none */
    uint32_t help_ms;                   /* ALGORITHM turned: its card (KID_HELP) since (fm1_ms | 1), 0 none */
    uint32_t cheer_ms;                  /* the cheer's next note at (a few notes the friend plays when something is won) */
    uint8_t cheer_i, cheer_n, cheer_on; /* .. which note, how many (0 none), sounding */
    uint8_t star_dirty;                 /* the star count changed: written at star_ms + 30 s, every 10 stars, at a secret */
    uint32_t star_ms;
    uint32_t hello_ms;                  /* the power-up hello since (fm1_ms | 1), 0 none */
    char hello_name[12];                /* .. the name it shows, with its "!" ("" none: HI! alone), and its letters' scale */
    uint8_t hello_sc;
    uint8_t name_on, name_cur;          /* the grown-ups' NAME is open; the letter being changed */
    char name_ed[11];                   /* .. the name as it is being written: 10 letters or spaces */
    uint32_t name_sig;                  /* .. what its screen last showed */
    uint8_t code_on;                    /* PIXEL's QR code fills the screen (kid_code_px) */
    /* (the times stored as fm1_ms | 1 are compared from now | 1: never "in the future") */
    uint32_t band_sig, pic_sig;         /* what the band and the picture last showed */
    int16_t bx0, by0, bx1, by1;         /* the area the friends covered last frame */
} kid = {1};

/* WRITE (SAVE): the child's own song, as Mario Paint's composer did it. A column a beat, 32 of them (4 pages of 8), at most two
 * notes a column; each note is one of the band's three friends (a friend a track: trk[0..2], the drums on trk[3]),
 * the one PRESETS picked when it was written. PLAY plays the song in a loop (Felucca's own sequencer, a step a beat).
 * Kept in bytes of the settings no engine uses (kw_pack: favorites.factory[14][0..31], [15][0..25]) */
#define KW_COLS 32u
#define KW_PAGE 8u
#define KW_SAVE_MS 4000u                /* saved this long after the last change (while stopped), and on leaving */
static struct {
    uint8_t on, cur, stamp, adv, dirty, beat, loaded, clear_on;
    uint8_t bpm;                        /* WRITE's tempo, kept when the friend's beat takes over outside WRITE */
    uint8_t floor;                      /* the loop is at least this many columns (a new song played empty: two bars, to play into) */
    uint8_t band[3];                    /* the friend of each track 0..2, 0xFF none */
    uint8_t note[KW_COLS][2];           /* (track << 5) | (key + 1), 0 empty */
    uint32_t edit_ms, clear_ms;
    uint32_t sig, col_ms;               /* the page drawn last; when the playing column changed */
    int16_t col, hx, hy;                /* the playing column drawn last (-1 none); where the hopping friend was */
    uint8_t hop_fr;                     /* the friend hopping along (the playing column's) */
} kw = {.col = -1};

/* THE LIBRARY: eight song books on the librarian's shelf, a white key each (C4 .. C5), and a train of them to play one
 * after another. SAVE held 2 s opens it, counting down in the band; from WRITE the song goes into a book first. Held again: out. The librarian is a picture, not a friend: PRESETS never meets it. Kept in flash as OBJ_KIDLIB (storage.c) */
#define KL_N 8u
#define KL_TRAIN 12u
#define KL_SONG 58u                     /* a song's bytes (kw_pack) */
#define KL_MAGIC 0x31424C4Bu            /* "KLB1" */
#define KL_TAP_MS 700u                  /* SAVE let go before this: a tap; after it the band counts down */
#define KL_HOLD_MS 2000u                /* SAVE held: to the library, from playing and from WRITE, and out of it */
static struct {
    uint32_t magic;
    uint8_t cur;                        /* the book WRITE's song is in, + 1; 0: in none yet */
    uint8_t n;                          /* the train's wagons */
    uint8_t rsv[2];
    uint8_t train[KL_TRAIN];            /* .. a book each */
    uint8_t book[KL_N][KL_SONG];
} lib;
static struct {
    uint8_t on, sel, pos, load;         /* the shelf is up; the book chosen; the wagon playing; 1: load it, 2: start it */
    uint8_t dirty, sv, rec, last;       /* lib to be written; SAVE, REC are down; the last column was playing */
    uint8_t hop;                        /* the book playing is up */
    uint8_t full;                       /* WRITE's song waits for a book: none is free */
    char txt[16];                       /* the countdown's word */
    uint8_t cover[KL_N];                /* a friend on each book (kl_draw) */
    uint32_t sv_ms, rec_ms, try_ms, full_ms, sig;
    const uint8_t *src;                 /* kw_bits_get reads this song (0: WRITE's own) */
} kl;

/* ---------------------------------------------------------------- expansion packs
 * A pack is more friends for those who want them (Christmas ..): tools/make_pack.py makes one from tools/packs/NAME.py,
 * the site's pack page sends it over USB into a user sample slot (eng_sample.c; editor.c ED_SMP_BEGIN / WRITE / END,
 * its header last, after its CRC is checked), and kid_pack_scan finds it. Its friends come after the built-in ones
 * (friends KID_N ..; pictures KP_ART ..), each with its picture (4 bits a pixel), palette, eyes, mouth, glow, hat place,
 * sound (an engine, one of its presets, tweaks), sky, beat, save ID (128 .. 255) and its name in every language (UTF-16,
 * drawn with this build's letters: KID_CP; a letter it lacks, the English name). Removing a pack (its slot erased)
 * takes them away; a song in WRITE keeps their notes with DUCKY */
#define KP_MAGIC 0x4B504252u            /* "RBPK" */
#define KP_MAX 16u                      /* friends from packs, all slots together */
#define KP_ART 160u                     /* a pack friend's picture number (kid_row): KP_ART + its place */
#define KP_LANGS 12u                    /* en pt de fr es it nl sv no da ja ru: KID_PACK_LANG is this build's */
#ifndef KID_PACK_LANG
#define KID_PACK_LANG 0                 /* KID_PACK_LANG (gen_kid_lang.py: a translated build's place in KP_LANGS) */
#endif
typedef struct {
    uint32_t magic, version, nf, data_len, crc;
    char name[16];                      /* the pack's name (ASCII) */
    uint8_t rsv[480 - 36];
} kp_hdr_t;
typedef struct {
    uint32_t eyes[4];                   /* as KID_EYES */
    uint16_t pal[16];                   /* as KID_PAL */
    uint16_t mouth, glow, shimmer, tint;   /* as KID_MOUTH, KID_GLOW, KID_SHIMMER, KID_TINT */
    int16_t tw[26];                     /* the sound's tweaks: parameter, value, .., -1 */
    char preset[12];                    /* the engine's preset, by name */
    uint8_t save_id, eng, level, sky, beat, kit, glide, dist;
    int8_t vib;
    uint8_t hat_at[3];                  /* as KID_HAT_AT */
    uint16_t name[KP_LANGS][20];        /* UTF-16, 0 after the last letter unless it fills the 20 */
    uint8_t pix[KID_PW * KID_PW / 2];   /* 48 x 48, 4 bits a pixel (palette slots, 0 clear), the left one high */
} kp_friend_t;
_Static_assert(sizeof(kp_hdr_t) == sizeof(smp_user_hdr_t), "a pack's header is a sample slot's (editor.c ED_SMP_END)");
_Static_assert(sizeof(kp_friend_t) % 4u == 0u, "pack friends stay aligned in flash");

/* the byte for each letter from \200 up in this build's font (KID_CP: gen_kid_lang.py writes a kana or Cyrillic
 * build's own), to draw a pack friend's name */
static const uint16_t KID_CP[] = {0xC1, 0xC0, 0xC2, 0xC3, 0xC7, 0xC9, 0xCA, 0xCD, 0xD3, 0xD4, 0xD5, 0xDA, 0xC8, 0xCB, 0xCE, 0xCF, 0xCC, 0xD1, 0xD2, 0xD9, 0xDB, 0xDC, 0xC4, 0xD6, 0xC5, 0xC6, 0xD8};   /* KID_CP */

static struct {
    uint8_t n;
    const kp_friend_t *f[KP_MAX];
    kid_sound_t snd[KP_MAX];
    char name[KP_MAX][24];
    uint8_t slot[KP_MAX];               /* the slot its pack is in: a pack's friends are a family (kid_fam) */
} kp;

static uint32_t st_crc32(const void *p, uint32_t n);   /* (storage.c) */

static int kid_pack_name(char *dst, const uint16_t *src)   /* 1: every letter is in this build's font */
{
    uint32_t i, j, n = 0;
    for (i = 0; i < 20u && src[i]; i++) {
        uint32_t c = src[i];
        if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '-' || c == '!' || c == '?' || c == '#')
            dst[n++] = (char)c;
        else {
            for (j = 0; j < sizeof KID_CP / sizeof KID_CP[0] && KID_CP[j] != c; j++)
                ;
            if (j == sizeof KID_CP / sizeof KID_CP[0])
                return 0;
            dst[n++] = (char)(0x80u + j);
        }
    }
    dst[n] = 0;
    return n != 0;
}

static int kid_pack_ok(const kp_hdr_t *h, const uint8_t *data)   /* (also editor.c: a pack's header, before it is written) */
{
    return h->magic == KP_MAGIC && h->version == 1u && h->nf && h->nf <= KP_MAX &&
           h->data_len == h->nf * sizeof(kp_friend_t) && h->data_len <= SMP_USER_SIZE - SMP_USER_DATA &&
           st_crc32(data, h->data_len) == h->crc;
}

static void kid_friend(uint32_t f);
static void kid_pack_scan(void)                 /* the packs in the user slots: their friends, after the built-in ones */
{
    uint32_t k, i;
    kp.n = 0;
    for (k = 0; k < SMP_USER_SLOTS; k++) {
        const kp_hdr_t *h = (const kp_hdr_t *)smp_user_xip(k);
        if (!SMP_SLOT_FLASH(k) || h->data_len > SMP_SLOT_LIMIT(k) - SMP_USER_DATA ||   /* (SMK-37: USR3, 40 KiB) */
            !kid_pack_ok(h, smp_user_xip(k) + SMP_USER_DATA))
            continue;
        for (i = 0; i < h->nf && kp.n < KP_MAX; i++) {
            const kp_friend_t *f = (const kp_friend_t *)(smp_user_xip(k) + SMP_USER_DATA) + i;
            kid_sound_t *s = &kp.snd[kp.n];
            if (f->save_id < 128u || f->eng >= NENGINES)
                continue;                                         /* (not a pack's: built-in IDs are below 128) */
            s->eng = f->eng;
            s->preset = f->preset;
            s->level = f->level;
            s->sky = (uint8_t)(f->sky % KS_COUNT);
            s->beat = (uint8_t)(f->beat % KB_COUNT);
            s->vib = f->vib;
            s->glide = f->glide;
            s->dist = f->dist;
            s->kit = f->kit;
            s->tw = f->tw;
            if (!kid_pack_name(kp.name[kp.n], f->name[KID_PACK_LANG]) && !kid_pack_name(kp.name[kp.n], f->name[0]))
                memcpy(kp.name[kp.n], "NEW FRIEND", 11);
            kp.slot[kp.n] = (uint8_t)k;
            kp.f[kp.n++] = f;
        }
    }
    if (kid.fr >= KID_N + kp.n)                                   /* (its pack was taken away) */
        kid.fr = 0;
}

static uint32_t kid_nf(void) { return KID_N + kp.n; }          /* the friends: the built-in ones, then the packs' */
static const kid_sound_t *kid_snd(uint32_t fr)
{
    fr %= kid_nf();
    return fr < KID_N ? &KID_SOUND[fr] : &kp.snd[fr - KID_N];
}
static const kp_friend_t *kid_kp(uint32_t art) { return kp.f[(art - KP_ART) % KP_MAX]; }
static const uint16_t *kid_pal(uint32_t art) { return art >= KP_ART ? kid_kp(art)->pal : KID_PAL[art]; }
static const char *kid_name(uint32_t art) { return art >= KP_ART ? kp.name[(art - KP_ART) % KP_MAX] : KID_NAME[art]; }
static const uint32_t *kid_eyes(uint32_t art) { return art >= KP_ART ? kid_kp(art)->eyes : KID_EYES[art]; }
static uint32_t kid_mouth(uint32_t art) { return art >= KP_ART ? kid_kp(art)->mouth : KID_MOUTH[art]; }
static uint32_t kid_glow(uint32_t art) { return art >= KP_ART ? kid_kp(art)->glow : KID_GLOW[art]; }
static uint32_t kid_shim_mask(uint32_t art) { return art >= KP_ART ? kid_kp(art)->shimmer : KID_SHIMMER[art]; }
static uint16_t kid_tint(uint32_t art) { return art >= KP_ART ? kid_kp(art)->tint : KID_TINT[art]; }
static const uint8_t *kid_hat_at(uint32_t art) { return art >= KP_ART ? kid_kp(art)->hat_at : KID_HAT_AT[art]; }
static uint32_t kid_save_id(uint32_t fr) { return fr < KID_N ? KID_WRITE_ID[fr] : kp.f[(fr - KID_N) % KP_MAX]->save_id; }
static uint32_t kid_of_save_id(uint32_t v)       /* a saved friend: its place now (a pack's not there: DUCKY), 0xFF none */
{
    uint32_t i;
    if (v < 127u && KID_WRITE_FRIEND[v] != 255u)
        return KID_WRITE_FRIEND[v];
    for (i = 0; i < kp.n; i++)
        if (kp.f[i]->save_id == v)
            return KID_N + i;
    return v >= 128u ? 0u : 0xFFu;
}

/* the picture and name friend fr shows: a look-alike's stand-in (KID_ALT: an original friend with the same sound, sky and
 * beat) while the grown-ups' LOOK-ALIKES is off, else its own; a pack's friend: its own (KP_ART ..) */
static uint32_t kid_art(uint32_t fr)
{
    fr %= kid_nf();
    if (fr >= KID_N)
        return KP_ART + fr - KID_N;
    return (KID_VOL_BYTE & KID_HIDE_BIT) && KID_ALT[fr] ? KID_ALT[fr] : fr;
}

/* row ry of picture art as colour indexes (0 clear), from its runs (KID_RLE, tools/gen_kid_art.py pack): a few rows kept, as
 * the screen is drawn a line at a time and a line meets only a few friends' rows (the friend and its echoes, WRITE's
 * band). A run may copy the row above, so a row not on a KID_KEY_ROW needs the row above first (at most 7 more, mostly
 * kept already). Read it before the next call */
#define KID_ROWS 16u
static struct {
    uint16_t key[KID_ROWS];             /* art * 64 + row + 1, 0 none */
    uint8_t px[KID_ROWS][KID_PW];
    uint8_t last, next;
} krow;

static int32_t kid_huf(const uint8_t *p, uint32_t *bit, uint32_t end)   /* the next run's code, -1 at the row's end */
{
    uint32_t len, code = 0, first = 0, index = 0;
    for (len = 1; len < 16u; len++) {
        uint32_t count = KID_HUF_COUNT[len];
        if (*bit >= end)
            return -1;                                            /* (only the padding's 1s were left) */
        code |= (p[*bit >> 3] >> (7u - (*bit & 7u))) & 1u;
        (*bit)++;
        if (code - first < count)
            return KID_HUF_RUN[index + code - first];
        index += count;
        first = (first + count) << 1;
        code <<= 1;
    }
    return -1;
}

static const uint8_t *kid_row(uint32_t art, uint32_t ry)
{
    uint32_t key = art * 64u + ry + 1u, i, r, x = 0, bit = 0, end;
    const uint8_t *len, *p, *up = 0;
    uint8_t *o;
    int32_t run;
    if (krow.key[krow.last] == key)
        return krow.px[krow.last];
    for (i = 0; i < KID_ROWS; i++)
        if (krow.key[i] == key) {
            krow.last = (uint8_t)i;
            return krow.px[i];
        }
    if (art >= KP_ART) {                                          /* a pack's friend: 4 bits a pixel */
        const uint8_t *q = kid_kp(art)->pix + ry * (KID_PW / 2u);
        i = krow.next;
        krow.next = (uint8_t)((i + 1u) % KID_ROWS);
        krow.last = (uint8_t)i;
        krow.key[i] = (uint16_t)key;
        for (x = 0; x < KID_PW; x++)
            krow.px[i][x] = (uint8_t)(x & 1u ? q[x >> 1] & 15u : q[x >> 1] >> 4);
        return krow.px[i];
    }
    if (ry % KID_KEY_ROW) {
        up = kid_row(art, ry - 1u);                               /* (first, and its slot is never the one taken */
        if (krow.next == krow.last)                               /*  below, even when it was kept already) */
            krow.next = (uint8_t)((krow.next + 1u) % KID_ROWS);
    }
    i = krow.next;
    krow.next = (uint8_t)((i + 1u) % KID_ROWS);
    krow.last = (uint8_t)i;
    krow.key[i] = (uint16_t)key;
    o = krow.px[i];
    len = KID_RLE + KID_RLE_AT[art];    /* (the 48 rows' lengths, then the rows) */
    p = len + KID_PW;
    for (r = 0; r < ry; r++)
        p += len[r];
    end = (uint32_t)len[ry] * 8u;
    while ((run = kid_huf(p, &bit, end)) >= 0) {
        uint32_t n = ((uint32_t)run & 15u) + 1u;
        if (run >= 256)                                           /* (as the row above) */
            for (; n-- && x < KID_PW; x++)
                o[x] = up ? up[x] : 0u;
        else
            while (n-- && x < KID_PW)
                o[x++] = (uint8_t)((uint32_t)run >> 4);
    }
    while (x < KID_PW)
        o[x++] = 0;
    return o;
}

#if BOARD_SMK37
#include "kid_smk.c"                           /* the SMK-37 build: its pads, faders, wheels, outer keys, spare buttons */
#else
#define KID_OUTER_PC(now) (-1)
#define KID_WIG kid.wiggle                     /* WIGGLE (the SMK: KNOB 4's and the mod wheel's) */
#define KID_PRESET_TURN() panel_enc(EN_PRESET)
#endif

static void kid_sound_to(track_t *t, uint32_t fr);

/* ---------------------------------------------------------------- sound */
/* the sub octave (seq.c kb_sub_on): under the friend's notes, an octave down, a soft triangle on track 3 that follows
 * the friend's envelope, about 12 dB under it, dry and in the middle. Not for the bass friends (they are low already),
 * the drum friends, the noise friend, STRUM (its black keys play the root low), ACCORDION's chords apart or WRITE (both
 * use track 3) */
#define KID_SUB_LEVEL 66
static uint32_t kid_sub_level(uint32_t fr)
{
    const kid_sound_t *s = kid_snd(fr);
    const char *p = s->preset;
    if (s->eng == 10u || s->eng == 11u)           /* DRUM, NOISE */
        return 0;
    for (; *p; p++)
        if (p[0] == 'B' && p[1] == 'A' && p[2] == 'S' && p[3] == 'S')
            return 0;
    return KID_SUB_LEVEL;
}

static void kid_sub(int ok)
{
    track_t *c = &trk[2], *t = &trk[0];
    uint32_t lv = ok ? kid_sub_level(kid.fr) : 0u, i;
    if (lv && !kid.sub_ready) {
        const engine_t *e = ENGINES[0];
        uint32_t p = 0;
        for (i = 0; i < e->npresets; i++)
            if (str_eq(e->presets[preset_orig(e, i)].name, "SUB BASS"))
                p = i;
        if (c->eng_req != 0u)
            set_engine_of(c, 0u);
        apply_preset_to(c, p);
        c->p[P_E0] = 2;                           /* a triangle: its 3rd harmonic carries it on a small speaker */
        c->p[P_E1] = c->p[P_E2] = c->p[P_E5] = c->p[P_E6] = 0;
        c->p[P_E4] = 48;                          /* (soft) */
        c->p[P_DIST] = c->p[P_CHOR] = c->p[P_DLY] = c->p[P_REV] = 0;
        c->p[P_PAN] = 0;
        c->p[P_VOICE] = V_POLY;
        c->p[P_CHRD] = CH_OFF;
        c->p[P_AMODE] = 0;
        c->p[P_GLIDE] = 0;
        c->p[P_LD_PIT] = c->p[P_ED_PIT] = c->p[P_ED_FLT] = c->p[P_LD_FLT] = 0;
        c->p[P_MUTE] = 0;
        kid.acc_fr = 0xFF;                        /* (ACCORDION's chords apart load their sound again) */
        kid.sub_ready = 1;
    }
    if (lv) {
        for (i = P_ATK; i <= P_REL; i++)          /* the friend's envelope: a pluck's sub fades with it */
            c->p[i] = t->p[i];
        c->p[P_LEVEL] = (int16_t)lv;
    }
    kb_sub_on = (uint8_t)(lv != 0u);
}

/* BUDDY is there: where a key plays the friend's own note (the ear games and the chords have none) */
static int kid_buddy(void)
{
    return kid.bud && !kw.on && (kid.mode == KM_ONE || kid.mode == KM_ACCORD || kid.mode == KM_FOLLOW);
}

static void kid_knobs(void)                       /* the knobs' state into the friend's track (track 1) */
{
    track_t *t = &trk[0];
    kb_bud = kid_buddy() && !drum_track(t) ? kid.bud : 0u;        /* (a drum friend's hops along) */
    fx_dark = (uint8_t)(kid.night * 8u);          /* night closes the master's filter to ~700 Hz (fx.c dark_block) */
    if (kw.on) {                                  /* (WRITE: track 1 is the band's, as written) */
        kb_sub_on = 0;
        kid.sub_ready = 0;
        return;
    }
    t->p[P_DLY] = (int16_t)clamp(kid.dly0 + kid.echo * 14, 0, 127);
    t->p[P_REV] = (int16_t)clamp(kid.rev0 + kid.echo * 6, 0, 127);
    t->p[P_LD_PIT] = (int16_t)clamp(kid_snd(kid.fr)->vib + KID_WIG * 5, -64, 63);
    t->p[P_LRATE] = 74;
    t->p[P_CHRD] = kid.chord && !drum_track(t) ? CH_MAJ : CH_OFF;    /* 3 FRIENDS: a major chord on any key, white or
                                                                   * black, to find the magic ones (a drum friend: one drum a key) */
    t->p[P_VOICE] = kid.chord || kid.mode == KM_STRUM || kid.mode == KM_ACCORD || kid.mode == KM_CHORDS || kb_bud ? V_POLY :
                    kid.voice0;                   /* (a mono friend sings one note at a time: its chords, strums,
                                                  * squeezes and CHORDS' lessons need its voices (@eyeball226 on
                                                  * YouTube: a chord game that played one note); 1 FRIEND keeps its slide) */
    t->p[P_LEVEL] = (int16_t)clamp(kid_snd(kid.fr)->level - (t->p[P_CHRD] ? 5 : kb_bud ? 3 : 0), 0, 127);   /* (three voices:
                                                  * 2.5 dB down, about as loud as one: the loudness audit, RAINBOW.md) */
    t->p[P_AMODE] = kid.arp ? 3 : 0;              /* UPDN */
    t->p[P_ARATE] = 2;                            /* 1/16 */
    {   /* ACCORDION with SPARKLE TUNE (ARP once): the black keys' chords on track 3, the friend's sound with no arp, so
         * the tune sparkles over steady chords; SPARKLE ALL (twice) arpeggiates them too (seq.c kb_accord_trk) */
        int apart = kid.mode == KM_ACCORD && kid.arp == 1u && !drum_track(t);
        if (apart) {
            track_t *c = &trk[2];
            static const uint8_t SAME[] = {P_DLY, P_REV, P_LD_PIT, P_LRATE, P_LEVEL};
            uint32_t i;
            if (kid.acc_fr != kid.fr) {
                kid_sound_to(c, kid.fr);
                kid.acc_fr = kid.fr;
            }
            for (i = 0; i < sizeof SAME; i++)
                c->p[SAME[i]] = t->p[SAME[i]];
            c->p[P_VOICE] = V_POLY;
            c->p[P_CHRD] = CH_OFF;
            c->p[P_AMODE] = 0;
            c->p[P_MUTE] = 0;
        }
        kb_accord_trk = apart ? 2u : 0u;
        if (apart)
            kid.sub_ready = 0;
        kid_sub(!apart && kid.mode != KM_STRUM && kid.mode != KM_CHORDS);   /* (CHORDS: a sub under every key of a
                                                  * four-note chord took four of the eight voices, and the chord
                                                  * lost its top notes; the bass line plays the root there) */
    }
    song.octave = kid.mode >= KM_GUESS || drum_track(t) ? 0 : kid.oct;   /* (GUESS, FOLLOW: the keys where the notes
                                                  * are; a drum friend: each key always its drum, big or small) */
}

/* friend fr's sound into track t */
static void kid_sound_to(track_t *t, uint32_t fr)
{
    const kid_sound_t *s = kid_snd(fr);
    const engine_t *e = ENGINES[s->eng % NENGINES];
    uint32_t i, p = 0;
    for (i = 0; i < e->npresets; i++)
        if (str_eq(e->presets[preset_orig(e, i)].name, s->preset)) {
            p = i;
            break;
        }
    if (t->eng_req != s->eng)
        set_engine_of(t, s->eng);
    apply_preset_to(t, p);
    t->p[P_LEVEL] = s->level;
    t->p[P_GLIDE] = s->glide;
    t->p[P_GLMODE] = 1;                           /* (TIME: Felucca's RATE glide at these values is a few ms, not heard) */
    if (s->dist)
        t->p[P_DIST] = s->dist;
    if (s->kit)
        t->p[P_E0] = (int16_t)(s->kit - 1u);
    t->p[P_LD_PIT] = s->vib;
    for (i = 0; s->tw && s->tw[i] >= 0; i += 2)
        t->p[s->tw[i]] = s->tw[i + 1];
}

static void kid_sound(void)
{
    track_t *t = &trk[0];
    kid_sound_to(t, kid.fr);
    if (!drum_track(t) && t->p[P_REV] < 24)      /* (the sound pass: a little room around the driest friends) */
        t->p[P_REV] = 24;
    kid.rev0 = (uint8_t)t->p[P_REV];
    kid.dly0 = (uint8_t)t->p[P_DLY];
    kid.voice0 = (uint8_t)t->p[P_VOICE];
    kid_knobs();
}

/* the beat: its drums into track 4 (DRUM), its bass line into track 2 (ANALOG SQR BASS), its tempo */
static void kid_beat_load(void)
{
    const kid_beat_t *b = &KID_BEATS[kid.beat % KB_COUNT];
    track_t *t = &trk[3], *bt = &trk[1];
    uint8_t note[16], flags[16];
    uint32_t i, l;
#if FELUCCA_SLICE
    if (b->brk) {                                 /* the break: SLICE's BREAK, a slice a step, in order (CHOP's sound) */
        if (t->eng_req != 13u) {
            set_engine_of(t, 13u);
            apply_preset_to(t, 0);
        }
        song.g[G_SWING] = 0;
        for (i = 0; i < 16u; i++) {
            note[i] = (uint8_t)(60u + i);
            flags[i] = 0;
        }
        load_pat16(t, note, flags);
        t->p[P_LEVEL] = b->dlvl;
    } else
#endif
    {
        if (t->eng_req != ENGI_DRUM)
            set_engine_of(t, ENGI_DRUM);
        song.g[G_SWING] = b->swing;               /* (LOFI, SHUFFLE: swung) */
        track_defaults_steps(t);
        t->p[P_SLEN] = 16;
        t->p[P_LEVEL] = b->dlvl;                  /* (the kit alone peaks about twice a friend) */
        for (l = 0; l < NLANE; l++)
            for (i = 0; b->lane[l] && i < 16u && b->lane[l][i]; i++)
                if (b->lane[l][i] == 'x')
                    grid_hit(t, i, l, 1);
    }
    if (kw.on) {                                  /* WRITE: the drums only (tracks 1 and 2 are the band's), and */
        t->p[P_MUTE] = !kw.beat;                  /* the song's tempo */
        return;
    }
    t->p[P_MUTE] = 0;
    if (kid.bass_ready != 1u + b->acid) {         /* the bass sound (SQR BASS, or ACID), when it changes */
        const engine_t *e = ENGINES[0];
        uint32_t p = 0;
        for (i = 0; i < e->npresets; i++)
            if (str_eq(e->presets[preset_orig(e, i)].name, b->acid ? "ACID" : "SQR BASS"))
                p = i;
        set_engine_of(bt, 0);
        apply_preset_to(bt, p);
        kid.bass_ready = (uint8_t)(1u + b->acid);
    }
    for (i = 0; i < 16u; i++) {
        note[i] = b->bass[i] > 1u ? b->bass[i] : 0u;
        flags[i] = (uint8_t)((b->bass[i] == 1u ? 4u : 0u) | b->bfl[i]);   /* (1: a TIE, the note before held on) */
    }
    load_pat16(bt, note, flags);
    kid.c_beat = 0;
    if (kid.mode == KM_CHORDS && kid.beat == KB_LOFI) {           /* CHORDS: a bar a chord, the bass on its root */
        uint32_t c, r;
        for (c = 0; c < KID_LESSON_LEN; c++) {
            kid_lesson_chord(kid.c_lesson, c, &r, 0, 0);
            for (i = 0; i < 16u; i++) {
                step_t *s = &bt->step[c * 16u + i];
                uint32_t on = i == 0u || i == 10u, tie = (i > 0u && i < 7u) || i == 11u;
                s->note[0] = (uint8_t)(on || tie ? 36u + r : 0u);
                s->n = on || tie ? 1u : 0u;
                s->time = tie ? ST_TIE : on ? ST_NOTE : ST_REST;
                s->flags = 0;
                s->vel = on ? 96u : 0u;
                s->hit = s->acc = 0;
                s->probability = 0;
            }
        }
        bt->p[P_SLEN] = (int16_t)(16u * KID_LESSON_LEN);
        kid.c_beat = 1;
    }
    bt->p[P_LEVEL] = b->blvl;
    bt->p[P_GLIDE] = b->acid ? 26 : 0;             /* (ACID: its slides ~60 ms, as a 303's; in TIME mode, see KID_SOUND) */
    bt->p[P_GLMODE] = 1;
    song.g[G_BPM] = b->bpm;
}

#define KID_HAT_BYTE (favorites.factory[13][19])
/* the STAFF (HOME held 1 s, then KNOB 1 right or left): the music staff over the friend, on or off, kept in a spare setting byte
 * (favorites.factory[13][31], after the name's): 1 is off, anything else on. An idea from Josh. */
#define KID_STAFF_BYTE (favorites.factory[13][31])
#define KID_STAFF (KID_STAFF_BYTE != 1u)
/* the KEY (HOME held 1 s, then SELECT): the white keys play in C, or in another key, a step a detent (C C# D .. B),
 * kept in a spare setting byte (favorites.factory[13][14]). Everything tuned moves together (the friend, the beat's bass,
 * the chords, the songs, the cheers), so the white keys still always fit and the letters and colours stay on their keys,
 * as a capo does on a guitar: for a child's singing voice, or a grown-up's guitar. C# to F go up, F# to B down, so the
 * friend never moves more than half an octave. voice.c key_shift plays it. An idea from Josh */
#define KID_KEY_BYTE (favorites.factory[13][14])
#define KID_KEY (KID_KEY_BYTE < 12u ? (uint32_t)KID_KEY_BYTE : 0u)
static void kid_key_apply(void)                  /* the KEY into voice.c (none out of Rainbow mode), the notes let go */
{
    int32_t sh = !kid.on ? 0 : KID_KEY <= 5u ? (int32_t)KID_KEY : (int32_t)KID_KEY - 12;
    uint32_t i;
    if (sh == key_shift)
        return;
    fm1_irq_off();
    key_shift = sh;
    for (i = 0; i < NTRK; i++)                    /* (a note started in the old key would not find its note-off) */
        trk_all_off(&trk[i]);
    fm1_irq_on();
}

/* STARS and secrets: each game won (the cheer's) is a star, kept over power-off (favorites.factory[13][15..17]: the
 * count, low and high, and a check byte; written every 10 stars, at each secret, after half a minute of quiet and on leaving: not at every one, to spare the flash). 10 stars: the STAR hat; 25: the secret sky, AURORA; 50: the secret friend (KID_SECRET_FR). HOME held 1 s,
 * then KNOB 3, shows how far the next one is. The count is written a few seconds after the last win */
#define KID_STAR_AT (&favorites.factory[13][15])
#define KID_STAR_HAT 10u
#define KID_STAR_SKY 25u
#define KID_STAR_FRIEND 50u
#define KID_STAR_MAX 9999u
static uint32_t kid_stars(void)
{
    const uint8_t *b = KID_STAR_AT;
    return (uint8_t)(b[0] ^ b[1] ^ 0xA5u) == b[2] ? (uint32_t)b[0] | (uint32_t)b[1] << 8 : 0u;
}

static void kid_stars_set(uint32_t n)
{
    uint8_t *b = KID_STAR_AT;
    n = n > KID_STAR_MAX ? KID_STAR_MAX : n;
    b[0] = (uint8_t)n;
    b[1] = (uint8_t)(n >> 8);
    b[2] = (uint8_t)(b[0] ^ b[1] ^ 0xA5u);
}

#define KID_HATS_OPEN (KID_HAT_N - (kid_stars() < KID_STAR_HAT))     /* (the last hat is the secret one) */
#define KID_HAT (KID_HAT_BYTE > KID_HATS_OPEN ? 0u : (uint32_t)KID_HAT_BYTE)
#define KID_FRIEND_LOCKED(f) ((f) == KID_SECRET_FR && kid_stars() < KID_STAR_FRIEND)
#define KID_SCENE_LOCKED(sc) ((sc) == KS_AURORA && kid_stars() < KID_STAR_SKY)
static void kid_cheer_stop(void);

/* the friends' families (gen_kid_art.py FAMILIES): PRESETS goes through the friends a family after another (KID_TOUR), then
 * the packs', each pack a family; with OCT- or OCT+ held it goes a family at a time. A friend's number stays what it was */
static const char *const KID_FAMILY[KID_FAM_N] = {
    [KID_FAM_DUCKS] = "DUCKS", [KID_FAM_PETS] = "PETS", [KID_FAM_FARM] = "FARM", [KID_FAM_ZOO] = "ZOO",
    [KID_FAM_BIRDS] = "BIRDS", [KID_FAM_POND] = "POND", [KID_FAM_OCEAN] = "OCEAN", [KID_FAM_DINOS] = "DINOS",
    [KID_FAM_GARDEN] = "GARDEN", [KID_FAM_FOOD] = "FOOD", [KID_FAM_MONSTERS] = "MONSTERS", [KID_FAM_MAGIC] = "MAGIC",
    [KID_FAM_HEROES] = "HEROES", [KID_FAM_SPACE] = "SPACE", [KID_FAM_THINGS_THAT_GO] = "THINGS THAT GO",
    [KID_FAM_THE_BAND] = "THE BAND", [KID_FAM_DANCE_SQUAD] = "DANCE SQUAD"};
/* the packs' names we know, so a translation can have them; another's as its header has it */
static const char *const KID_PACK_FAMILY[][2] = {{"CHRIST" "MAS", "CHRISTMAS"}, {"STORY" "BOOK", "STORYBOOK"},
                                                  {"PRAI" "RIE", "PRAIRIE"}};

static uint32_t kid_fam(uint32_t f) { return f < KID_N ? KID_FAM[f] : KID_FAM_N + kp.slot[(f - KID_N) % KP_MAX]; }

static const char *kid_fam_name(uint32_t f)      /* the name of friend f's family */
{
    static char own[17];
    const char *n;
    uint32_t i;
    if (f < KID_N)
        return KID_FAMILY[KID_FAM[f]];
    n = ((const kp_hdr_t *)smp_user_xip(kp.slot[(f - KID_N) % KP_MAX]))->name;
    for (i = 0; i < 16u && n[i]; i++)            /* (capitals: the band's font) */
        own[i] = (char)(n[i] >= 'a' && n[i] <= 'z' ? n[i] - 32 : n[i]);
    own[i] = 0;
    for (i = 0; i < sizeof KID_PACK_FAMILY / sizeof KID_PACK_FAMILY[0]; i++)
        if (str_eq(own, KID_PACK_FAMILY[i][0]))
            return KID_PACK_FAMILY[i][1];
    return own;
}

static uint32_t kid_tour_step(uint32_t f, int32_t d)              /* the friend after (d > 0) or before f, a secret one left out */
{
    uint32_t at = f;
    if (f < KID_N)
        for (at = 0; at < KID_N - 1u && KID_TOUR[at] != f; at++)
            ;
    do {
        at = (at + (d > 0 ? 1u : kid_nf() - 1u)) % kid_nf();        /* (the packs' friends after the built-in ones) */
        f = at < KID_N ? KID_TOUR[at] : at;
    } while (KID_FRIEND_LOCKED(f));
    return f;
}
static uint32_t kid_next_friend(int32_t d) { return kid_tour_step(kid.fr, d); }

static uint32_t kid_next_family(int32_t d)                        /* the first friend of the family after or before */
{
    uint32_t f = kid.fr, p, fam = kid_fam(f);
    while (kid_fam(f) == fam)
        f = kid_tour_step(f, d);
    if (d < 0)                                                    /* (its last friend: back to its first) */
        for (fam = kid_fam(f); kid_fam(p = kid_tour_step(f, -1)) == fam; f = p)
            ;
    return f;
}

static void kid_friend(uint32_t f)
{
    kid_cheer_stop();                             /* (its note off while its sound is still there) */
    f %= kid_nf();
    kid.fr = (uint8_t)(KID_FRIEND_LOCKED(f) ? 0u : f);
    kid_sound();
    kid.scene = kid_snd(kid.fr)->sky;
    if (kid.beat != kid_snd(kid.fr)->beat) {
        kid.beat = kid_snd(kid.fr)->beat;
        kid_beat_load();
    }
    kid.hop_ms = fm1_ms;
    kid.key = -1;
    kid.hint = KH_NONE;
    kid.full = 1;
}

/* the top row's effects: the buffer effects pressed / let go as they change (the ISR reads perf_held: with the IRQs
 * off; two effects on one, SQUEAKY and MAGIC, stay pressed across), the macros set */
static void kid_fx_set(uint32_t want)
{
    uint32_t k, e = KX_COUNT, on = 0, was = 0;
    kid.rearm = 0;
    for (k = 0; k < KX_COUNT; k++) {
        if (KID_FX_PF[k] < PF_N && ((want >> k) & 1u))
            on |= PF_BIT(KID_FX_PF[k]);
        if (KID_FX_PF[k] < PF_N && ((kid.fx >> k) & 1u))
            was |= PF_BIT(KID_FX_PF[k]);
        if ((want >> k) & 1u)
            e = k;
    }
    for (k = 0; k < PF_M1; k++)
        if (((on ^ was) >> k) & 1u) {
            fm1_irq_off();
            perf_press(k, (int)((on >> k) & 1u));
            fm1_irq_on();
        }
    for (k = 0; k < 4u; k++)
        perf_k[k] = e < KX_COUNT ? KID_FX_K[e][k] : 0;
    perf_klp = e < KX_COUNT ? KID_FX_K[e][4] : 0;
    perf_ring = e < KX_COUNT ? (uint8_t)KID_FX_K[e][5] : 0u;
    kid.fx = (uint16_t)want;
    kid.full = 1;                                 /* (CAVE, UNDERWATER: the sky changes too) */
}

static uint32_t kid_fx_led(uint32_t b)
{
    return ((kid.fx >> b) & 1u) || (((kid.fx >> (b + KX_BTNS)) & 1u) && ((fm1_ms / 250u) & 1u));
}

/* the looping effects let go (the buffer effects of those in m) */
static void kid_fx_let(uint32_t m)
{
    uint32_t k;
    for (k = 0; k < KX_COUNT; k++)
        if ((m >> k) & 1u) {
            fm1_irq_off();
            perf_press(KID_FX_PF[k], 0);
            fm1_irq_on();
        }
}

/* every pass. HICCUP, BUZZ, BACKWARDS, SLEEPY and FREEZE loop or stop what they heard, so they follow the friend's notes
 * (keys, and GUESS's, COPY ME's, the cheers', WRITE's song): a note starting on the friend's tracks lets them go, and
 * they take hold again next pass (kid.rearm), of the new note, not the last (and a key tapped in a silence is heard).
 * The friend quiet for KID_FX_QUIET: HICCUP, BUZZ and BACKWARDS let go, or their loop would go on by itself (FREEZE
 * holds what it caught: that is its job; SLEEPY has wound down). And UNDERWATER's filter wobbles a little, slowly */
static void kid_fx_poll(uint32_t now)
{
    static uint8_t was[3 * NVOICE];
    uint32_t k, i, tr = kw.on ? 7u : 5u, fresh = 0, any = 0, loop = kid.fx & KID_FX_LOOPS;
    if ((kid.fx >> KX_WATER) & 1u)
        perf_k[0] = (int8_t)(KID_FX_K[KX_WATER][0] + KID_SIN[(now / 40u) & 31u] * 7 / 127);
    for (k = 0; k < 3u; k++)
        for (i = 0; i < NVOICE; i++) {
            const voice_t *v = &trk[k].v[i];
            uint8_t s = ((tr >> k) & 1u) && v->gate ? (uint8_t)(v->note | 0x80u) : 0u;   /* (a note sounding, and which) */
            if (s && s != was[k * NVOICE + i])
                fresh = 1;
            any |= s;
            was[k * NVOICE + i] = s;
        }
    if (any)
        kid.fx_heard = now | 1u;
    if (!loop)
        return;
    if (fresh) {
        kid_fx_let(loop);
        kid.rearm = (uint16_t)loop;
    } else if (kid.fx_heard && (now | 1u) - kid.fx_heard > KID_FX_QUIET) {
        kid_fx_let(loop & KID_FX_STOPS);
        kid.fx_heard = 0;
    }
}

/* the grown-ups' VOLUME, 1 .. 8 */
static uint32_t kid_vol_level(void)
{
    uint32_t l = ((uint32_t)KID_VOL_BYTE & 0x7Fu) ^ 6u;
    return l >= 1u && l <= 8u ? l : KID_VOL_DEF;
}

/* every main-loop pass (main.c, web_frame), after master_poll: MASTER at most the VOLUME's level, and the limiter's
 * ceiling a little over what a plain note makes at that MASTER: an effect that raises the volume (an octave down, a
 * frozen or repeated chord) is held to it. Out of Rainbow mode it is the full Felucca's again */
static void kid_master(void)
{
    int32_t c;
    if (!kid.on) {
        lim_t = LIM_T;
        return;
    }
    c = KID_VOL_CAP[kid_vol_level() - 1u];
#if BOARD_SMK37
    kid_smk_master_cap(c);
#endif
    if (song.master_q12 > (uint32_t)c)
        song.master_q12 = (uint32_t)c;
    c = (int32_t)song.master_q12 * (int32_t)KID_LIM_X2 / 2;
    lim_t = c < 400 ? 400 : c > LIM_T ? LIM_T : c;
}

static void kl_boot(void);
static void kl_leave(void);
static void kl_write(void);
static void kid_enter(void)
{
    fx_warm = 1;                                  /* (fx.c: the highs softened while Rainbow mode plays) */
    led_pos_init();
    song.sel = 0;
    kid.ready = 1;
    kid.key = -1;
    kid.acc_fr = 0xFF;
    kid_pack_scan();                              /* (the packs' friends, from the user slots) */
    kid.beat = kid_snd(kid.fr)->beat;
    kid_beat_load();
    kid_friend(kid.fr);
    kid_key_apply();
    kid.hello_ms = fm1_ms | 1u;
    kl_boot();
}

static int autosave_boot(int allowed);           /* (project.c) */

/* HOME + SAVE held: the full Felucca, with the music of the last session (the autosave, which the toy never
 * writes: main.c skips autosave_poll while Rainbow mode is on) */
static void kw_leave(void);
static int32_t kw_at(void);
static void kid_mode_set(uint32_t m);

static void kid_leave(void)
{
    fx_warm = 0;
    if (kid.star_dirty) {
        kid.star_dirty = 0;
        settings_save();
    }
    if (kl.on)
        kl_leave();
    if (kw.on)
        kw_leave();
    kl_write();
    kid.bud = 0;
    kid_mode_set(KM_ONE);                         /* (the keys back to their own notes: STRUM and BUDDY off) */
    kid.on = 0;
    kt.talk = 0;
    kid_key_apply();                              /* (the full Felucca plays in its own key) */
    kid_fx_set(0);
    perf_k[0] = perf_k[1] = perf_k[2] = perf_k[3] = 0;
    fx_fr = 0;                                    /* (the full Felucca: its FX layer on the whole master again) */
    fx_dark = 0;
    trk[0].p[P_AMODE] = 0;
    if (song.playing)
        transport_req = 2;
    autosave_boot(1);
    lcd_fill(0, 0, 240, 240, T_BG);
    ui.home = 1;
    ui.force = 1;
}

/* ---------------------------------------------------------------- input */
static void kid_hint(uint32_t h)
{
    kid.hint = (uint8_t)h;
    kid.hint_ms = fm1_ms;
}

static void kid_bud_set(int32_t b)                /* BUDDY: nobody, or a third, a fifth, an octave above */
{
    b = clamp(b, 0, 3);
    if (b != kid.bud) {
        if (!kid.bud)
            kid.bud_ms = fm1_ms | 1u;             /* (it slides in) */
        kid.bud = (uint8_t)b;
        kid.hop_ms = fm1_ms;
        kid_knobs();
    }
    kid_hint(kid.bud && !kid_buddy() ? KH_CHORD : KH_BUDDY);      /* (a game with no buddy: the game's name) */
}

static void kid_oct_set(int32_t o)                /* OCT- / OCT+: the keys' octave, and the friend's size */
{
    o = clamp(o, -2, 2);
    if (o != kid.oct) {
        kid.oct = (int8_t)o;
        kid.hop_ms = fm1_ms;
        kid_knobs();
    }
    kid_hint(KH_SIZE);
}

static void kid_arrive(uint32_t f, int32_t d)     /* friend f, sliding in from the side of d */
{
    kid_friend(f);
    kid.arr_ms = fm1_ms | 1u;
    kid.arr_dir = (int8_t)(d > 0 ? 1 : -1);
}

/* the grown-ups' VOLUME one step (OCT- / OCT+ with HOME held 1 s): kept over power-off */
static void kid_vol_step(int32_t d)
{
    uint32_t l = (uint32_t)clamp((int32_t)kid_vol_level() + d, 1, 8);
    KID_VOL_BYTE = (uint8_t)((l ^ 6u) | (KID_VOL_BYTE & KID_HIDE_BIT));
    settings_save();
    kid_hint(KH_VOLUME);
}

/* the grown-ups' LOOK-ALIKES (PRESETS with HOME held 1 s, left off, right on; u/ReallyLongLake's idea): the friends
 * drawn after characters from TV and films, or their stand-ins (kid_art), kept over power-off */
static void kid_look_set(int hide)
{
    if (!(KID_VOL_BYTE & KID_HIDE_BIT) != !hide) {
        KID_VOL_BYTE ^= KID_HIDE_BIT;
        settings_save();
    }
    kid.full = 1;
    kid_hint(KH_LOOK);
}

/* the grown-ups' NAME (HOME held 1 s, then ALGORITHM): the name the hello greets, 10 letters at most, in bytes of the
 * settings no engine uses (SLICE has two presets, so its favourites use one byte of 32): its letters or spaces, then a
 * check byte. None kept: the name the build has (KID_HELLO_NAME, the private build), else HI! alone */
#define KID_NAME_MAX 10u
#define KID_NAME_AT (&favorites.factory[13][20])
#ifndef KID_NAME_ABC
#define KID_NAME_ABC " ABCDEFGHIJKLMNOPQRSTUVWXYZ"   /* the letters PRESETS turns through, a space first (a build in another script: its own) */
#endif
static const char KID_ABC[] = KID_NAME_ABC;
#define KID_ABC_N ((uint32_t)(sizeof KID_ABC - 1u))
static uint32_t kid_name_check(const uint8_t *b)
{
    uint32_t i, c = 0x5Au;
    for (i = 0; i < KID_NAME_MAX; i++)
        c = ((c << 1) | (c >> 7)) ^ b[i];
    return c & 0xFFu;
}

static uint32_t kid_name_load(char *out)          /* the kept name, its spaces at the end left off; its length, 0 none */
{
    const uint8_t *b = KID_NAME_AT;
    uint32_t i, n = 0;
    for (i = 0; i < KID_NAME_MAX; i++) {
        uint32_t k = 0;
        while (k < KID_ABC_N && (uint8_t)KID_ABC[k] != b[i])
            k++;
        if (k == KID_ABC_N && (b[i] < 'A' || b[i] > 'Z'))   /* (not one of the letters, nor A to Z: the website's name box) */
            return 0;
    }
    if (kid_name_check(b) != b[KID_NAME_MAX])
        return 0;
    for (i = 0; i < KID_NAME_MAX; i++) {
        out[i] = (char)b[i];
        if (b[i] != ' ')
            n = i + 1u;
    }
    out[n] = 0;
    return n;
}

static void kid_hello_name(void)                  /* the name the hello shows: the kept one, else the build's */
{
    uint32_t n = kid_name_load(kid.hello_name), sc = 5;
    if (!n) {
        for (n = 0; KID_HELLO_NAME[n] && n + 1u < sizeof kid.hello_name; n++)
            kid.hello_name[n] = KID_HELLO_NAME[n];
        kid.hello_name[n] = 0;
        kid.hello_sc = KID_HELLO_SC;
        return;
    }
    kid.hello_name[n++] = '!';
    kid.hello_name[n] = 0;
    while (sc > 2u && n * KID_ADV * sc - sc > 236u)
        sc--;
    kid.hello_sc = (uint8_t)sc;
}

static void kid_name_open(void)
{
    char cur[KID_NAME_MAX + 1];
    uint32_t i, n = kid_name_load(cur);
    if (!n) {                                     /* (none kept: the build's, its "!" left off) */
        for (i = 0; KID_HELLO_NAME[i] && KID_HELLO_NAME[i] != '!' && i < KID_NAME_MAX; i++)
            cur[i] = KID_HELLO_NAME[i];
        n = i;
    }
    for (i = 0; i < KID_NAME_MAX; i++)
        kid.name_ed[i] = i < n ? cur[i] : ' ';
    kid.name_ed[KID_NAME_MAX] = 0;
    kid.name_cur = (uint8_t)(n < KID_NAME_MAX ? n : 0u);
    kid.name_on = 1;
    kid.vol_open = kid.vol_hold = kid.home_down = 0;
    kid.hello_ms = 0;
    kid.full = 1;
}

static void kid_name_input(uint32_t pressed)       /* the NAME's own controls; everything else waits */
{
    uint32_t id;
    int32_t s;
    if ((s = KID_PRESET_TURN()) != 0) {           /* PRESETS: the letter, round the alphabet (a space first) */
        uint32_t i = 0;
        while (i < KID_ABC_N && KID_ABC[i] != kid.name_ed[kid.name_cur])
            i++;
        kid.name_ed[kid.name_cur] = KID_ABC[(i % KID_ABC_N + (s > 0 ? 1u : KID_ABC_N - 1u)) % KID_ABC_N];
    }
    if ((s = panel_enc(EN_ALGO)) != 0)            /* ALGORITHM: the next letter or the one before */
        kid.name_cur = (uint8_t)clamp((int32_t)kid.name_cur + (s > 0 ? 1 : -1), 0, (int32_t)KID_NAME_MAX - 1);
    (void)panel_enc(EN_SELECT);                   /* (the rest turn nothing here) */
    (void)panel_enc(EN_K1);
    (void)panel_enc(EN_K2);
    (void)panel_enc(EN_K3);
    (void)panel_enc(EN_K4);
    for (id = 0; id < FM1_NBTN; id++) {
        uint32_t b;
        if (!((pressed >> id) & 1u))
            continue;
        b = panel_btn_of(id);
        if (b == B_SAVE) {                        /* SAVE: kept, and the hello says it */
            uint8_t *d = KID_NAME_AT;
            for (id = 0; id < KID_NAME_MAX; id++)
                d[id] = (uint8_t)kid.name_ed[id];
            d[KID_NAME_MAX] = (uint8_t)kid_name_check(d);
            settings_save();
            kid.name_on = 0;
            kid.hello_ms = fm1_ms | 1u;
            kid.full = 1;
            return;
        }
        if (b == B_HOME) {                        /* HOME: left as it was */
            kid.name_on = 0;
            kid.full = 1;
            return;
        }
    }
}

/* the HAT (HOME held 1 s, then KNOB 4): one of KID_HAT_N hats on every friend, or none, kept over power-off in a spare
 * setting byte (favorites.factory[13][19]: SLICE has two presets, so its favourites use one byte of 32) */
static void kid_hat_step(int32_t d)
{
    int32_t h = (int32_t)KID_HAT + (d > 0 ? 1 : -1), n = (int32_t)KID_HATS_OPEN;
    h = h < 0 ? n : h > n ? 0 : h;                                               /* round: none, the hats, none */
    KID_HAT_BYTE = (uint8_t)h;
    settings_save();
    kid.full = 1;
    kid_hint(KH_HAT);
}

static uint32_t kid_beat_ms(void);

/* a held time's note value (KT_*), against the beat */
static uint32_t kid_st_type(uint32_t m)
{
    uint32_t q = kid_beat_ms();
    return m * 8u < q * 3u ? KT_16TH : m * 4u < q * 3u ? KT_8TH : m * 2u < q * 3u ? KT_4TH : m < q * 3u ? KT_HALF : KT_WHOLE;
}

static uint32_t kid_st_len(uint32_t m)  /* .. and its length in sixteenths (the staff's measures: 16 a bar of 4/4) */
{
    return 1u << kid_st_type(m);
}

static void kid_st_spell(const uint8_t *pcs, uint32_t n, uint8_t *let);

static void kid_st_head(kid_st_t *e, int32_t s, int32_t a)     /* a head on step s, a # (a > 0) or a b (a < 0) */
{
    uint32_t d = e->n, i, sh = a > 0, fl = a < 0;
    for (i = 0; i < d; i++)
        if (e->step[i] == s && ((e->sharp >> i) & 1u) == sh && ((e->flat >> i) & 1u) == fl)
            return;
    if (d >= 6u)
        return;
    e->step[d] = (int8_t)s;
    e->sharp = (uint8_t)(e->sharp | sh << d);
    e->flat = (uint8_t)(e->flat | fl << d);
    e->n++;
}

static int32_t kid_st_step(uint32_t n, uint32_t l, int32_t *a)  /* note n written on letter l: its step (C4 = 0) */
{
    *a = kid_acc(l, n % 12u);
    return (((int32_t)n - *a) / 12 - 5) * 7 + (int32_t)l;
}

static void kid_st_chord(kid_st_t *e, const uint8_t *an, uint32_t na)   /* a chord's notes, spelled as the band does */
{
    uint8_t pcs[CHORD_MAX], let[CHORD_MAX];
    uint32_t i;
    int32_t a, s;
    for (i = 0; i < na; i++)
        pcs[i] = (uint8_t)(an[i] % 12u);
    kid_st_spell(pcs, na, let);
    for (i = 0; i < na; i++) {
        s = kid_st_step(an[i], let[i], &a);
        kid_st_head(e, s, a);
    }
}

/* the staff gets the keys pressed now (a bit a key: key k plays MIDI 53 + k, F3 .. G5 at OCT 0), with a chord's
 * third and fifth if CHORD is on; keys within 90 ms of the entry's start are one chord, written again with each key
 * so they are spelled as the chord they make (C D# G: C, E flat, G) */
static void kid_staff_add(uint32_t keys, uint32_t now)
{
    kid_st_t *e;
    uint32_t k, j, np = 0, fr = kid.chord && !drum_track(&trk[0]);
    uint8_t pcs[12], let[12], lof[12];
    if (kid.st_n && now - kid.st_t0 < 90u && now - kid.st_ms < 90u) {
        e = &kid.st[kid.st_n - 1u];
    } else {
        if (kid.st_n == KID_ST_N) {
            kid.st_pos0 = (uint16_t)(kid.st_pos0 + kid_st_len(kid.st[0].ms));   /* (its measure goes on) */
            for (j = 1; j < KID_ST_N; j++)
                kid.st[j - 1u] = kid.st[j];
            kid.st_n--;
        }
        if (!kid.st_n)
            kid.st_pos0 = 0;
        e = &kid.st[kid.st_n++];
        e->ms = 0;
        e->keys = 0;
        kid.st_t0 = now;
    }
    e->keys |= keys;
    e->n = 0;
    e->sharp = e->flat = 0;
    for (k = 0; k < 27u; k++) {                                  /* (the keys that are a note each: their chord) */
        uint32_t pc = (53u + k) % 12u;
        if (((e->keys >> k) & 1u) && !fr && !(kid.mode == KM_ACCORD && ((0x54Au >> pc) & 1u))) {
            for (j = 0; j < np && pcs[j] != pc; j++)
                ;
            if (j == np)
                pcs[np++] = (uint8_t)pc;
        }
    }
    kid_st_spell(pcs, np, let);
    for (j = 0; j < np; j++)
        lof[pcs[j]] = let[j];
    for (k = 0; k < 27u; k++) {
        uint32_t n = 53u + k, pc = n % 12u, h;
        int32_t a, st;
        uint8_t an[CHORD_MAX];
        if (!((e->keys >> k) & 1u))
            continue;
        if (kid.mode == KM_ACCORD && ((0x54Au >> pc) & 1u)) {    /* ACCORDION: a black key's chord (seq.c) */
            kid_st_chord(e, an, accord_chord(&trk[0], k, 0, an));
        } else if (fr) {                                          /* 3 FRIENDS: the major chord on the key, as it sounds */
            an[0] = (uint8_t)n; an[1] = (uint8_t)(n + 4u); an[2] = (uint8_t)(n + 7u);
            kid_st_chord(e, an, 3);
        } else {
            st = kid_st_step(n, lof[pc], &a);
            for (h = 0; h < (kid.chord ? 3u : 1u); h++)           /* (CHORD on a drum friend: two letters up, plain) */
                kid_st_head(e, st + (int32_t)h * 2, h ? 0 : a);
            if (kb_bud) {                                         /* BUDDY's note, if the panel has room for it */
                static const uint8_t WHITE[12] = {0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6};
                uint32_t m = n + kb_bud_iv(n), mp = m % 12u;      /* (a white key plain; a black one spelled as the key) */
                st = kid_st_step(m, (0x54Au >> mp) & 1u ? (lof[pc] + (kb_bud == 3u ? 0u : kb_bud * 2u)) % 7u : WHITE[mp], &a);
                if (st <= 15)
                    kid_st_head(e, st, a);
            }
        }
    }
    kid.st_ms = now;
}

/* ---------------------------------------------------------------- WRITE: the child's song */
static int32_t kw_step(uint32_t key, uint32_t *sharp)          /* a key's staff step (C4 = 0), sharp or not */
{
    static const uint8_t IDX[12] = {0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6};
    uint32_t n = 53u + key, pc = n % 12u;
    *sharp = (0x54Au >> pc) & 1u;                                /* C# D# F# G# A# */
    return ((int32_t)(n / 12u) - 5) * 7 + IDX[pc];
}

static uint8_t *kw_byte(uint32_t i)                             /* the 58 bytes it is kept in */
{
    return i < 32u ? &favorites.factory[14][i] : &favorites.factory[15][i - 32u];
}

static void kw_bits_put(uint32_t *at, uint32_t v, uint32_t n)
{
    while (n--) {
        uint8_t *b = kw_byte(*at >> 3);
        *b = (uint8_t)((*b & ~(1u << (*at & 7u))) | (v & 1u) << (*at & 7u));
        v >>= 1;
        (*at)++;
    }
}

static uint32_t kw_bits_get(uint32_t *at, uint32_t n)
{
    uint32_t v = 0, i;
    for (i = 0; i < n; i++, (*at)++)
        v |= (((kl.src ? kl.src[*at >> 3] : *kw_byte(*at >> 3)) >> (*at & 7u)) & 1u) << i;
    return v;
}

/* WRITE's save IDs for the beats (the friends' are KID_WRITE_ID, gen_kid_art.py SAVE_ID): a beat keeps its number in
 * saved songs if the beats are put in another order. A new beat takes the next unused number (31 at most), and a
 * removed beat's is never used again. They start as SEQ's order was in release 12 (mentoc3000's idea, PR 43) */
static const uint8_t KW_BEAT_ID[KB_COUNT] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21};

static uint32_t kw_beat_of_id(uint32_t id)                       /* a saved beat ID: its KB_ + 1, 0 none */
{
    uint32_t b;
    for (b = 0; id && b < KB_COUNT; b++)
        if (KW_BEAT_ID[b] == id)
            return b + 1u;
    return 0;
}

/* the song into its bytes: a version (4 bits), the band (3 x 7: save IDs, 0 none), the tempo ((BPM - 60) / 5), the beat (its save ID, 0 none; 5 bits),
 * then each column as one number: ((track A * 3 + track B) * 28 + key A) * 28 + key B (keys + 1, 0 empty), 13 bits */
static void kw_pack(void)
{
    uint32_t at = 0, c, i;
    kw_bits_put(&at, 4, 4);                                      /* (version 4: a band friend in 8 bits, packs' 128 ..; 3 and 2 had
                                                                  * 7, 1 had 6; the beat in 5 bits since 3: 2 had 4) */
    for (i = 0; i < 3u; i++)
        kw_bits_put(&at, kw.band[i] == 0xFFu ? 0u : kid_save_id(kw.band[i]), 8);
    kw_bits_put(&at, (uint32_t)clamp((kw.bpm - 60) / 5, 0, 24), 5);
    kw_bits_put(&at, kw.beat ? KW_BEAT_ID[kw.beat - 1u] : 0u, 5);
    for (c = 0; c < KW_COLS; c++) {
        uint32_t a = kw.note[c][0], b = kw.note[c][1];
        kw_bits_put(&at, (((a >> 5) % 3u * 3u + (b >> 5) % 3u) * 28u + (a & 31u)) * 28u + (b & 31u), 13);
    }
}

_Static_assert(4 + 3 * 8 + 5 + 5 + KW_COLS * 13 <= 58 * 8, "WRITE's song fits its 58 bytes");
_Static_assert(KB_COUNT == sizeof KW_BEAT_ID, "every beat has a save ID (KW_BEAT_ID)");

static void kw_unpack(void)
{
    uint32_t at = 0, c, i, v, ver;
    for (c = 0; c < KW_COLS; c++)
        kw.note[c][0] = kw.note[c][1] = 0;
    kw.band[0] = kw.band[1] = kw.band[2] = 0xFF;
    kw.beat = 0;
    kw.floor = 0;
    ver = kw_bits_get(&at, 4);
    if (ver < 1u || ver > 4u)                                     /* none yet (or another version): an empty song */
        return;
    for (i = 0; i < 3u; i++) {
        v = kw_bits_get(&at, ver >= 4u ? 8u : ver >= 2u ? 7u : 6u);   /* (a song saved before 63 friends: 6 bits) */
        kw.band[i] = (uint8_t)(v ? kid_of_save_id(v) : 0xFFu);   /* (songs saved before release 12: the same numbers) */
    }
    v = kw_bits_get(&at, 5);
    kw.bpm = (uint8_t)(60u + 5u * (v < 24u ? v : 24u));          /* (a damaged song: no faster than 180) */
    v = kw_bits_get(&at, ver >= 3u ? 5u : 4u);                   /* (a song saved before 16 beats: 4 bits) */
    kw.beat = (uint8_t)kw_beat_of_id(v);
    for (c = 0; c < KW_COLS; c++) {
        uint32_t x = kw_bits_get(&at, 13), kb = x % 28u, ka = x / 28u % 28u, s = x / 784u, sa = s / 3u, sb = s % 3u;
        if (s > 8u || ka > 27u)
            continue;
        kw.note[c][0] = (uint8_t)(ka && kw.band[sa] != 0xFFu ? sa << 5 | ka : 0u);
        kw.note[c][1] = (uint8_t)(kb && kw.band[sb] != 0xFFu ? sb << 5 | kb : 0u);
    }
}

static uint32_t kw_len(void)                                    /* the song's length: to its last note, whole bars */
{
    uint32_t c, last = 0;
    for (c = 0; c < KW_COLS; c++)
        if (kw.note[c][0] | kw.note[c][1])
            last = c + 1u;
    last = (last + 3u) & ~3u;
    last = last < 4u ? 4u : last;
    return last < kw.floor ? kw.floor : last;
}

static int kw_empty(void)
{
    uint32_t c;
    for (c = 0; c < KW_COLS; c++)
        if (kw.note[c][0] | kw.note[c][1])
            return 0;
    return 1;
}

/* the song into the band's tracks: a step a beat (DIV 1/4), its notes as the keys play them (seq.c kb_map: a drum
 * friend's keys are its drums, not their pitches) */
static void kw_commit(void)
{
    uint32_t s, c, j, len = kw_len();
    for (s = 0; s < 3u; s++) {
        track_t *t = &trk[s];
        for (c = 0; c < NSTEP; c++) {
            step_t *st = &t->step[c];
            step_clear(st);
            for (j = 0; c < KW_COLS && j < 2u; j++) {
                uint32_t n = kw.note[c][j], x;
                if (n && (n >> 5) == s && (x = kb_map(t, (n & 31u) - 1u)) != KB_SILENT) {
                    st->note[st->n++] = (uint8_t)x;
                    st->time = ST_NOTE;
                    st->vel = 100;
                }
            }
            if (drum_track(t))
                step_to_grid(st);                                 /* (a drum's own lane: a hit, as the grid has it) */
        }
        t->p[P_SLEN] = (int16_t)len;
        t->p[P_SDIV] = 0;                                        /* 1/4: a column a beat */
        t->p[P_SGATE] = 100;
    }
}

static void kw_mark_dirty(void)
{
    kw.dirty = 1;
    kw.edit_ms = fm1_ms;
}

static void kw_changed(void)
{
    kw_mark_dirty();
    kw_commit();
}

static void kw_save(void)
{
    if (!kw.dirty)
        return;
    kw.dirty = 0;
    kw_pack();
    if (lib.cur) {                                                /* (its book too) */
        uint32_t i;
        for (i = 0; i < KL_SONG; i++)
            lib.book[lib.cur - 1u][i] = kw_empty() ? 0u : *kw_byte(i);
        kl.dirty = 1;
    }
    settings_save();                                             /* (written now, or once the transport stops) */
}

static void kw_track_sound(uint32_t s)                          /* track s gets its friend's sound, for chords */
{
    track_t *t = &trk[s];
    if (kw.band[s] == 0xFFu)
        return;
    kid_sound_to(t, kw.band[s]);
    t->p[P_VOICE] = V_POLY;
    t->p[P_CHRD] = CH_OFF;
    t->p[P_AMODE] = 0;
    t->p[P_MUTE] = 0;
}

/* friend fr is the stamp: its track if it is in the band, else a free track, else the track used least (its notes
 * become fr's) */
static void kw_stamp(uint32_t fr)
{
    uint32_t s, c, j, use[3] = {0, 0, 0}, best = 0;
    for (s = 0; s < 3u; s++)
        if (kw.band[s] == fr) {
            kw.stamp = (uint8_t)s;
            song.sel = s;
            return;
        }
    for (c = 0; c < KW_COLS; c++)
        for (j = 0; j < 2u; j++)
            if (kw.note[c][j])
                use[kw.note[c][j] >> 5]++;
    for (best = 3, s = 0; s < 3u && best == 3u; s++)
        if (kw.band[s] == 0xFFu)
            best = s;
    if (best == 3u)
        for (best = 0, s = 1; s < 3u; s++)
            if (use[s] < use[best])
                best = s;
    kw.band[best] = (uint8_t)fr;
    kw_track_sound(best);
    kw.stamp = (uint8_t)best;
    song.sel = best;
    kw_changed();
}

static void kw_enter(void)
{
    uint32_t s;
    kb_sub_on = 0;                                /* (WRITE: track 3 is a band friend's) */
    kid.sub_ready = 0;
    if (song.playing || chain_busy())
        transport_req = 2;
    if (!kw.loaded) {
        kw.bpm = (uint8_t)song.g[G_BPM];                          /* (a new song: the tempo it had) */
        kw_unpack();
        kw.loaded = 1;
    }
    song.g[G_BPM] = kw.bpm;
    kw.on = 1;
    kb_strum = kb_accord = kb_bud = 0;
    kid.acc_fr = 0xFF;                                            /* (track 3 is the band's now) */
    kw.col = -1;
    kw.sig = 0;
    kid.key = -1;
    kid.st_n = 0;
    song.octave = 0;                                              /* (written as it is heard) */
    for (s = 0; s < 3u; s++)
        kw_track_sound(s);
    if (kw.band[0] != 0xFFu && kw.band[1] != 0xFFu && kw.band[2] != 0xFFu &&   /* a full band without this friend: */
        kid.fr != kw.band[0] && kid.fr != kw.band[1] && kid.fr != kw.band[2])  /* write with one of the band, so no */
        kw_stamp(kw.band[kw.stamp]);                                           /* friend is swapped out (mentoc3000) */
    else
        kw_stamp(kid.fr);
    kw.dirty = 0;
    if (kw.beat)
        kid.beat = (uint8_t)(kw.beat - 1u);
    kid_beat_load();                                              /* (the drums only, muted without a beat) */
    kw_commit();
    kid.full = 1;
}

static void kw_leave(void)
{
    uint32_t s;
    if (song.playing || chain_busy())
        transport_req = 2;
    kw_save();
    kw.on = 0;
    kw.floor = 0;
    kb_strum = kid.mode == KM_STRUM;
    kb_accord = kid.mode == KM_ACCORD;
    for (s = 0; s < 3u; s++) {
        track_defaults_steps(&trk[s]);
        trk[s].p[P_SDIV] = 2;
        trk[s].p[P_SLEN] = 16;
        trk[s].p[P_MUTE] = 0;
    }
    song.sel = 0;
    kid.bass_ready = 0;                                           /* the bass sound back on track 2 */
    kid.beat = kid_snd(kid.fr)->beat;
    kid_beat_load();
    kid_sound();
    kid.full = 1;
}

/* WRITE's keys: a key writes its note into the column (with the stamp friend), the same key again takes it out; the
 * column is left when every key is up */
static void kw_notes(uint32_t notes)
{
    uint32_t k, j, at = kw.cur;
    if (song.playing) {                                           /* playing: a key is written where the beat is (the nearest
                                                                   * column), to be heard the next time round: loop and layer */
        uint32_t len = kw_len(), bm = kid_beat_ms(), ph = (fm1_ms - kw.col_ms) * 256u / (bm ? bm : 500u);
        at = ((uint32_t)kw_at() + (ph >= 128u ? 1u : 0u)) % len;
    }
    for (k = 0; k < 27u; k++) {
        uint8_t *col = kw.note[at], n = (uint8_t)(kw.stamp << 5 | (k + 1u));
        if (!((notes >> k) & 1u))
            continue;
        if (song.playing) {                                       /* (a note is added, never taken out, while it plays) */
            for (j = 0; j < 2u && (col[j] & 31u) != k + 1u; j++)
                ;
            if (j < 2u && (col[j] >> 5) == kw.stamp)
                continue;
            col[col[0] ? 1 : 0] = n;
            kw_changed();
            continue;
        }
        for (j = 0; j < 2u && (col[j] & 31u) != k + 1u; j++)
            ;
        if (j < 2u) {                                             /* there already: out */
            col[j] = 0;
            if (!j) {
                col[0] = col[1];
                col[1] = 0;
            }
            kw.adv = 0;
        } else {
            col[col[0] ? 1 : 0] = n;                              /* (a third replaces the second) */
            kw.adv = 1;
        }
        kw_changed();
    }
}

static void kw_clear(void)
{
    uint32_t c;
    for (c = 0; c < KW_COLS; c++)
        kw.note[c][0] = kw.note[c][1] = 0;
    kw.cur = 0;
    kw.floor = 0;
    kw_changed();
}

/* ---------------------------------------------------------------- THE LIBRARY: the songs, in books */
static int kidlib_load(void *dst, uint32_t n);                    /* (project.c) */
static int kidlib_save(const void *src, uint32_t n);
static void kid_cheer(uint32_t big);
static const uint8_t KL_KEY[KL_N] = {7, 9, 11, 12, 14, 16, 18, 19};   /* a book's key: C4 D4 E4 F4 G4 A4 B4 C5 */

static int kl_full(uint32_t i) { return lib.book[i][0] != 0u; }      /* (the version is in a song's first 4 bits) */

static uint32_t kl_notes_at(uint32_t ver) { return ver >= 4u ? 38u : ver == 3u ? 35u : ver == 2u ? 34u : 31u; }   /* (kw_pack:
                                                                   * past the band, the tempo and the beat) */

static uint32_t kl_fr(uint32_t i)                                /* the friend on a book's cover: its first note's */
{
    uint32_t at, c, v = 0, ver = lib.book[i][0] & 15u, w = ver >= 4u ? 8u : ver >= 2u ? 7u : 6u;
    kl.src = lib.book[i];
    at = kl_notes_at(ver);
    for (c = 0; c < KW_COLS; c++) {
        uint32_t x = kw_bits_get(&at, 13);
        if (x / 28u % 28u) {
            at = 4u + x / 784u / 3u % 3u * w;
            v = kw_bits_get(&at, w);
            break;
        }
    }
    kl.src = 0;
    return v ? kid_of_save_id(v) : 0u;
}

static void kl_boot(void)                                         /* the books from flash; damaged or none: an empty shelf */
{
    uint32_t i;
    if (kidlib_load(&lib, sizeof lib) != (int)sizeof lib || lib.magic != KL_MAGIC)
        memset(&lib, 0, sizeof lib);
    lib.magic = KL_MAGIC;
    if (lib.cur > KL_N)
        lib.cur = 0;
    if (lib.n > KL_TRAIN)
        lib.n = 0;
    for (i = 0; i < lib.n; i++)
        if (lib.train[i] >= KL_N)
            lib.n = 0;
    for (i = 0; i < KL_N; i++)
        if ((lib.book[i][0] & 15u) < 1u || (lib.book[i][0] & 15u) > 4u)
            lib.book[i][0] = 0;
}

static void kl_write(void)                                        /* to flash, never while it plays (as settings_poll) */
{
    if (!kl.dirty || song.playing || chain_busy() || transport_req || (kl.try_ms && fm1_ms - kl.try_ms < 1000u))
        return;
    kl.try_ms = 0;
    if (kidlib_save(&lib, sizeof lib) == 0)
        kl.dirty = 0;
    else
        kl.try_ms = fm1_ms | 1u;                                  /* (again in a second) */
}

static int kl_own(void)                                           /* WRITE's song has notes (as it was last packed) */
{
    uint32_t at = 0, c, ver = kw_bits_get(&at, 4);
    if (ver < 1u || ver > 4u)
        return 0;
    at = kl_notes_at(ver);
    for (c = 0; c < KW_COLS; c++) {
        uint32_t x = kw_bits_get(&at, 13);
        if (x % 28u || x / 28u % 28u)
            return 1;
    }
    return 0;
}

static int kl_keep(uint32_t not)                                  /* WRITE's song into a free book (never `not`): 1 kept */
{
    uint32_t i, k;
    for (i = 0; i < KL_N && (kl_full(i) || i == not); i++)
        ;
    if (i == KL_N)
        return 0;
    for (k = 0; k < KL_SONG; k++)
        lib.book[i][k] = *kw_byte(k);
    lib.cur = (uint8_t)(i + 1u);
    kl.dirty = 1;
    return 1;
}

static void kl_away(void)                                         /* a song with a book is put away: WRITE is a clean page,
                                                                   * so the next song gets a book of its own */
{
    uint32_t i;
    if (!lib.cur)
        return;
    for (i = 0; i < KL_SONG; i++)
        *kw_byte(i) = 0;
    lib.cur = 0;
    kw.cur = 0;
    kw.loaded = 0;
    kl.dirty = 1;
    settings_save();
}

static void kl_enter(void)                                        /* the shelf: WRITE's band and sequencer, its own screen */
{
    uint32_t i;
    kw_enter();
    for (i = 0; i < KW_COLS; i++)
        kw.note[i][0] = kw.note[i][1] = 0;
    kw_commit();
    kw.dirty = 0;
    kw.loaded = 0;                                                /* (WRITE reads its own song again) */
    kl.on = 1;
    kb_mute = 1;                                                  /* (the keys pick books: no notes) */
    kl.load = kl.last = kl.rec = 0;
    kl.pos = 0;
    if (lib.cur)
        kl.sel = (uint8_t)(lib.cur - 1u);                         /* (the book the song just went into) */
    kl_away();
    kl.sig = 0;
    kid.full = 1;
    kid.party_ms = fm1_ms | 1u;
}

static void kl_leave(void)
{
    kl.on = kl.load = kl.full = 0;
    kb_mute = 0;
    kw.dirty = 0;                                                 /* (a book that played is not WRITE's song) */
    kw_leave();
    kw.loaded = 0;
}

static void kl_open(void)                                         /* the chosen book, in WRITE */
{
    uint32_t i, f = kid.fr;
    if (kl_own() && !kl_keep(kl.sel)) {                           /* (the song in WRITE has no book and no room for one) */
        kl.full = 1;
        kl.full_ms = fm1_ms;
        return;
    }
    for (i = 0; i < KL_SONG; i++)
        *kw_byte(i) = lib.book[kl.sel][i];
    lib.cur = (uint8_t)(kl.sel + 1u);
    kw.cur = 0;
    kl.dirty = 1;
    if (kl_full(kl.sel))
        f = kl_fr(kl.sel);
    kl_leave();
    settings_save();                                              /* (WRITE's own copy) */
    if (f != kid.fr)
        kid_friend(f);
    kw_enter();
    kid.party_ms = fm1_ms | 1u;
}

static void kl_hold(void)                                         /* SAVE held: WRITE's song into its book, and the shelf; there, out */
{
    uint32_t h = KH_NONE;
    if (kl.on) {
        kl_leave();
        return;
    }
    if (kw.on) {
        if (!kw_empty()) {
            kw.dirty = 1;
            h = KH_KEPT;
        }
        kw_leave();                                               /* (kw_save: its bytes, and its book if it has one) */
        if (h == KH_KEPT && !lib.cur && !kl_keep(KL_N))
            h = KH_FULL;
    }
    kl_enter();
    if (h == KH_FULL) {                                           /* (the band says so until a book is emptied: kl_erase) */
        kl.full = 1;
        kl.full_ms = fm1_ms;
    } else if (h == KH_KEPT) {
        kid_hint(h);
        kid_cheer(0);
    }
}

static void kl_go(uint32_t pos)                                   /* the train from wagon pos */
{
    if (!lib.n)
        return;
    kl.pos = (uint8_t)(pos % lib.n);
    kl.load = 1;
    kl.last = 0;
    if (song.playing)
        transport_req = 2;
}

static void kl_stop(void)
{
    kl.load = 0;
    if (song.playing || transport_req)
        transport_req = 2;
}

static void kl_uncouple(void)                                     /* the last wagon off */
{
    if (!lib.n)
        return;
    lib.n--;
    kl.dirty = 1;
    if (!lib.n)
        kl_stop();
    else if (kl.pos >= lib.n && (song.playing || kl.load))
        kl_go(0);
    else if (kl.pos >= lib.n)
        kl.pos = 0;
}

static void kl_erase(uint32_t b)                                  /* a book emptied, and its wagons off the train */
{
    uint32_t i, n = 0;
    kl_stop();
    for (i = 0; i < KL_SONG; i++)
        lib.book[b][i] = 0;
    for (i = 0; i < lib.n; i++)
        if (lib.train[i] != b)
            lib.train[n++] = lib.train[i];
    lib.n = (uint8_t)n;
    kl.pos = 0;
    kl.dirty = 1;
    if (kl.full && kl_own() && kl_keep(KL_N)) {                   /* (the song that waited takes the place) */
        kl.full = 0;
        kl.sel = (uint8_t)(lib.cur - 1u);
        kl_away();
        kid_hint(KH_KEPT);
        kid_cheer(0);
        return;
    }
    kid_hint(KH_ERASED);
}

static uint32_t kl_lit(uint32_t now)                              /* the keys: a full book's is lit, the one playing blinks */
{
    uint32_t i, m = 0;
    for (i = 0; i < KL_N; i++)
        if (kl_full(i) && !(song.playing && lib.n && lib.train[kl.pos] == i && (now / 200u) & 1u))
            m |= 1u << KL_KEY[i];
    return m;
}

static int kl_button(uint32_t b)                                  /* the shelf's buttons: 1 if it took it */
{
    switch (b) {
    case B_PLAY:                                                  /* the train, from its first wagon; again, stop */
        if (song.playing || kl.load)
            kl_stop();
        else if (lib.n)
            kl_go(0);
        else
            kid_hint(KH_EMPTY);
        return 1;
    case B_OCTDN:
    case B_OCTUP:                                                 /* another book, with no wagon for it */
        if (kid.vol_open)
            return 0;
        kl.sel = (uint8_t)((kl.sel + (b == B_OCTUP ? 1u : KL_N - 1u)) % KL_N);
        return 1;
    case B_REC:                                                   /* held 2 s: the chosen book emptied */
        kl.rec = 1;
        kl.rec_ms = fm1_ms;
        return 1;
    case B_SEQ:
    case B_ARP:
        return 1;
    default:
        return 0;
    }
}

static void kl_poll(uint32_t held, uint32_t home, uint32_t notes)
{
    uint32_t i, sv = (held >> panel.btn[B_SAVE]) & 1u;
    if (kl.sv && (held & home)) {                                 /* (HOME + SAVE: the way out, not this) */
        kl.sv = 0;
    } else if (kl.sv && sv && fm1_ms - kl.sv_ms >= KL_HOLD_MS) {
        kl.sv = 0;
        kl_hold();
    } else if (kl.sv && !sv) {                                    /* a tap (let go while it counts down: nothing) */
        kl.sv = 0;
        if (fm1_ms - kl.sv_ms >= KL_TAP_MS)
            kid.full = 1;
        else if (kl.on)
            kl_open();
        else if (kw.on)
            kw_leave();
        else {
            kl_away();
            kw_enter();
        }
        kid.party_ms = fm1_ms | 1u;
    }
    kl_write();
    if (!kl.on)
        return;
    if (kl.rec && !((held >> panel.btn[B_REC]) & 1u))
        kl.rec = 0;
    if (kl.rec && fm1_ms - kl.rec_ms > 2000u) {
        kl.rec = 0;
        kl_erase(kl.sel);
    }
    for (i = 0; i < KL_N; i++) {                                  /* a key: its book, and a wagon for it */
        if (!((notes >> KL_KEY[i]) & 1u))
            continue;
        kl.sel = (uint8_t)i;
        if (!kl_full(i)) {
            kid_hint(KH_EMPTY);
        } else if (lib.n == KL_TRAIN) {
            kid_hint(KH_LONG);
        } else {
            lib.train[lib.n++] = (uint8_t)i;
            kl.dirty = 1;
            if (!song.playing && !kl.load)
                kl_go(lib.n - 1u);
        }
    }
    if (kl.load == 1u && !song.playing && !transport_req) {       /* stopped: the wagon's song in, and go */
        uint32_t s;
        kl.src = lib.book[lib.train[kl.pos]];
        kw_unpack();
        kl.src = 0;
        song.g[G_BPM] = kw.bpm;
        for (s = 0; s < 3u; s++)
            kw_track_sound(s);
        if (kw.beat)
            kid.beat = (uint8_t)(kw.beat - 1u);
        kid_beat_load();
        kw_commit();
        kw.dirty = 0;
        kl.load = 2;
        transport_req = 1;
    } else if (kl.load == 2u && song.playing) {
        kl.load = 0;
    } else if (!kl.load && song.playing && !transport_req && lib.n > 1u) {   /* a song's end: the next wagon. Stopped in the
                                                                   * last beat's last moments, so its first note isn't heard again */
        uint32_t len = trk[0].p[P_SLEN] > 0 ? (uint32_t)trk[0].p[P_SLEN] : 1u, idx = trk[0].seq_idx, pos = trk[0].seq_pos;
        uint32_t beat = 44100u * 60u / (uint32_t)(song.g[G_BPM] > 0 ? song.g[G_BPM] : 120);
        if (idx + 1u == len && pos < 0x7FFFFFFFu)
            kl.last = 1;
        if (kl.last && (idx + 1u != len || (pos < 0x7FFFFFFFu && pos + 1800u >= beat)))
            kl_go(kl.pos + 1u);
    }
}

/* ---------------------------------------------------------------- ALGORITHM: how the keys play */
/* a key as a one-byte string (its number + 1, so never the end of a string): songs and lessons are written with
 * these side by side, K_C4 K_E4 K_G4, a byte a note */
#define K_F3 "\x01"
#define K_FS3 "\x02"
#define K_G3 "\x03"
#define K_GS3 "\x04"
#define K_A3 "\x05"
#define K_AS3 "\x06"
#define K_B3 "\x07"
#define K_C4 "\x08"
#define K_CS4 "\x09"
#define K_D4 "\x0a"
#define K_DS4 "\x0b"
#define K_E4 "\x0c"
#define K_F4 "\x0d"
#define K_FS4 "\x0e"
#define K_G4 "\x0f"
#define K_GS4 "\x10"
#define K_A4 "\x11"
#define K_AS4 "\x12"
#define K_B4 "\x13"
#define K_C5 "\x14"
#define K_CS5 "\x15"
#define K_D5 "\x16"
#define K_DS5 "\x17"
#define K_E5 "\x18"
#define K_F5 "\x19"
#define K_FS5 "\x1a"
#define K_G5 "\x1b"
/* FOLLOW's songs (old ones, free to use), a note a key (K_*); each fits the keys at OCT 0 (F3 .. G5) */
typedef struct { const char *name, *notes; uint8_t pic, flag; } kid_song_t;   /* pic: a friend's picture for the song
                                                                     * (KID_PIC_*), so a child who can't read knows it;
                                                                     * flag: where a song from another version is from */
enum { KID_FLAG_NONE, KID_FLAG_US, KID_FLAG_GB, KID_FLAG_FR, KID_FLAG_DE, KID_FLAG_ES, KID_FLAG_MX, KID_FLAG_IT,
       KID_FLAG_BR, KID_FLAG_NL, KID_FLAG_SE, KID_FLAG_NO, KID_FLAG_DK, KID_FLAG_JP, KID_FLAG_RU };
static const kid_song_t KID_SONGS[] = {
    {"TWINKLE", K_C4 K_C4 K_G4 K_G4 K_A4 K_A4 K_G4 K_F4 K_F4 K_E4 K_E4 K_D4 K_D4 K_C4 K_G4 K_G4 K_F4 K_F4 K_E4 K_E4
                K_D4 K_G4 K_G4 K_F4 K_F4 K_E4 K_E4 K_D4 K_C4 K_C4 K_G4 K_G4 K_A4 K_A4 K_G4 K_F4 K_F4 K_E4 K_E4 K_D4
                K_D4 K_C4, KID_PIC_STAR},
    {"MARY", K_E4 K_D4 K_C4 K_D4 K_E4 K_E4 K_E4 K_D4 K_D4 K_D4 K_E4 K_G4 K_G4 K_E4 K_D4 K_C4 K_D4 K_E4 K_E4 K_E4
             K_E4 K_D4 K_D4 K_E4 K_D4 K_C4, KID_PIC_SHEEP},
    {"HOT CROSS BUNS", K_E4 K_D4 K_C4 K_E4 K_D4 K_C4 K_C4 K_C4 K_C4 K_C4 K_D4 K_D4 K_D4 K_D4 K_E4 K_D4 K_C4, KID_PIC_DONUT},
    {"ROW YOUR BOAT", K_C4 K_C4 K_C4 K_D4 K_E4 K_E4 K_D4 K_E4 K_F4 K_G4 K_C5 K_C5 K_C5 K_G4 K_G4 K_G4 K_E4 K_E4
                      K_E4 K_C4 K_C4 K_C4 K_G4 K_F4 K_E4 K_D4 K_C4, KID_PIC_FISH},
    {"OLD MACDONALD", K_G4 K_G4 K_G4 K_D4 K_E4 K_E4 K_D4 K_B4 K_B4 K_A4 K_A4 K_G4 K_D4 K_G4 K_G4 K_G4 K_D4 K_E4
                      K_E4 K_D4 K_B4 K_B4 K_A4 K_A4 K_G4, KID_PIC_PIG},
    {"FRERE JACQUES", K_C4 K_D4 K_E4 K_C4 K_C4 K_D4 K_E4 K_C4 K_E4 K_F4 K_G4 K_E4 K_F4 K_G4 K_G4 K_A4 K_G4 K_F4
                      K_E4 K_C4 K_G4 K_A4 K_G4 K_F4 K_E4 K_C4 K_C4 K_G3 K_C4 K_C4 K_G3 K_C4, KID_PIC_BEAR},
    {"LONDON BRIDGE", K_G4 K_A4 K_G4 K_F4 K_E4 K_F4 K_G4 K_D4 K_E4 K_F4 K_E4 K_F4 K_G4 K_G4 K_A4 K_G4 K_F4 K_E4
                      K_F4 K_G4 K_D4 K_G4 K_E4 K_C4, KID_PIC_TRAIN},
    {"ODE TO JOY", K_E4 K_E4 K_F4 K_G4 K_G4 K_F4 K_E4 K_D4 K_C4 K_C4 K_D4 K_E4 K_E4 K_D4 K_D4 K_E4 K_E4 K_F4 K_G4
                   K_G4 K_F4 K_E4 K_D4 K_C4 K_C4 K_D4 K_E4 K_D4 K_C4 K_C4, KID_PIC_PIANO_PAL},
    {"JINGLE BELLS", K_E4 K_E4 K_E4 K_E4 K_E4 K_E4 K_E4 K_G4 K_C4 K_D4 K_E4 K_F4 K_F4 K_F4 K_F4 K_F4 K_E4 K_E4 K_E4
                     K_E4 K_G4 K_G4 K_F4 K_D4 K_C4, KID_PIC_SNOWMAN},
    {"HAPPY BIRTHDAY", K_G3 K_G3 K_A3 K_G3 K_C4 K_B3 K_G3 K_G3 K_A3 K_G3 K_D4 K_C4 K_G3 K_G3 K_G4 K_E4 K_C4 K_B3
                       K_A3 K_F4 K_F4 K_E4 K_C4 K_D4 K_C4, KID_PIC_CUPCAKE},
    {"ITSY BITSY", K_G3 K_C4 K_C4 K_C4 K_D4 K_E4 K_E4 K_E4 K_D4 K_C4 K_D4 K_E4 K_C4 K_E4 K_E4 K_F4 K_G4 K_G4 K_F4
                   K_E4 K_F4 K_G4 K_E4 K_C4 K_C4 K_D4 K_E4 K_E4 K_D4 K_C4 K_D4 K_E4 K_C4, KID_PIC_SPIDER},
    {"YANKEE DOODLE", K_C4 K_C4 K_D4 K_E4 K_C4 K_E4 K_D4 K_G3 K_C4 K_C4 K_D4 K_E4 K_C4 K_B3 K_G3 K_C4 K_C4 K_D4
                      K_E4 K_F4 K_E4 K_D4 K_C4 K_B3 K_G3 K_A3 K_B3 K_C4 K_C4, KID_PIC_PEACOCK},
    {"OH SUSANNA", K_C4 K_D4 K_E4 K_G4 K_G4 K_A4 K_G4 K_E4 K_C4 K_D4 K_E4 K_E4 K_D4 K_C4 K_D4 K_C4 K_D4 K_E4 K_G4
                   K_G4 K_A4 K_G4 K_E4 K_C4 K_D4 K_E4 K_E4 K_D4 K_D4 K_C4, KID_PIC_RANCHER},
    {"AMAZING GRACE", K_G3 K_C4 K_E4 K_C4 K_E4 K_D4 K_C4 K_A3 K_G3 K_G3 K_C4 K_E4 K_C4 K_E4 K_D4 K_G4, KID_PIC_RAINBOW},
    {"SILENT NIGHT", K_G4 K_A4 K_G4 K_E4 K_G4 K_A4 K_G4 K_E4 K_D5 K_D5 K_B4 K_C5 K_C5 K_G4 K_A4 K_A4 K_C5 K_B4 K_A4
                     K_G4 K_A4 K_G4 K_E4 K_A4 K_A4 K_C5 K_B4 K_A4 K_G4 K_A4 K_G4 K_E4 K_D5 K_D5 K_F5 K_D5 K_B4 K_C5
                     K_E5 K_C5 K_G4 K_E4 K_G4 K_F4 K_D4 K_C4, KID_PIC_NIGHT_LIGHT},
    {"JOY TO WORLD", K_C5 K_B4 K_A4 K_G4 K_F4 K_E4 K_D4 K_C4 K_G4 K_A4 K_A4 K_B4 K_B4 K_C5 K_C5 K_C5 K_B4 K_A4 K_G4
                     K_G4 K_F4 K_E4 K_C5 K_C5 K_B4 K_A4 K_G4 K_G4 K_F4 K_E4 K_E4 K_E4 K_E4 K_E4 K_E4 K_F4 K_G4 K_F4
                     K_E4 K_D4 K_D4 K_D4 K_D4 K_D4 K_E4 K_F4 K_E4 K_D4 K_C4, KID_PIC_ROCKET},
    {"AU CLAIR", K_C4 K_C4 K_C4 K_D4 K_E4 K_D4 K_C4 K_E4 K_D4 K_D4 K_C4 K_C4 K_C4 K_C4 K_D4 K_E4 K_D4 K_C4 K_E4
                 K_D4 K_D4 K_C4, KID_PIC_OWL},
    {"FARMER IN DELL", K_G3 K_C4 K_C4 K_C4 K_C4 K_C4 K_D4 K_E4 K_E4 K_E4 K_E4 K_E4 K_G4 K_G4 K_A4 K_G4 K_E4 K_C4
                       K_D4 K_E4 K_E4 K_D4 K_D4 K_C4, KID_PIC_SUNFLOWER},
    {"THE SAINTS", K_C4 K_E4 K_F4 K_G4 K_C4 K_E4 K_F4 K_G4 K_C4 K_E4 K_F4 K_G4 K_E4 K_C4 K_E4 K_D4 K_E4 K_E4 K_D4
                   K_C4 K_C4 K_E4 K_G4 K_G4 K_G4 K_F4 K_E4 K_F4 K_G4 K_E4 K_C4 K_D4 K_C4, KID_PIC_SAX_CAT},
    {"MICHAEL ROW", K_C4 K_E4 K_G4 K_E4 K_G4 K_A4 K_G4 K_E4 K_G4 K_A4 K_G4 K_E4 K_G4 K_G4 K_E4 K_F4 K_E4 K_D4 K_C4
                    K_D4 K_E4 K_D4 K_C4, KID_PIC_WHALE},
    {"CLEMENTINE", K_C4 K_C4 K_C4 K_G3 K_E4 K_E4 K_E4 K_C4 K_C4 K_E4 K_G4 K_G4 K_F4 K_E4 K_D4 K_D4 K_E4 K_F4 K_F4
                   K_E4 K_D4 K_E4 K_C4 K_C4 K_E4 K_D4 K_G3 K_B3 K_D4 K_C4, KID_PIC_DUCKY},
    {"LIGHTLY ROW", K_G4 K_E4 K_E4 K_F4 K_D4 K_D4 K_C4 K_D4 K_E4 K_F4 K_G4 K_G4 K_G4 K_G4 K_E4 K_E4 K_E4 K_F4 K_D4
                    K_D4 K_D4 K_C4 K_E4 K_G4 K_G4 K_E4 K_E4 K_E4 K_D4 K_D4 K_D4 K_D4 K_D4 K_E4 K_F4 K_E4 K_E4 K_E4
                    K_E4 K_E4 K_F4 K_G4 K_G4 K_E4 K_E4 K_E4 K_F4 K_D4 K_D4 K_D4 K_C4 K_E4 K_G4 K_G4 K_C4, KID_PIC_SEAHORSE},
    {"BRAHMS LULLABY", K_E4 K_E4 K_G4 K_E4 K_E4 K_G4 K_E4 K_G4 K_C5 K_B4 K_A4 K_A4 K_G4 K_D4 K_E4 K_F4 K_D4 K_D4
                       K_E4 K_F4 K_D4 K_F4 K_B4 K_A4 K_G4 K_B4 K_C5 K_C4 K_C4 K_C5 K_A4 K_F4 K_G4 K_E4 K_C4 K_F4
                       K_G4 K_A4 K_G4 K_C4 K_C4 K_C5 K_A4 K_F4 K_G4 K_E4 K_C4 K_F4 K_E4 K_D4 K_C4, KID_PIC_PANDA},
    {"WE WISH YOU", K_G4 K_C5 K_C5 K_D5 K_C5 K_B4 K_A4 K_A4 K_A4 K_D5 K_D5 K_E5 K_D5 K_C5 K_B4 K_G4 K_G4 K_E5 K_E5
                    K_F5 K_E5 K_D5 K_C5 K_A4 K_G4 K_G4 K_A4 K_D5 K_B4 K_C5, KID_PIC_PENGUIN},
    /* ten more (2026-11): each read note for note from the score in its Wikipedia article (tools/wiki_song.py), the
     * melody only, and moved, where it says, to fit the keys with the fewest black keys */
    /* Pop Goes the Weasel (en.wikipedia.org) */
    {"POP WEASEL", K_C4 K_C4 K_D4 K_D4 K_E4 K_G4 K_E4 K_C4 K_C4 K_C4 K_D4 K_D4 K_E4 K_C4 K_C4 K_C4 K_D4 K_D4 K_E4
                   K_G4 K_E4 K_C4 K_A4 K_D4 K_F4 K_E4 K_C4, KID_PIC_MONKEY},
    /* Rock-a-bye Baby (de.wikipedia.org) */
    {"ROCK-A-BYE", K_E4 K_G4 K_E5 K_D5 K_C5 K_E4 K_G4 K_C5 K_B4 K_F4 K_G4 K_F5 K_E5 K_D5 K_D5 K_C5 K_A4 K_G4 K_E4
                   K_G4 K_E5 K_D5 K_C5 K_E4 K_G4 K_C5 K_B4 K_G4 K_C5 K_F5 K_E5 K_C5 K_D5 K_A4 K_B4 K_C5, KID_PIC_BUNNY},
    /* Hickory Dickory Dock (en.wikipedia.org, moved -2) */
    {"HICKORY DOCK", K_E4 K_F4 K_G4 K_G4 K_A4 K_B4 K_C5 K_G4 K_E4 K_F4 K_G4 K_G4 K_A4 K_B4 K_C5 K_G4 K_C5 K_C5 K_B4
                     K_B4 K_A4 K_A4 K_G4 K_G4 K_A4 K_G4 K_F4 K_E4 K_D4 K_C4, KID_PIC_KITTY},
    /* If You're Happy and You Know It (en.wikipedia.org, moved -5) */
    {"IF YOURE HAPPY", K_G3 K_G3 K_C4 K_C4 K_C4 K_C4 K_C4 K_C4 K_B3 K_C4 K_D4 K_F4 K_F4 K_G3 K_G3 K_D4 K_D4 K_D4
                       K_D4 K_D4 K_D4 K_C4 K_D4 K_E4 K_F4 K_F4 K_E4 K_E4 K_F4 K_F4 K_F4 K_F4 K_A3 K_A3 K_F4 K_F4
                       K_E4 K_E4 K_E4 K_D4 K_C4 K_C4 K_E4 K_E4 K_D4 K_D4 K_D4 K_C4 K_B3 K_B3 K_A3 K_B3 K_C4 K_F4
                       K_F4, KID_PIC_FROG},
    /* Humpty Dumpty (en.wikipedia.org, moved +2) */
    {"HUMPTY DUMPTY", K_E4 K_G4 K_F4 K_A4 K_G4 K_A4 K_B4 K_C5 K_E4 K_G4 K_F4 K_A4 K_G4 K_E4 K_C4 K_D4 K_E4 K_E4
                      K_G4 K_F4 K_F4 K_A4 K_G4 K_A4 K_B4 K_C5 K_E5 K_E5 K_C5 K_F5 K_F5 K_E5 K_D5 K_C5 K_B4 K_C5, KID_PIC_KING_AXOLOTL},
    /* Lavender's Blue (en.wikipedia.org) */
    {"LAVENDER BLUE", K_G4 K_D5 K_D5 K_D5 K_C5 K_B4 K_A4 K_G4 K_G4 K_E5 K_E5 K_E5 K_G4 K_D5 K_D5 K_D5 K_C5 K_B4
                      K_A4 K_G4 K_C5 K_B4 K_A4 K_G4, KID_PIC_MORNING_GLORY},
    /* For He's a Jolly Good Fellow (en.wikipedia.org, moved +2) */
    {"JOLLY FELLOW", K_G4 K_B4 K_B4 K_B4 K_A4 K_B4 K_C5 K_B4 K_B4 K_A4 K_A4 K_A4 K_G4 K_A4 K_B4 K_G4 K_G4 K_B4 K_B4
                     K_B4 K_A4 K_B4 K_C5 K_E5 K_E5 K_D5 K_D5 K_C5 K_A4 K_G4, KID_PIC_ICE_CREAM},
    /* Here We Go Round the Mulberry Bush (en.wikipedia.org, moved -2) */
    {"MULBERRY BUSH", K_F4 K_F4 K_F4 K_F4 K_A4 K_C5 K_A4 K_F4 K_F4 K_G4 K_G4 K_G4 K_F4 K_E4 K_D4 K_C4 K_F4 K_F4
                      K_F4 K_F4 K_A4 K_C5 K_A4 K_F4 K_F4 K_G4 K_G4 K_C4 K_C4 K_F4 K_F4, KID_PIC_BUTTERFLY},
    /* Hey Diddle Diddle (en.wikipedia.org, moved -5) */
    {"HEY DIDDLE", K_E4 K_E4 K_E4 K_E4 K_F4 K_G4 K_D4 K_D4 K_D4 K_D4 K_C4 K_D4 K_E4 K_E4 K_E4 K_F4 K_G4 K_D4 K_E4
                   K_F4 K_F4 K_F4 K_F4 K_G4 K_A4 K_G4 K_E4 K_C4 K_D4 K_E4 K_G3 K_G3 K_G3 K_A3 K_B3 K_C4, KID_PIC_COW},
    /* My Bonnie Lies over the Ocean (en.wikipedia.org, moved -2) */
    {"MY BONNIE", K_C4 K_A4 K_G4 K_F4 K_G4 K_F4 K_D4 K_C4 K_A3 K_C4 K_A4 K_G4 K_F4 K_F4 K_E4 K_F4 K_G4 K_C4 K_A4
                  K_G4 K_F4 K_G4 K_F4 K_D4 K_C4 K_A3 K_C4 K_D4 K_G4 K_F4 K_E4 K_D4 K_E4 K_F4 K_C4 K_F4 K_D4 K_G4
                  K_E4 K_E4 K_E4 K_E4 K_D4 K_E4 K_F4 K_G4 K_A4 K_C4 K_F4 K_D4 K_G4 K_E4 K_E4 K_E4 K_E4 K_D4 K_E4
                  K_F4, KID_PIC_OCTOPUS},
    /* then every other version's songs (u/comsK's and u/Competitive_Tank_150's idea), each tune once, with its flag:
     * tools/gen_kid_lang.py world makes them from the languages in tools/lang (a translated build: its own songs, then
     * the rest) */
#include "kid_world.h"
};
#define KID_NSONGS (sizeof KID_SONGS / sizeof KID_SONGS[0])

static uint32_t kid_song_key(uint32_t song_i, uint32_t i)       /* note i of a song as a key (0 .. 26), 99 past its end */
{
    const char *s = KID_SONGS[song_i % KID_NSONGS].notes;
    for (; *s; s++)
        if (!i--)
            return (uint32_t)(uint8_t)*s - 1u;
    return 99u;
}

/* FOLLOW's FAVORITES (u/recore_87's idea): a grown-up holds HOME 1 s, then SEQ goes through every song and REC puts a
 * heart on the one showing, or takes it off. Once any song has a heart, SEQ (without HOME) goes through only those; with
 * none, through all. Up to KID_FAV_N hearts, kept over power-off: each one the song's tune as a 16-bit fingerprint (its
 * notes), so a heart stays on its song when a release adds songs and moves the list, and a song that's gone just drops
 * out. Kept in bytes no engine's favourites reach: 24 .. 31 of engines 2 .. 9 (their presets 192 .. 255; none has
 * near that many) */
#define KID_FAV_N 32u
static uint8_t *kid_fav_at(uint32_t i) { return &favorites.factory[2u + i / 4u][24u + (i % 4u) * 2u]; }
static uint32_t kid_song_id(uint32_t song)                       /* the tune's fingerprint, 1 .. 0xFFFF */
{
    const char *n = KID_SONGS[song % KID_NSONGS].notes;
    uint32_t h = 2166136261u;
    for (; *n; n++)
        h = (h ^ (uint8_t)*n) * 16777619u;
    h = (h ^ (h >> 16)) & 0xFFFFu;
    return h ? h : 1u;
}
static int32_t kid_fav_slot(uint32_t id)                         /* the heart's place, -1 none (id 0: a free place) */
{
    uint32_t i;
    for (i = 0; i < KID_FAV_N; i++) {
        const uint8_t *b = kid_fav_at(i);
        if (((uint32_t)b[0] | (uint32_t)b[1] << 8) == id)
            return (int32_t)i;
    }
    return -1;
}
static int kid_faved(uint32_t song) { return kid_fav_slot(kid_song_id(song)) >= 0; }
static int kid_fav_any(void)                                     /* a heart on any of this build's songs */
{
    uint32_t s;
    for (s = 0; s < KID_NSONGS; s++)
        if (kid_faved(s))
            return 1;
    return 0;
}
static void kid_fav_toggle(uint32_t song)                        /* (all KID_FAV_N in use: no new one) */
{
    int32_t i = kid_fav_slot(kid_song_id(song));
    uint32_t id = 0;
    if (i < 0) {
        i = kid_fav_slot(0);
        id = kid_song_id(song);
    }
    if (i < 0)
        return;
    kid_fav_at((uint32_t)i)[0] = (uint8_t)id;
    kid_fav_at((uint32_t)i)[1] = (uint8_t)(id >> 8);
    settings_save();
}
static uint32_t kid_song_next(uint32_t song, int all)           /* the next song: a hearted one, unless all or none */
{
    uint32_t n;
    if (all || !kid_fav_any())
        return (song + 1u) % KID_NSONGS;
    for (n = 1; n <= KID_NSONGS; n++)
        if (kid_faved((song + n) % KID_NSONGS))
            return (song + n) % KID_NSONGS;
    return song;
}

/* CHORDS (u/Yablan's idea): lessons of four chords, from first chords to lofi. A chord's keys light up and its name and
 * letters show; holding exactly its keys plays it, says YES and lights the next. With PLAY a slow, swung LOFI beat runs,
 * each chord gets a bar (the bass plays its root) and the next one blinks a beat early. Voiced so the hand barely
 * moves from chord to chord. A token: its name (_ a space), =, its keys (K_*); a space between tokens */
typedef struct { const char *name, *chords; } kid_lesson_t;
static const kid_lesson_t KID_LESSONS[] = {
    {"FIRST CHORDS", "C_MAJOR=" K_C4 K_E4 K_G4 " "
        "F_MAJOR=" K_C4 K_F4 K_A4 " "
        "G_MAJOR=" K_B3 K_D4 K_G4 " "
        "C_MAJOR=" K_C4 K_E4 K_G4},
    {"POP FOUR", "C_MAJOR=" K_C4 K_E4 K_G4 " "
        "G_MAJOR=" K_B3 K_D4 K_G4 " "
        "A_MINOR=" K_C4 K_E4 K_A4 " "
        "F_MAJOR=" K_C4 K_F4 K_A4},
    {"SEVENTHS", "C_MAJ7=" K_C4 K_E4 K_G4 K_B4 " "
        "A_MIN7=" K_C4 K_E4 K_G4 K_A4 " "
        "D_MIN7=" K_C4 K_D4 K_F4 K_A4 " "
        "G_SEVEN=" K_B3 K_D4 K_F4 K_G4},
    {"LOFI", "F_MAJ7=" K_F3 K_A3 K_C4 K_E4 " "
        "E_MIN7=" K_G3 K_B3 K_D4 K_E4 " "
        "D_MIN7=" K_F3 K_A3 K_C4 K_D4 " "
        "C_MAJ7=" K_G3 K_B3 K_C4 K_E4},
    {"LOFI JAZZ", "D_MIN9=" K_F3 K_A3 K_C4 K_E4 " "
        "G_13=" K_F3 K_A3 K_B3 K_E4 " "
        "C_MAJ9=" K_G3 K_B3 K_D4 K_E4 " "
        "C_MAJ9=" K_G3 K_B3 K_D4 K_E4},   /* (rootless: the
                                                  * bass plays the root, as lofi keys do) */
};
#define KID_NLESSONS (sizeof KID_LESSONS / sizeof KID_LESSONS[0])

/* chord i of a lesson: its keys (a bit a key), its root's pitch class, its name into name (the band's), 0 none */
static uint32_t kid_lesson_chord(uint32_t lesson, uint32_t i, uint32_t *root, char *name, uint32_t cap)
{
    static const uint8_t PC[7] = {9, 11, 0, 2, 4, 5, 7};          /* A .. G */
    const char *s = KID_LESSONS[lesson % KID_NLESSONS].chords;
    uint32_t keys = 0, j = 0;
    for (; i && *s; s++)                                          /* to token i */
        if (*s == ' ')
            i--;
    if (!*s)
        return 0;
    if (root)
        *root = PC[(*s - 'A') % 7] + (s[1] == '#');
    for (; *s && *s != '='; s++)
        if (name && j + 1u < cap)
            name[j++] = *s == '_' ? ' ' : *s;
    if (name)
        name[j] = 0;
    for (s++; *s && *s != ' '; s++)                              /* (past the =: a byte a key) */
        keys |= 1u << ((uint32_t)(uint8_t)*s - 1u);
    return keys;
}

/* GUESS: the notes it asks, the first two far apart; a level more after three right in a row */
static const uint8_t KID_GUESS_KEY[8] = {7, 14, 11, 9, 16, 12, 18, 19};   /* C4 G4 E4 D4 A4 F4 B4 C5 */
enum { KG_IDLE, KG_SING, KG_WAIT };

static void kid_sing(uint32_t key, int on)                       /* the friend sings (or stops) a note itself */
{
    fm1_irq_off();
    if (on)
        trk_note_on(&trk[0], 53u + key, 100);
    else
        trk_note_off(&trk[0], 53u + key);
    fm1_irq_on();
}

/* the cheer: when a game is won (or a friend or sky arrives), the friend plays a few notes up the C major chord: four for a win
 * of a whole song or lesson, two for the rest. Not the bass, drum and noise friends (their notes are no tune) */
static const uint8_t KID_CHEER_KEY[4] = {19, 23, 26, 31};        /* C5 E5 G5 C6 */
static void kid_cheer_off(void)
{
    if (kid.cheer_on) {
        kid_sing(KID_CHEER_KEY[kid.cheer_i - 1u], 0);
        kid.cheer_on = 0;
    }
}

static void kid_cheer_stop(void)
{
    kid_cheer_off();
    kid.cheer_n = 0;
}

static void kid_cheer(uint32_t big)
{
    if (kw.on || !kid_sub_level(kid.fr))
        return;
    kid_cheer_off();
    kid.cheer_n = (uint8_t)(big ? 4u : 2u);
    kid.cheer_i = (uint8_t)(big ? 0u : 1u);                       /* (the small one: E5 G5) */
    kid.cheer_ms = fm1_ms;
}

static void kid_cheer_tick(uint32_t now)
{
    if (!kid.cheer_n || (int32_t)(now - kid.cheer_ms) < 0)
        return;
    if (kid.cheer_on) {
        kid_cheer_off();
        if (kid.cheer_i >= kid.cheer_n)
            kid.cheer_n = 0;
        else
            kid.cheer_ms = now + 40u;
    } else {
        kid_sing(KID_CHEER_KEY[kid.cheer_i], 1);
        kid.cheer_i++;
        kid.cheer_on = 1;
        kid.cheer_ms = now + (kid.cheer_i >= kid.cheer_n ? 520u : 110u);
    }
}

/* a game won: the cheer, and a star (10 and 50 of them open a secret) */
static void kid_win(uint32_t big)
{
    uint32_t n = kid_stars();
    if (n < KID_STAR_MAX)
        kid_stars_set(++n);
    kid.star_dirty = 1;
    kid.star_ms = fm1_ms | 1u;
    kid.win_ms = fm1_ms | 1u;                                    /* (two big hops and a spin; the star flies home) */
    if (n % 10u == 0u || n == KID_STAR_SKY) {                     /* (kept now) */
        kid.star_dirty = 0;
        settings_save();
    }
    if (n == KID_STAR_HAT) {                                      /* the STAR hat, on at once */
        KID_HAT_BYTE = KID_HAT_N;
        kid.full = 1;
        kid_hint(KH_NEWHAT);
    } else if (n == KID_STAR_SKY) {                               /* the secret sky, on at once */
        kid.scene = KS_AURORA;
        kid.full = 1;
        kid_hint(KH_NEWSKY);
    } else if (n == KID_STAR_FRIEND) {                            /* the secret friend, there at once */
        kid_friend(KID_SECRET_FR);
        kid_hint(KH_NEWFRIEND);
    }
    if (n == KID_STAR_HAT || n == KID_STAR_SKY || n == KID_STAR_FRIEND)
        kid.party_ms = fm1_ms | 1u;
    kid_cheer(big || n == KID_STAR_HAT || n == KID_STAR_SKY || n == KID_STAR_FRIEND);
}

/* COPY ME (Double Rainbow's idea, here first): the friend plays a pattern of notes, lighting each key; the child plays
 * it back. A round won adds a note (2 .. 8: then a party and it starts again); a wrong key and the friend plays it
 * again, and after three wrong in a row the pattern gets a note shorter. PLAY: hear it again. The notes: C D E G A
 * (a pentatonic scale, so any pattern sounds right) */
static const uint8_t KID_COPY_KEY[5] = {7, 9, 11, 14, 16};      /* C4 D4 E4 G4 A4 */
enum { MS_PAUSE, MS_SHOW, MS_WAIT };
#define KID_COPY_MAX 8u

static void kid_copy_extend(void)                                /* one more note, not the one before */
{
    uint32_t t = KID_COPY_KEY[rng() % 5u];
    while (kid.m_len && t == kid.m_seq[kid.m_len - 1u])
        t = KID_COPY_KEY[rng() % 5u];
    kid.m_seq[kid.m_len++] = (uint8_t)t;
}

static void kid_copy_stop(void)
{
    if (kid.m_on) {
        kid_sing(kid.m_seq[kid.m_i % KID_COPY_MAX], 0);
        kid.m_on = 0;
    }
}

static void kid_copy_again(uint32_t now, uint32_t in)           /* the friend plays the pattern, in ms */
{
    kid_copy_stop();
    kid.m_state = MS_PAUSE;
    kid.m_ms = now + in;
    kid.m_i = kid.m_pos = 0;
}

static void kid_copy(int32_t lo, uint32_t now)
{
    if (kid.m_state == MS_PAUSE && (int32_t)(now - kid.m_ms) >= 0) {
        if (!kid.m_len) {                                         /* a new game: two notes */
            kid_copy_extend();
            kid_copy_extend();
        }
        kid.m_state = MS_SHOW;
        kid.m_i = 0;
        kid.m_on = 0;
        kid.m_ms = now;
    } else if (kid.m_state == MS_SHOW) {
        if (!kid.m_on && (int32_t)(now - kid.m_ms) >= 0) {
            if (kid.m_i < kid.m_len) {
                kid_sing(kid.m_seq[kid.m_i], 1);
                kid.m_on = 1;
                kid.hop_ms = now;
                kid.m_ms = now + 420u;
            } else {
                kid.m_state = MS_WAIT;                            /* the child's turn */
                kid.m_pos = 0;
            }
        } else if (kid.m_on && (int32_t)(now - kid.m_ms) >= 0) {
            kid_sing(kid.m_seq[kid.m_i], 0);
            kid.m_on = 0;
            kid.m_i++;
            kid.m_ms = now + 240u;
        }
    } else if (kid.m_state == MS_WAIT && lo >= 0) {
        if ((uint32_t)lo == kid.m_seq[kid.m_pos]) {
            if (++kid.m_pos >= kid.m_len) {                       /* the whole pattern: a party, and a note more */
                kid.m_yes_ms = now | 1u;
                kid.m_try_ms = 0;
                kid.party_ms = now | 1u;
                kid.m_stars++;
                kid.m_wrong = 0;
                kid_win(kid.m_len >= KID_COPY_MAX);
                if (kid.m_len >= KID_COPY_MAX) {                  /* the longest: all the way round, and again from two */
                    kid.m_done_ms = now | 1u;
                    kid.m_len = 0;
                    kid_copy_again(now, 3200u);
                } else {
                    kid_copy_extend();
                    kid_copy_again(now, 1900u);
                }
            }
        } else {                                                  /* not that one: the friend plays it again */
            kid.m_try_ms = now | 1u;
            kid.shake_ms = now | 1u;                     /* (a shake of the head) */
            kid.m_yes_ms = kid.m_done_ms = 0;
            if (++kid.m_wrong >= 3u && kid.m_len > 2u) {
                kid.m_len--;
                kid.m_wrong = 0;
            }
            kid_copy_again(now, 1400u);
        }
    }
}

/* ECHO BEAT and HIGH OR LOW: Rainbow Wave's two games, the same here (felucca-rainbow's sister, rainbow-wave games.c).
 * ECHO BEAT: the friend plays a rhythm on G (its key lit), the child taps it back on any key, at any speed: what counts
 * is the notes' spacing against each other. Two right in a row and harder rhythms join in; three wrong and an easier
 * one. The rhythm is written in the staff's panel as it plays, a note at a time (kid_staff_px), to be read as well as
 * heard. HIGH OR LOW: two notes, OCT+ if the second is higher, OCT- if lower. An octave first, smaller as three in a row
 * come right, down to a half step; two wrong and a step easier, and after a miss the keys light as the notes play
 * (before the first answer, nothing lights: the keys never give it away). PLAY: again, in both */
static const char *const KID_RHYTHM[] = {"22", "222", "211", "112", "121", "2211", "1122", "2112", "312", "1212"};   /* the
                                                                  * gaps between the notes, in eighths, easiest first */
#define KID_NRHYTHMS (sizeof KID_RHYTHM / sizeof KID_RHYTHM[0])
#define KID_ECHO_KEY 14u                                         /* G4 */
#define KID_ECHO_EIGHTH 240u                                     /* ms */
#define KID_ECHO_TAPS 8u
static const uint8_t KID_HILO_STEP[7] = {12, 7, 5, 4, 3, 2, 1};  /* HIGH OR LOW's leaps, a level each */
enum { HS_PAUSE, HS_PLAY, HS_WAIT };

static uint32_t kid_echo_n(void)                                 /* the rhythm's notes (a gap fewer) */
{
    return str_len(KID_RHYTHM[kid.e_rhythm % KID_NRHYTHMS]) + 1u;
}

static void kid_echo_stop(void)
{
    if (kid.e_on) {
        kid_sing(KID_ECHO_KEY, 0);
        kid.e_on = 0;
    }
}

static void kid_echo_again(uint32_t now, uint32_t in)           /* the friend plays the rhythm, in ms */
{
    kid_echo_stop();
    kid.e_state = MS_PAUSE;
    kid.e_ms = now + in;
    kid.e_i = kid.e_taps = 0;
}

/* a tap's gaps against the rhythm's, the child's own speed found from the whole (from about half the friend's speed to
 * twice it), each gap within a third of where it should be (and a little more, for small hands) */
static int kid_echo_match(void)
{
    const char *r = KID_RHYTHM[kid.e_rhythm % KID_NRHYTHMS];
    uint32_t i, n = kid.e_taps - 1u, sum = 0, want = 0, sp;
    for (i = 0; i < n; i++) {
        sum += kid.e_tap[i + 1u] - kid.e_tap[i];
        want += (uint32_t)(r[i] - '0');
    }
    sp = want ? sum / want : 0;                                   /* the child's eighth, ms */
    if (sp < 110u || sp > 520u)
        return 0;
    for (i = 0; i < n; i++) {
        int32_t g = (int32_t)(kid.e_tap[i + 1u] - kid.e_tap[i]), q = (int32_t)(sp * (uint32_t)(r[i] - '0'));
        if ((g > q ? g - q : q - g) > q * 34 / 100 + 50)
            return 0;
    }
    return 1;
}

static void kid_echo_judge(uint32_t now, int ok)
{
    if (ok) {
        uint32_t pool, t;
        kid.e_yes_ms = now | 1u;
        kid.e_try_ms = 0;
        kid.e_wrong = 0;
        kid.party_ms = now | 1u;
        kid_win(0);
        if (++kid.e_streak >= 2u && kid.e_level < KID_NRHYTHMS - 2u) {
            kid.e_level++;
            kid.e_streak = 0;
        }
        pool = 2u + kid.e_level;                                  /* the next rhythm, not this one */
        t = rng() % pool;
        while (t == kid.e_rhythm)
            t = rng() % pool;
        kid.e_rhythm = (uint8_t)t;
        kid_echo_again(now, 1800u);
    } else {
        kid.e_try_ms = now | 1u;
        kid.shake_ms = now | 1u;                     /* (a shake of the head) */
        kid.e_yes_ms = 0;
        kid.e_streak = 0;
        if (++kid.e_wrong >= 3u && kid.e_level > 0u) {           /* three misses: an easier one */
            kid.e_level--;
            kid.e_rhythm = (uint8_t)(rng() % (2u + kid.e_level));
            kid.e_wrong = 0;
        }
        kid_echo_again(now, 1400u);
    }
}

static void kid_echo(int32_t lo, uint32_t now)
{
    const char *r = KID_RHYTHM[kid.e_rhythm % KID_NRHYTHMS];
    uint32_t n = kid_echo_n();
    if (kid.e_state == MS_PAUSE && (int32_t)(now - kid.e_ms) >= 0) {
        if (kid.help_ms && now - kid.help_ms < 3000u)             /* (the card first, a moment: then it goes, so the */
            return;                                               /*  rhythm can be read on the staff it covered) */
        kid.help_ms = 0;
        kid.e_state = MS_SHOW;
        kid.e_i = 0;
        kid.e_on = 0;
        kid.e_ms = now;
    } else if (kid.e_state == MS_SHOW) {
        if (!kid.e_on && (int32_t)(now - kid.e_ms) >= 0) {
            kid_sing(KID_ECHO_KEY, 1);
            kid.e_on = 1;
            kid.hop_ms = now;
            kid.e_ms = now + 130u;
        } else if (kid.e_on && (int32_t)(now - kid.e_ms) >= 0) {
            kid_sing(KID_ECHO_KEY, 0);
            kid.e_on = 0;
            if (kid.e_i + 1u >= n) {
                kid.e_state = MS_WAIT;                            /* the child's turn */
                kid.e_taps = 0;
                kid.e_ms = now;
            } else {
                kid.e_ms += (uint32_t)(r[kid.e_i] - '0') * KID_ECHO_EIGHTH - 130u;
                kid.e_i++;
            }
        }
    } else if (kid.e_state == MS_WAIT) {
        if (lo >= 0 && kid.e_taps < KID_ECHO_TAPS) {
            kid.e_tap[kid.e_taps++] = now;
            kid.e_ms = now;
            if (kid.e_taps >= n)
                kid_echo_judge(now, kid_echo_match());
        } else if (kid.e_taps && now - kid.e_ms > 1600u) {       /* stopped short */
            kid_echo_judge(now, 0);
        } else if (!kid.e_taps && now - kid.e_ms > 6000u) {      /* nothing yet: the rhythm again */
            kid_echo_again(now, 0u);
        }
    }
}

static uint32_t kid_hilo_key(uint32_t i) { return (kid.h_up ? i == 0u : i != 0u) ? kid.h_lo : kid.h_hi; }   /* note i */

static void kid_hilo_stop(void)
{
    if (kid.h_on) {
        kid_sing(kid_hilo_key(kid.h_i), 0);
        kid.h_on = 0;
    }
}

static void kid_hilo_again(uint32_t now, uint32_t in, int fresh)   /* the two notes, in ms; fresh: a new pair */
{
    kid_hilo_stop();
    kid.h_state = HS_PAUSE;
    kid.h_ms = now + in;
    kid.h_i = 0;
    kid.h_new = (uint8_t)(fresh || kid.h_new);
}

static void kid_hilo(uint32_t now)                               /* two notes, 600 ms each, a little apart */
{
    if (kid.h_state == HS_PAUSE && (int32_t)(now - kid.h_ms) >= 0) {
        if (kid.h_new) {                                          /* a new pair: this level's leap, up or down */
            uint32_t step = KID_HILO_STEP[kid.h_level % sizeof KID_HILO_STEP];
            kid.h_lo = (uint8_t)(2u + rng() % (23u - step));
            kid.h_hi = (uint8_t)(kid.h_lo + step);
            kid.h_up = (uint8_t)(rng() & 1u);
            kid.h_new = 0;
            kid.h_wrong = 0;
        }
        kid.h_state = HS_PLAY;
        kid.h_i = 0;
        kid.h_on = 0;
        kid.h_ms = now;
    } else if (kid.h_state == HS_PLAY) {
        if (!kid.h_on && (int32_t)(now - kid.h_ms) >= 0) {
            kid_sing(kid_hilo_key(kid.h_i), 1);
            kid.h_on = 1;
            kid.hop_ms = now;
            kid.h_ms = now + 600u;
        } else if (kid.h_on && (int32_t)(now - kid.h_ms) >= 0) {
            kid_sing(kid_hilo_key(kid.h_i), 0);
            kid.h_on = 0;
            if (++kid.h_i >= 2u)
                kid.h_state = HS_WAIT;
            else
                kid.h_ms = now + 250u;
        }
    }
}

static int kid_hilo_answer(int up, uint32_t now)                 /* OCT+ or OCT-: 0 when it is not an answer yet */
{
    if (kid.h_state == HS_PAUSE || (kid.h_state == HS_PLAY && kid.h_i == 0u))
        return 0;                                                 /* (once the second note has begun) */
    kid_hilo_stop();
    if (!up == !kid.h_up) {                                       /* right */
        kid.h_yes_ms = now | 1u;
        kid.h_try_ms = 0;
        kid.h_wrong = 0;
        kid.party_ms = now | 1u;
        kid_win(0);
        if (++kid.h_streak >= 3u && kid.h_level < sizeof KID_HILO_STEP - 1u) {
            kid.h_level++;
            kid.h_streak = 0;
        }
        kid_hilo_again(now, 1600u, 1);
    } else {                                                      /* not that way: the same two again */
        kid.h_try_ms = now | 1u;
        kid.shake_ms = now | 1u;                     /* (a shake of the head) */
        kid.h_yes_ms = 0;
        kid.h_streak = 0;
        if (++kid.h_wrong >= 2u && kid.h_level > 0u) {
            kid.h_level--;
            kid.h_wrong = 1;                                      /* (still a miss: the keys light) */
        }
        kid_hilo_again(now, 1300u, 0);
    }
    return 1;
}

static void kid_mode_set(uint32_t m)
{
    uint32_t was = kid.mode;
    if (kid.mode == KM_GUESS && kid.g_state == KG_SING)
        kid_sing(kid.g_note, 0);
    if (kid.mode == KM_COPY)
        kid_copy_stop();
    kid_echo_stop();
    kid_hilo_stop();
    kid_cheer_stop();
    kid.mode = (uint8_t)(m % KM_COUNT);
    if (kid.mode == KM_FOLLOW && kid_fav_any() && !kid_faved(kid.f_song)) {   /* (FOLLOW: on a hearted song) */
        kid.f_song = (uint8_t)kid_song_next(kid.f_song, 0);
        kid.f_pos = 0;
        kid.f_done_ms = 0;
    }
    kid.c_pos = kid.c_ok = 0;
    kid.c_held = fm1_in.notes;
    kid.c_yes_ms = 0;
    if ((was == KM_CHORDS && kid.c_beat) || (kid.mode == KM_CHORDS && kid.beat == KB_LOFI && !kw.on))
        kid_beat_load();                                          /* (CHORDS' bass: the lesson's roots, or back) */
    if (kid.mode != KM_ACCORD && kid.arp > 1u)                    /* (SPARKLE ALL is ACCORDION's: elsewhere SPARKLE) */
        kid.arp = 1;
    kid.chord = kid.mode == KM_CHOIR;
    kb_strum = kid.mode == KM_STRUM && !kw.on;
    kb_accord = kid.mode == KM_ACCORD && !kw.on;
    kid.g_state = KG_IDLE;
    kid.g_ms = fm1_ms + 900u;                                     /* (GUESS: the first note in a moment) */
    kid.g_level = kid.g_streak = kid.g_wrong = kid.g_again = 0;
    kid.f_pos = 0;
    kid.f_done_ms = 0;
    kid.m_len = kid.m_stars = kid.m_wrong = 0;                    /* (COPY ME: a new game, the first pattern in a moment) */
    kid.m_yes_ms = kid.m_try_ms = kid.m_done_ms = 0;
    kid_copy_again(fm1_ms, 900u);
    kid.e_level = kid.e_streak = kid.e_wrong = kid.e_rhythm = 0;   /* (ECHO BEAT, HIGH OR LOW: from the start) */
    kid.e_yes_ms = kid.e_try_ms = 0;
    kid_echo_again(fm1_ms, 900u);
    kid.h_level = kid.h_streak = kid.h_wrong = 0;
    kid.h_yes_ms = kid.h_try_ms = 0;
    kid_hilo_again(fm1_ms, 900u, 1);
    kid_knobs();
}

/* every frame: GUESS asks, listens and answers; FOLLOW moves on. lo: the lowest key pressed just now, -1 none */
static void kid_game(int32_t lo)
{
    uint32_t now = fm1_ms;
    kid_cheer_tick(now);
    if (kid.mode == KM_GUESS) {
        uint32_t pool = 2u + kid.g_level;
        if (kid.g_state == KG_IDLE && (int32_t)(now - kid.g_ms) >= 0) {
            if (!kid.g_again) {                                   /* a new note, not the one before */
                uint32_t t = KID_GUESS_KEY[rng() % pool];
                while (t == kid.g_target && pool > 1u)
                    t = KID_GUESS_KEY[rng() % pool];
                kid.g_target = (uint8_t)t;
                kid.g_wrong = 0;
            }
            kid.g_again = 0;
            kid.g_note = kid.g_target;
            kid_sing(kid.g_note, 1);
            kid.hop_ms = now;
            kid.g_state = KG_SING;
            kid.g_ms = now;
        } else if (kid.g_state == KG_SING && now - kid.g_ms > 700u) {
            kid_sing(kid.g_note, 0);
            kid.g_state = KG_WAIT;
        }
        if (lo >= 0 && kid.g_state != KG_IDLE) {
            if (kid.g_state == KG_SING)
                kid_sing(kid.g_note, 0);
            if ((uint32_t)lo == kid.g_target) {                   /* right: confetti, and the next one */
                kid.g_yes_ms = now | 1u;
                kid.g_try_ms = 0;
                kid.party_ms = now | 1u;
                kid_win(0);
                if (++kid.g_streak >= 3u && kid.g_level < 6u) {
                    kid.g_level++;
                    kid.g_streak = 0;
                }
                kid.g_ms = now + 1700u;
            } else {                                              /* not yet: no sound of its own, the note again */
                kid.g_try_ms = now | 1u;
                kid.shake_ms = now | 1u;                     /* (a shake of the head) */
                kid.g_yes_ms = 0;
                kid.g_streak = 0;
                kid.g_wrong++;
                kid.g_again = 1;
                kid.g_ms = now + 1100u;
            }
            kid.g_state = KG_IDLE;
        }
    } else if (kid.mode == KM_COPY) {
        kid_copy(lo, now);
    } else if (kid.mode == KM_ECHO) {
        kid_echo(lo, now);
    } else if (kid.mode == KM_HILO) {
        kid_hilo(now);
    } else if (kid.mode == KM_FOLLOW) {
        if (kid.f_done_ms && now - kid.f_done_ms > 3000u) {      /* the song again from the start */
            kid.f_done_ms = 0;
            kid.f_pos = 0;
            kid.st_n = 0;
        }
        if (lo >= 0 && !kid.f_done_ms && (uint32_t)lo == kid_song_key(kid.f_song, kid.f_pos)) {
            kid.f_pos++;
            if (kid_song_key(kid.f_song, kid.f_pos) == 99u) {     /* the whole song: a party */
                kid.f_done_ms = now | 1u;
                kid.party_ms = now | 1u;
                kid_win(1);
            }
        }
    } else if (kid.mode == KM_CHORDS) {
        uint32_t held = fm1_in.notes & 0x7FFFFFFu, want, beat = kid.c_beat && song.playing;
        if (beat && (trk[1].seq_idx / 16u) % KID_LESSON_LEN != kid.c_pos) {   /* with the beat: a bar a chord */
            kid.c_pos = (uint8_t)((trk[1].seq_idx / 16u) % KID_LESSON_LEN);
            kid.c_ok = 0;
        }
        want = kid_lesson_chord(kid.c_lesson, kid.c_pos, 0, 0, 0);
        if (held != kid.c_held) {                                 /* (a change of keys: the same chord twice needs a
                                                                   * new press) */
            kid.c_held = held;
            if (held == want && !kid.c_ok) {                      /* exactly its keys: YES */
                kid.c_yes_ms = now | 1u;
                kid.hop_ms = now;
                if (beat) {
                    kid.c_ok = 1;
                } else {                                          /* at the child's own pace: the next, a party at the end */
                    kid.c_pos = (uint8_t)((kid.c_pos + 1u) % KID_LESSON_LEN);
                    if (!kid.c_pos) {
                        kid.party_ms = now | 1u;
                        kid_win(1);
                    }
                }
            }
        }
    }
}

static uint32_t kid_lit_mask(uint32_t now);

static int32_t kid_lit_key(uint32_t now)                         /* the key to light (GUESS's hint, FOLLOW's next), -1 */
{
    if (kid.mode == KM_FOLLOW && !kid.f_done_ms)
        return (int32_t)kid_song_key(kid.f_song, kid.f_pos);
    if (kid.mode == KM_GUESS && kid.g_wrong >= 2u && (now / 250u) & 1u)
        return kid.g_target;
    if (kid.mode == KM_COPY && kid.m_state == MS_SHOW && kid.m_on)   /* COPY ME: the key the friend is playing */
        return kid.m_seq[kid.m_i];
    if (kid.mode == KM_ECHO && kid.e_state == MS_SHOW && kid.e_on)   /* ECHO BEAT: the friend's drum */
        return KID_ECHO_KEY;
    if (kid.mode == KM_HILO && kid.h_on && kid.h_wrong)          /* HIGH OR LOW: after a miss, where the notes are */
        return (int32_t)kid_hilo_key(kid.h_i);
    return -1;
}

static uint32_t kid_lit_mask(uint32_t now)
{
    int32_t k;
    if (kl.on)                                                    /* the library: the full books' keys */
        return kl_lit(now);
    if (kw.on) {
        uint32_t mask = 0, j, column = (uint32_t)kw_at();
        for (j = 0; j < 2u; j++) {
            uint32_t key = kw.note[column][j] & 31u;   /* zero is empty, otherwise the key index plus one */
            if (key)
                mask |= 1u << (key - 1u);
        }
        return mask;
    }
    if (kid.mode == KM_CHORDS) {
        if (kid.c_beat && song.playing && trk[1].seq_idx % 16u >= 12u)   /* the bar's last beat: the next chord, blinking */
            return (now / 150u) & 1u ? kid_lesson_chord(kid.c_lesson, (kid.c_pos + 1u) % KID_LESSON_LEN, 0, 0, 0) : 0u;
        return kid.c_ok ? 0u : kid_lesson_chord(kid.c_lesson, kid.c_pos, 0, 0, 0);
    }
    k = kid_lit_key(now);
    return k >= 0 ? 1u << k : 0u;
}

static void kid_input(void)
{
    uint32_t pressed = fm1_input_edges(0), notes = fm1_input_note_edges(), held = fm1_in.buttons, id, k;
    uint32_t home = 1u << panel.btn[B_HOME], both = home | (1u << panel.btn[B_SAVE]);
    int32_t s;
    uint32_t any = pressed | notes;
    fm6_poll();
    if (kid.name_on) {                            /* the grown-ups' NAME: its own controls */
        kid_name_input(pressed);
        return;
    }
#if BOARD_SMK37
    any |= (uint32_t)kid_smk_input(pressed);
#endif
    song.grid = 0;
    perf_kill = 0;
    perf_latch_on = 0;                            /* (held, not latched) */
    if (kid.rearm) {                              /* the looping effects, let go for the last note: on again */
        uint32_t m = kid.rearm & kid.fx;
        kid.rearm = 0;
        for (k = 0; k < KX_COUNT; k++)
            if ((m >> k) & 1u) {
                fm1_irq_off();
                perf_press(KID_FX_PF[k], 1);
                fm1_irq_on();
            }
    }
    for (id = 0; id < FM1_NBTN; id++) {
        uint32_t b;
        if (!((pressed >> id) & 1u))
            continue;
        b = panel_btn_of(id);
        if (kl.on && kl_button(b))
            continue;
        for (k = 0; k < KX_BTNS; k++)             /* the top row: a tap, the button's first effect (another's off); */
            if (b == KID_FX_BTN[k]) {             /* the next tap, its second; the next, off: little hands need not hold */
                uint32_t e = (kid.fx >> k) & 1u ? k + KX_BTNS : (kid.fx >> (k + KX_BTNS)) & 1u ? KX_COUNT : k;
                if (e < KX_COUNT)
                    kid.fxk = (uint8_t)e;
                kid_fx_set(e < KX_COUNT ? 1u << e : 0u);
            }
        switch (b) {
        case B_PLAY:
            if (kid.mode == KM_COPY && !kw.on) {  /* COPY ME: the pattern again */
                kid_copy_again(fm1_ms, 100u);
                break;
            }
            if (kid.mode == KM_ECHO && !kw.on) {  /* ECHO BEAT: the rhythm again */
                kid_echo_again(fm1_ms, 100u);
                break;
            }
            if (kid.mode == KM_HILO && !kw.on) {  /* HIGH OR LOW: the two notes again */
                kid_hilo_again(fm1_ms, 100u, 0);
                break;
            }
            if (kid.mode == KM_GUESS && !kw.on) { /* GUESS: the note again */
                if (kid.g_state == KG_SING)
                    kid_sing(kid.g_note, 0);
                kid.g_again = kid.g_state != KG_IDLE || kid.g_again;
                kid.g_state = KG_IDLE;
                kid.g_ms = fm1_ms;
                break;
            }
            if (song.playing || chain_busy()) {
                transport_req = 2;
            } else {
                if (kid.mode == KM_CHORDS && !kw.on && kid.beat != KB_LOFI) {   /* CHORDS: practice over the LOFI beat */
                    kid.beat = KB_LOFI;
                    kid_beat_load();
                }
                if (kw.on && kw_empty()) {            /* WRITE, nothing written yet: a loop of two bars to play into */
                    kw.floor = 8;
                    kw_commit();
                }
                transport_req = 1;
                kid.play_ms = fm1_ms;
                kid.c_pos = kid.c_ok = 0;
            }
            break;
        case B_ARP:
            if (kw.on)
                break;
            kid.arp = (uint8_t)(kid.mode == KM_ACCORD && !drum_track(&trk[0]) ? (kid.arp + 1u) % 3u : !kid.arp);   /* (ACCORDION:
                                                  * SPARKLE TUNE, SPARKLE ALL, off) */
            kid_knobs();
            kid_hint(KH_SPARKLE);
            break;
        case B_SEQ:
            if (kid.mode == KM_CHORDS && !kw.on) {   /* CHORDS: the next lesson */
                kid.c_lesson = (uint8_t)((kid.c_lesson + 1u) % KID_NLESSONS);
                kid.c_pos = kid.c_ok = 0;
                kid.c_held = fm1_in.notes;
                if (kid.c_beat)
                    kid_beat_load();
                kid_hint(KH_SONG);
                break;
            }
            if (kid.mode == KM_FOLLOW && !kw.on) {   /* FOLLOW: the next song (a hearted one; HOME held 1 s: any) */
                kid.f_song = (uint8_t)kid_song_next(kid.f_song, kid.vol_open);
                kid.f_pos = 0;
                kid.f_done_ms = 0;
                kid.st_n = 0;
                kid_hint(KH_SONG);
                break;
            }
            if (kw.on) {                          /* WRITE: no beat, then each of them */
                kw.beat = (uint8_t)((kw.beat + 1u) % (KB_COUNT + 1u));
                if (kw.beat)
                    kid.beat = (uint8_t)(kw.beat - 1u);
                kid_beat_load();
                kw_changed();
            } else {
                kid.beat = (uint8_t)((kid.beat + 1u) % KB_COUNT);
                kid_beat_load();
            }
            kid_hint(KH_BEAT);
            break;
        case B_REC:                               /* the next sky, with a party; WRITE: held 2 s, a new song */
            if (kid.vol_open && kid.mode == KM_FOLLOW && !kw.on) {   /* HOME held 1 s, FOLLOW: the song's heart */
                kid_fav_toggle(kid.f_song);
                kid_hint(KH_SONG);
                break;
            }
            if (kw.on) {
                kw.clear_on = 1;
                kw.clear_ms = fm1_ms | 1u;
                break;
            }
            do
                kid.scene = (uint8_t)((kid.scene + 1u) % KS_COUNT);
            while (KID_SCENE_LOCKED(kid.scene));
            kid.full = 1;
            kid.party_ms = fm1_ms | 1u;
            kid.hop_ms = fm1_ms;
            kid_cheer(0);
            break;
        case B_SAVE:                              /* WRITE and back, as it is let go; held: the library (kl_poll; not with HOME: that leaves) */
            if (held & home)
                break;
            kl.sv = 1;
            kl.sv_ms = fm1_ms;
            break;
        case B_HOME:
            kid.home_down = 1;
            kid.vol_hold = 1;
            kid.vol_ms = fm1_ms | 1u;
            break;
        case B_OCTDN:
        case B_OCTUP:
            if (kid.vol_open)
                kid_vol_step(b == B_OCTUP ? 1 : -1);
            else if (kid.mode == KM_HILO && !kw.on)   /* HIGH OR LOW: the answer (not the friend's size) */
                kid_hilo_answer(b == B_OCTUP, fm1_ms);
            else if (kw.on) {                     /* WRITE: the column back / on */
                kw.cur = (uint8_t)((kw.cur + (b == B_OCTUP ? 1u : KW_COLS - 1u)) % KW_COLS);
                kw.adv = 0;
            } else {                              /* an octave down / up */
                kid.oct0 = kid.oct;
                kid.oct_held = 1;
                kid_oct_set(kid.oct + (b == B_OCTUP ? 1 : -1));
            }
            break;
        default:
            break;
        }
    }
    kl_poll(held, home, notes);
    if (!(held & (1u << panel.btn[B_OCTDN] | 1u << panel.btn[B_OCTUP])))
        kid.oct_held = 0;
    if (kid.star_dirty && (fm1_ms | 1u) - kid.star_ms > 30000u) {           /* the stars, kept after a quiet half minute */
        kid.star_dirty = 0;
        settings_save();
    }
    kid_fx_poll(fm1_ms);
    fx_fr = (uint8_t)(kw.on ? 7u : 5u);           /* the friend's tracks (fx.c): 1, and 3 (its sub octave, ACCORDION's
                                                   * chords); WRITE: all three of the band's friends. Never the drums */
    if ((held & both) == both) {                  /* HOME + SAVE held 3 s: the full Felucca */
        kid.home_down = 0;
        if (!kid.exit_ms)
            kid.exit_ms = fm1_ms | 1u;
        else if ((fm1_ms | 1u) - kid.exit_ms > KID_EXIT_MS) {
            kid_leave();
            return;
        }
    } else {
        kid.exit_ms = 0;
    }
    if (kid.vol_hold && (held & home) && !(held & both & ~home) && !kid.vol_open &&
        (fm1_ms | 1u) - kid.vol_ms >= KID_VOL_HOLD_MS) {   /* HOME held 1 s: the grown-ups' VOLUME opens */
        kid.vol_open = 1;
        kid.home_down = 0;                        /* (no surprise friend when it is let go) */
        kid_hint(kw.on ? KH_VOLUME : KH_ABOUT);   /* (first which release this is: RELEASES.md) */
    }
    if (kid.vol_open && (held & home)) {
        if (kid.hint == KH_ABOUT && (fm1_ms | 1u) - kid.vol_ms >= KID_VOL_HOLD_MS + KID_ABOUT_MS)
            kid_hint(KH_VOLUME);
        kid.hint_ms = fm1_ms;                     /* (stays up while HOME is held) */
    }
    if (!(held & home)) {
        if (kid.vol_open)
            kid.hint_ms = fm1_ms - 800u;          /* (a moment more, then the name again) */
        kid.vol_open = kid.vol_hold = 0;
    }
    if (kid.home_down && !(held & home)) {        /* HOME let go: a surprise friend (WRITE: the column wiped) */
        kid.home_down = 0;
        if (kl.on) {                              /* (the library: the last wagon off) */
            kl_uncouple();
        } else if (kw.on) {                              /* (playing: the column being played) */
            uint32_t c = song.playing ? (uint32_t)kw_at() % KW_COLS : kw.cur;
            kw.note[c][0] = kw.note[c][1] = 0;
            kw_changed();
        } else {
            kid_friend(kid.fr + 1u + rng() % (kid_nf() - 1u));
            kid.party_ms = fm1_ms | 1u;
            kid_cheer(0);
        }
    }
    if (kw.on && !kl.on) {
        if (kw.clear_on && !((held >> panel.btn[B_REC]) & 1u))
            kw.clear_on = 0;
        if (kw.clear_on && (fm1_ms | 1u) - kw.clear_ms > 2000u) {  /* REC held 2 s: a new song */
            kw.clear_on = 0;
            if (lib.cur) {                        /* (the old one stays in its book) */
                lib.cur = 0;
                kl.dirty = 1;
            }
            kw_clear();
            kid_hint(KH_NEWSONG);
            kid.party_ms = fm1_ms | 1u;
        }
        if (kw.dirty && !song.playing && fm1_ms - kw.edit_ms > KW_SAVE_MS)
            kw_save();
    }
    if (kw.on && !kl.on) {                        /* WRITE: a key writes (kw_notes), the column is left when all are up */
        if (notes)
            kw_notes(notes);
        if (kw.adv && !fm1_in.notes) {
            kw.adv = 0;
            kw.cur = (uint8_t)((kw.cur + 1u) % KW_COLS);
        }
    }
    if (notes) {                                  /* a key: its letter, and a hop (the effects: kid_fx_poll) */
        if (!kw.on) {                             /* (WRITE: the big staff is the child's already) */
            for (k = 26u; notes >> k == 0u; k--)
                ;
            kid.key = (int8_t)k;
            kid.key_ms = fm1_ms;
            kid.hop_ms = fm1_ms;
#if BOARD_SMK37
            kid_outer = -1;
#endif
            if (kid.mode != KM_STRUM && !drum_track(&trk[0]))   /* (STRUM, a drum friend: the keys are not notes) */
                kid_staff_add(notes, fm1_ms);
        }
    } else if (!kw.on && kid.key >= 0 && ((fm1_in.notes >> kid.key) & 1u)) {
        kid.key_ms = fm1_ms;                      /* (held: it stays) */
    } else if (!kw.on && kid.key >= 0 && fm1_in.notes) {   /* let go with others held: the highest of them */
        for (k = 26u; fm1_in.notes >> k == 0u; k--)
            ;
        kid.key = (int8_t)k;
        kid.key_ms = fm1_ms;
    }
    if (!kw.on) {
        uint32_t c = fm1_in.notes, nk = 0;
        int32_t lo = -1;
        for (k = 0; k < 27u; k++) {
            nk += (c >> k) & 1u;
            if (lo < 0 && ((notes >> k) & 1u))
                lo = (int32_t)k;
        }
        if (nk >= 2u) {                           /* keys held together: their chord's letters and name */
            kid.chord_keys = c;
            kid.chord_ms = fm1_ms;
        } else if (notes) {
            kid.chord_ms = 0;
        }
        kid_game(lo);
    }
    if ((s = KID_PRESET_TURN()) != 0 && kid.vol_open) {   /* HOME held 1 s: the grown-ups' LOOK-ALIKES */
        any = 1u;
        kid_look_set(s < 0);
    } else if (s != 0) {
        any = 1u;
        if (kl.on) {                              /* the library: on to another friend */
            kl_leave();
            kid_arrive(kid_next_friend(s), s);
        } else if (kw.on) {                       /* WRITE: the friend to write with */
            kid.fr = (uint8_t)kid_next_friend(s);
            kw_stamp(kid.fr);
        } else if (kid.oct_held) {                /* OCT- or OCT+ held: the family before / after, the octave as it was */
            if (kid.oct_held == 1u)
                kid_oct_set(kid.oct0);
            kid.oct_held = 2;
            kid_arrive(kid_next_family(s), s);
            kid_hint(KH_FAMILY);
        } else {
            kid_arrive(kid_next_friend(s), s);    /* (from the side PRESETS turned toward) */
        }
    }
    if ((s = panel_enc(EN_ALGO)) != 0 && kid.vol_open && !kw.on) {   /* HOME held 1 s: the grown-ups' NAME */
        kid_name_open();
        return;
    } else if (s != 0 && !kw.on) {                /* how the keys play: a step a turn */
        any = 1u;
        kid_mode_set((uint32_t)clamp((int32_t)kid.mode + (s > 0 ? 1 : -1), 0, KM_COUNT - 1));
        kid_hint(KH_CHORD);
        kid.help_ms = fm1_ms | 1u;                /* .. and how it plays, on a card */
    }
    s = panel_enc(EN_SELECT);                                     /* (read once: a read takes the turn) */
#if !BOARD_SMK37
    if (s != 0 && kid.vol_open) {                                 /* HOME held 1 s: the KEY, a step a detent */
        any = 1u;
        KID_KEY_BYTE = (uint8_t)(((int32_t)KID_KEY + s % 12 + 12) % 12);
        settings_save();
        kid_key_apply();
        kid_hint(KH_KEY);
    } else
#endif
    if (s != 0 && !kl.on) {                       /* (a book keeps its own tempo) */
        any = 1u;
        song.g[G_BPM] = (int16_t)clamp(song.g[G_BPM] + s * 5, 60, 180);
        if (kw.on && kw.bpm != song.g[G_BPM]) {
            kw.bpm = (uint8_t)song.g[G_BPM];
            kw_mark_dirty();
        }
        kid_hint(KH_SPEED);
    }
    s = panel_enc(EN_K1);                                         /* (read once: a read takes the turn) */
#if !BOARD_SMK37
    if (s != 0 && kid.vol_open) {                                 /* HOME held 1 s: the STAFF, on or off */
        any = 1u;
        KID_STAFF_BYTE = s > 0 ? 0u : 1u;                         /* (right: on, left: off) */
        settings_save();
        kid.full = 1;
        kid_hint(KH_STAFF);
    } else
#endif
    if (s != 0 && !kw.on) {                      /* BUDDY: two detents a step: a small hand turns a lot */
        any = 1u;
        kid.acc = (int8_t)clamp(kid.acc + s, -2, 2);
        s = kid.acc / 2;
        if (s)
            kid.acc = 0;
        kid_bud_set(kid.bud + s);
    }
    s = panel_enc(EN_K2);                                         /* (read once: a read takes the turn) */
#if !BOARD_SMK37
    if (s != 0 && kid.vol_open) {                                 /* HOME held 1 s: NOTE NAMES, C D E or DO RE MI */
        any = 1u;
        KID_DOREMI_BYTE = KID_DOREMI ? 2u : 1u;
        settings_save();
        kid.full = 1;
        kid_hint(KH_NOTES);
    } else
#endif
    if (s != 0) {
        any = 1u;
        uint32_t n = (uint32_t)clamp(kid.night + s, 0, 8);
        if (n != kid.night) {
            kid.night = (uint8_t)n;
            kid.full = 1;
        }
        kid_knobs();
        kid_hint(KH_NIGHT);
    }
    s = panel_enc(EN_K3);                                         /* (read once: a read takes the turn) */
#if !BOARD_SMK37
    if (s != 0 && kid.vol_open) {                                 /* HOME held 1 s: the STARS */
        any = 1u;
        kid_hint(KH_STARS);
    } else
#endif
    if (s != 0 && !kw.on) {
        any = 1u;
        kid.echo = (uint8_t)clamp(kid.echo + s, 0, 8);
        kid_knobs();
        kid_hint(KH_ECHO);
    }
    s = panel_enc(EN_K4);                                         /* (read once: a read takes the turn) */
#if !BOARD_SMK37
    if (s != 0 && kid.vol_open) {                                 /* HOME held 1 s: the HAT */
        any = 1u;
        kid_hat_step(s);
    } else
#endif
    if (s != 0 && !kw.on) {
        any = 1u;
        kid.wiggle = (uint8_t)clamp(kid.wiggle + s, 0, 8);
        kid_knobs();
        kid_hint(KH_WIGGLE);
    }
    if (any || fm1_in.notes)                       /* (DOZING: a minute after the last of these) */
        kid.act_ms = fm1_ms;
    if (any && kid.hello_ms) {                    /* the child is playing: the hello makes way */
        kid.hello_ms = 0;
        kid.full = 1;
    }
}

#if BOARD_SMK37
static void kid_leds(void) { kid_smk_leds(); }
#else
static void kid_leds(void)
{
    uint8_t nl[FM1_NCOL] = {0}, nd[FM1_NCOL] = {0};
    uint32_t k, c, lit;
    for (k = 0; k < KX_BTNS; k++)
        led_put(nl, panel.btn[KID_FX_BTN[k]], kid_fx_led(k));
    led_put(nl, panel.btn[B_ARP], kid.arp && !kw.on);
    led_put(nl, panel.btn[B_SEQ], (kid.mode == KM_FOLLOW || kid.mode == KM_CHORDS) && !kw.on);   /* (SEQ picks the song or
                                                  * the lesson there: lit, so it is easy to find; u/jrej) */
    led_put(nl, panel.btn[B_SAVE], kw.on);        /* (WRITE: SAVE lit) */
    if (kid.mode == KM_HILO && !kw.on && kid.h_state == HS_WAIT && (fm1_ms / 300u) & 1u) {   /* HIGH OR LOW: the */
        led_put(nl, panel.btn[B_OCTDN], 1);                                                 /* answers, blinking */
        led_put(nl, panel.btn[B_OCTUP], 1);
    }
    lit = kid_lit_mask(fm1_ms);
    for (k = 0; k < 27u; k++) {
        led_put(nl, 14u + k, (int)((fm1_in.notes >> k) & 1u) || (int)((lit >> k) & 1u));
        led_put(nd, 14u + k, 1);
    }
    for (k = 0; k < NB; k++)
        led_put(nd, panel.btn[k], 1);
    if (song.playing) {
        led_clear(nd, panel.btn[B_PLAY]);
        nl[LED_PLAY_GREEN >> 3] |= (uint8_t)(1u << (LED_PLAY_GREEN & 7u));
    }
    fm1_led_dim_level(0);
    for (c = 0; c < FM1_NCOL; c++) {
        fm1_led_dim[c] = nd[c];
        fm1_led_breath[c] = 0;
        fm1_led[c] = nl[c];
    }
}
#endif

/* -------------------------------------------------------------- drawing */
static inline uint16_t kid_mix(uint32_t a, uint32_t b, uint32_t t)     /* a .. b, t 0 .. 256 */
{
    uint32_t r = ((a >> 11) * (256u - t) + (b >> 11) * t) >> 8;
    uint32_t g = (((a >> 5) & 63u) * (256u - t) + ((b >> 5) & 63u) * t) >> 8;
    uint32_t bl = ((a & 31u) * (256u - t) + (b & 31u) * t) >> 8;
    return (uint16_t)(r << 11 | g << 5 | bl);
}

static inline uint32_t kid_hash(uint32_t a, uint32_t b)
{
    uint32_t h = a * 374761393u + b * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

typedef struct {
    const char *s;
    int16_t x, y, sc;                   /* top left, scale (a font pixel is sc x sc) */
} kid_txt_t;

typedef struct {
    int16_t x, y, w, h, wig;            /* top left, size (px), wobble (px) */
    uint16_t invx, invy;                /* KID_PW * 256 / w, / h */
    uint8_t flip;                       /* mirrored (BACKWARDS) */
    uint8_t art;                        /* the picture (kid_art) */
    const uint16_t *pal;
} kid_inst_t;

/* one frame's picture: computed by kid_frame_setup, read by kid_px */
static struct {
    uint32_t t, ph;                     /* ms; the wobble's phase */
    uint16_t sky[KID_BAND_Y];
    uint16_t sky_mid;
    kid_inst_t in[6];                   /* front first */
    uint8_t hat;                        /* the hat worn (KID_HAT), 0 none */
    uint32_t n;
    uint16_t pal[4][16];                /* the echoes' faded palettes */
    uint16_t ice[16];                   /* FREEZE: the friend's palette, icy */
    kid_txt_t zz;                       /* SLEEPY: a Z floating up */
    int8_t zz_on;
    uint8_t party;
    int8_t xwig;                        /* the dance squad (kid_moves): a jiggle on top of WIGGLE's (Wobble) */
    int8_t xhop;                        /* .. a higher hop, in % more (Pom-Pom) */
    int8_t xlift;                       /* .. hovering, px up (the Ghost, the Bee, the Firefly) */
    uint8_t blink;                      /* everyone's eyes are closed this moment (KID_EYES) */
    uint8_t mouth;                      /* .. the mouth is open this far, the friend singing (KID_MOUTH), 0 shut */
    uint8_t wag;                        /* .. MANGO's tail: 0 up, at rest; 1 and 2 the two sides of a wag */
    uint8_t nt_n;                       /* .. or music notes rising from a friend with no mouth (kid_notes_px), and the
                                         * star flying home (the same list, kid_frame_setup) */
    int16_t nt_x[8], nt_y[8];
    uint16_t nt_c[8];                   /* .. each one's colour */
    uint8_t nt_k[8];                    /* .. and shape: KN_NOTE, KN_STAR */
    int8_t look;                        /* the eyes glance toward the key: -1 left (a low key), 1 right (a high one), 0 ahead */
    int8_t hat_lag;                     /* the hat a moment behind the hop (px: + lower, - floating up) */
    uint8_t doze;                       /* nobody has played for a minute: eyes shut, Zs floating up */
    uint8_t glow;                       /* .. KID_GLOW's colours this much brighter (the Firefly, the Night Light) */
    /* the band */
    uint8_t band;
    const char *txt;
    kid_txt_t bt;                       /* the band's text */
    kid_txt_t bt2;                      /* .. its second line (a long name: two lines), sc 0 = none */
    char l1[24], l2[24];
    char cname[12];                     /* CHORDS: the chord's name */
    uint16_t ccol[24];                  /* KB_CHORD: the colour of each of l1's letters */
    int8_t icon;                        /* ALGORITHM's mode as a picture at the band's left (KID_ICON_*), -1 none */
    int16_t pic;                        /* .. or, in FOLLOW, the song's friend picture (an art index), -1 none */
    uint8_t flag;                       /* .. and the flag of a song from another version (KID_FLAG_*), 0 none */
    uint8_t heart;                      /* .. and its heart, while a grown-up holds HOME (FAVORITES) */
    int16_t ol;                         /* its outline (px) */
    uint16_t ink, bg, bg2;
    int8_t meter;                       /* dots lit (HINT), -1 none */
    int8_t batt;                        /* LOW BATTERY at the band's top right (kid_batt_setup): 0 or 1 bar, -1 none */
    uint8_t batt_blink;                 /* .. empty, and its blink is on */
    uint8_t staff;                      /* the staff shows */
    uint8_t card, card_n;               /* .. as ALGORITHM's card instead (KID_HELP): it shows, its lines */
    int16_t card_y;                     /* .. its first line's top */
    const char *card_s[3];              /* .. each line's start */
    uint8_t rhythm, rh_n;               /* .. or ECHO BEAT's rhythm (kid_rhythm_px): its notes */
    uint8_t rh_dur[8], rh_col[8];       /* .. each one's length in eighths, and colour (0 ink, 1 sounding, 2 tapped) */
    uint8_t rh_beam[8];                 /* .. 1: the first of two eighths beamed, 2: the second, 0 neither */
    int16_t rh_x[8];                    /* .. and its head's middle */
    uint8_t card_len[3];                /* .. and length */
    uint8_t st_ty[KID_ST_N];            /* .. each entry's note value (KT_*) */
    uint8_t st_bar[KID_ST_N];           /* .. a barline after it (its note ends a 4/4 measure, or crosses into the next) */
    int8_t st_lo[KID_ST_N], st_hi[KID_ST_N];   /* .. its lowest and highest head (steps) */
    kid_txt_t stl;                      /* .. its octave mark (8VA ..), sc 0 = none */
} kf;

static uint32_t kid_beat_ms(void) { return 60000u / (uint32_t)clamp(song.g[G_BPM], 40, 240); }

enum { KN_NOTE, KN_STAR };

static int32_t kid_hop(uint32_t t)      /* how high the friend is at ms t */
{
    int32_t h = 0;
    uint32_t d = t - kid.hop_ms, dance = KID_BEATS[kid.beat % KB_COUNT].dance, w = t - kid.win_ms;
    if (d < 320u)
        h = (int32_t)(18u * 4u * d * (320u - d) / (320u * 320u)) * (100 + kf.xhop) / 100;
    if (kid.win_ms && w < 760u) {                                 /* a game won: two big hops (the second smaller) */
        uint32_t q = w % 380u;
        int32_t v = (int32_t)((w < 380u ? 30u : 20u) * 4u * q * (380u - q) / (380u * 380u));
        h = v > h ? v : h;
    }
    h += kf.xlift;
    if (song.playing && (dance == KD_HOP || dance == KD_BOTH)) {   /* a hop on every beat */
        uint32_t bm = kid_beat_ms(), half = bm / 2u, p = (t - kid.play_ms) % bm;
        if (p < half && (int32_t)(10u * 4u * p * (half - p) / (half * half)) > h)
            h = (int32_t)(10u * 4u * p * (half - p) / (half * half));
    }
    return h;
}

static int32_t kid_sway(uint32_t t)     /* side to side, px (the swaying dances) */
{
    uint32_t dance = KID_BEATS[kid.beat % KB_COUNT].dance, bm;
    if (!song.playing || dance == KD_HOP)
        return 0;
    bm = kid_beat_ms() * (dance == KD_SLOW ? 4u : 2u);           /* one sway over two beats (four, slow) */
    return KID_SIN[(((t - kid.play_ms) % bm) * 32u / bm) & 31u] * (dance == KD_SLOW ? 6 : 10) / 127;
}

/* the friend's size by octave (-2 .. 2): 3x, 2.5x, 2x, 1.5x and 1x the 48 px picture (kid_inst keeps every friend on
 * the screen) */
static const uint8_t KID_SIZES[5] = {144, 120, 96, 72, 48};
#define KID_MAXS 168                    /* GIANT: at most this */

static void kid_inst(kid_inst_t *in, int32_t cx, int32_t w, int32_t h, int32_t hop, const uint16_t *pal)
{
    in->w = (int16_t)w;
    in->h = (int16_t)h;
    in->invx = (uint16_t)(KID_PW * 256u / (uint32_t)w);
    in->invy = (uint16_t)(KID_PW * 256u / (uint32_t)h);
    in->wig = (int16_t)((KID_WIG + kf.xwig) * w / 96);
    in->x = (int16_t)clamp(cx - w / 2, in->wig, 240 - w - in->wig);           /* never off the screen's sides */
    in->y = (int16_t)clamp(KID_GROUND - h - hop, 0, KID_GROUND - h);         /* .. nor its top */
    in->flip = (kid.fx >> KX_BACK) & 1u;
    in->art = (uint8_t)kid_art(kid.fr);
    in->pal = pal;
}

/* the friends' little moves, a few lines each and no pictures of their own (asked for at home):
 *   everyone   blinks every few seconds (now and then twice), where its eyes are (KID_EYES), and opens its smile to sing
 *              while its sound plays (KID_MOUTH; not a drum friend: its keys are drums). The look-alikes keep their faces
 *   the dance squad   WOBBLE jiggles after each note, POM-POM bounces much higher, BOOMBOX thumps (wider, shorter) on
 *              each note and beat, STRETCH springs up for a high key and squashes into its box for a low one; the
 *              QUEEN BUTTERFLY's sparkles, crown and wand glint (KID_SHIMMER)
 *   the BUTTERFLY, the QUEEN BUTTERFLY and the BAT flap their wings; the BEE, the FIREFLY and the GHOST hover; the JELLYFISH
 *              pulses; the SNAIL inches along; the FIREFLY's light and the NIGHT LIGHT's egg glow brighter and back */
static void kid_moves(uint32_t now, int32_t *s, int32_t *h)
{
    uint32_t art = kid_art(kid.fr), d = now - kid.key_ms, per = 3100u + art * 389u % 1900u, ph = (now + art * 977u) % per, i;
    int32_t want = 0, sn = KID_SIN[(now / 18u) & 31u];
    kf.xwig = 0;
    kf.xhop = 0;
    kf.xlift = 0;
    kf.blink = (uint8_t)(ph < 130u || (art % 3u == 0u && ph - 260u < 110u));
    kf.mouth = 0;
    {
        int drum = drum_track(&trk[0]), singing = 0, notes = !kid_mouth(art) || drum;   /* (a drum friend's keys are
                                                                  * drums: notes, as each one is struck) */
        for (i = 0; i < NVOICE; i++)
            singing |= trk[0].v[i].gate != 0;
        if (drum)                                                 /* (a drum's gate is gone at once: its hit) */
            singing = now - kid.hop_ms < 200u;
        if (singing && !notes)
            kf.mouth = (uint8_t)(now - kid.hop_ms < 140u ? 4 : 3);   /* (wider as each note starts) */
        if (singing && notes && (!kid.sang || now - kid.nt_ms >= 420u)) {   /* the NOTES: one up as a note starts, */
            uint32_t k = kid.nt_i++ % 4u;                                   /* another each 0.4 s while it holds */
            kid.nt_t[k] = now ? now : 1u;                      /* (0: none) */
            kid.nt_side[k] = (int8_t)(kid.nt_i & 1u ? 1 : -1);
            kid.nt_ms = now;
        }
        kid.sang = (uint8_t)singing;
        kf.wag = (uint8_t)(art == KID_PIC_MANGO && singing ? 1u + ((now / 90u) & 1u) : 0u);   /* (a happy wag) */
        /* DOZING: a minute with no key, button or knob and nothing playing: the eyes shut and Zs float up; a key wakes it */
        kf.doze = (uint8_t)(!singing && !song.playing && !kid.hello_ms && now - kid.act_ms > 60000u);
        if (kf.doze)
            kf.blink = 1;
    }
    kf.look = 0;                                                  /* the eyes glance toward the key, for a moment */
    if (kid.key >= 0 && d < 1500u && kid.key != 13)
        kf.look = (int8_t)(kid.key < 13 ? -1 : 1);
    if (art != KID_PIC_STRETCH) {                                 /* a low key makes a big friend, a high one a small */
        int32_t b = kid.key >= 0 && d < 900u ? (13 - kid.key) * 16 / 13 : 0;
        kid.big = (int8_t)(b - kid.big > -3 && b - kid.big < 3 ? b : kid.big + (b - kid.big) / 3);
        *h = *h * (100 + kid.big) / 100;
        *s = *s * (100 + kid.big) / 100;
    }
    if (art != KID_PIC_STRETCH && art != KID_PIC_BOOMBOX && kid.key >= 0 && d < 250u) {   /* everyone: squished a */
        int32_t q = (kid.key - 13) * 8 * (int32_t)(250u - d) / (13 * 250);                /* little on a low key, a */
        *h = *h * (100 + q) / 100;                                                        /* little taller on a high */
        *s = *s * (100 - q / 3) / 100;                                                    /* one (Stretch: its own) */
    }
    if (kf.doze)                                                  /* (asleep: slow breaths) */
        *h = *h * (1000 + 20 * KID_SIN[(now / 90u) & 31u] / 127) / 1000;
    kf.glow = kid_glow(art) ? (uint8_t)((KID_SIN[(now / 50u) & 31u] + 127) * 150 / 254) : 0u;
    if (art == KID_PIC_WOBBLE && kid.key >= 0 && d < 900u)
        kf.xwig = (int8_t)(8u * (900u - d) / 900u);
    if (art == KID_PIC_POM_POM)
        kf.xhop = 80;
    if (art == KID_PIC_BOOMBOX) {
        uint32_t p = kid.key >= 0 && d < 160u ? 160u - d : 0u;
        if (song.playing) {
            uint32_t q = (now - kid.play_ms) % kid_beat_ms();
            if (q < 160u && 160u - q > p)
                p = 160u - q;
        }
        *s = *s * (int32_t)(1000u + p * 140u / 160u) / 1000;
        *h = *h * (int32_t)(1000u - p * 140u / 160u) / 1000;
    }
    if (art == KID_PIC_STRETCH && kid.key >= 0 && d < 250u)
        want = (kid.key - 13) * 36 / 13;                          /* (-36 .. +36 %: the key's height) */
    kid.stretch = (int8_t)(want - kid.stretch > -3 && want - kid.stretch < 3 ? want : kid.stretch + (want - kid.stretch) / 3);
                                                  /* (a third of the way a frame, the last few at once: no stopping short) */
    if (art == KID_PIC_STRETCH) {
        *h = *h * (100 + kid.stretch) / 100;
        *s = *s * (100 - kid.stretch / 3) / 100;
    }
    if (art == KID_PIC_BUTTERFLY || art == KID_PIC_QUEEN_BUTTERFLY || art == KID_PIC_BAT)   /* wings: narrower and back */
        *s = *s * (1000 - 110 * (sn < 0 ? -sn : sn) / 127) / 1000;
    if (art == KID_PIC_BEE || art == KID_PIC_FIREFLY || art == KID_PIC_GHOST)          /* hovering, gently */
        kf.xlift = (int8_t)(5 + KID_SIN[(now / (art == KID_PIC_GHOST ? 60u : 30u)) & 31u] * 4 / 127);
    if (art == KID_PIC_JELLYFISH) {                                                     /* a slow pulse */
        int32_t j = KID_SIN[(now / 40u) & 31u];
        *h = *h * (1000 + 60 * j / 127) / 1000;
        *s = *s * (1000 - 30 * j / 127) / 1000;
    }
    if (art == KID_PIC_SNAIL)                                                           /* inching along */
        *s = *s * (1000 + 50 * KID_SIN[(now / 45u) & 31u] / 127) / 1000;
    if (*h > (int32_t)KID_GROUND - 4)
        *h = (int32_t)KID_GROUND - 4;
}

static void kid_frame_setup(uint32_t now)
{
    static const uint16_t DAY_T = RGB(110, 196, 255), DAY_B = RGB(206, 238, 255);
    static const uint16_t NIGHT_T = RGB(18, 22, 70), NIGHT_B = RGB(96, 60, 150);
    uint32_t y, k, ne = kid.echo ? 1u + (kid.echo - 1u) / 3u : 0u, n = 0, fx = kid.fx;
    int32_t s = KID_SIZES[clamp(kid.oct + 2, 0, 4)], h, bx = 0, jx = 0, sway = kid_sway(now);
    static const uint16_t SKY_T[4] = {RGB(70, 190, 220), RGB(120, 132, 156), RGB(14, 12, 54), RGB(4, 8, 36)};
    static const uint16_t SKY_B[4] = {RGB(18, 86, 170), RGB(188, 198, 214), RGB(86, 44, 112), RGB(22, 56, 78)};
    uint32_t ns = kid.scene >= KS_SEA ? kid.scene - KS_SEA : 0u;          /* (the sea, the rain, fireworks, the aurora: their own sky) */
    uint16_t dt = kid.scene >= KS_SEA ? SKY_T[ns] : kid.scene == KS_DESERT ? RGB(255, 156, 110) : kid.scene == KS_SNOW ? RGB(168, 204, 240) : DAY_T;
    uint16_t db = kid.scene >= KS_SEA ? SKY_B[ns] : kid.scene == KS_DESERT ? RGB(255, 222, 150) : kid.scene == KS_SNOW ? RGB(236, 242, 252) : DAY_B;
    uint16_t top = kid_mix(dt, NIGHT_T, kid.night * 32u), bot = kid_mix(db, NIGHT_B, kid.night * 32u);   /* (the desert:
                                                  * a sunset sky; snow: a pale one) */
    const uint16_t *pal = kid_pal(kid_art(kid.fr));
    kid_inst_t tmp[6];
    kf.t = now;
    kf.ph = now / 45u;
    kf.hat = (uint8_t)KID_HAT;
    if ((fx >> KX_CAVE) & 1u) {                                   /* CAVE: dark all round, and echoes of the friend */
        top = kid_mix(top, RGB(28, 20, 40), 190u);
        bot = kid_mix(bot, RGB(64, 48, 72), 190u);
        if (ne < 2u)
            ne = 2u;
    }
    if ((fx >> KX_WATER) & 1u) {                                  /* UNDERWATER: the sea's blues */
        top = kid_mix(top, RGB(30, 140, 200), 150u);
        bot = kid_mix(bot, RGB(10, 60, 130), 150u);
    }
    for (y = 0; y < KID_BAND_Y; y++)
        kf.sky[y] = kid_mix(top, bot, y * 256u / KID_BAND_Y);
    kf.sky_mid = kf.sky[KID_BAND_Y / 2u];
    kf.party = kid.party_ms && (now | 1u) - kid.party_ms < 1600u;
    /* the top row's pictures: SQUEAKY smaller, GIANT bigger, SLEEPY squashed (and a Z), FREEZE icy, HICCUP shaking,
     * BACKWARDS mirrored (kid_inst); BUZZ a fast small shake, ROBOT steel grey in stiff steps, UNDERWATER swaying,
     * RADIO in old photo browns, MAGIC in rainbow colours that move */
    if ((fx >> KX_SQUEAKY) & 1u)
        s = s * 2 / 3;
    if ((fx >> KX_GIANT) & 1u)
        s = s * 4 / 3 > KID_MAXS ? KID_MAXS : s * 4 / 3;
    h = (fx >> KX_SLEEPY) & 1u ? s * 3 / 4 : s;
    kid_moves(now, &s, &h);
    if ((fx >> KX_HICCUP) & 1u)
        jx = (now / 45u) & 1u ? 3 : -3;
    if ((fx >> KX_BUZZ) & 1u)
        jx = (now / 20u) & 1u ? 2 : -2;
    if ((fx >> KX_ROBOT) & 1u)
        jx = (now / 250u) & 1u ? 3 : -3;
    if ((fx >> KX_WATER) & 1u)
        jx = KID_SIN[(now / 60u) & 31u] * 5 / 127;
    if (kid.shake_ms && now - kid.shake_ms < 450u)                /* a wrong answer: a quick shake of the head, fading */
        jx += KID_SIN[((now - kid.shake_ms) / 10u) & 31u] * 6 * (int32_t)(450u - (now - kid.shake_ms)) / (127 * 450);
    if (kid.arr_ms && now - kid.arr_ms < 300u) {                  /* a new friend slides in from the side it came from */
        int32_t r = (int32_t)(300u - (now - kid.arr_ms));
        jx += kid.arr_dir * r * r * 150 / (300 * 300);
    }
    if (fx & (1u << KX_FREEZE | 1u << KX_ROBOT | 1u << KX_RADIO | 1u << KX_MAGIC)) {
        for (k = 0; k < 16u; k++) {                               /* each colour's brightness, in another light */
            uint32_t c = pal[k], l = (((c >> 11) << 3) * 77u + (((c >> 5) & 63u) << 2) * 150u + ((c & 31u) << 3) * 29u) >> 8;
            if ((fx >> KX_FREEZE) & 1u)                           /* FREEZE: ice blues */
                kf.ice[k] = RGB(l * 3u / 4u + 20u, l * 7u / 8u + 24u, l / 3u + 170u > 255u ? 255u : l / 3u + 170u);
            else if ((fx >> KX_ROBOT) & 1u)                       /* ROBOT: steel */
                kf.ice[k] = RGB(l * 3u / 4u + 30u, l * 3u / 4u + 40u, l * 3u / 4u + 56u);
            else if ((fx >> KX_RADIO) & 1u)                       /* RADIO: an old photo's browns */
                kf.ice[k] = RGB(l * 7u / 8u + 32u, l * 3u / 4u + 24u, l / 2u + 14u);
            else                                                  /* MAGIC: rainbow colours that move (dark ones stay) */
                kf.ice[k] = l < 70u ? (uint16_t)c : kid_mix((uint16_t)c, KID_RAINBOW[(k + now / 120u) % 7u], 150u);
        }
        pal = kf.ice;
    }
    /* back to front into tmp: the echoes (farthest first), the chord's two friends, the friend */
    for (k = ne; k >= 1u; k--) {
        uint32_t i;
        for (i = 0; i < 16u; i++)
            kf.pal[k - 1u][i] = kid_mix(pal[i], kf.sky_mid, 70u + 50u * k);
        kid_inst(&tmp[n++], 120 + sway + jx - (int32_t)k * (6 + kid.echo * 3), s, h, kid_hop(now - 110u * k),
                 kf.pal[k - 1u]);
    }
    if (kid.chord) {                                              /* (half size: whole pixels at 2x and 3x) */
        int32_t lean = kid.sang ? 10 : 0;                         /* (3 FRIENDS singing: the two lean in, hopping in turn) */
        kid_inst(&tmp[n++], 120 - 80 + lean + sway, s / 2, h / 2, kid_hop(now - 70u), pal);
        kid_inst(&tmp[n++], 120 + 80 - lean + sway, s / 2, h / 2, kid_hop(now - 140u), pal);
    }
    if (kid_buddy()) {                                            /* BUDDY: beside the friend, smaller the higher it */
        static const uint8_t BUD[4] = {0, 6, 5, 4};               /* sings (3/4, 5/8, 1/2), hopping a moment later */
        int32_t w = s * BUD[kid.bud & 3u] / 8, in = 0;
        if (kid.bud_ms) {
            int32_t r = 300 - (int32_t)(now - kid.bud_ms);        /* (signed: now can be the ms before) */
            if (r > 0)
                in = r * r * 110 / (300 * 300);
            else
                kid.bud_ms = 0;
        }
        bx = -w / 2 + in * w / 220;
        kid_inst(&tmp[n++], 120 + sway + jx + s / 2 + in, w, h * BUD[kid.bud & 3u] / 8, kid_hop(now - 80u), pal);
    }
    kid_inst(&tmp[n++], 120 + sway + jx + bx, s, h, kid_hop(now), pal);
    if (kid.win_ms && now - kid.win_ms - 190u < 190u)             /* (a game won: a spin at the top of the first hop) */
        tmp[n - 1u].flip ^= 1u;
    for (k = 0; k < n; k++)
        kf.in[k] = tmp[n - 1u - k];
    kf.n = n;
    {
        int32_t lag = kid_hop(now) - kid_hop(now - 90u);          /* the hat lands a moment after the friend */
        kf.hat_lag = (int8_t)clamp(lag, -6, 6);
    }
    kf.zz_on = ((fx >> KX_SLEEPY) & 1u) || kf.doze;
    if (kf.zz_on) {                                               /* a Z rising by the friend's head, again and again */
        kf.zz.s = "Z";
        kf.zz.sc = 4;
        kf.zz.x = (int16_t)clamp(kf.in[0].x + kf.in[0].w - 8, 4, 210);
        kf.zz.y = (int16_t)clamp(kf.in[0].y - 6 - (int32_t)((now / 30u) % 40u), 2, 150);
    }
    kf.nt_n = 0;                                                  /* the NOTES: each rises from the head for 1.2 s, */
    for (k = 0; k < 4u; k++) {                                    /* swaying, in the rainbow's colours */
        uint32_t age = now - kid.nt_t[k];
        int32_t x, y;
        const kid_inst_t *o = &kf.in[kid_buddy() && (k & 1u)];    /* (every other one BUDDY's: just behind the friend) */
        if (!kid.nt_t[k] || age >= 1200u) {
            kid.nt_t[k] = 0;
            continue;
        }
        x = o->x + o->w / 2 + kid.nt_side[k] * (o->w / 4 + 6) - 8 +
            KID_SIN[((age / 40u) + k * 8u) & 31u] * 5 / 127;
        y = o->y + 6 - (int32_t)(age * 56u / 1200u);
        if (y < 2)
            continue;
        kf.nt_x[kf.nt_n] = (int16_t)clamp(x, 2, 222);
        kf.nt_y[kf.nt_n] = (int16_t)y;
        kf.nt_k[kf.nt_n] = KN_NOTE;
        kf.nt_c[kf.nt_n++] = KID_RAINBOW[(kid.nt_t[k] / 7u + k) % 7u];
    }
    if (kid.star_ms && now - kid.star_ms < 900u) {                /* a star won flies home, in an arc to the top right */
        int32_t a = (int32_t)(now - kid.star_ms), x0 = kf.in[0].x + kf.in[0].w / 2 - 8, y0 = kf.in[0].y;
        int32_t x = x0 + (220 - x0) * a / 900, y = y0 + (4 - y0) * a / 900 - KID_SIN[(a * 16 / 900) & 31] * 30 / 127;
        kf.nt_x[kf.nt_n] = (int16_t)clamp(x, 2, 222);
        kf.nt_y[kf.nt_n] = (int16_t)clamp(y, 2, 200);
        kf.nt_k[kf.nt_n] = KN_STAR;
        kf.nt_c[kf.nt_n++] = RGB(255, 210, 40);
    }
}

/* the band's content for this frame; returns its signature (a change redraws it) */
/* a drum friend's key: the drum it strikes, as a word, and the drum's colour (Felucca's kit or a model kit's piece) */
static const char *kid_drum_word(uint32_t key, uint16_t *col)
{
    static const char *const STD[DVT_COUNT] = {"KICK", "KICK", "SNARE", "CLAP", "HI-HAT", "OPEN HAT", "TOM", "CONGA",
                                                "RIM", "CLAVE", "COWBELL", "CYMBAL"};
    static const uint8_t LANE_OF[DVT_COUNT] = {0, 0, 1, 2, 3, 4, 5, 5, 6, 6, 7, 7};
    track_t *t = &trk[0];
    int32_t st;
    uint32_t n = kb_map(t, key), ty = drum_gm(t->p, n == KB_SILENT ? 36u : n, &st), lane;
    const char *w;
    if (ty >= 16u) {                                              /* a model kit: its piece in the lane */
        lane = ty & 7u;
        static const uint8_t STD_OF[8] = {0, 2, 3, 4, 5, 6, 8, 10};   /* a lane as the band says it (STD: a translated
                                                  * build's words too, so no lane name is compared with a word) */
        w = drum_lane_name(t, lane);                              /* (the kit's swaps: CONGA, CLAVE, CYM) */
        w = STD[str_eq(w, "CONGA") ? 7u : str_eq(w, "CLAVE") ? 9u : str_eq(w, "CYM") ? 11u : STD_OF[lane]];
    } else {
        lane = LANE_OF[ty % DVT_COUNT];
        w = STD[ty % DVT_COUNT];
    }
    *col = KID_RAINBOW[lane % 7u];
    return w;
}

static uint32_t kid_band_word(const char *s, int16_t sc, uint16_t bg, uint32_t sig)   /* a word alone in the band */
{
    uint32_t w;
    while (sc > 3 && str_len(s) * KID_ADV * (uint32_t)sc - (uint32_t)sc > 232u)   /* (a longer word, in a translation) */
        sc--;
    w = str_len(s) * KID_ADV * (uint32_t)sc - (uint32_t)sc;
    kf.band = KB_NAME;
    kf.txt = kf.bt.s = s;
    kf.bt.sc = sc;
    kf.bt.x = (int16_t)((240 - (int32_t)w) / 2);
    kf.bt.y = (int16_t)(KID_BAND_Y + (56 - 7 * sc) / 2 + 2);
    kf.bt2.sc = 0;
    kf.ol = sc >= 6 ? 3 : 2;
    kf.ink = KID_WHITE;
    kf.bg = bg;
    kf.bg2 = kid_mix(bg, RGB(0, 0, 0), 60u);
    return sig;
}

/* a chord tone's letter, its root on letter rl: the 3rd two letters up, the 5th four (a b5 by a M3 or M7: a #11) */
static uint32_t kid_chord_letter(uint32_t rl, uint32_t root, uint32_t pc, uint32_t rel)
{
    static const uint8_t STEP[12] = {0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6};
    uint32_t iv = (pc + 12u - root) % 12u;
    return (rl + (iv == 6u && (rel & 0x810u) ? 3u : STEP[iv])) % 7u;
}
static uint32_t kid_chord_cost(const uint8_t *pcs, uint32_t n, uint32_t root, uint32_t rl, uint32_t rel)
{   /* (its sharps and flats spelled on rl) */
    uint32_t c = 0;
    while (n--) {
        int32_t a = kid_acc(kid_chord_letter(rl, root, pcs[n], rel), pcs[n]);
        c += (uint32_t)(a < 0 ? -a : a);
    }
    return c;
}

static uint32_t kid_chord_rel(const uint8_t *pcs, uint32_t n, uint32_t root)   /* its notes as intervals from root */
{
    uint32_t mask = 0;
    while (n--)
        mask |= 1u << pcs[n];
    return ((mask >> root) | (mask << (12u - root))) & 0xFFFu;
}

/* the name of the chord pcs make (MAJOR, MIN7, ..; 0: none) and its root */
static const char *kid_chord_q(const uint8_t *pcs, uint32_t n, uint32_t *root)
{
    static const struct { uint16_t m; const char *q; } T[] = {
        {0x091, "MAJOR"}, {0x089, "MINOR"}, {0x491, "SEVEN"}, {0x049, "DIM"}, {0x0A1, "SUS"},
        {0x891, "MAJ7"}, {0x489, "MIN7"}, {0x815, "MAJ9"}, {0x415, "NINE"}, {0x40D, "MIN9"}, {0x851, "MAJ7#11"},
        {0x811, "MAJ7"}, {0x411, "SEVEN"}, {0x409, "MIN7"}, {0x841, "MAJ7#11"}};   /* (shells: no 5th; ACCORDION) */
    uint32_t i, j;
    for (i = 0; i < n; i++) {                                     /* (any of its notes can be the root: inversions) */
        uint32_t rel = kid_chord_rel(pcs, n, pcs[i]);
        for (j = 0; j < sizeof T / sizeof T[0]; j++)
            if (rel == T[j].m) {
                *root = pcs[i];
                return T[j].q;
            }
    }
    return 0;
}

/* a named chord's root letter: a black-key root takes the spelling with fewer sharps and flats (Db F Ab, but G# B D#),
 * a tie KID_NOTE's */
static uint32_t kid_chord_rl(const uint8_t *pcs, uint32_t n, uint32_t root, uint32_t rel)
{
    uint32_t rl = KID_LETTER_OF[root], o;
    if (KID_LETTER_PC[rl] == root)
        return rl;
    o = KID_LETTER_PC[rl] > root ? rl - 1u : rl + 1u;
    return kid_chord_cost(pcs, n, root, o, rel) < kid_chord_cost(pcs, n, root, rl, rel) ? o : rl;
}

/* notes sounding together, for the staff: spelled as the band spells them (a chord from its root, else KID_NOTE's) */
static void kid_st_spell(const uint8_t *pcs, uint32_t n, uint8_t *let)
{
    uint32_t root, rl = 0, rel = 0, i;
    const char *q = n >= 2u ? kid_chord_q(pcs, n, &root) : 0;
    if (q) {
        rel = kid_chord_rel(pcs, n, root);
        rl = kid_chord_rl(pcs, n, root, rel);
    }
    for (i = 0; i < n; i++)
        let[i] = (uint8_t)(q ? kid_chord_letter(rl, root, pcs[i], rel) : KID_LETTER_OF[pcs[i]]);
}

/* a chord in the band: its letters in their colours (low to high), and its name under them when it has one (named:
 * that name, its root nroot; CHORDS' lessons name their rootless chords) */
static uint32_t kid_chord_band_n(const uint8_t *pcs, uint32_t n, const char *named, uint32_t nroot)
{
    uint32_t i, root = pcs[0], sig = 0x600u, w, rl = 0, rel;
    const char *q = 0;
    char *p = kf.l1, nm[8];
    if (named) {
        q = named;
        root = nroot;
    } else {
        q = kid_chord_q(pcs, n, &root);
    }
    rel = kid_chord_rel(pcs, n, root);
    if (q)
        rl = kid_chord_rl(pcs, n, root, rel);
    for (i = 0; i < n && p < kf.l1 + 18; i++) {                   /* (DO RE MI: up to 4 letters a note) */
        const char *l = nm;
        kid_spell(nm, q ? kid_chord_letter(rl, root, pcs[i], rel) : KID_LETTER_OF[pcs[i]], pcs[i]);   /* (spelled from the root) */
        if (i)
            *p++ = ' ';
        for (; *l; l++, p++) {
            *p = *l;
            kf.ccol[p - kf.l1] = KID_NOTE_COL[pcs[i]];
        }
        sig = sig * 31u + pcs[i];
    }
    *p = 0;
    kf.band = KB_CHORD;
    kf.txt = kf.bt.s = kf.l1;
    kf.bt.sc = (int16_t)(str_len(kf.l1) * (4u * KID_ADV) - 4u <= 232u ? 4 : str_len(kf.l1) * (3u * KID_ADV) - 3u <= 232u ? 3 : 2);
    w = str_len(kf.l1) * KID_ADV * (uint32_t)kf.bt.sc - (uint32_t)kf.bt.sc;
    kf.bt.x = (int16_t)((240 - (int32_t)w) / 2);
    kf.bt.y = (int16_t)(q ? KID_BAND_Y + 4 : KID_BAND_Y + 15);
    kf.bt2.sc = 0;
    if (q) {
        if (named) {                                              /* (a lesson's name: its root as DO RE MI too) */
            const char *rest = named;
            while (*rest >= 'A' && *rest <= 'G')
                rest++;
            if (*rest == '#')
                rest++;
            kid_spell(nm, rl, root);
            str_cpy(kf.l2, rest != named ? nm : "", sizeof kf.l2);
            p = kf.l2 + str_len(kf.l2);
            str_cpy(p, rest, sizeof kf.l2 - (uint32_t)(p - kf.l2));
        } else {
            kid_spell(nm, rl, root);
            str_cpy(kf.l2, nm, sizeof kf.l2);
            p = kf.l2 + str_len(kf.l2);
            *p++ = ' ';
            str_cpy(p, q, sizeof kf.l2 - (uint32_t)(p - kf.l2));
        }
        kf.bt2.s = kf.l2;
        kf.bt2.sc = (int16_t)(str_len(kf.l2) * (3u * KID_ADV) - 3u <= 232u ? 3 : 2);
        kf.bt2.x = (int16_t)((240 - (int32_t)(str_len(kf.l2) * KID_ADV * (uint32_t)kf.bt2.sc - (uint32_t)kf.bt2.sc)) / 2);
        kf.bt2.y = KID_BAND_Y + 34;
        sig = sig * 31u + root * 7u + (uint32_t)(q[1]);
    }
    kf.ol = 2;
    kf.ink = KID_WHITE;
    kf.bg = kid_mix(KID_NOTE_COL[root], KID_WHITE, 170u);
    kf.bg2 = kid_mix(KID_NOTE_COL[root], KID_WHITE, 90u);
    return sig;
}

static uint32_t kid_chord_band(const uint8_t *pcs, uint32_t n) { return kid_chord_band_n(pcs, n, 0, 0); }

/* ALGORITHM's modes in the band: 0 = nothing of theirs now (the usual band) */
static uint32_t kid_play_band(uint32_t now)
{
    int keyed = kid.key >= 0 && now - kid.key_ms < 900u;
    uint8_t pcs[6];
    uint32_t n = 0, k;
    if (KID_OUTER_PC(now) >= 0)                                    /* (an outer key: its letter) */
        return 0;
    if (kid.hint != KH_NONE && now - kid.hint_ms < 1500u && !(keyed && kid.key_ms - kid.hint_ms < 0x80000000u))
        return 0;                                                 /* (a knob's word, unless a key came after it) */
    if (kid.mode == KM_GUESS) {
        if (kid.g_yes_ms && (now | 1u) - kid.g_yes_ms < 1300u)
            return kid_band_word("YES!", 6, RGB(56, 170, 80), 0x701u);
        if (kid.g_try_ms && (now | 1u) - kid.g_try_ms < 1500u)
            return kid_band_word("TRY AGAIN", 4, RGB(236, 120, 40), 0x702u);
        if (!keyed)
            return kid_band_word("?", 7, RGB(150, 110, 230), 0x703u);
        return 0;
    }
    if (kid.mode == KM_COPY) {                                    /* COPY ME: listen, then your turn */
        if (kid.m_yes_ms && (now | 1u) - kid.m_yes_ms < 1500u)
            return kid_band_word(kid.m_done_ms ? "STAR!" : "YES!", 6, RGB(56, 170, 80), kid.m_done_ms ? 0x70Au : 0x705u);
        if (kid.m_try_ms && (now | 1u) - kid.m_try_ms < 1300u)
            return kid_band_word("TRY AGAIN", 4, RGB(236, 120, 40), 0x706u);
        if (!keyed)
            return kid.m_state == MS_WAIT ? kid_band_word("YOUR TURN", 4, RGB(56, 128, 244), 0x707u) :
                                            kid_band_word("LISTEN", 5, RGB(150, 110, 230), 0x708u);
        return 0;
    }
    if (kid.mode == KM_ECHO) {                                    /* ECHO BEAT: listen, then your turn */
        if (kid.e_yes_ms && (now | 1u) - kid.e_yes_ms < 1500u)
            return kid_band_word("YES!", 6, RGB(56, 170, 80), 0x70Bu);
        if (kid.e_try_ms && (now | 1u) - kid.e_try_ms < 1300u)
            return kid_band_word("TRY AGAIN", 4, RGB(236, 120, 40), 0x70Cu);
        if (!keyed || kid.e_state == MS_WAIT)
            return kid.e_state == MS_WAIT ? kid_band_word("YOUR TURN", 4, RGB(56, 128, 244), 0x70Du) :
                                            kid_band_word("LISTEN", 5, RGB(150, 110, 230), 0x70Eu);
        return 0;
    }
    if (kid.mode == KM_HILO) {                                    /* HIGH OR LOW: listen, then up or down */
        if (kid.h_yes_ms && (now | 1u) - kid.h_yes_ms < 1400u)
            return kid_band_word("YES!", 6, RGB(56, 170, 80), 0x70Fu);
        if (kid.h_try_ms && (now | 1u) - kid.h_try_ms < 1200u)
            return kid_band_word("TRY AGAIN", 4, RGB(236, 120, 40), 0x710u);
        return kid.h_state == HS_WAIT ? kid_band_word("UP OR DOWN?", 3, RGB(56, 128, 244), 0x711u) :
                                        kid_band_word("LISTEN", 5, RGB(150, 110, 230), 0x712u);
    }
    if (kid.mode == KM_CHORDS) {                                  /* CHORDS: the chord to play, its letters and name */
        uint32_t keys, r;
        if (kid.c_yes_ms && (now | 1u) - kid.c_yes_ms < 700u)
            return kid_band_word("YES!", 6, RGB(56, 170, 80), 0x704u);
        keys = kid_lesson_chord(kid.c_lesson, kid.c_pos, &r, kf.cname, sizeof kf.cname);
        for (k = 0; k < 27u && n < 6u; k++)
            if ((keys >> k) & 1u)
                pcs[n++] = (uint8_t)((53u + k) % 12u);
        return kid_chord_band_n(pcs, n, kf.cname, r) ^ (uint32_t)kid.c_pos << 28;
    }
    if (kid.mode == KM_STRUM && keyed && !ENGINES[eng_idx(trk[0].eng_req)]->keys) {   /* the chord strummed */
        uint32_t r = kb_strum_root;
        pcs[0] = (uint8_t)r;
        pcs[1] = (uint8_t)((r + (kb_strum_minor ? 3u : 4u)) % 12u);
        pcs[2] = (uint8_t)((r + 7u) % 12u);
        return kid_chord_band(pcs, 3);
    }
    if (kid.mode == KM_ACCORD && keyed && ((0x54Au >> ((53u + (uint32_t)kid.key) % 12u)) & 1u) &&
        !ENGINES[eng_idx(trk[0].eng_req)]->keys) {                /* ACCORDION: a black key's chord */
        uint8_t an[CHORD_MAX];
        uint32_t na = accord_chord(&trk[0], (uint32_t)kid.key, 0, an);
        for (k = 0; k < na; k++)
            pcs[k] = (uint8_t)(an[k] % 12u);
        return kid_chord_band(pcs, na);
    }
    if (drum_track(&trk[0]))                                      /* (a drum friend: drums, not chords) */
        return 0;
    if (kid.mode == KM_CHOIR && keyed) {                          /* three friends: the major chord on the key */
        uint32_t pc = (53u + (uint32_t)kid.key) % 12u;
        pcs[0] = (uint8_t)pc;
        pcs[1] = (uint8_t)((pc + 4u) % 12u);
        pcs[2] = (uint8_t)((pc + 7u) % 12u);
        return kid_chord_band(pcs, 3);
    }
    if (keyed && kid.chord_ms && now - kid.chord_ms < 900u) {     /* keys pressed together: their chord */
        uint32_t seen = 0;
        for (k = 0; k < 27u && n < 5u; k++)
            if ((kid.chord_keys >> k) & 1u) {
                uint32_t pc = (53u + k) % 12u;
                if (!((seen >> pc) & 1u)) {
                    seen |= 1u << pc;
                    pcs[n++] = (uint8_t)pc;
                }
            }
        if (n >= 2u)
            return kid_chord_band(pcs, n);
    }
    if (kid.mode == KM_FOLLOW && !keyed) {                        /* the next note: its letter, waiting */
        uint32_t nk = kid_song_key(kid.f_song, kid.f_pos), pc;
        if (kid.f_done_ms)
            return kid_band_word("YAY!", 6, RGB(56, 170, 80), 0x704u);
        pc = (53u + nk) % 12u;
        kid_band_word(kid_note_name(pc), 7, kid_mix(KID_NOTE_COL[pc], KID_WHITE, 170u), 0);
        kf.ink = KID_NOTE_COL[pc];
        kf.bg2 = kid_mix(KID_NOTE_COL[pc], KID_WHITE, 90u);
        kf.ol = 3;
        kf.bt.y = KID_BAND_Y + 5;
        return 0x800u | nk << 4 | kid.f_pos << 12;
    }
    return 0;
}

static uint32_t kid_band_setup(uint32_t now)
{
    uint32_t sig, len, w;
    int vol = (kid.hint == KH_VOLUME || kid.hint == KH_LOOK || kid.hint == KH_NOTES || kid.hint == KH_STAFF || kid.hint == KH_KEY || kid.hint == KH_HAT || kid.hint == KH_STARS || kid.hint == KH_NEWHAT ||
               kid.hint == KH_NEWFRIEND || kid.hint == KH_NEWSKY || kid.hint == KH_ABOUT) && now - kid.hint_ms < 1500u;     /* (the grown-ups' VOLUME comes before all) */
    int hint = kid.hint != KH_NONE && now - kid.hint_ms < 1500u;
    uint32_t count = 0;
    kf.meter = -1;
    kf.ol = 2;
    if (kl.sv && !kl.on && fm1_ms - kl.sv_ms >= KL_TAP_MS) {      /* SAVE held: 2 1, and the library opens */
        uint32_t left = (KL_HOLD_MS + 999u - (fm1_ms - kl.sv_ms)) / 1000u, i;
        const char *t = "SONGS";
        for (i = 0; t[i] && i < sizeof kl.txt - 3u; i++)
            kl.txt[i] = t[i];
        kl.txt[i++] = ' ';
        kl.txt[i++] = (char)('0' + clamp((int32_t)left, 1, 9));
        kl.txt[i] = 0;
        if (!kw.on)
            return kid_band_word(kl.txt, 4, RGB(150, 110, 230), 0xB00u + left);
        count = left;                                             /* (WRITE: beside its friend, below) */
    }
    if (kw.on && !(hint && (kid.hint == KH_SPEED || kid.hint == KH_NIGHT || kid.hint == KH_VOLUME || kid.hint == KH_LOOK || kid.hint == KH_HAT || kid.hint == KH_KEY))) {
        /* WRITE: the friend to write with, and a word */
        kf.band = KB_NAME;
        kf.txt = count ? kl.txt : kl.on ? (hint && kid.hint == KH_KEPT ? "SAVED!" :
                          hint && kid.hint == KH_LONG ? "TRAIN FULL" :
                          hint && kid.hint == KH_EMPTY ? "EMPTY" : hint && kid.hint == KH_ERASED ? "ERASED" :
                          kl.full ? ((now - kl.full_ms) / 2000u & 1u ? "HOLD REC" : "SHELF FULL") : "MY SONGS") :
                 hint && kid.hint == KH_BEAT ? (kw.beat ? KID_BEATS[(kw.beat - 1u) % KB_COUNT].name : "NO BEAT") :
                 hint && kid.hint == KH_NEWSONG ? "NEW SONG" : song.playing ? "LOOP" : "WRITE";
        kf.bt.sc = str_len(kf.txt) * (4u * KID_ADV) - 4u <= 176u ? 4 : str_len(kf.txt) * (3u * KID_ADV) - 3u <= 176u ? 3 : 2;   /* (2: a translation) */
        kf.ink = KID_WHITE;
        kf.bg = RGB(150, 110, 230);
        kf.bg2 = RGB(120, 84, 200);
        sig = 0x500u ^ count << 12 ^ (uint32_t)(uintptr_t)kf.txt * 7u ^ (kl.on ? (uint32_t)KID_PIC_LIBRARIAN : (uint32_t)kw.band[kw.stamp % 3u]) << 24;
    } else if (!vol && !kw.on && (sig = kid_play_band(now)) != 0) {   /* (ALGORITHM's modes, a chord: all set) */
        return sig;
    } else if (!vol && kid.key >= 0 && now - kid.key_ms < 900u && drum_track(&trk[0]) && !kid.fx) {   /* a drum friend: */
        uint16_t c;                                                   /* the drum's name */
        const char *w = kid_drum_word((uint32_t)kid.key, &c);
        return kid_band_word(w, str_len(w) * (4u * KID_ADV) - 4u <= 232u ? 4 : 3, kid_mix(c, RGB(0, 0, 0), 30u),
                             0x900u ^ (uint32_t)(uintptr_t)w * 7u);
    } else if (!vol && ((kid.key >= 0 && now - kid.key_ms < 900u) || KID_OUTER_PC(now) >= 0)) {   /* a note: its letter, big
                                                                  (the effect's word, if one is on) */
        uint32_t pc = KID_OUTER_PC(now) >= 0 ? (uint32_t)KID_OUTER_PC(now) :
                      (53u + (uint32_t)kid.key) % 12u;    /* key 0 is F (seq.c kb_map: 53 + k) */
        kf.band = KB_NOTE;
        kf.txt = kid_note_name(pc);
        kf.bt.sc = 7;                                     /* (the band's own: as big as fits) */
        kf.ol = 3;
        kf.ink = KID_NOTE_COL[pc];
        kf.bg = kid_mix(KID_NOTE_COL[pc], KID_WHITE, 170u);
        kf.bg2 = kid_mix(KID_NOTE_COL[pc], KID_WHITE, 90u);
        sig = 0x100u | pc;
        if (kid.fx) {
            kf.txt = KID_FX_NAME[kid.fxk % KX_COUNT];
            kf.bt.sc = str_len(kf.txt) * (4u * KID_ADV) - 4u <= 228u ? 4 : 3;   /* (UNTERWASSER: smaller) */
            kf.ol = 2;
            kf.ink = KID_WHITE;
            kf.bg = KID_RAINBOW[kid.fxk % 7u];
            kf.bg2 = kid_mix(kf.bg, RGB(0, 0, 0), 60u);
            sig = 0x400u | kid.fxk;
        }
    } else if (kid.fx && !vol) {                          /* an effect held: its word */
        kf.band = KB_NAME;
        kf.txt = KID_FX_NAME[kid.fxk % KX_COUNT];
        kf.bt.sc = str_len(kf.txt) * (4u * KID_ADV) - 4u <= 228u ? 4 : 3;
        kf.ink = KID_WHITE;
        kf.bg = KID_RAINBOW[kid.fxk % 7u];
        kf.bg2 = kid_mix(kf.bg, RGB(0, 0, 0), 60u);
        sig = 0x400u | kid.fxk;
    } else if (kid.hint != KH_NONE && now - kid.hint_ms < 1500u) {
        static const char *const WORD[] = {"", "", "DAY", "ECHO", "WIGGLE", "", "", "SPARKLE", "", "VOLUME", "", "", "", "", "STARS",
                                           "NEW HAT!", "NEW FRIEND!", "NEW SKY!", "", "", "", "", "", ""};
        static char key_word[16];
        int32_t v = 0;
        kf.band = KB_HINT;
        kf.txt = WORD[kid.hint];
        switch (kid.hint) {
        case KH_BUDDY: kf.txt = kid.bud ? "BUDDY" : "SOLO"; v = kid.bud == 3u ? 8 : 1 + kid.bud * 2; break;   /* (the
                                                  * dots count the letters: 1, a third 3, a fifth 5, an octave 8) */
        case KH_NIGHT: kf.txt = kid.night >= 5u ? "NIGHT" : kid.night >= 3u ? "SUNSET" : "DAY"; v = kid.night; break;
        case KH_ECHO: v = kid.echo; break;
        case KH_WIGGLE: v = KID_WIG; break;
        case KH_SPEED:
            v = (song.g[G_BPM] - 60) / 15;
            kf.txt = song.g[G_BPM] < 100 ? "SLOW" : song.g[G_BPM] > 135 ? "FAST" : "WALK";
            break;
        case KH_CHORD: kf.txt = KID_MODE_NAME[kid.mode % KM_COUNT]; v = -1; break;   /* (its picture: kid_band_icon) */
        case KH_SPARKLE:
            v = kid.arp ? 8 : 0;
            if (kid.mode == KM_ACCORD && kid.arp)
                kf.txt = kid.arp == 1u ? "SPARKLE TUNE" : "SPARKLE ALL";
            break;
        case KH_BEAT: kf.txt = KID_BEATS[kid.beat % KB_COUNT].name; v = -1; break;
        case KH_VOLUME: v = (int32_t)kid_vol_level(); break;
        case KH_SONG:
            kf.txt = kid.mode == KM_CHORDS ? KID_LESSONS[kid.c_lesson % KID_NLESSONS].name : KID_SONGS[kid.f_song % KID_NSONGS].name;
            v = -1;
            break;
        case KH_LOOK: kf.txt = KID_VOL_BYTE & KID_HIDE_BIT ? "LOOK-ALIKES OFF" : "LOOK-ALIKES ON"; v = -1; break;
        case KH_NOTES: kf.txt = KID_DOREMI ? "DO RE MI" : "C D E"; v = -1; break;
        case KH_STAFF: kf.txt = KID_STAFF ? "STAFF ON" : "STAFF OFF"; v = -1; break;
        case KH_KEY:                                      /* KEY C, KEY D# .. (DO RE MI: KEY RE#) */
            str_cpy(key_word, "KEY", sizeof key_word);
            str_cpy(key_word + str_len(key_word), " ", sizeof key_word - str_len(key_word));
            str_cpy(key_word + str_len(key_word), kid_note_name(KID_KEY), sizeof key_word - str_len(key_word));
            kf.txt = key_word;
            v = -1;
            break;
        case KH_HAT: kf.txt = KID_HAT ? KID_HAT_NAME[KID_HAT - 1u] : "NO HAT"; v = -1; break;
        case KH_ABOUT: kf.txt = RAINBOW_RELEASE; v = -1; break;   /* (its friend's name and picture: kid_band_icon) */
        case KH_FAMILY: kf.txt = kid_fam_name(kid.fr); v = -1; break;
        case KH_SIZE: kf.txt = kid.oct < 0 ? "BIG" : kid.oct > 0 ? "SMALL" : "MEDIUM"; v = 4 - kid.oct * 2; break;
        case KH_NEWHAT: case KH_NEWFRIEND: case KH_NEWSKY: v = -1; break;
        case KH_STARS: {                                  /* how far the next secret is (dots: no reading needed) */
            uint32_t n = kid_stars(), next = n < KID_STAR_HAT ? KID_STAR_HAT : n < KID_STAR_SKY ? KID_STAR_SKY : KID_STAR_FRIEND;
            v = n >= KID_STAR_FRIEND ? 8 : (int32_t)(n * 8u / next);
            break;
        }
        default: break;
        }
        kf.meter = (int8_t)clamp(v, -1, 8);
        kf.bt.sc = kid.hint == KH_LOOK ? 2 : 3;
        kf.ink = KID_WHITE;
        kf.bg = RGB(150, 110, 230);
        kf.bg2 = RGB(120, 84, 200);
        sig = (0x200u | (uint32_t)kid.hint << 4 | (uint32_t)(v + 1) << 12 | (uint32_t)kid.beat << 20 |
               (uint32_t)kid.c_lesson << 29) + (uint32_t)kid.f_song * 0x01000193u;   /* (any song: drawn again) */
        if (kid.hint == KH_KEY)
            sig ^= (KID_KEY + 1u) << 20;                  /* (another key: drawn again) */
        if (kid.hint == KH_FAMILY)
            sig ^= (kid.fr + 1u) << 20;                   /* (another family: drawn again) */
    } else {
        kf.band = KB_NAME;
        kf.txt = kid_name(kid_art(kid.fr));
        kf.bt.sc = str_len(kf.txt) * (4u * KID_ADV) - 4u <= 228u ? 4 : 3;
        kf.ink = KID_WHITE;
        kf.bg = kid.night >= 5u ? RGB(40, 110, 70) : RGB(96, 200, 90);
        kf.bg2 = kid.night >= 5u ? RGB(24, 80, 50) : RGB(56, 156, 66);
        sig = 0x300u | (uint32_t)kid.fr << 4 | (kid.night >= 5u) << 12;
    }
    kf.bt2.sc = 0;
    len = str_len(kf.txt);
    w = len * KID_ADV * (uint32_t)kf.bt.sc - (uint32_t)kf.bt.sc;
    kf.bt.s = kf.txt;
    kf.bt.x = (int16_t)((240 - (int32_t)w) / 2);
    if (kw.on && kf.band == KB_NAME)                      /* (WRITE: beside the friend) */
        kf.bt.x = (int16_t)(58 + (178 - (int32_t)w) / 2);
    kf.bt.y = (int16_t)(kf.band == KB_NOTE ? KID_BAND_Y + 5 : KID_BAND_Y + ((kf.band == KB_HINT ? 40 : 56) - 7 * kf.bt.sc) / 2 + 2);
    if (kf.bt.x < 4 && len < sizeof kf.l1) {              /* too wide even at 3: two lines, split at the middle space */
        uint32_t i, cut = 0;
        for (i = 0; i < len; i++)
            if (kf.txt[i] == ' ' && (!cut || (i > cut ? i - len / 2 : len / 2 - i) < (cut > len / 2 ? cut - len / 2 : len / 2 - cut)))
                cut = i;
        if (cut) {
            for (i = 0; i < cut; i++)
                kf.l1[i] = kf.txt[i];
            kf.l1[cut] = 0;
            str_cpy(kf.l2, kf.txt + cut + 1, sizeof kf.l2);
            kf.bt.s = kf.l1;
            kf.bt.sc = kf.bt2.sc = 3;
            kf.bt2.s = kf.l2;
            kf.bt.x = (int16_t)((240 - (int32_t)(str_len(kf.l1) * (3u * KID_ADV) - 3u)) / 2);
            kf.bt2.x = (int16_t)((240 - (int32_t)(str_len(kf.l2) * (3u * KID_ADV) - 3u)) / 2);
            kf.bt.y = KID_BAND_Y + 7;
            kf.bt2.y = KID_BAND_Y + 33;
        }
    }
    if (kf.bt.x < 4 && !kf.bt2.sc && kf.bt.sc > 2) {     /* one long word (SOMMERFUGLEDRONNING): a size smaller */
        w = len * KID_ADV * 2u - 2u;
        kf.bt.sc = 2;
        kf.bt.x = (int16_t)((240 - (int32_t)w) / 2);
        kf.bt.y = (int16_t)(KID_BAND_Y + ((kf.band == KB_HINT ? 40 : 56) - 14) / 2 + 2);
    }
    return sig;
}

static inline int kid_ink_at(const kid_txt_t *t, int32_t x, int32_t y)   /* is (x, y) on the text */
{
    int32_t gx, gy, ci, g;
    x -= t->x;
    y -= t->y;
    if (x < 0 || y < 0)
        return 0;
    gx = x / t->sc;
    gy = y / t->sc;
    ci = gx / KID_ADV;
    if (gy >= 7 || gx % KID_ADV == KID_ADV - 1 || ci >= (int32_t)str_len(t->s) || (g = kid_glyph_of(t->s[ci])) < 0)
        return 0;
    return (kid_glyph_row(g, gy) >> (KID_ADV - 2 - gx % KID_ADV)) & 1;
}

/* 1 on the text, 2 on its outline (o px around it), 0 neither */
static int kid_text_at(const kid_txt_t *t, int32_t x, int32_t y, int32_t o)
{
    if (kid_ink_at(t, x, y))
        return 1;
    if (kid_ink_at(t, x - o, y) || kid_ink_at(t, x + o, y) || kid_ink_at(t, x, y - o) || kid_ink_at(t, x, y + o) ||
        kid_ink_at(t, x - o, y - o) || kid_ink_at(t, x + o, y - o) || kid_ink_at(t, x - o, y + o) ||
        kid_ink_at(t, x + o, y + o))
        return 2;
    return 0;
}

static int32_t kw_sprite(uint32_t fr, int32_t x, int32_t y, int32_t sz);
static int32_t kl_mouse(int32_t x, int32_t y)                     /* the librarian, 48 x 48, (x, y) inside; -1 clear */
{
    uint32_t b = x < 0 || y < 0 || x >= (int32_t)KID_PW || y >= (int32_t)KID_PW ? 0u : kid_row(KID_PIC_LIBRARIAN, (uint32_t)y)[x];
    return b ? (int32_t)kid_pal(KID_PIC_LIBRARIAN)[b] : -1;
}

/* ALGORITHM's mode as a picture for children who do not read yet: beside its name when the knob turns, and at the band's
 * left while a mode other than 1 FRIEND is on, the words moved over beside it (none when they would not fit) */
static uint32_t kid_song_pic(uint32_t song)                      /* FOLLOW's song's picture: a friend's (LOOK-ALIKES */
{                                                                 /* followed), or a stand-in's own (KID_N ..) */
    uint32_t p = KID_SONGS[song % KID_NSONGS].pic;
    return p < KID_N ? kid_art(p) : p;
}

static uint32_t kid_band_icon(uint32_t sig)
{
    int32_t m = -1, pic = -1, w1, w2 = 0;
    kf.icon = -1;
    kf.pic = -1;
    kf.flag = 0;
    kf.heart = 0;
    if (kf.band == KB_HINT && kid.hint == KH_ABOUT) {             /* the release: its friend's picture, its number big */
        int32_t sc = 2;                                           /* over the friend's name (translated, as on PRESETS) */
        const char *nm = kid_name(RAINBOW_FRIEND);
        if ((int32_t)(str_len(nm) * KID_ADV) * 2 - 2 > 178)
            sc = 1;
        w1 = (int32_t)(str_len(kf.bt.s) * KID_ADV) * 4 - 4;
        w2 = (int32_t)(str_len(nm) * KID_ADV) * sc - sc;
        kf.bt.sc = 4;
        kf.bt.x = (int16_t)(58 + (178 - w1) / 2);
        kf.bt.y = (int16_t)(KID_BAND_Y + 5);
        kf.bt2.s = nm;
        kf.bt2.sc = (int16_t)sc;
        kf.bt2.x = (int16_t)(58 + (178 - w2) / 2);
        kf.bt2.y = (int16_t)(KID_BAND_Y + 37 + (2 - sc) * 3);
        kf.pic = RAINBOW_FRIEND;
        return sig * 31u + 1000u + RAINBOW_FRIEND;
    }
    if (kw.on || kid.hello_ms)
        return sig;
    if (kf.band == KB_HINT && kid.hint == KH_SONG && kid.mode == KM_FOLLOW) {   /* FOLLOW's song, SEQ pressed: its picture */
        pic = (int32_t)kid_song_pic(kid.f_song);
        if (!kf.bt2.sc)
            kf.bt.y = (int16_t)(KID_BAND_Y + (56 - 7 * kf.bt.sc) / 2 + 2);
    } else if (kf.band == KB_HINT && kid.hint == KH_FAMILY) {     /* (no dots under it: the word in the middle) */
        if (!kf.bt2.sc)
            kf.bt.y = (int16_t)(KID_BAND_Y + (56 - 7 * kf.bt.sc) / 2 + 2);
    } else if (kf.band == KB_HINT && kid.hint == KH_CHORD) {      /* (nor here) */
        m = kid.mode;
        kf.bt.y = (int16_t)(KID_BAND_Y + (56 - 7 * kf.bt.sc) / 2 + 2);
    }
    else if (kf.band != KB_HINT && kid.mode == KM_FOLLOW)        /* FOLLOW: the song's picture while it plays (u/jrej: for */
        pic = (int32_t)kid_song_pic(kid.f_song);                   /* a child who can't read the name yet) */
    else if (kf.band != KB_HINT && kid.mode != KM_ONE)
        m = kid.mode;
    if (m < 0 && pic < 0)
        return sig;
    w1 = (int32_t)(str_len(kf.bt.s) * KID_ADV) * kf.bt.sc - kf.bt.sc;
    if (kf.bt2.sc)
        w2 = (int32_t)(str_len(kf.bt2.s) * KID_ADV) * kf.bt2.sc - kf.bt2.sc;
    if (pic >= 0 && (w1 > 178 || w2 > 178) && kf.bt.sc > 2) {    /* (a song's name: smaller, so its picture always fits) */
        kf.bt.sc = 2;
        w1 = (int32_t)(str_len(kf.bt.s) * KID_ADV) * 2 - 2;
        if (kf.bt2.sc) {
            kf.bt2.sc = 2;
            w2 = (int32_t)(str_len(kf.bt2.s) * KID_ADV) * 2 - 2;
            kf.bt.y = (int16_t)(KID_BAND_Y + 12);
            kf.bt2.y = (int16_t)(KID_BAND_Y + 32);
        } else {
            kf.bt.y = (int16_t)(KID_BAND_Y + (56 - 14) / 2 + 2);
        }
    }
    if (w1 > 178 || w2 > 178)
        return sig;
    kf.bt.x = (int16_t)(58 + (178 - w1) / 2);
    if (kf.bt2.sc)
        kf.bt2.x = (int16_t)(58 + (178 - w2) / 2);
    kf.icon = (int8_t)m;
    kf.pic = (int16_t)pic;
    if (pic >= 0) {
        kf.flag = KID_SONGS[kid.f_song % KID_NSONGS].flag;
        kf.heart = (uint8_t)(kid.vol_open && kid_faved(kid.f_song));
    }
    return sig * 31u + (uint32_t)(pic >= 0 ? 1000 + pic + 4096 * kf.flag + 65536 * kf.heart : m + 1);
}

/* LOW BATTERY: a little battery at the band's top right, only when the battery is low, so a grown-up knows to charge
 * it. Its reading is the full Felucca's (ui_draw.c batt_shown): one bar left, a red bar; none, an empty battery that
 * blinks red. Two bars or more, or USB power: nothing. The band's words never go under it: they move over a little, a
 * long friend's name (ELEPHANT, LUCCIOLA) goes one size smaller, and only a long hint hides it while it shows; and it
 * waits for the first reading */
#define KID_BAT_X 215                   /* its left; 19 x 10, the nub included */
#define KID_BAT_Y ((int32_t)KID_BAND_Y + 4)
#define KID_BAT_W 19
#define KID_BAT_H 10

static uint32_t kid_batt_setup(uint32_t now)
{
    int32_t l = batt_shown(), x0 = KID_BAT_X - 2, y1 = KID_BAT_Y + KID_BAT_H + 2;
    kid_txt_t *t[2] = {&kf.bt, &kf.bt2}, was[2];
    uint32_t i;
    kf.batt = -1;
    if (!song.batt_raw || l > 1)                                  /* (not read yet; plenty left; USB power: 4) */
        return 0;
    was[0] = kf.bt;
    was[1] = kf.bt2;
    for (i = 0; i < 2u; i++) {                                    /* (the band's words: not under it) */
        kid_txt_t *w = t[i];
        int32_t sc = w->sc, len = w->s ? (int32_t)str_len(w->s) : 0, wd = len * KID_ADV * sc - sc;
        int32_t lo = kf.icon >= 0 || kf.pic >= 0 || kw.on ? 58 : kf.ol;   /* (nor over the mode's picture or WRITE's friend) */
        if (!sc || !len || w->x + wd + kf.ol <= x0 || w->y - kf.ol >= y1)
            continue;
        if (x0 - kf.ol - wd >= lo) {                              /* over to the left a little */
            w->x = (int16_t)(x0 - kf.ol - wd);
            continue;
        }
        if (kf.band == KB_NAME && !kf.bt2.sc && sc == 4) {        /* a long name: one size smaller, under its row */
            wd = len * KID_ADV * 3 - 3;
            w->sc = 3;
            w->x = (int16_t)(lo == 58 ? 58 + (178 - wd) / 2 : (240 - wd) / 2);
            w->y = (int16_t)(KID_BAND_Y + (56 - 7 * 3) / 2 + 2);
            if (w->y - kf.ol >= y1)
                continue;
        }
        kf.bt = was[0];                                           /* (a long hint: as it was, and no battery) */
        kf.bt2 = was[1];
        return 0;
    }
    kf.batt = (int8_t)l;
    kf.batt_blink = (uint8_t)(l == 0 && ((now / 500u) & 1u));
    return 0x5A000000u | (uint32_t)l << 4 | kf.batt_blink;
}

static int32_t kid_batt_px(int32_t x, int32_t y)
{
    int32_t bx = x - KID_BAT_X, by = y - KID_BAT_Y;
    uint16_t rim = kf.batt_blink ? RGB(236, 52, 64) : KID_INK;
    if (bx < 0 || by < 0 || bx >= KID_BAT_W || by >= KID_BAT_H)
        return -1;
    if (bx >= 17)                                                 /* the nub */
        return by >= 3 && by <= 6 ? rim : -1;
    if ((bx == 0 || bx == 16) && (by == 0 || by == 9))            /* (round corners) */
        return -1;
    if (bx < 2 || bx > 14 || by < 2 || by > 7)
        return rim;
    if (kf.batt == 1 && by >= 3 && by <= 6 && bx >= 3 && bx <= 5)   /* the last bar */
        return RGB(236, 52, 64);
    return KID_WHITE;
}

/* A song from another version: its flag at the corner of its picture (18 x 12, outlined), so a child sees where it's
 * from */
#define KID_FLAG_X 38
#define KID_FLAG_Y ((int32_t)KID_BAND_Y + 42)
static uint16_t kid_flag_px(uint32_t f, int32_t x, int32_t y)    /* (x, y) inside the outline: 0 .. 15, 0 .. 9 */
{
    const uint16_t red = RGB(220, 40, 52), white = RGB(255, 255, 255), blue = RGB(30, 60, 160), green = RGB(0, 140, 70),
                   yellow = RGB(255, 204, 0);
    int32_t dx = 2 * x - 15, dy = 2 * y - 9;                      /* (from the middle, in half pixels) */
    switch (f) {
    case KID_FLAG_US:                                             /* stripes, the blue corner with stars */
        if (x < 7 && y < 5)
            return x & y & 1 ? white : blue;
        return y & 1 ? white : red;
    case KID_FLAG_GB: {                                           /* the crosses, upright and from corner to corner */
        int32_t d1 = 10 * x - 16 * y, d2 = 10 * x + 16 * y - 150;
        if (x >= 7 && x <= 8) return red;
        if (y >= 4 && y <= 5) return red;
        if (x >= 6 && x <= 9) return white;
        if (y >= 3 && y <= 6) return white;
        if ((d1 > -12 && d1 < 12) || (d2 > -12 && d2 < 12)) return (d1 > -4 && d1 < 4) || (d2 > -4 && d2 < 4) ? red : white;
        return blue;
    }
    case KID_FLAG_FR: return x < 5 ? blue : x < 11 ? white : red;
    case KID_FLAG_IT: return x < 5 ? green : x < 11 ? white : red;
    case KID_FLAG_MX:
        if (x >= 7 && x <= 8 && y >= 4 && y <= 5) return RGB(140, 90, 40);   /* (the eagle) */
        return x < 5 ? green : x < 11 ? white : red;
    case KID_FLAG_DE: return y < 3 ? RGB(30, 30, 30) : y < 7 ? red : yellow;
    case KID_FLAG_NL: return y < 3 ? red : y < 7 ? white : blue;
    case KID_FLAG_ES: return y < 3 || y > 6 ? red : yellow;
    case KID_FLAG_BR:                                             /* the yellow diamond, the blue globe */
        if (dx * dx + dy * dy <= 26) return blue;
        return 4 * (dx < 0 ? -dx : dx) + 7 * (dy < 0 ? -dy : dy) <= 52 ? yellow : green;
    case KID_FLAG_SE: return (x >= 5 && x <= 6) || (y >= 4 && y <= 5) ? yellow : RGB(0, 100, 180);
    case KID_FLAG_DK: return (x >= 5 && x <= 6) || (y >= 4 && y <= 5) ? white : red;
    case KID_FLAG_NO:
        if ((x >= 5 && x <= 6) || (y >= 4 && y <= 5)) return blue;
        return (x >= 4 && x <= 7) || (y >= 3 && y <= 6) ? white : red;
    case KID_FLAG_JP: return dx * dx + dy * dy <= 40 ? red : white;
    case KID_FLAG_RU: return y < 3 ? white : y < 7 ? blue : red;
    default: return white;
    }
}

/* a hearted song's heart (FAVORITES), at the top left of its picture: 9 x 8, at twice the size */
#define KID_HEART_X 2
#define KID_HEART_Y ((int32_t)KID_BAND_Y + 2)
static int32_t kid_heart_px(int32_t x, int32_t y)
{
    static const char *const H[8] = {".##...##.", "#ww#.#rr#", "#wrr#rrr#", "#rrrrrrr#", ".#rrrrr#.", "..#rrr#..",
                                     "...#r#...", "....#...."};
    char c;
    x = (x - KID_HEART_X) / 2;
    y = (y - KID_HEART_Y) / 2;
    if (x < 0 || y < 0 || x > 8 || y > 7)
        return -1;
    c = H[y][x];
    return c == '#' ? KID_INK : c == 'r' ? RGB(236, 52, 96) : c == 'w' ? RGB(255, 190, 210) : -1;
}

static uint16_t kid_band_px(int32_t x, int32_t y)
{
    int k;
    if (kf.heart && x < KID_HEART_X + 18 && y < KID_HEART_Y + 16 && (k = kid_heart_px(x, y)) >= 0)
        return (uint16_t)k;
    if (kf.flag && x >= KID_FLAG_X && x < KID_FLAG_X + 18 && y >= KID_FLAG_Y && y < KID_FLAG_Y + 12)
        return x == KID_FLAG_X || x == KID_FLAG_X + 17 || y == KID_FLAG_Y || y == KID_FLAG_Y + 11
                   ? KID_INK : kid_flag_px(kf.flag, x - KID_FLAG_X - 1, y - KID_FLAG_Y - 1);
    if (kf.batt >= 0 && x >= KID_BAT_X && y < KID_BAT_Y + KID_BAT_H && (k = kid_batt_px(x, y)) >= 0)
        return (uint16_t)k;                                       /* (LOW BATTERY) */
    if (kf.icon >= 0 && x >= 6 && x < 54 && y >= (int32_t)KID_BAND_Y + 5 && y < (int32_t)KID_BAND_Y + 53) {
        uint32_t ix = (uint32_t)(x - 6), iy = (uint32_t)(y - ((int32_t)KID_BAND_Y + 5)), b;   /* the mode's picture */
        b = kid_row(KID_ICON_ART + (uint32_t)kf.icon % KID_ICON_N, iy)[ix];
        if (b)
            return KID_ICON_PAL[kf.icon % KID_ICON_N][b];
    }
    if (kf.pic >= 0 && x >= 6 && x < 54 && y >= (int32_t)KID_BAND_Y + 5 && y < (int32_t)KID_BAND_Y + 53) {
        uint32_t ix = (uint32_t)(x - 6), iy = (uint32_t)(y - ((int32_t)KID_BAND_Y + 5)), b;   /* the song's friend */
        b = kid_row((uint32_t)kf.pic, iy)[ix];
        if (b)
            return kid_pal(kf.pic)[b];
    }
    if (kw.on && kf.band == KB_NAME && x < 56 && y >= (int32_t)KID_BAND_Y + 5) {    /* WRITE: the stamp friend */
        int32_t p = kl.on ? kl_mouse(x - 4, y - ((int32_t)KID_BAND_Y + 6)) : kw_sprite(kw.band[kw.stamp % 3u], x - 4, y - ((int32_t)KID_BAND_Y + 6), 48);
        if (p >= 0)
            return (uint16_t)p;
    }
    k = kid_text_at(&kf.bt, x, y, kf.ol);
    if (!k && kf.bt2.sc)
        k = kid_text_at(&kf.bt2, x, y, kf.ol);
    if (k == 1 && kf.band == KB_CHORD && kid_text_at(&kf.bt, x, y, kf.ol) == 1)   /* (a chord: each letter its colour) */
        return kf.ccol[((x - kf.bt.x) / (KID_ADV * kf.bt.sc)) % 16];
    if (k)
        return k == 1 ? kf.ink : KID_INK;
    if (kf.meter >= 0 && y >= (int32_t)KID_BAND_Y + 38) {         /* the meter: 8 dots */
        int32_t i = (x - 28) / 24, dx = (x - 28) % 24 - 12, dy = y - ((int32_t)KID_BAND_Y + 46), d = dx * dx + dy * dy;
        if (x >= 28 && i < 8 && d <= 49)
            return d >= 30 ? KID_INK : i < kf.meter ? KID_RAINBOW[i % 7] : KID_WHITE;
    }
    if (y < (int32_t)KID_BAND_Y + 3)
        return KID_INK;
    if (y < (int32_t)KID_BAND_Y + 7)
        return kf.bg2;
    return kf.bg;
}

/* the street (an idea from home: a street like a famous one on children's TV, and all the monster friends): two brick
 * houses, one with a stoop, a lamp post and a trash can on the sidewalk, and the monsters at home in the windows, on
 * the stoop and Grouch in the can (Fairy Monster and Slimy next door). The friend being played is out on the
 * sidewalk, so its spot is empty. At night the windows and the lamp light up */
static int32_t kid_street_who(uint32_t fr, int32_t x, int32_t y, int32_t x0, int32_t y0, int32_t sz)
{
    if (kid_art(fr) == kid_art(kid.fr))
        return -1;
    return kw_sprite(fr, x - x0, y - y0, sz);
}

static int32_t kid_street_px(int32_t x, int32_t y)
{
    static const int16_t WIN[6][3] = {   /* windows: left, top, who (a friend, -1 none) */
        {8, 62, 10}, {44, 62, -1}, {80, 62, 22}, {132, 84, 23}, {168, 84, 67}, {200, 84, 9}};   /* (23 SLIMY, 67 FAIRY MONSTER) */
    uint32_t t = kf.t, nt = kid.night * 20u, i;
    int32_t c, bob = KID_SIN[(t / 70u) & 31u] * 2 / 127, lit = kid.night >= 4u;
    uint16_t dusk = RGB(24, 20, 56);
    if (x >= 225 && x <= 230 && y >= 64 && y < 182)               /* the lamp post */
        return kid_mix(x == 225 ? RGB(70, 120, 90) : RGB(40, 84, 62), dusk, nt);
    if (x >= 221 && x <= 234 && y >= 174 && y < 184)
        return kid_mix(RGB(40, 84, 62), dusk, nt);
    if (y >= 48 && y < 64 && x >= 220 && x <= 235) {              /* .. its lantern */
        int32_t dx = x - 227 < 0 ? 227 - x : x - 227;
        if (y < 52)
            return dx <= (y - 46) * 2 ? kid_mix(RGB(40, 84, 62), dusk, nt) : -1;
        if (y >= 61 || dx >= 6)
            return kid_mix(RGB(40, 84, 62), dusk, nt);
        return lit ? RGB(255, 236, 150) : RGB(220, 232, 236);
    }
    if (kid_art(69) != kid_art(kid.fr)) {                        /* GROUCH in its can (its picture has it), bobbing */
        if (x >= 166 && x < 206 && y >= 140 && (c = kid_street_who(69, x, y, 167, 146 + (bob > 0), 36)) >= 0)
            return c;
    } else if (x >= 174 && x <= 198 && y >= 154 && y < 182) {    /* .. or, while GROUCH is the friend, its can, empty */
        if (y < 158)
            return kid_mix(RGB(118, 124, 132), dusk, nt);
        return kid_mix((x - 174) % 5 == 0 ? RGB(128, 134, 142) : RGB(168, 174, 180), dusk, nt);
    } else if (y >= 150 && y < 154 && x >= 171 && x <= 201) {    /* .. its lid on */
        return kid_mix(y == 150 ? RGB(186, 192, 198) : RGB(140, 146, 154), dusk, nt);
    } else if (y >= 147 && y < 150 && x >= 183 && x <= 189) {
        return kid_mix(RGB(118, 124, 132), dusk, nt);
    }
    if ((c = kid_street_who(7, x, y, 21, 126, 26)) >= 0)          /* GOOBERT in the doorway, GOO on the steps */
        return c;
    if ((c = kid_street_who(6, x, y, 50, 147 + (bob > 0), 22)) >= 0)
        return c;
    if (y >= 136 && y < 168) {                                    /* the stoop's rails */
        int32_t lx = 16 - (y - 136) * 12 / 32, rx = 52 + (y - 136) * 12 / 32;
        if ((x >= lx - 1 && x <= lx) || (x >= rx && x <= rx + 1))
            return kid_mix(RGB(44, 38, 50), dusk, nt);
    }
    if (y >= 152 && y < 168) {                                    /* .. and its steps */
        int32_t k = (y - 152) / 4;
        if (x >= 18 - k * 3 && x <= 50 + k * 3)
            return kid_mix((y - 152) % 4 == 0 ? RGB(196, 134, 100) : RGB(146, 92, 70), dusk, nt);
    }
    if (y >= 168) {                                               /* the sidewalk */
        if (y >= 181)
            return kid_mix(RGB(150, 148, 142), dusk, nt);
        return kid_mix(y == 168 || x % 40 == 0 ? RGB(168, 166, 158) : RGB(208, 206, 198), dusk, nt);
    }
    for (i = 0; i < 6; i++) {                                     /* the windows */
        int32_t wx = WIN[i][0], wy = WIN[i][1], dx = x - wx, dy = y - wy;
        if (dx < 0 || dx >= 24 || dy < 0 || dy >= 30)
            continue;
        if (dx < 2 || dx >= 22 || dy < 2 || dy >= 26 || dx == 11 || dx == 12)
            return kid_mix(dy >= 26 ? RGB(236, 226, 200) : RGB(250, 242, 220), dusk, nt / 2u);
        if (WIN[i][2] >= 0 && (c = kid_street_who((uint32_t)WIN[i][2], x, y, wx - 1, wy + 5 + bob * (i == 2 ? -1 : 1), 26)) >= 0)
            return c;
        if (lit)
            return kid_mix(RGB(255, 214, 110), RGB(255, 170, 70), (uint32_t)dy * 8u);
        return dy - dx > 2 && dy - dx < 6 ? RGB(170, 200, 236) : kid_mix(RGB(96, 140, 200), RGB(70, 104, 170), (uint32_t)dy * 8u);
    }
    if (x >= 20 && x <= 48 && y >= 112 && y < 152) {              /* the door, round at the top, and its light */
        int32_t dx = x - 34, dy = y - 126;
        if (y >= 126 || dx * dx + dy * dy <= 14 * 14) {
            if (y < 126 && dx * dx + dy * dy >= 10 * 10)
                return kid_mix(RGB(250, 242, 220), dusk, nt / 2u);
            if (y < 126)
                return lit ? RGB(255, 214, 110) : RGB(120, 160, 210);
            if (x < 22 || x > 46)
                return kid_mix(RGB(250, 242, 220), dusk, nt / 2u);
            if (x == 42 && y == 140)
                return RGB(255, 210, 60);
            return kid_mix(x == 34 || (y - 126) % 12 == 0 ? RGB(28, 86, 62) : RGB(40, 118, 84), dusk, nt);
        }
    }
    {                                                             /* the houses: brick, a stone trim at the top */
        int32_t top = x < 118 ? 52 : 72, row;
        uint16_t b, m;
        if (y < top)
            return -1;
        if (y < top + 6)
            return kid_mix(y == top + 5 ? RGB(150, 120, 96) : RGB(222, 200, 170), dusk, nt);
        row = (y - top) / 5;
        b = x < 118 ? RGB(150, 88, 70) : RGB(204, 116, 78);
        m = x < 118 ? RGB(126, 72, 58) : RGB(176, 94, 64);
        if (x == 117 || x == 118)
            return kid_mix(RGB(96, 58, 48), dusk, nt);
        return kid_mix((y - top) % 5 == 0 || (x + (row & 1) * 6) % 12 == 0 ? m : b, dusk, nt);
    }
}

static int32_t kid_scene_px(uint32_t scene, int32_t x, int32_t y)   /* the scene's decoration, -1 none */
{
    uint32_t t = kf.t, h;
    switch (scene) {
    case KS_RAINBOW: {
        int32_t dx = x - 120, dy = y - 236, d = dx * dx + dy * dy, i;
        if (d >= 208 * 208 || d < 136 * 136)
            break;
        for (i = 0; i < 6; i++)
            if (d >= (208 - 12 * (i + 1)) * (208 - 12 * (i + 1)))
                return kid_mix(KID_RAINBOW[i], kf.sky[y], 70u + kid.night * 14u);
        break;
    }
    case KS_STARS: {
        int32_t cx = x / 24, cy = y / 24, sx, sy, dx, dy, r;
        h = kid_hash((uint32_t)cx, (uint32_t)cy);
        if ((h & 3u) == 0u)
            break;
        sx = cx * 24 + 4 + (int32_t)((h >> 4) % 16u);
        sy = cy * 24 + 4 + (int32_t)((h >> 8) % 16u);
        dx = x - sx < 0 ? sx - x : x - sx;
        dy = y - sy < 0 ? sy - y : y - sy;
        r = 1 + (int32_t)((h >> 12) & 1u) + (((h >> 16) + t / 260u) % 4u == 0u);
        if ((dx == 0 && dy <= r) || (dy == 0 && dx <= r))
            return (h >> 14) % 3u == 0u ? RGB(255, 236, 120) : (h >> 14) % 3u == 1u ? RGB(255, 190, 230) : KID_WHITE;
        break;
    }
    case KS_HEARTS: {
        static const uint16_t HEART[8] = {0x0C6, 0x1EF, 0x1FF, 0x1FF, 0x0FE, 0x07C, 0x038, 0x010};
        int32_t yy = y + (int32_t)(t / 45u), cx = x / 30, cy = yy / 30, sc, hx, hy;
        h = kid_hash((uint32_t)cx + 7u, (uint32_t)cy);
        if ((h & 3u) == 0u)
            break;
        sc = 1 + (int32_t)((h >> 9) & 1u);
        hx = (x - cx * 30 - (int32_t)(h % 12u)) / sc;
        hy = (yy - cy * 30 - (int32_t)((h >> 5) % 12u)) / sc;
        if (x - cx * 30 - (int32_t)(h % 12u) >= 0 && yy - cy * 30 - (int32_t)((h >> 5) % 12u) >= 0 && hx < 9 && hy < 8 &&
            ((HEART[hy] >> (8 - hx)) & 1u))
            return (h >> 12) % 3u == 0u ? RGB(236, 64, 150) : (h >> 12) % 3u == 1u ? RGB(255, 120, 170) : RGB(236, 52, 80);
        break;
    }
    case KS_BUBBLES: {
        int32_t yy = y + (int32_t)(t / 35u), cx = x / 32, cy = yy / 32, r, bx, by, d;
        h = kid_hash((uint32_t)cx + 13u, (uint32_t)cy);
        if ((h & 3u) == 0u)
            break;
        r = 3 + (int32_t)(h % 6u);
        bx = cx * 32 + 9 + (int32_t)((h >> 4) % 14u) + KID_SIN[(cy * 5 + (int32_t)(t / 90u)) & 31] * 3 / 127;
        by = cy * 32 + 9 + (int32_t)((h >> 8) % 14u);
        d = (x - bx) * (x - bx) + (yy - by) * (yy - by);
        if (d <= r * r + r && d >= (r - 1) * (r - 1))
            return RGB(255, 255, 255);
        if (d < (r - 1) * (r - 1))
            return (x - bx == -r / 2 && yy - by == -r / 2) ? KID_WHITE : kid_mix(kf.sky[y], RGB(200, 240, 255), 90u);
        break;
    }
    case KS_FLOWERS: {
        int32_t hy = 146 + KID_SIN[(x / 8) & 31] * 8 / 127, cx, fx, fy, dx, dy;
        if (y >= hy)
            return y < hy + 3 ? RGB(56, 156, 66) : kid_mix(RGB(110, 210, 90), RGB(70, 170, 70), (uint32_t)(y - hy) * 6u);
        cx = x / 26;
        h = kid_hash((uint32_t)cx + 31u, 5u);
        fx = cx * 26 + 13;
        fy = 146 + KID_SIN[(fx / 8) & 31] * 8 / 127 - 8 - (int32_t)(h % 10u);
        dx = x - fx;
        dy = y - fy;
        if (dx * dx + dy * dy <= 4)
            return RGB(255, 216, 46);
        if ((dx - 3) * (dx - 3) + dy * dy <= 5 || (dx + 3) * (dx + 3) + dy * dy <= 5 || dx * dx + (dy - 3) * (dy - 3) <= 5 ||
            dx * dx + (dy + 3) * (dy + 3) <= 5)
            return KID_RAINBOW[(h >> 8) % 7u == 2u ? 6u : (h >> 8) % 7u];
        if (dx == 0 && dy > 0 && dy < 14)
            return RGB(36, 130, 64);
        break;
    }
    case KS_CLOUDS: {                                             /* puffy clouds, drifting by */
        int32_t xx = x + (int32_t)(t / 70u), cx = xx / 96, cy = y / 56, bx, by, k;
        if (y >= 150)
            break;
        h = kid_hash((uint32_t)cx + 41u, (uint32_t)cy);
        if ((h & 3u) == 0u)
            break;
        bx = cx * 96 + 30 + (int32_t)(h % 30u);
        by = cy * 56 + 24 + (int32_t)((h >> 6) % 14u);
        for (k = -1; k <= 1; k++) {                               /* three puffs and a flat bottom */
            int32_t r = k ? 11 : 15, dx = xx - (bx + k * 15), dy = y - (by - (k ? 0 : 5));
            if (dx * dx + dy * dy <= r * r && y <= by + 8)
                return y >= by + 5 ? kid_mix(KID_WHITE, kf.sky[y], 70u) : KID_WHITE;
        }
        break;
    }
    case KS_SNOW: {                                               /* snowy hills, little pines, and falling snow */
        int32_t hy = 150 + KID_SIN[((x + 20) / 9) & 31] * 7 / 127, yy, cx, cy, fx, fy, dx, dy, tx;
        cx = x / 44;                                              /* a pine on some of the hills */
        h = kid_hash((uint32_t)cx + 53u, 9u);
        tx = cx * 44 + 10 + (int32_t)(h % 24u);
        if ((h >> 5) % 3u != 0u) {
            int32_t ty = 150 + KID_SIN[((tx + 20) / 9) & 31] * 7 / 127, top = ty - 30, w;
            if (y >= top && y < ty - 4) {
                w = (y - top) * 9 / 26 + ((y - top) % 9) / 2;
                if (x - tx <= w && tx - x <= w)
                    return y < top + 6 || (y - top) % 9 == 0 ? KID_WHITE : RGB(36, 130, 64);
            }
            if (y >= ty - 4 && y < ty + 2 && x - tx <= 1 && tx - x <= 1)
                return RGB(120, 76, 40);
        }
        if (y >= hy)
            return y < hy + 2 ? RGB(186, 210, 240) : kid_mix(KID_WHITE, RGB(200, 222, 248), (uint32_t)(y - hy) * 5u);
        yy = y - (int32_t)(t / 38u) + (1 << 26);                  /* the flakes fall: the field moves down */
        cx = x / 22;
        cy = yy / 22;
        h = kid_hash((uint32_t)cx + 61u, (uint32_t)cy);
        if ((h & 1u) == 0u)
            break;
        fx = cx * 22 + 4 + (int32_t)(h % 14u) + KID_SIN[(cy * 7 + (int32_t)(t / 110u)) & 31] * 3 / 127;
        fy = cy * 22 + 4 + (int32_t)((h >> 5) % 14u);
        dx = x - fx < 0 ? fx - x : x - fx;
        dy = yy - fy < 0 ? fy - yy : yy - fy;
        if ((h >> 10) & 1u ? (dx + dy <= 1) : ((dx == 0 && dy <= 2) || (dy == 0 && dx <= 2) || (dx == dy && dx == 1)))
            return KID_WHITE;
        break;
    }
    case KS_LEAVES: {                                             /* autumn hills, and leaves drifting down */
        static const uint8_t LEAF[7] = {0x08, 0x1C, 0x3E, 0x7F, 0x3E, 0x1C, 0x08};
        static const uint16_t LC[4] = {RGB(236, 92, 36), RGB(255, 176, 30), RGB(200, 52, 40), RGB(170, 110, 40)};
        int32_t hy = 152 + KID_SIN[((x + 60) / 8) & 31] * 6 / 127, yy, cx, cy, lx, ly;
        if (y >= hy)
            return y < hy + 3 ? RGB(150, 120, 40) : kid_mix(RGB(206, 170, 70), RGB(150, 140, 60), (uint32_t)(y - hy) * 6u);
        yy = y - (int32_t)(t / 30u) + (1 << 26);                  /* (twice size: a leaf is 14 x 18) */
        lx = x + KID_SIN[((yy / 40) * 5 + (int32_t)(t / 140u)) & 31] * 6 / 127 + 40;   /* (swaying as it falls) */
        cx = lx / 40;
        cy = yy / 40;
        h = kid_hash((uint32_t)cx + 71u, (uint32_t)cy);
        if ((h & 3u) == 0u)
            break;
        lx = (lx - cx * 40 - 4 - (int32_t)(h % 20u)) >> 1;
        ly = (yy - cy * 40 - 4 - (int32_t)((h >> 5) % 18u)) >> 1;
        if (lx >= 0 && lx < 7 && ly >= 0 && ly < 9) {
            if (ly >= 7)                                           /* the stem */
                return lx == 3 ? RGB(120, 76, 40) : -1;
            if ((LEAF[ly] >> (6 - lx)) & 1u)
                return lx == 3 && ly >= 2 ? kid_mix(LC[(h >> 9) & 3u], RGB(0, 0, 0), 50u) : LC[(h >> 9) & 3u];
        }
        break;
    }
    case KS_DESERT: {                                             /* mesas far off, dunes, and cacti */
        int32_t dy0 = 156 + KID_SIN[((x + 40) / 10) & 31] * 6 / 127, cx, tx, ty, dx, ry;
        cx = x / 70;                                              /* a cactus on some of the dunes */
        h = kid_hash((uint32_t)cx + 83u, 3u);
        tx = cx * 70 + 14 + (int32_t)(h % 40u);
        ty = 156 + KID_SIN[((tx + 40) / 10) & 31] * 6 / 127;
        if ((h >> 6) % 3u != 0u) {
            dx = x - tx;
            ry = ty - y;
            if ((dx >= -3 && dx <= 3 && ry >= 0 && ry < 34) ||                        /* the trunk, two arms */
                (dx >= -11 && dx <= -8 && ry >= 14 && ry < 26) || (dx >= -11 && dx <= -3 && ry >= 14 && ry < 17) ||
                (dx >= 8 && dx <= 11 && ry >= 18 && ry < 28) || (dx >= 3 && dx <= 11 && ry >= 18 && ry < 21))
                return dx == -1 || dx == 2 || dx == -10 || dx == 10 ? RGB(46, 140, 70) : RGB(70, 180, 90);
            if (dx * dx + (ry - 34) * (ry - 34) <= 9 && ry >= 34)
                return RGB(70, 180, 90);
        }
        if (y >= dy0)
            return y < dy0 + 2 ? RGB(214, 150, 70) : kid_mix(RGB(250, 200, 110), RGB(232, 170, 90), (uint32_t)(y - dy0) * 6u);
        cx = x / 120;                                             /* the mesas: flat tops, steep sides */
        h = kid_hash((uint32_t)cx + 97u, 1u);
        {
            int32_t mx = cx * 120 + 20 + (int32_t)(h % 40u), mw = 22 + (int32_t)((h >> 6) % 20u), mt = 112 + (int32_t)((h >> 11) % 18u);
            int32_t side = (y - mt) / 2;
            if (y >= mt && x >= mx - side && x <= mx + mw + side)
                return kid_mix(RGB(206, 110, 80), kf.sky[y], 60u + kid.night * 12u);
        }
        break;
    }
    case KS_STREET:
        return kid_street_px(x, y);
    case KS_SEA: {                                                /* underwater: light from above, bubbles, seaweed, a sandy floor */
        int32_t fl = 170 + KID_SIN[((x + 10) / 11) & 31] * 4 / 127, cx, cy, sx, sh, sw, yy, r, bx, by, d;
        uint32_t nt = kid.night * 18u;
        if (y >= fl)
            return kid_mix(y < fl + 3 ? RGB(240, 218, 150) : kid_mix(RGB(228, 202, 142), RGB(170, 146, 98), (uint32_t)(y - fl) * 8u),
                           RGB(8, 14, 50), nt);
        cx = x / 34;                                              /* seaweed on some of the floor, swaying */
        h = kid_hash((uint32_t)cx + 83u, 5u);
        sx = cx * 34 + 8 + (int32_t)(h % 18u);
        sh = 22 + (int32_t)((h >> 6) % 26u);
        if ((h >> 3) % 3u != 0u && y > fl - sh) {
            sw = sx + KID_SIN[(((fl - y) / 5) * 3 + (int32_t)(t / 110u) + cx * 5) & 31] * 3 / 127;
            if (x - sw <= 2 && sw - x <= 2)
                return kid_mix(x == sw ? RGB(36, 150, 80) : RGB(60, 190, 100), RGB(8, 14, 50), nt);
        }
        yy = y + (int32_t)(t / 40u);                              /* bubbles rise: the field moves up */
        cx = x / 38;
        cy = yy / 38;
        h = kid_hash((uint32_t)cx + 89u, (uint32_t)cy);
        if ((h & 3u) != 0u) {
            r = 2 + (int32_t)(h % 4u);
            bx = cx * 38 + 8 + (int32_t)((h >> 4) % 20u) + KID_SIN[(cy * 5 + (int32_t)(t / 100u)) & 31] * 3 / 127;
            by = cy * 38 + 8 + (int32_t)((h >> 8) % 20u);
            d = (x - bx) * (x - bx) + (yy - by) * (yy - by);
            if (d <= r * r + r && d >= (r - 1) * (r - 1))
                return KID_WHITE;
        }
        if ((x + y / 3 + (int32_t)(t / 90u)) % 64 < 6)            /* light rays from the surface */
            return kid_mix(kf.sky[y], KID_WHITE, 36u);
        break;
    }
    case KS_RAIN: {                                               /* a grey sky, rain, ripples in the puddles */
        int32_t yy = y - (int32_t)(t / 5u) + (1 << 26), xs = x + yy / 5, cx = xs / 11, cy = yy / 40, px, py, bx, by, ph, d, R;
        if (y >= 168) {
            cx = x / 60;
            h = kid_hash((uint32_t)cx + 101u, 7u);
            bx = cx * 60 + 12 + (int32_t)(h % 36u);
            by = 173 + (int32_t)((h >> 6) % 7u);
            ph = (int32_t)((t / 70u + (h >> 12)) % 14u);
            R = ph + 2;
            d = (x - bx) * (x - bx) + (y - by) * (y - by) * 9;
            if (d >= R * R - R * 2 && d <= R * R + R * 2 && ph < 12)
                return kid_mix(kf.sky[y], KID_WHITE, 200u - (uint32_t)ph * 12u);
            break;
        }
        h = kid_hash((uint32_t)cx + 91u, (uint32_t)cy);
        if (h % 3u == 0u)
            break;
        px = xs - cx * 11 - (int32_t)(h % 9u);
        py = yy - cy * 40 - (int32_t)((h >> 5) % 36u);
        if (px == 0 && py >= 0 && py < 5)
            return kid_mix(kf.sky[y], RGB(200, 224, 255), 170u);
        break;
    }
    case KS_FIREWORKS: {                                          /* bursts of sparks, one in each cell in turn, a few stars */
        static const int8_t DIR[12][2] = {{16, 0}, {14, 8}, {8, 14}, {0, 16}, {-8, 14}, {-14, 8},
                                          {-16, 0}, {-14, -8}, {-8, -14}, {0, -16}, {8, -14}, {14, -8}};
        int32_t cx = x / 120, cy = y / 96, bx, by, ph, R, fall, k, dx, dy;
        h = kid_hash((uint32_t)cx + 111u, (uint32_t)cy);
        bx = cx * 120 + 38 + (int32_t)(h % 44u);
        by = cy * 96 + 36 + (int32_t)((h >> 6) % 28u);
        ph = (int32_t)((t + (h >> 12) % 2200u) % 2200u);
        if (ph < 1700) {
            R = 4 + ph * 32 / 1700;
            fall = ph > 1000 ? (ph - 1000) * (ph - 1000) / 18000 : 0;
            dx = x - bx;
            dy = y - by - fall;
            if (dx <= R + 2 && -dx <= R + 2 && dy <= R + 2 && -dy <= R + 2) {
                for (k = 0; k < 12; k++) {
                    int32_t ex = dx - DIR[k][0] * R / 16, ey = dy - DIR[k][1] * R / 16;
                    if (ex >= -1 && ex <= 1 && ey >= -1 && ey <= 1)
                        return kid_mix(KID_RAINBOW[(h >> 17) % 6u], kf.sky[y], ph > 1000 ? 60u + (uint32_t)(ph - 1000) / 4u : 0u);
                    ex = dx - DIR[k][0] * R * 5 / 128;                                     /* an inner ring, paler */
                    ey = dy - DIR[k][1] * R * 5 / 128;
                    if (ex == 0 && ey == 0 && ph < 1300)
                        return kid_mix(KID_WHITE, kf.sky[y], ph > 800 ? (uint32_t)(ph - 800) / 3u : 0u);
                }
            }
        }
        if ((kid_hash((uint32_t)x, (uint32_t)y) & 255u) == 0u && (kid_hash((uint32_t)x / 7u, (uint32_t)y / 7u) + t / 400u) % 3u)
            return KID_WHITE;
        break;
    }
    case KS_AURORA: {                                             /* northern lights: green and violet ribbons, waving, over stars */
        int32_t w1 = KID_SIN[((x / 9) + (int32_t)(t / 170u)) & 31], w2 = KID_SIN[((x / 6) - (int32_t)(t / 230u) + 9) & 31];
        int32_t d1 = y - (62 + w1 * 20 / 127), d2 = y - (104 + w2 * 16 / 127), a;
        if (d1 >= -3 && d1 < 44) {
            a = d1 < 0 ? 120 + d1 * 30 : 200 - d1 * 4;
            a = a * (10 + (int32_t)(kid_hash((uint32_t)x / 3u, 17u) & 7u)) / 17;
            return kid_mix(kf.sky[y], RGB(70, 240, 150), a > 0 ? (uint32_t)a : 0u);
        }
        if (d2 >= -3 && d2 < 36) {
            a = d2 < 0 ? 100 + d2 * 30 : 160 - d2 * 4;
            a = a * (10 + (int32_t)(kid_hash((uint32_t)x / 3u, 29u) & 7u)) / 17;
            return kid_mix(kf.sky[y], RGB(170, 110, 255), a > 0 ? (uint32_t)a : 0u);
        }
        if ((kid_hash((uint32_t)x, (uint32_t)y) & 127u) == 0u && (kid_hash((uint32_t)x / 5u, (uint32_t)y / 5u) + t / 500u) % 4u)
            return KID_WHITE;
        break;
    }
    default:
        break;
    }
    return -1;
}

static int32_t kid_confetti(int32_t x, int32_t y, uint32_t speed, uint32_t salt)
{
    int32_t yy = y - (int32_t)(kf.t / speed), cx = x / 14, cy = (yy + 1400) / 14, px, py;
    uint32_t h = kid_hash((uint32_t)cx + salt, (uint32_t)cy);
    if ((h & 1u) == 0u)
        return -1;
    px = x - cx * 14 - (int32_t)(h % 10u);
    py = yy + 1400 - cy * 14 - (int32_t)((h >> 4) % 10u);
    if ((h >> 7) & 1u ? (px >= 0 && px < 4 && py >= 0 && py < 2) : (px >= 0 && px < 2 && py >= 0 && py < 4))
        return KID_RAINBOW[(h >> 8) % 7u];
    return -1;
}

/* the shimmer: a band of light runs slowly across the peacock's tail and the Queen Butterfly's sparkles, over the
 * colours only they have (KID_SHIMMER, a palette mask a picture, tools/gen_kid_art.py), so the eye-spots and the
 * sparkles glint as it goes (a request: shimmer and grandeur) */
static uint16_t kid_shimmer(uint16_t c, int32_t x, int32_t y)
{
    int32_t w = KID_SIN[(uint32_t)((x + 2 * y) / 5 - (int32_t)(kf.t / 60u)) & 31u];
    return w > 80 ? kid_mix(c, KID_WHITE, (uint32_t)(w - 80) * 4u) : c;
}

/* a friend's face at art pixel (rx, ry): its eyelids while it blinks (the face's own colour, a dark line across), its
 * open mouth while it sings (dark, a pink tongue when wide); -1: the picture's own pixel there */
static int32_t kid_face_px(const kid_inst_t *in, int32_t rx, int32_t ry)
{
    uint32_t i, a = in->art, m;
    if (kf.blink)
        for (i = 0; i < 4u; i++) {
            uint32_t e = kid_eyes(a)[i];
            int32_t ex, ey, ax, ay, dx, dy;
            if (!e)
                break;
            ex = (int32_t)(e & 63u);
            ey = (int32_t)((e >> 6) & 63u);
            ax = 2 * (int32_t)((e >> 12) & 7u) + 1;
            ay = 2 * (int32_t)((e >> 15) & 7u) + 1;
            dx = 2 * (rx - ex);
            dy = 2 * (ry - ey);
            if (dx * dx * ay * ay + dy * dy * ax * ax <= ax * ax * ay * ay)
                return ry == ey + 1 && dx > 2 - ax && dx < ax - 2 ? KID_INK : in->pal[(e >> 18) & 15u];
        }
    else if (kf.look)                                             /* glancing: what is inside each eye, a pixel over */
        for (i = 0; i < 4u; i++) {
            uint32_t e = kid_eyes(a)[i], b;
            int32_t ex, ey, ax, ay, dy, lk = in->flip ? -kf.look : kf.look, d0, d1;
            if (!e)
                break;
            ex = (int32_t)(e & 63u);
            ey = (int32_t)((e >> 6) & 63u);
            ax = 2 * (int32_t)((e >> 12) & 7u) - 1;               /* (inside its rim) */
            ay = 2 * (int32_t)((e >> 15) & 7u) - 1;
            if (ax < 1 || ay < 1)
                continue;
            dy = 2 * (ry - ey);
            d0 = 2 * (rx - ex);
            d1 = 2 * (rx - lk - ex);
            if (d0 * d0 * ay * ay + dy * dy * ax * ax <= ax * ax * ay * ay) {
                if (d1 * d1 * ay * ay + dy * dy * ax * ax > ax * ax * ay * ay)
                    return -1;                                    /* (its edge as it is) */
                b = kid_row(a, (uint32_t)ry)[rx - lk];
                return b ? in->pal[b] : -1;
            }
        }
    if (kf.mouth && (m = kid_mouth(a)) != 0u) {
        int32_t mx = (int32_t)(m & 63u), my = (int32_t)((m >> 6) & 63u), o = kf.mouth * ((m >> 15) ? 2 : 1);   /* (big:
                                                                  * twice as far, over a mouth drawn open) */
        int32_t ax = 2 * (int32_t)((m >> 12) & 7u) - 1, ay = o + 1, dx = 2 * (rx - mx), dy = 2 * ry - (2 * my + o);
        if (dx * dx * ay * ay + dy * dy * ax * ax <= ax * ax * ay * ay)
            return o >= 3 && (ry - my) * 3 >= o * 2 ? RGB(236, 84, 130) : RGB(60, 18, 36);
    }
    return -1;
}

/* MANGO's tail, behind its body (the picture has none): a short thick stroke from its back, up at rest and swung from
 * side to side while it sings (kf.wag). Its coat's colour with the ink round it, or -1 */
static int32_t kid_tail_px(int32_t rx, int32_t ry)
{
    static const int8_t TIP[3][2] = {{5, -8}, {9, -4}, {0, -9}};
    int32_t bx = 33, by = 35, tx = TIP[kf.wag % 3u][0], ty = TIP[kf.wag % 3u][1];
    int32_t px = rx - bx, py = ry - by, ll = tx * tx + ty * ty, t = px * tx + py * ty, dx, dy, d2;
    t = t < 0 ? 0 : t > ll ? ll : t;
    dx = px * ll - t * tx;                                       /* (the distance to the stroke, times its length^2) */
    dy = py * ll - t * ty;
    d2 = (dx * dx + dy * dy) / ll;
    if (d2 <= 2 * ll)
        return RGB(255, 150, 40);
    if (d2 <= 5 * ll)
        return KID_INK;
    return -1;
}

static int32_t kid_friends_px(int32_t x, int32_t y)        /* the friends, front first; -1 none */
{
    uint32_t i;
    for (i = 0; i < kf.n; i++) {
        const kid_inst_t *in = &kf.in[i];
        int32_t up = kf.hat ? KID_HAT_UP * in->h / KID_PW + 6 : 0;   /* a hat may rise above the picture (KID_HAT_UP rows,
                                                                     * and floating up behind a hop: kf.hat_lag) */
        int32_t sy = y - in->y, sx, ry, rx, xo;
        uint32_t b;
        if ((uint32_t)(sy + up) >= (uint32_t)(in->h + up))
            continue;
        ry = sy >= 0 ? sy * in->invy >> 8 : -((-sy * in->invy + 255) >> 8);
        xo = in->wig ? KID_SIN[((uint32_t)ry / 3u + kf.ph) & 31u] * in->wig / 127 : 0;
        sx = x - in->x - xo;
        if ((uint32_t)sx >= (uint32_t)in->w)
            continue;
        rx = sx * in->invx >> 8;
        if (in->flip)
            rx = KID_PW - 1 - rx;
        if (kf.hat) {                                    /* the hat, over the head top (KID_HAT_AT) */
            const uint8_t *at = kid_hat_at(in->art);
            int32_t hw = at[2], hh = KID_HAT_H * hw / KID_HAT_W, cx = in->flip ? KID_PW - 1 - (int32_t)at[0] : (int32_t)at[0];
            int32_t lag = kf.hat_lag * (int32_t)in->invy / 256;   /* (the hop's follow-through, in the picture's pixels) */
            int32_t hx = rx - (cx - hw / 2), hy = ry - lag - ((int32_t)at[1] - hh);
            if ((uint32_t)hx < (uint32_t)hw && (uint32_t)hy < (uint32_t)hh) {
                uint32_t hb;
                hx = hx * KID_HAT_W / hw;
                hy = hy * KID_HAT_W / hw;
                hb = KID_HAT_PIX[kf.hat - 1u][(uint32_t)(hy * KID_HAT_W + hx) >> 1];
                hb = hx & 1 ? hb & 15u : hb >> 4;
                if (hb)
                    return KID_HAT_PAL[kf.hat - 1u][hb];
            }
        }
        if (ry < 0)
            continue;                                    /* (above the picture: only the hat) */
        if ((kf.blink || kf.mouth || kf.look) && in->pal != kf.ice) {   /* (FREEZE: a still face) */
            int32_t f = kid_face_px(in, rx, ry);
            if (f >= 0)
                return f;
        }
        b = kid_row(in->art, (uint32_t)ry)[rx];
        if (!b && in->art == KID_PIC_MANGO && in->pal != kf.ice) {   /* (behind the picture: MANGO's tail) */
            int32_t t = kid_tail_px(rx, ry);
            if (t >= 0)
                return t;
        }
        if (b && kf.glow && ((kid_glow(in->art) >> b) & 1u) && in->pal != kf.ice)
            return kid_mix(in->pal[b], RGB(255, 250, 214), kf.glow);
        if (b && ((kid_shim_mask(in->art) >> b) & 1u) && in->pal != kf.ice)
            return kid_shimmer(in->pal[b], x, y);                /* (not frozen: FREEZE stills it) */
        if (b)
            return in->pal[b];
    }
    return -1;
}

/* the hello: HI and the name, a letter at a time, each dropping in, then a wave running through them */
static int kid_char_ink(char ch, int32_t cx, int32_t cy, int32_t sc, int32_t x, int32_t y)
{
    int32_t g = kid_glyph_of(ch), gx, gy;
    if (g < 0 || x < cx || y < cy || x >= cx + (KID_ADV - 1) * sc || y >= cy + 7 * sc)
        return 0;
    gx = (x - cx) / sc;
    gy = (y - cy) / sc;
    return (kid_glyph_row(g, gy) >> (KID_ADV - 2 - gx)) & 1;
}

static int32_t kid_hello_line(const char *s, int32_t sc, int32_t top, uint32_t first, int32_t x, int32_t y)
{
    static const int8_t OX[8] = {-1, 1, 0, 0, -1, 1, -1, 1}, OY[8] = {0, 0, -1, 1, -1, -1, 1, 1};
    int32_t n = (int32_t)str_len(s), x0 = (240 - (n * KID_ADV * sc - sc)) / 2, k, o, pass, ol = sc >= 7 ? 3 : 2;
    int32_t ci = x < x0 ? -1 : (x - x0) / (KID_ADV * sc);
    uint32_t t = (kf.t | 1u) - kid.hello_ms;
    for (pass = 0; pass < 2; pass++)                  /* the letters first, then their outlines (under neighbours) */
        for (k = ci - 1; k <= ci + 1; k++) {
            uint32_t i = first + (uint32_t)k, at = i * 160u, d;
            int32_t cx = x0 + k * KID_ADV * sc, cy, w;
            if (k < 0 || k >= n || t < at)
                continue;
            d = t - at;
            w = KID_SIN[((t / 40u) + i * 3u) & 31u];
            cy = top - (d < 300u ? (int32_t)(300u - d) / 2 : 0) - (w > 0 ? w * 7 / 127 : 0);   /* drop in, then wave */
            if (y < cy - ol || y >= cy + 7 * sc + ol)                 /* (most pixels are nowhere near the letter) */
                continue;
            if (!pass && kid_char_ink(s[k], cx, cy, sc, x, y))
                return KID_RAINBOW[i % 7u];
            for (o = 0; pass && o < 8; o++)
                if (kid_char_ink(s[k], cx, cy, sc, x + OX[o] * ol, y + OY[o] * ol))
                    return KID_INK;
        }
    return -1;
}

static const char KID_HI[] = "HI!";          /* the hello without a name (a longer word, in a translation, draws smaller) */
#define KID_HI_W(sc) ((sizeof KID_HI - 1u) * KID_ADV * (sc) - (sc))
#define KID_HI_SC (KID_HI_W(8) <= 228u ? 8 : KID_HI_W(6) <= 228u ? 6 : KID_HI_W(5) <= 228u ? 5 : 4)
static int32_t kid_hello_fit(const char *s, int32_t sc)   /* a longer greeting (a translation) a size smaller, as the name's is */
{
    while (sc > 4 && (int32_t)str_len(s) * KID_ADV * sc - sc > 236)
        sc--;
    return sc;
}

static uint16_t kid_hello_px(int32_t x, int32_t y)
{
    int32_t c;
    if (kid.hello_name[0] ? (c = kid_hello_line("HI", kid_hello_fit("HI", 7), 14, 0u, x, y)) >= 0 ||
                            (c = kid_hello_line(kid.hello_name, kid.hello_sc, 76, 2u, x, y)) >= 0
                          : (c = kid_hello_line(KID_HI, KID_HI_SC, 34 + (8 - KID_HI_SC) * 4, 0u, x, y)) >= 0)
        return (uint16_t)c;
#if BOARD_SMK37
    if (y >= 190 && (c = kid_hello_line("RAINBOW", 3, 196, 3u, x, y)) >= 0)
        return (uint16_t)c;
#endif
    if ((c = kid_confetti(x, y, 14u, 5u)) >= 0)
        return (uint16_t)c;
    if ((c = kid_friends_px(x, y)) >= 0)
        return (uint16_t)c;
    if (y >= KID_GROUND)
        return y < KID_GROUND + 3 ? RGB(56, 156, 66) : RGB(96, 200, 90);
    if ((c = kid_scene_px(KS_RAINBOW, x, y)) >= 0)
        return (uint16_t)c;
    return kf.sky[y];
}

/* a music note rising from a friend with no mouth to sing with (the NOTES): an eighth note, 8 x 9 at twice the size,
 * in its colour, outlined in ink. -1: none here */
static int32_t kid_notes_px(int32_t x, int32_t y)
{
    static const char *const SHAPE[2][9] = {
        {"...##...", "...###..", "...#.##.", "...#..#.", "...#....", ".###....", "####....", "####....", ".##....."},
        {"...#....", "..###...", "#######.", ".#####..", "..###...", ".##.##..", "##...##.", "........", "........"}};
    uint32_t i;
    for (i = 0; i < kf.nt_n; i++) {
        const char *const *NOTE = SHAPE[kf.nt_k[i] % 2u];
        int32_t gx = x - kf.nt_x[i] + 2, gy = y - kf.nt_y[i] + 2, cx, cy, ox, oy;
        if (gx < 0 || gy < 0 || gx >= 20 || gy >= 22)
            continue;
        cx = gx / 2 - 1;
        cy = gy / 2 - 1;
        if (cx >= 0 && cy >= 0 && cx < 8 && cy < 9 && NOTE[cy][cx] == '#')
            return kf.nt_c[i];
        for (oy = -1; oy <= 1; oy++)                              /* (its outline: next to the note) */
            for (ox = -1; ox <= 1; ox++) {
                int32_t ux = cx + ox, uy = cy + oy;
                if (ux >= 0 && uy >= 0 && ux < 8 && uy < 9 && NOTE[uy][ux] == '#')
                    return KID_INK;
            }
    }
    return -1;
}

static uint16_t kid_pic_px(int32_t x, int32_t y)
{
    int32_t c;
    if (kf.nt_n && (c = kid_notes_px(x, y)) >= 0)
        return (uint16_t)c;
    if (kf.party && (c = kid_confetti(x, y, 9u, 77u)) >= 0)
        return (uint16_t)c;
    if (kf.zz_on && (c = kid_text_at(&kf.zz, x, y, 2)) != 0)
        return c == 1 ? KID_WHITE : KID_INK;
    if ((c = kid_friends_px(x, y)) >= 0)
        return (uint16_t)c;
    if (kid.scene >= KS_SEA) {                                    /* (no sun: underwater, in the rain, a night sky) */
    } else if (kid.night >= 3u || kid.scene == KS_RAINBOW || kid.scene == KS_FLOWERS) {   /* the sun or the moon */
        int32_t dx = x - 206, dy = y - 32, d = dx * dx + dy * dy;
        if (kid.night < 5u) {
            int32_t ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
            if (d <= 15 * 15)
                return d >= 13 * 13 ? RGB(255, 150, 30) : kid.night >= 3u ? RGB(255, 150, 60) : RGB(255, 220, 50);
            if (d >= 19 * 19 && d <= 25 * 25 && (ax <= 1 || ay <= 1 || (ax - ay <= 1 && ay - ax <= 1)))
                return RGB(255, 200, 40);
        } else if (d <= 15 * 15 && (dx - 7) * (dx - 7) + (dy + 5) * (dy + 5) > 12 * 12) {
            return RGB(255, 246, 200);
        }
    } else if (kid.scene != KS_STARS) {
        int32_t dx = x - 206, dy = y - 32, d = dx * dx + dy * dy, ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
        if (d <= 15 * 15)
            return d >= 13 * 13 ? RGB(255, 150, 30) : RGB(255, 220, 50);
        if (d >= 19 * 19 && d <= 25 * 25 && (ax <= 1 || ay <= 1 || (ax - ay <= 1 && ay - ax <= 1)))
            return RGB(255, 200, 40);
    }
    if ((c = kid_scene_px(kid.scene, x, y)) >= 0)
        return (uint16_t)c;
    if (kid.scene == KS_CONFETTI && (c = kid_confetti(x, y, 30u, 3u)) >= 0)
        return (uint16_t)c;
    return kf.sky[y];
}

/* the staff: whether it shows, and a signature of what it shows (a change repaints its panel) */
static uint32_t kid_staff_setup(uint32_t now)
{
    static const char *const MARK[5] = {"15MB", "8VB", 0, "8VA", "15MA"};
    uint32_t i, j, sig = 7, pos;
    kf.card = 0;
    kf.rhythm = 0;
    if (kid.help_ms && ((int32_t)(now - kid.help_ms) >= (int32_t)KID_HELP_MS || (int32_t)(kid.key_ms - kid.help_ms) > 0))
        kid.help_ms = 0;                                  /* (the card goes after a while, or at the first key; signed:
                                                           * a frame's now can be a moment before the turn) */
    if (kid.help_ms) {                                    /* ALGORITHM's card: its lines, centred in the panel */
        const char *p = KID_HELP[kid.mode % KM_COUNT];
        kf.card = 1;
        kf.staff = 1;
        kf.card_n = 0;
        while (*p && kf.card_n < 3u) {
            const char *e = p;
            while (*e && *e != '\n')
                e++;
            kf.card_s[kf.card_n] = p;
            kf.card_len[kf.card_n++] = (uint8_t)(e - p);
            p = *e ? e + 1 : e;
        }
        kf.card_y = (int16_t)(KID_ST_Y0 + (KID_ST_Y1 - KID_ST_Y0 - ((int32_t)kf.card_n * 18 - 4)) / 2);
        return 0xCA4D0000u + kid.mode + (kid_art(kid.fr) << 4);   /* (another friend: its colour) */
    }
    if (kid.mode == KM_ECHO && !kw.on) {                  /* ECHO BEAT: its rhythm, written (whatever the STAFF) */
        const char *r = KID_RHYTHM[kid.e_rhythm % KID_NRHYTHMS];
        uint32_t n = 0, total = 0, sounding = kid.e_state == MS_SHOW && kid.e_on ? kid.e_i : 99u;
        int32_t w, x;
        while (r[n] && n + 1u < 8u) {
            kf.rh_dur[n] = (uint8_t)(r[n] - '0');
            total += kf.rh_dur[n++];
        }
        kf.rh_dur[n++] = 2;                               /* (the last: a quarter) */
        total += 2;
        w = 168 / (int32_t)total;                         /* an eighth's width */
        w = w > 28 ? 28 : w;
        x = 56 + (168 - w * (int32_t)total) / 2;
        for (i = 0; i < n; i++) {
            kf.rh_x[i] = (int16_t)(x + 4);
            kf.rh_col[i] = (uint8_t)(i == sounding ? 1u : i < kid.e_taps && kid.e_state == MS_WAIT ? 2u : 0u);
            x += w * kf.rh_dur[i];
            sig = sig * 7u + kf.rh_col[i];
        }
        for (i = 0; i < n; i++)                           /* two eighths side by side: beamed, in pairs from the left */
            kf.rh_beam[i] = 0;
        for (i = 0; i + 1u < n; i++)
            if (kf.rh_dur[i] == 1u && kf.rh_dur[i + 1u] == 1u) {
                kf.rh_beam[i] = 1;
                kf.rh_beam[++i] = 2;
            }
        kf.rh_n = (uint8_t)n;
        kf.rhythm = 1;
        kf.staff = 1;
        kf.stl.sc = 0;
        return 0xEC000000u + sig * 16u + kid.e_rhythm;
    }
    kf.staff = KID_STAFF && kid.st_n && now - kid.st_ms < KID_ST_MS;   /* (the grown-ups' STAFF off: none) */
    if (!kf.staff) {
        kid.st_n = 0;
        return 0;
    }
    {                                                   /* the newest note grows while its keys are held */
        kid_st_t *e = &kid.st[kid.st_n - 1u];
        if (fm1_in.notes & e->keys)
            e->ms = (uint16_t)(now - kid.st_t0 > 60000u ? 60000u : now - kid.st_t0);
    }
    for (i = 0, pos = kid.st_pos0; i < kid.st_n; i++) {
        const kid_st_t *e = &kid.st[i];
        int32_t lo = 99, hi = -99;
        kf.st_ty[i] = (uint8_t)kid_st_type(e->ms);
        kf.st_bar[i] = (uint8_t)((pos + (1u << kf.st_ty[i])) / 16u != pos / 16u);   /* (a note that crosses the bar: the
                                                  * line after it; a toy's staff writes no ties) */
        pos += 1u << kf.st_ty[i];
        sig = sig * 3u + kf.st_bar[i];
        for (j = 0; j < e->n; j++) {
            lo = e->step[j] < lo ? e->step[j] : lo;
            hi = e->step[j] > hi ? e->step[j] : hi;
        }
        kf.st_lo[i] = (int8_t)lo;
        kf.st_hi[i] = (int8_t)hi;
        sig = sig * 31u + e->n + (uint32_t)e->sharp * 7u + (uint32_t)e->flat * 263u + (uint32_t)kf.st_ty[i] * 4099u;
        for (j = 0; j < e->n; j++)
            sig = sig * 31u + (uint8_t)e->step[j];
    }
    kf.stl.s = MARK[clamp(song.octave + 2, 0, 4)];                /* (not in FOLLOW, whose keys stay where they are) */
    kf.stl.sc = kf.stl.s ? 1 : 0;
    kf.stl.x = 31;
    kf.stl.y = song.octave < 0 ? 60 : 8;
    return sig * 5u + (uint32_t)(clamp(song.octave, -2, 2) + 3);
}

static int kid_staff_in(int32_t x, int32_t y, int32_t in, int32_t r)    /* in the panel, shrunk by in (corners: radius r) */
{
    int32_t x0 = KID_ST_X0 + in, x1 = KID_ST_X1 - 1 - in, y0 = KID_ST_Y0 + in, y1 = KID_ST_Y1 - 1 - in, cx, cy;
    if (x < x0 || x > x1 || y < y0 || y > y1)
        return 0;
    cx = x < x0 + r ? x0 + r : x > x1 - r ? x1 - r : x;
    cy = y < y0 + r ? y0 + r : y > y1 - r ? y1 - r : y;
    return (x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r + r;
}

static int kid_card_ink(int32_t x, int32_t y)                    /* on a letter of ALGORITHM's card */
{
    int32_t li = (y - kf.card_y) / 18, n, x0, ci;
    if (y < kf.card_y || li >= (int32_t)kf.card_n || y - kf.card_y - li * 18 >= 14)
        return 0;
    n = kf.card_len[li];
    x0 = 120 - (n * 2 * KID_ADV - 2) / 2;
    ci = (x - x0) / (2 * KID_ADV);
    return x >= x0 && ci < n && kid_char_ink(kf.card_s[li][ci], x0 + ci * 2 * KID_ADV, kf.card_y + li * 18, 2, x, y);
}

/* ECHO BEAT's rhythm on the staff, as Rainbow Wave writes it: the notes on G (the friend's note), each as long as it
 * lasts (an eighth, a quarter, a dotted quarter; the last a quarter) and spaced so, stems up, two eighths together
 * beamed, one alone flagged. The note sounding is orange; each one tapped back turns green. -1: none here */
static int32_t kid_rhythm_px(int32_t x, int32_t y)
{
    static const int8_t FLAG[12] = {0, 1, 2, 3, 4, 5, 6, 6, 6, 5, 4, 3};
    const int32_t gy = KID_ST_Y(4), top = gy - 21;
    uint32_t i;
    for (i = 0; i < kf.rh_n; i++) {
        int32_t hx = kf.rh_x[i], dx = x - hx, dy = y - gy;
        uint16_t c = kf.rh_col[i] == 1u ? RGB(255, 140, 30) : kf.rh_col[i] == 2u ? RGB(47, 168, 74) : KID_INK;
        if (dx >= -4 && dx <= 4 && dy >= -3 && dy <= 3 && 49 * dx * dx + 81 * dy * dy <= 992)
            return c;                                             /* the head */
        if ((dx == 3 || dx == 4) && y >= top && y < gy)
            return c;                                             /* the stem, up on the right */
        if (kf.rh_dur[i] == 3u && dx >= 8 && dx <= 10 && y >= gy - 5 && y <= gy - 3)
            return c;                                             /* dotted: the dot in the space above */
        if (kf.rh_beam[i] == 1u && x >= hx + 3 && x <= kf.rh_x[i + 1u] + 4 && y >= top && y < top + 4)
            return KID_INK;                                       /* two eighths: one beam */
        if (kf.rh_dur[i] == 1u && !kf.rh_beam[i] && y >= top && y < top + 12) {   /* an eighth alone: a flag */
            int32_t k = y - top, f0 = hx + 5 + FLAG[k] - (k < 6 ? 2 : 1);
            if (x >= f0 && x < f0 + (k < 6 ? 3 : 2))
                return c;
        }
    }
    return -1;
}

/* a pixel of the panel: the picture through a pale glass, the clef, five lines, the notes in their colours */
static uint16_t kid_staff_px(int32_t x, int32_t y)
{
    static const uint8_t SPC[7] = {0, 2, 4, 5, 7, 9, 11};            /* a letter's pitch class */
    int32_t i = x < 44 ? -1 : (x - 44) / 21, d, h;
    uint16_t pic = kid_pic_px(x, y);
    if (!kid_staff_in(x, y, 0, 6))
        return pic;
    if (!kid_staff_in(x, y, 2, 4))
        return KID_INK;
    if (kf.card) {                                                    /* ALGORITHM's card, as Rainbow Wave draws it: a */
        static const int8_t OX[8] = {-1, 1, 0, 0, -1, 1, -1, 1}, OY[8] = {0, 0, -1, 1, -1, -1, 1, 1};   /* box in */
        int32_t k;                                                    /* the friend's own colour, white edged, and */
        if (!kid_staff_in(x, y, 5, 2))                                /* white letters outlined in ink (2x capitals) */
            return KID_WHITE;
        if (kid_card_ink(x, y))
            return KID_WHITE;
        for (k = 0; k < 8; k++)
            if (kid_card_ink(x + OX[k], y + OY[k]))
                return KID_INK;
        return kid_tint(kid_art(kid.fr));
    }
    if (kf.rhythm) {                                                  /* ECHO BEAT: the rhythm, not the child's notes */
        int32_t r = kid_rhythm_px(x, y);
        if (r >= 0)
            return (uint16_t)r;
        i = -1;
    }
    if (i >= 1 && i <= (int32_t)kid.st_n && (x - 44) % 21 == 0 && y >= 24 && y <= 48 && kf.st_bar[i - 1])
        return KID_INK;                                               /* a barline after slot i - 1: its measure is full */
    if (i >= 0 && i < (int32_t)kid.st_n) {                           /* the notes of this slot */
        const kid_st_t *e = &kid.st[i];
        int32_t cx = 56 + 21 * i, dx = x - cx, lo = kf.st_lo[i], hi = kf.st_hi[i], ls, ty = kf.st_ty[i];
        for (h = 0; h < (int32_t)e->n; h++) {
            int32_t s = e->step[h], dy = y - KID_ST_Y(s), a = dx * dx, pc;
            if (dx >= -4 && dx <= 4 && dy >= -3 && dy <= 3 && 49 * a + 81 * dy * dy <= 992) {
                pc = (SPC[((s % 7) + 7) % 7] + 12 + (int32_t)((e->sharp >> h) & 1u) - (int32_t)((e->flat >> h) & 1u)) % 12;
                if (36 * a + 49 * dy * dy > 440)
                    return KID_INK;
                return ty >= KT_HALF && 36 * a + 49 * dy * dy <= 100 ? KID_WHITE : KID_NOTE_COL[pc];   /* half, whole: open */
            }
            if (((e->sharp >> h) & 1u) && kid_char_ink('#', cx - 12, KID_ST_Y(s) - 3, 1, x, y))
                return KID_INK;
            if (((e->flat >> h) & 1u) && kid_char_ink('b', cx - 11, KID_ST_Y(s) - 5, 1, x, y))   /* (its bowl beside the head) */
                return KID_INK;
        }
        if (ty != KT_WHOLE) {                                         /* the stem, up on the right below the middle */
            int up = lo + hi < 12, sx = up ? cx + 4 : cx - 4;          /* line, down on the left from it; 3.5 spaces */
            int32_t y0 = up ? KID_ST_Y(hi) - 20 : KID_ST_Y(hi), y1 = up ? KID_ST_Y(lo) : KID_ST_Y(lo) + 20, f;
            if (x == sx && y >= y0 && y <= y1)
                return KID_INK;
            for (f = 0; f < (ty == KT_16TH ? 2 : ty == KT_8TH ? 1 : 0); f++) {   /* flags: an eighth one, a sixteenth two */
                int32_t fx = x - sx - 1, fy = up ? y - y0 - 5 * f : y1 - 5 * f - y;
                if (fx >= 0 && fx <= 3 && fy >= 2 * fx && fy <= 2 * fx + 2)
                    return KID_INK;
            }
        }
        ls = (54 - y) % 3 == 0 ? (54 - y) / 3 : 1;                   /* a ledger line: on an even step off the staff */
        if (dx >= -7 && dx <= 7 && !(ls & 1) && ((ls <= 0 && lo <= ls) || (ls >= 12 && hi >= ls)))
            return KID_INK;
    }
    d = y - 15;
    if (x >= 13 && x < 13 + KID_CLEF_W && d >= 0 && d < KID_CLEF_H && ((KID_CLEF[d] >> (15 - (x - 13))) & 1u))
        return KID_INK;
    if (x >= 12 && x < 228 && y >= 24 && y <= 48 && (y - 24) % 6 == 0)
        return KID_INK;
    if (kid_char_ink('4', 35, 27, 1, x, y) || kid_char_ink('4', 35, 39, 1, x, y))   /* the time: 4/4 */
        return KID_INK;
    if (kf.stl.sc && kid_ink_at(&kf.stl, x, y))
        return KID_INK;
    return kid_mix(pic, KID_WHITE, 214u);
}

static inline uint16_t kid_view_px(int32_t x, int32_t y)             /* the picture, and the staff over it */
{
    if (kf.staff && x >= KID_ST_X0 && x < KID_ST_X1 && y >= KID_ST_Y0 && y < KID_ST_Y1)
        return kid_staff_px(x, y);
    return kid_pic_px(x, y);
}

/* ---------------------------------------------------------------- WRITE's screen: a big staff, a page of 8 columns */
#define KW_X0 46                        /* the first column's left edge */
#define KW_CW 23                        /* a column's width */
#define KW_Y(s) (128 - 6 * (s))         /* a step's line or space: 12 px between the lines */
#define KW_HOP_W 24                     /* the hopping friend (PLAY) */

static int32_t kw_at(void)                                      /* the column shown: the playing one, or the cursor */
{
    if (song.playing) {
        uint32_t len = trk[0].p[P_SLEN] > 0 ? (uint32_t)trk[0].p[P_SLEN] : 1u;
        return (int32_t)(trk[0].seq_idx % len);
    }
    return kw.cur;
}

static int kw_in_box(int32_t x, int32_t y, int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t r)
{
    int32_t cx, cy;
    if (x < x0 || x > x1 || y < y0 || y > y1)
        return 0;
    cx = x < x0 + r ? x0 + r : x > x1 - r ? x1 - r : x;
    cy = y < y0 + r ? y0 + r : y > y1 - r ? y1 - r : y;
    return (x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r + r;
}

static int32_t kw_sprite(uint32_t fr, int32_t x, int32_t y, int32_t sz)   /* friend fr at sz x sz, (x, y) inside; -1 clear */
{
    uint32_t rx = (uint32_t)(x * KID_PW / sz), ry = (uint32_t)(y * KID_PW / sz), b;
    if (x < 0 || y < 0 || x >= sz || y >= sz)
        return -1;
    fr = kid_art(fr);
    b = kid_row(fr, ry)[rx];
    return b ? (int32_t)kid_pal(fr)[b] : -1;
}

static uint16_t kw_px(int32_t x, int32_t y)
{
    static const uint8_t SPC[7] = {0, 2, 4, 5, 7, 9, 11};
    int32_t at = kw_at(), page = at / (int32_t)KW_PAGE, c, col, cx, j, s, d;
    if (!kw_in_box(x, y, 3, 4, 236, 179, 8))
        return kf.sky[y];
    if (!kw_in_box(x, y, 5, 6, 234, 177, 6))
        return KID_INK;
    if (song.playing && x >= kw.hx && x < kw.hx + KW_HOP_W && (d = kw_sprite(kw.hop_fr, x - kw.hx, y - kw.hy, KW_HOP_W)) >= 0)
        return (uint16_t)d;                                       /* the friend hopping along */
    c = x >= KW_X0 ? (x - KW_X0) / KW_CW : -1;
    if (c >= 0 && c < (int32_t)KW_PAGE) {
        col = page * (int32_t)KW_PAGE + c;
        cx = KW_X0 + c * KW_CW + KW_CW / 2 - 1;
        for (j = 1; j >= 0; j--) {                                /* its notes: a friend in a coloured ball */
            uint32_t n = kw.note[col][j], sh, key;
            int32_t cy, dx, dy, r2;
            if (!n)
                continue;
            key = (n & 31u) - 1u;
            s = kw_step(key, &sh);
            cy = KW_Y(s);
            dx = x - cx;
            dy = y - cy;
            if (sh && (dx - 8) * (dx - 8) + (dy + 8) * (dy + 8) <= 25)   /* a sharp: a # on a white badge */
                return kid_char_ink('#', cx + 6, cy - 11, 1, x, y) ? KID_INK : KID_WHITE;
            r2 = dx * dx + dy * dy;
            if (r2 <= 110) {
                int32_t p = kw_sprite(kw.band[(n >> 5) % 3u], dx + 9, dy + 9, 18);
                if (r2 >= 82)
                    return KID_INK;
                if (p >= 0)
                    return (uint16_t)p;
                return KID_NOTE_COL[(SPC[((s % 7) + 7) % 7] + sh) % 12u];
            }
            if (s <= 0 && dx >= -13 && dx <= 13 && y <= KW_Y(s) && (KW_Y(0) - y) % 12 == 0 && y >= KW_Y(0))
                return KID_INK;                                    /* ledger lines under the staff */
        }
        if ((col + 1) % 4 == 0 && x == KW_X0 + c * KW_CW + KW_CW - 1 && y >= KW_Y(10) && y <= KW_Y(2))
            return KID_INK;                                        /* a barline: four beats a measure */
        if (col == at && x <= KW_X0 + c * KW_CW + KW_CW - 2 && y >= 10 && y <= 173) {   /* the column: highlighted */
            if (y >= KW_Y(10) && y <= KW_Y(2) && (KW_Y(2) - y) % 12 == 0)
                return KID_INK;
            return song.playing ? RGB(200, 240, 170) : RGB(255, 236, 160);
        }
    }
    d = (y - 50) / 2;                                             /* the clef, twice its size */
    if (x >= 10 && x < 10 + 2 * KID_CLEF_W && y >= 50 && d < KID_CLEF_H && ((KID_CLEF[d] >> (15 - (x - 10) / 2)) & 1u))
        return KID_INK;
    if (x >= 10 && x < 231 && y >= KW_Y(10) && y <= KW_Y(2) && (KW_Y(2) - y) % 12 == 0)
        return KID_INK;
    for (c = 0; c < 4; c++) {                                     /* the pages: dots */
        int32_t dx = x - (198 + c * 10), dy = y - 166;
        if (dx * dx + dy * dy <= 12)
            return c == page ? KID_INK : RGB(200, 190, 220);
    }
    return kid_mix(kf.sky[y], KID_WHITE, 224u);
}

/* ---------------------------------------------------------------- THE LIBRARY's screen: the shelf over the train */
#define KL_X0 8                         /* the first book's left edge; a book every 28 px, 25 wide */
#define KL_TOP 20
#define KL_PLANK 104
#define KL_WX 10                        /* the train: two rows of six wagons */
#define KL_WY 120

static int32_t kl_up(uint32_t i)                                  /* how far a book stands out: chosen, or playing */
{
    return song.playing && lib.n && lib.train[kl.pos] == i ? (int32_t)((kf.t / 180u) & 1u) * 6 + 2 : i == kl.sel ? 6 : 0;
}

static uint16_t kl_px(int32_t x, int32_t y)
{
    static const uint8_t PC[KL_N] = {0, 2, 4, 5, 7, 9, 11, 0}, TALL[KL_N] = {66, 72, 62, 70, 64, 74, 66, 72};
    int32_t i, bx, top, d;
    uint16_t c;
    if (y >= KL_PLANK && y < KL_PLANK + 8)                        /* the plank */
        return y == KL_PLANK || y == KL_PLANK + 7 ? KID_INK : y < KL_PLANK + 3 ? RGB(206, 140, 80) : RGB(168, 104, 56);
    if (y < KL_PLANK && x >= KL_X0 && x < KL_X0 + 28 * (int32_t)KL_N) {
        i = (x - KL_X0) / 28;
        bx = (x - KL_X0) % 28;
        top = KL_PLANK - TALL[i] - kl_up((uint32_t)i);
        if (i == (int32_t)kl.sel && y >= top - 12 && y < top - 4 && bx >= 12 - (top - 4 - y) && bx <= 12 + (top - 4 - y))
            return RGB(255, 216, 46);                             /* an arrow over the chosen one */
        if (bx < 25 && y >= top) {
            int edge = bx == 0 || bx == 24 || y == top;
            if (!kl_full((uint32_t)i))                            /* empty: a pale place, its color at the foot */
                return edge ? (((x + y) >> 2) & 1 ? KID_NOTE_COL[PC[i]] : KID_WHITE)
                            : y >= KL_PLANK - 8 ? KID_NOTE_COL[PC[i]] : kid_mix(KID_WHITE, KID_NOTE_COL[PC[i]], 40u);
            c = KID_NOTE_COL[PC[i]];
            if (edge)
                return KID_INK;
            d = kw_sprite(kl.cover[i], bx - 1, y - top - 16, 23); /* its friend on the cover */
            if (d >= 0)
                return (uint16_t)d;
            if (y >= top + 14 && y < top + 41)
                return KID_WHITE;
            if (y == top + 6 || y == top + 9 || y == KL_PLANK - 8 || y == KL_PLANK - 5)   /* gold bands */
                return RGB(255, 226, 120);
            return bx < 4 ? kid_mix(c, KID_WHITE, 90u) : bx > 20 ? kid_mix(c, RGB(0, 0, 0), 50u) : c;
        }
    }
    if (y >= KL_WY && y < KL_WY + 60 && x >= KL_WX && x < KL_WX + 6 * 37) {
        int32_t wx = (x - KL_WX) % 37, wy = (y - KL_WY) % 30;
        i = (y - KL_WY) / 30 * 6 + (x - KL_WX) / 37;
        if (i < (int32_t)lib.n) {
            uint32_t b = lib.train[i];
            int32_t w0 = (wx - 8) * (wx - 8) + (wy - 24) * (wy - 24), w1 = (wx - 25) * (wx - 25) + (wy - 24) * (wy - 24);
            d = kw_sprite(kl.cover[b], wx - 6, wy, 22);
            if (d >= 0)
                return (uint16_t)d;
            if (w0 <= 12 || w1 <= 12)                             /* wheels */
                return w0 <= 2 || w1 <= 2 ? KID_WHITE : KID_INK;
            if (wx < 34 && wy >= 11 && wy < 24)
                return wx == 0 || wx == 33 || wy == 11 || wy == 23 ? KID_INK :
                       i == (int32_t)kl.pos && song.playing ? RGB(255, 236, 120) : KID_NOTE_COL[PC[b]];
            if (wx >= 34 && wy >= 18 && wy < 21 && i + 1 < (int32_t)lib.n)
                return KID_INK;                                   /* the coupling */
        } else if (wx >= 14 && wx < 20 && wy >= 18 && wy < 21) {
            return kid_mix(kf.sky[y], KID_WHITE, 120u);           /* a wagon to come: a tie on the track */
        }
    }
    return kf.sky[y];
}

/* the grown-ups' NAME: the name in rainbow letters on ten places, the one being changed lit (blinking), and how */
static uint16_t kid_name_px(int32_t x, int32_t y)
{
    static const kid_txt_t T[5] = {
        {"YOUR NAME", 40, 16, 3}, {"PRESETS  LETTER", 30, 120, 2}, {"ALGORITHM  NEXT", 30, 146, 2},
        {"SAVE  KEEP IT", 42, 172, 2}, {"HOME  LEAVE IT", 36, 198, 2}};
    static const int8_t OX[4] = {-1, 1, 0, 0}, OY[4] = {0, 0, -1, 1};
    const uint16_t BG = RGB(255, 246, 228);
    int32_t i, k, c;
    for (i = 0; i < 5; i++)
        if (y >= T[i].y - 2 && y < T[i].y + 7 * T[i].sc + 2 && (c = i ? kid_ink_at(&T[i], x, y) : kid_text_at(&T[i], x, y, 2)) != 0)
            return c == 1 && !i ? KID_RAINBOW[4] : KID_INK;
    if (y >= 60 && y < 100 && x >= 22 && x < 218) {               /* the ten places, 19 px apart */
        i = (x - 22) / 19;
        k = (x - 22) % 19;
        if (i == kid.name_cur && ((kf.t / 400u) & 1u) == 0u && k < 17 && y < 92)
            if (!kid_char_ink(kid.name_ed[i], 22 + i * 19 + 1, 66, 3, x, y))
                return RGB(255, 222, 120);                       /* (the place being changed, lit) */
        if (kid_char_ink(kid.name_ed[i], 22 + i * 19 + 1, 66, 3, x, y))
            return KID_RAINBOW[i % 7u];
        for (c = 0; c < 4; c++)
            if (kid_char_ink(kid.name_ed[i], 22 + i * 19 + 1, 66, 3, x + OX[c] * 2, y + OY[c] * 2))
                return KID_INK;
        if (y >= 94 && y < 97 && k < 17)                          /* a line under each place */
            return i == kid.name_cur ? KID_RAINBOW[0] : RGB(190, 180, 200);
    }
    return BG;
}

/* PIXEL's QR code, to the packs' page (gen_kid_art.py CODE): left alone for a few seconds in 1 FRIEND, it holds up the
 * real thing, the whole screen, still, so a phone can read it; a key, a button or a knob and PIXEL is back. The code has
 * enough spare in it that PIXEL's face can sit in the middle */
#define KID_CODE_MS 4000u
#define KID_CODE_PX 4                   /* a square of the code */
#define KID_CODE_FACE 13                /* .. and the face's plate, in squares */
static int kid_code_on(uint32_t now)
{
    uint32_t i;
    if (kid_art(kid.fr) != KID_PIC_PIXEL || kid.mode != KM_ONE || kw.on || kid.vol_open || kid.bud || song.playing ||
        now - kid.act_ms < KID_CODE_MS)
        return 0;
    for (i = 0; i < NVOICE; i++)
        if (trk[0].v[i].gate)
            return 0;
    return 1;
}
static uint16_t kid_code_px(int32_t x, int32_t y)
{
    const int32_t O = (240 - KID_CODE_N * KID_CODE_PX) / 2, F = (KID_CODE_N - KID_CODE_FACE) / 2 * KID_CODE_PX;
    const uint32_t art = KID_PIC_PIXEL, *e = KID_EYES[art];
    int32_t cx = x - O, cy = y - O, r;
    if (cx < -4 * KID_CODE_PX || cy < -4 * KID_CODE_PX || cx >= (KID_CODE_N + 4) * KID_CODE_PX || cy >= (KID_CODE_N + 4) * KID_CODE_PX)
        return RGB(150, 206, 255);                                /* (past the white border every code needs) */
    if (cx < 0 || cy < 0 || cx >= KID_CODE_N * KID_CODE_PX || cy >= KID_CODE_N * KID_CODE_PX)
        return KID_WHITE;
    if (cx >= F && cy >= F && cx < F + KID_CODE_FACE * KID_CODE_PX && cy < F + KID_CODE_FACE * KID_CODE_PX) {
        r = (cy - F) / 2 - 9;                                     /* the picture's face at 2x, from its eyes to its smile */
        if (r < -5 || r > 10)
            return KID_WHITE;
        return kid_pal(art)[kid_row(art, (uint32_t)((int32_t)((e[0] >> 6) & 63u) + r))
                            [((e[0] & 63u) + (e[1] & 63u)) / 2u - 13u + (uint32_t)(cx - F) / 2u]];
    }
    cx /= KID_CODE_PX;
    cy /= KID_CODE_PX;
    return (KID_CODE[cy][cx >> 3] >> (7 - (cx & 7))) & 1u ? RGB(28, 20, 36) : KID_WHITE;
}

static uint32_t kid_name_sig(uint32_t now)
{
    uint32_t i, h = kid.name_cur * 31u + ((now / 400u) & 1u);
    for (i = 0; i < KID_NAME_MAX; i++)
        h = h * 33u + (uint8_t)kid.name_ed[i];
    return h;
}

/* draw x0 .. x1-1, y0 .. y1-1: strips into the canvas's two halves, one drawn while the other goes out */
static void kid_paint(int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{
    uint32_t w, rows, buf = 0;
    int32_t y;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > 240) x1 = 240;
    if (y1 > 240) y1 = 240;
    if (x1 <= x0 || y1 <= y0)
        return;
    w = (uint32_t)(x1 - x0);
    rows = CV_MAX / 2u / w;
    lcd_sync();
    for (y = y0; y < y1; y += (int32_t)rows) {
        uint16_t *px = cv_px + buf * (CV_MAX / 2u), *p = px;
        int32_t yy, x, n = y1 - y < (int32_t)rows ? y1 - y : (int32_t)rows;
        for (yy = y; yy < y + n; yy++) {
            if (kid.hello_ms) {                   /* the hello in 2 x 2 blocks: a quarter of the work (it ran choppy) */
                if ((yy & 1) && yy > y) {
                    for (x = x0; x < x1; x++, p++)
                        *p = p[-(int32_t)w];
                } else {
                    for (x = x0; x < x1; x++, p++)
                        *p = (x & 1) && x > x0 ? p[-1] : swap16(kid_hello_px(x & ~1, yy & ~1));
                }
                continue;
            }
            for (x = x0; x < x1; x++)
                *p++ = swap16(kid.name_on ? kid_name_px(x, yy)
                              : kid.code_on ? kid_code_px(x, yy)
                              : yy < (int32_t)KID_BAND_Y ? (kl.on ? kl_px(x, yy) : kw.on ? kw_px(x, yy) : kid_view_px(x, yy)) : kid_band_px(x, yy));
        }
        lcd_blit((uint32_t)x0, (uint32_t)y, w, (uint32_t)n, px);
        buf ^= 1u;
    }
}

/* the library's frame: all of it when something changed (a book bounces as it plays: the shelf alone) */
static void kl_draw(uint32_t now, uint32_t band)
{
    uint32_t i, sig = 0x7F4A7C15u ^ kl.sel ^ (uint32_t)lib.n << 8 ^ (uint32_t)kl.pos << 16 ^ (uint32_t)song.playing << 24 ^
                       (uint32_t)kid.night << 26, hop = song.playing ? (now / 180u) & 1u : 0u;
    for (i = 0; i < KL_N; i++) {
        kl.cover[i] = (uint8_t)(kl_full(i) ? kl_fr(i) : 0u);
        sig = sig * 31u + kl.cover[i] + (kl_full(i) ? 1u : 0u) * 256u;
    }
    for (i = 0; i < lib.n; i++)
        sig = sig * 31u + lib.train[i];
    if (sig != kl.sig || kid.full) {
        kid_paint(0, 0, 240, kid.full ? 240 : (int32_t)KID_BAND_Y);
        if (kid.full)
            kid.band_sig = band;
        kl.sig = sig;
        kid.full = 0;
    } else if (hop != kl.hop && lib.n) {
        int32_t x = KL_X0 + 28 * (int32_t)lib.train[kl.pos];
        kid_paint(x, 0, x + 28, KL_PLANK);
    }
    kl.hop = (uint8_t)hop;
    if (band != kid.band_sig) {
        kid_paint(0, KID_BAND_Y, 240, 240);
        kid.band_sig = band;
    }
}

/* WRITE's frame: the page when it changed, the playing column as it moves, the hopping friend */
static void kw_draw(uint32_t now, uint32_t band)
{
    int32_t at = kw_at(), page = at / (int32_t)KW_PAGE, c;
    uint32_t sig = 0x9E3779B9u ^ (uint32_t)page * 977u ^ (song.playing ? 1u : (uint32_t)kw.cur << 8) ^ kid.night << 20;
    for (c = page * (int32_t)KW_PAGE; c < (page + 1) * (int32_t)KW_PAGE; c++)
        sig = sig * 31u + kw.note[c][0] * 257u + kw.note[c][1];
    sig = sig * 31u + kw.band[0] + kw.band[1] * 64u + kw.band[2] * 4096u;
    if (song.playing) {                                           /* the friend of the column hops over it */
        uint32_t ph = (now - kw.col_ms) * 256u / (kid_beat_ms() ? kid_beat_ms() : 500u), hop;
        if (at != kw.col) {
            kw.col_ms = now;
            ph = 0;
            if (kw.note[at][0])
                kw.hop_fr = kw.band[(kw.note[at][0] >> 5) % 3u];
            else if (kw.note[at][1])
                kw.hop_fr = kw.band[(kw.note[at][1] >> 5) % 3u];
        }
        ph = ph > 256u ? 256u : ph;
        hop = ph * (256u - ph) * 16u / 16384u;                    /* (0 .. 16 px) */
        {
            int16_t ox = kw.hx, oy = kw.hy;
            kw.hx = (int16_t)(KW_X0 + (at % (int32_t)KW_PAGE) * KW_CW - 1);
            kw.hy = (int16_t)(26 - (int32_t)hop);
            if (sig == kw.sig && !kid.full) {
                if (at != kw.col && kw.col >= 0 && kw.col / (int32_t)KW_PAGE == page) {   /* the column moved on */
                    kid_paint(KW_X0 + (kw.col % (int32_t)KW_PAGE) * KW_CW - 2, 8, KW_X0 + (kw.col % (int32_t)KW_PAGE + 1) * KW_CW + 2, 176);
                    kid_paint(KW_X0 + (at % (int32_t)KW_PAGE) * KW_CW - 2, 8, KW_X0 + (at % (int32_t)KW_PAGE + 1) * KW_CW + 2, 176);
                } else {                                          /* the hop alone */
                    int32_t x0 = ox < kw.hx ? ox : kw.hx, y0 = oy < kw.hy ? oy : kw.hy;
                    int32_t x1 = (ox > kw.hx ? ox : kw.hx) + KW_HOP_W, y1 = (oy > kw.hy ? oy : kw.hy) + KW_HOP_W;
                    kid_paint(x0 > 6 ? x0 : 6, y0 > 7 ? y0 : 7, x1 < 234 ? x1 : 234, y1);
                }
            }
        }
    }
    kw.col = (int16_t)at;
    if (sig != kw.sig || kid.full) {
        kid_paint(0, 0, 240, kid.full ? 240 : KID_BAND_Y);
        kw.sig = sig;
        if (kid.full)
            kid.band_sig = band;
        kid.full = 0;
    }
    if (band != kid.band_sig) {
        kid_paint(0, KID_BAND_Y, 240, 240);
        kid.band_sig = band;
    }
}

static void kid_draw(void)
{
    uint32_t now = fm1_ms, i, band = kid_band_icon(kid_band_setup(now)), sig = 0, ssig, top = 0;
    int32_t x0 = 240, y0 = 240, x1 = 0, y1 = 0;
    int anim = kid.scene == KS_STARS || kid.scene == KS_HEARTS || kid.scene == KS_BUBBLES || kid.scene == KS_CONFETTI || kid.scene >= KS_SEA;
    band ^= kid_batt_setup(now);                                  /* (the battery: the band again when it changes) */
    kid_frame_setup(now);
    if (kid.name_on) {                                            /* the grown-ups' NAME: all of it, when it changes */
        uint32_t ns = kid_name_sig(now);
        if (ns != kid.name_sig || kid.full) {
            kid.full = 0;
            kid.name_sig = ns;
            kid_paint(0, 0, 240, 240);
        }
        return;
    }
    if (kid.hello_ms) {                                           /* the hello: the whole screen, every frame */
        kid_hello_name();
        if ((now | 1u) - kid.hello_ms > KID_HELLO_MS) {
            kid.hello_ms = 0;
            kid.full = 1;
        } else {
            if (now - kid.hop_ms > 700u)
                kid.hop_ms = now;                                 /* the friend hops along, small, under the name */
            kid_inst(&kf.in[0], 120, 72, 72, kid_hop(now), kid_pal(kid_art(kid.fr)));
            kf.n = 1;
            kid_paint(0, 0, 240, 240);
            return;
        }
        kid_frame_setup(now);
    }
    if (kid_code_on(now)) {                                       /* PIXEL's code: once, then it keeps still */
        if (!kid.code_on || kid.full) {
            kid.code_on = 1;
            kid.full = 0;
            kid_paint(0, 0, 240, 240);
        }
        return;
    }
    if (kid.code_on) {
        kid.code_on = 0;
        kid.full = 1;
    }
    if (kl.on) {
        kl_draw(now, band);
        return;
    }
    if (kw.on) {
        kw_draw(now, band);
        return;
    }
    ssig = kid_staff_setup(now);
    for (i = 0; i < kf.n; i++) {
        const kid_inst_t *in = &kf.in[i];
        int32_t up = kf.hat ? KID_HAT_UP * in->h / KID_PW + 6 : 0;   /* (the hat's headroom) */
        x0 = in->x - in->wig < x0 ? in->x - in->wig : x0;
        x1 = in->x + in->w + in->wig > x1 ? in->x + in->w + in->wig : x1;
        y0 = in->y - up < y0 ? in->y - up : y0;
        y1 = in->y + in->h > y1 ? in->y + in->h : y1;
        sig = sig * 31u + (uint32_t)in->x * 7u + (uint32_t)in->y * 131u + (uint32_t)in->w * 3u + (uint32_t)in->h
              + (uint32_t)in->flip * 977u + (uint32_t)(in->pal == kf.ice) * 1931u;
    }
    if (kf.zz_on) {                                               /* SLEEPY's Z: its area too (rising: every frame) */
        x0 = kf.zz.x - 4 < x0 ? kf.zz.x - 4 : x0;
        x1 = kf.zz.x + 26 > x1 ? kf.zz.x + 26 : x1;
        y0 = kf.zz.y - 4 < y0 ? kf.zz.y - 4 : y0;
        sig = sig * 31u + (uint32_t)kf.zz.y;
    }
    if (kid.zz_was) {                                             /* (where it was, when it goes) */
        x0 = x0 < kid.zx0 ? x0 : kid.zx0;
        y0 = y0 < kid.zy0 ? y0 : kid.zy0;
        x1 = x1 > kid.zx0 + 30 ? x1 : kid.zx0 + 30;
    }
    if (kf.nt_n || kid.nt_was) {                                   /* the NOTES: where they are, and were */
        int32_t a0 = 240, b0 = 240, a1 = 0, b1 = 0;
        for (i = 0; i < kf.nt_n; i++) {
            a0 = kf.nt_x[i] - 2 < a0 ? kf.nt_x[i] - 2 : a0;
            b0 = kf.nt_y[i] - 2 < b0 ? kf.nt_y[i] - 2 : b0;
            a1 = kf.nt_x[i] + 20 > a1 ? kf.nt_x[i] + 20 : a1;
            b1 = kf.nt_y[i] + 22 > b1 ? kf.nt_y[i] + 22 : b1;
            sig = sig * 31u + (uint32_t)kf.nt_x[i] * 7u + (uint32_t)kf.nt_y[i] * 263u + kf.nt_c[i] + kf.nt_k[i] * 5u;
        }
        if (kid.nt_was) {
            a0 = kid.nx0 < a0 ? kid.nx0 : a0;
            b0 = kid.ny0 < b0 ? kid.ny0 : b0;
            a1 = kid.nx1 > a1 ? kid.nx1 : a1;
            b1 = kid.ny1 > b1 ? kid.ny1 : b1;
        }
        x0 = a0 < x0 ? a0 : x0;
        y0 = b0 < y0 ? b0 : y0;
        x1 = a1 > x1 ? a1 : x1;
        y1 = b1 > y1 ? b1 : y1;
        kid.nx0 = (int16_t)a0;
        kid.ny0 = (int16_t)b0;
        kid.nx1 = (int16_t)a1;
        kid.ny1 = (int16_t)b1;
        sig += kf.nt_n * 1009u;
    }
    kid.nt_was = kf.nt_n != 0;
    kid.zz_was = kf.zz_on;
    kid.zx0 = (int16_t)(kf.zz.x - 4);
    kid.zy0 = (int16_t)(kf.zz.y - 4);
    if (KID_WIG || kf.xwig)
        sig += kf.ph;
    sig += kf.blink * 7919u + kf.mouth * 104729u + kf.glow + kf.wag * 13u + (uint32_t)(kf.look + 1) * 3571u +
           (uint32_t)(kf.hat_lag + 8) * 61u;      /* (a blink, the mouth, a glow: the friend again) */
    if (kf.n && kid_shim_mask(kf.in[0].art) && kf.in[0].pal != kf.ice)   /* (in[0]: the friend, in front) */
        sig += kf.t / 60u;                                        /* (the peacock's shimmer moves: its area, each step) */
    if (y1 > (int32_t)KID_BAND_Y)
        y1 = KID_BAND_Y;
    if (kid.full) {
        kid.full = 0;
        kid_paint(0, 0, 240, 240);
        kid.band_sig = band;
        kid.bg_ms = now;
        top = 1;
    } else {
        if (kf.party || (kid.party_ms && (now | 1u) - kid.party_ms < 1700u) || (anim && now - kid.bg_ms >= 90u)) {
            kid_paint(0, 0, 240, KID_BAND_Y);                     /* (the confetti's last frame clears it) */
            kid.bg_ms = now;
            top = 1;
        } else if (sig != kid.pic_sig) {                          /* the friends moved: where they were and are */
            kid_paint(x0 < kid.bx0 ? x0 : kid.bx0, y0 < kid.by0 ? y0 : kid.by0,
                      x1 > kid.bx1 ? x1 : kid.bx1, y1 > kid.by1 ? y1 : kid.by1);
        }
        if (ssig != kid.st_sig && !top)                           /* the staff came, wrote a note, or went */
            kid_paint(KID_ST_X0, KID_ST_Y0, KID_ST_X1, KID_ST_Y1);
        if (band != kid.band_sig) {
            kid_paint(0, KID_BAND_Y, 240, 240);
            kid.band_sig = band;
        }
    }
    kid.st_sig = ssig;
    kid.pic_sig = sig;
    kid.bx0 = (int16_t)x0;
    kid.by0 = (int16_t)y0;
    kid.bx1 = (int16_t)x1;
    kid.by1 = (int16_t)y1;
}

/* the main loop's frame (main.c, the browser's web_frame): 1 if Rainbow mode took it */
static void settings_poll(void);                 /* (project.c) */

static int kid_frame(void)
{
    if (!kid.on)
        return 0;
    if (!kid.ready)
        kid_enter();
    kid_input();
    settings_poll();                              /* the VOLUME saved (only while the transport is stopped) */
    if (!kid.on)                                  /* (left just now) */
        return 0;
#if !KID_LANG
    /* ROBOT says each key's letter (kid_talk.c), in English, with the letters C D E (not DO RE MI), when the keys play
     * one note each: not in the games (it would give the answer away), the chords, with BUDDY or in WRITE */
    kt.talk = (uint8_t)(kid.fr == KID_PIC_ROBOT && kid.mode == KM_ONE && !kid.chord && !kw.on && !KID_DOREMI && !kb_bud);
#endif
    kid_leds();
    kid_draw();
    return 1;
}
#define KID_ON() (kid.on)
#else
#define KID_ON() 0
static int kid_frame(void) { return 0; }
static void kid_master(void) {}
#endif
