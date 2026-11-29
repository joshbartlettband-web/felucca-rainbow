# Ideas for later

Things Josh liked and asked to save, not to build yet. Ask before starting one.

## A wavetable friend (bookmarked November 29, 2026)

The idea: a wavetable voice in Rainbow mode, so a friend can play sounds that morph from one shape into another as it
sings. It could be the start of a fun follow-up.

Where it came from: Shrub, Steve Duda's free Serum-style firmware for the FM-1 (shrub.audio, November 2026). It shows
the FM-1 can run wavetable voices (two wavetable oscillators, up to four notes at once). Shrub itself is closed
("SHRUB is copyright 2026 Xfer Inc. All rights reserved"), with no published source and no plugin or scripting API, so
Rainbow mode can't be built on top of it.

What it would take, as far as we know:

- A new engine in Felucca's style (`firmware/src/eng_*.c`), written from scratch. Nothing copied from Serum or Shrub.
- A small set of wavetables of our own (a few frames of a single cycle each), drawn or generated in `tools/`, kept
  small: about 31 KB of the app slot was free after the blinks and singing mouths (550,552 of 581,564 B).
- A friend (or a few) to play it, with a move that shows the morph, the way the Disco Moth's wings show its sparkle.
- Its CPU cost checked on the hardware alongside the other engines, and the loudness test in `kid_test.mjs`.

Another way in, if it ever makes sense: Steve takes ideas at steve@xferrecords.com and in the Shrub Club Discord, and
Shrub's guide mentions a child lock (HOME held at power-on). Rainbow mode's ideas are free to borrow, but its code is
GPL, so it can't go into a closed firmware.

## Also waiting

- A Rainbow Island episode with the dance squad having a dance party (`tools/video/island`).
- The battery level on the grown-ups' screen while HOME is held (only the low-battery warning shows now).
- Drawn second frames for a few friends, about 500 B each: a mouth that opens, the Whale's spout, the Helicopter's rotor.
- The "other projects" block (`tools/landing/more.py`) is shared with Double Rainbow and Fretbound. Their copies still
  say 95 friends.
