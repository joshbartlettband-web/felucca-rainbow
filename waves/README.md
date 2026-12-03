# Rainbow Waves

A second firmware for the M-VAVE FM-1, for kids, with Rainbow mode's friends. Each friend is a wavetable: a wave
that changes shape as the note plays. The screen shows the friend's whole table as a rainbow landscape, back to
front, and the wave that's playing lights up white.

It's its own firmware, not an add-on to Rainbow mode. It's at an early stage: version 0.1, not yet tried on a real
FM-1.

## The crew

Ducky, Kitty, Pom-Pom, Wobble, Stretch, the Queen Butterfly, Peacock, Axolotl, Cool Ducky, Unicorn, April,
Flytrap, Night Light and Boombox. Their pictures come straight from Rainbow mode's art (`tools/crew_art.py` makes
`app/crew_art.h` from `tools/gen_kid_art.py`), and their sounds are in `app/dsp/crew.c`.

## Playing it

| Control | What it does |
| --- | --- |
| Keys | Play the friend. Up to eight notes at once. |
| PRESETS or SELECT | The next friend, or the one before. |
| KNOB 1 · SHAPE | Where in the table a note starts. |
| KNOB 2 · SWOOSH | How far a note travels through the table as it plays. |
| KNOB 3 · WIGGLE | A slow wobble through the table. PLAY's green light blinks along with it. |
| KNOB 4 · RING | How long a note rings after it's let go. |
| OCT- and OCT+ | Two octaves down or up. The button stays lit while you're away from the middle. |
| SAVE | Keeps the friend, the knobs and the octave. Lit when there's something to keep. |
| HOME (held) | For grown-ups: the version, the frame rate and whether both cores are running. |

At power-on a light rolls along the keys and back, and round the buttons. Held keys light up, and notes still ringing
stay half lit. Leave it alone for half a minute and a slow wave of light rolls across the keys now and then.

## How it's built

- [fm1-base](https://github.com/charlesvestal/fm1-base) by Charles Vestal (MPL-2.0) is the platform: the screen,
  keys, lights, sound, MIDI, saving, the installer, the host simulator and the browser version. It's the submodule
  `base`, and its own submodule is [felucca-bsp](https://github.com/hugelton/felucca-bsp) by Leo Kuroshita and
  Hügelton Instruments (MPL-2.0).
- The second core plays four of the eight voices, the way Album 01 does it. If it ever fails, the FM-1 carries on
  with one core until it's switched off.
- The wavetable engine is `app/dsp/wt.c`. Each table is eight waves, built at six widths (64 harmonics down to 2),
  so high notes don't alias.
- Rainbow Waves is GPL-3.0, like the rest of this repository. No code is taken from Felucca. The band's letters are
  Rainbow mode's own (`app/kidfont.h`, from `firmware/src/kid.c`); the small print is fm1-base's Barlow.

From this folder (`waves/`), after `git submodule update --init --recursive`:

    base/tools/build.py app                     # app/build/waves.fwsc (JieLi toolchain, AC79 SDK)
    base/tools/build.py app --host              # the host simulator, then:
    app/build/host/waves_host app/tests/basic.txt app/build/host
    base/tools/build.py app --web               # the browser version: app/build/emu/

## Next

- The friend in 3D: a sprite-stacked figure that turns, on the band or in front of the landscape.
- The copy game: a friend plays a shape and a sound, and the child matches it.
- Its own page and installer, a release list like Rainbow mode's, and a CI job that builds it.
- More engines beside the wavetable.
