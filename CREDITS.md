# Credits

## Felucca

Rainbow mode is built on [Felucca](https://github.com/hugelton/Felucca), the multi-engine synthesizer firmware for the M-VAVE FM-1 by
Leo Kuroshita and Hügelton Instruments (GPL-3.0). Every sound, the sequencer, the screen and the web installer are Felucca's.

Rainbow mode 5.2 brought in these fixes from Felucca 1.8.4 and [Felucca-Engines](https://github.com/hugelton/Felucca-Engines)
(MIT), each by its author: the screen's full setup for newer FM-1 panels (Leo Kuroshita, with foomatic), TRIO keeping its
filter on a retrigger (Leo Kuroshita), LOFI's tone filter within 32 bits (Paul Walsh), TRS MIDI read only on receive
events and signed DSP scaling (Mario Faúndez Vidal), TRS MIDI timestamps under load (Felix Gebhard), Editor SysEx kept
across an update's dispatch and FX LATCH letting go of a held effect (Jan Kampling), and no divide by a tempo of 0
(Leo Kuroshita).

## Ideas from the community

Thank you to the people who suggested these on r/MVaveFM1:

| Who | What they suggested | What it became |
| --- | --- | --- |
| u/veecheech | A T-Rex with a growly bass | **T-REX** (a saw bass driven hard through DIST, ROCK beat) |
| u/veecheech | A skeleton with a wide-vibrato, theremin-like spooky sound | **SKELETON** (a sine with a wide vibrato that slides between notes, SPOOKY beat) |
| u/veecheech | Western friends with a twangy guitar pluck | **RANCHER** and **RODEO** (twangy plucks, and a new beat for them: HOEDOWN) |
| u/veecheech | A vacuum with a "hoover" bass, a joke for the adults | **VACUUM** (ANALOG RAVE, the rave hoover) |
| u/veecheech | A space ranger with a buzzy, spacey synth | **SPACE HERO** (TRIO SAW3: three buzzy saws that swoop into each note and shimmer, STARS sky, DISCO beat) |
| u/lastapoc | "Mario Paint music mode" | **WRITE** (SAVE): write a song on a big staff, each note a friend, and plays it back |
| u/veecheech | Omnichord strumming with chords (as dxsloop's arp mode does it) | **STRUM** (ALGORITHM): black keys pick a chord, white keys strum it |
| u/nutty_cartoon | Show chords, not only the last key | Keys held together show their letters and the chord's name |
| u/nutty_cartoon | An ear game: a note plays, find the key | **GUESS** (ALGORITHM), gentle: TRY AGAIN with no sound of its own |
| u/nutty_cartoon | Simple songs to learn by following lit keys | **FOLLOW** (ALGORITHM): old songs to learn (34 in English, 104 with the other languages'), the next key lit |
| u/theskyisfalling1 | Show the note value on the staff by how long a key is held, so kids learn rhythm too | The staff writes sixteenths, eighths, quarters, halves and wholes, and a held note grows while the key is down |
| u/Yablan | Learning really basic lofi chords | **CHORDS** (ALGORITHM): lessons from first chords to lofi, the chord's keys lit and named, and a slow, swung LOFI beat to practice over |
| u/litomanu | 303-style acid sounds | **SCIENTIST**, **FLYTRAP** and **SUNFLOWER** on ANALOG's ACID (the Scientist set like a TD-3), and the **ACID** beat with a 303-style line |
| u/ReallyLongLake | A secret setting that turns off the characters based on TV and film ones | **LOOK-ALIKES** (HOME held 1 s, then PRESETS left / right): swaps them for original stand-ins with the same sounds (a spider, a fox, a bat, an alien and more), kept over power-off |
| u/Competitive_Tank_150 | Note names as Do Re Mi, the way they are taught in Brazil | **NOTE NAMES**: HOME held 1 s, then KNOB 2 |
| u/jrej | A picture for each song, for a child who can't read yet, and SEQ lit where it picks the song | **FOLLOW**: each song's friend picture in the band; SEQ lit in FOLLOW and CHORDS |
| @eyeball226 (YouTube) | CHORDS should sound the chords: on a one-note friend it played a single note | **CHORDS** now plays every chord in full on every friend that plays notes. One-note leads and basses get their voices there, as in 3 FRIENDS, and the sub octave steps aside so the chord keeps all its notes over the LOFI beat |
| u/Quaglek's daughter | A peacock | **PEACOCK**: its tail fanned out, with a shimmer that runs across it, and a harp in a great hall |
| u/Competitive_Tank_150 | Brazilian songs | **Rainbow mode in Portuguese** (its own firmware, on the site at /pt/): Do Re Mi from the start and 15 Brazilian children's songs in FOLLOW |
| u/comsK and u/Competitive_Tank_150 | All the songs in every language | **FOLLOW** in every version: its own songs first, then the other versions' (each tune once), each with a little flag for where it's from |
| u/recore_87 | Pick a subset of FOLLOW's songs for their kid | **FAVORITES**: HOME held 1 s, then SEQ goes through every song and REC puts a heart on it; then SEQ alone goes through the hearted ones |
| A fan in Norway | The songs Norwegian kids learn first on the piano, and a hot dog for Pølser her | **Rainbow mode in Norwegian**: 14 songs in FOLLOW; the **HOT DOG** friend |
| zreese and their 9-year-old daughter (GitHub) | Their dog, drawn pixel for pixel | **NOODLE**: every note a giant dog's yawn |
| Josh's kid | Her bird whistle | **BIRD WHISTLE**: drawn from the real one, and it warbles |
| kbrooks (GitHub) | Chords spelled with flats, and flats on the staff | **Flats**: C D# G is C Eb G, and the staff agrees with the band |
| mentoc3000 (GitHub) | Friends and beats that keep their place in saved songs, and a full band kept whole in WRITE | **WRITE**'s save IDs |
| Undiy (GitHub) | Rainbow mode in Russian | **Rainbow mode in Russian**: Cyrillic capitals, ДО РЕ МИ, Russian names and two Russian songs |
| mentoc3000 (GitHub) | The Rainbow mode name on the installer and the FM-1, and a site that keeps working when a firmware build fails | The installer's and FM-1's name; the site's fallback |
| rondlite (GitHub) | Better Dutch: names without double meanings, lines finished and grammatical | **Rainbow mode in Dutch**, revised |

The characters are original drawings in the spirit of the suggestions, not copies. They are credited on the website and on the
installer page too.

## The Brazilian songs

The 15 Brazilian songs in the Portuguese version's FOLLOW are copied note for note from the recorder pages of
[Cifra Visual](https://www.cifravisual.com.br/flauta-doce), which marks each one as public domain (domínio público).

## Japanese

The Japanese version's kana are from the Misaki Gothic 2nd font by Num Kadoma (<https://littlelimit.net/misaki.htm>),
which is free to use, change and pass on (`LICENSES/Misaki.txt`). Its FOLLOW songs are read from the scores in Japanese
Wikipedia's articles on them (and German Wikipedia's for ちょうちょう, かっこう and きよしこのよる).

## Russian

The Russian version's FOLLOW has eight songs known everywhere (Twinkle, Frère Jacques, Ode to Joy and the like), with the same notes as the
English list. Two Russian songs are read from the scores in Wikipedia's articles on them:

- "Ёлочка" (В лесу родилась ёлочка, Leonid Karlovich Beckman, 1871 to 1939): the public domain score in English Wikipedia's
  [A Spruce Was Born in the Forest](https://en.wikipedia.org/wiki/A_Spruce_Was_Born_in_the_Forest) (Wikimedia Commons,
  "В лесу родилась ёлочка (in F).svg"), moved down to C major.
- "Во поле берёза стояла" (a folk song, no. 39 of Rimsky-Korsakov's 100 Russian Folk Songs, op. 24, 1877): the score in Russian
  Wikipedia's [Во поле берёза стояла](https://ru.wikipedia.org/wiki/Во_поле_берёза_стояла) (Wikimedia Commons,
  `Rimsky-Korsakov_Vo_pole_bereza_stoyala.jpg` by Dmitrismirnov, CC BY-SA 4.0), moved down to A minor.

The other versions play these two after their own songs, spelled YOLOCHKA and VO POLE BEREZA, with a Russian flag.

Its Cyrillic letters are 5 x 7 capitals drawn for this project (`CYR` in `tools/gen_kid_lang.py`).

## The songs in the other languages

The German, French, Spanish, Italian, Dutch, Swedish, Norwegian and Danish versions' FOLLOW songs are read note for note from
the scores in Wikipedia's articles on them (named in each `tools/lang/LL.py`). The tunes are traditional or long out of
copyright: the newest are Carl Nielsen's (died 1931) and Ole Jacobsen's (died 1921) Danish ones.

## Robot's voice

Robot's talking is a fixed-point C port of the LPC speech synthesizer in [Mutable Instruments Plaits](https://github.com/pichenettes/eurorack)
by Emilie Gillet (MIT, `LICENSES/MIT-Plaits.txt`), with seven of the TI LPC-10 words Plaits carries. It came by way of
Aaron Grando's port of Plaits to the FM-1 in [JamesOS](https://github.com/aarongrando/jamesos-plaits).

## Melodee

The eight Prophet-style friends (Elephant to Camel) were nudged by [Melodee](https://github.com/keremimo/melodee), Kerem Kilic's
Felucca fork with a PROPHET engine for Sequential Prophet-5 programs. No Melodee code and none of Sequential's programs are used:
the sounds are Felucca's own engines, tweaked toward the Prophet's classic patches.

## Also

- The treble clef: from the FreeSerif font (GNU FreeFont, GPL-3.0 or later), scaled down to a bitmap.
- The installer page's layout, its check before installing, the Open firmware message, the port picker and the
  m-bootloader step: after [fm1-base](https://github.com/charlesvestal/fm1-base)'s installer by Charles Vestal (MPL-2.0),
  the one Rainbow Wave uses.
- Everything else: original work in this repository, GPL-3.0.
