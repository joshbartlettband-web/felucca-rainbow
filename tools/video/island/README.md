# Rainbow Island, the film

A short 3D film for kids: Rainbow mode's friends spend a day on a floating island under a rainbow. Every friend is its own
48 x 48 pixel art, pushed out into little cubes and made thicker toward the middle. Every sound is the friend's own, played
by Rainbow mode itself in the browser build, and the speech bubbles show each note in the toy's colors with its letter.

The story, about 1 minute 50:

1. The Star rings each letter of RAINBOW MODE.
2. Ducky, Kitty, Bunny, Elephant, Bear, Frog and April arrive one by one and say hello in notes, then all together.
3. COPY ME: the Owl sings C D E G. The Frog gets the last note wrong (F#), everyone giggles, and the Frog gets it on
   the second try. YES! and confetti.
4. The Peacock rises on the hill and plays its harp while the island shimmers gold.
5. Beat Bot starts the DANCE beat and everyone takes a turn. The camera goes once round the island.
6. The sun sets, the Sheep floats in on a cloud and plays Brahms' Lullaby, and the friends fall asleep one by one.

`script.mjs` holds all of it: who sings which notes when, where everyone stands and the camera moves. The sound and the
picture both read it, so a note shows up in a bubble when it's heard.

## Making it

```sh
EMU_PREVIEW=0 sh web/emu/build.sh                           # (after ./build.sh once): build/emu/felucca.wasm
python3 tools/video/island/gen_pics.py                      # the cast's pictures and the toy's font -> pics.js
cd tools/video/island
npm install three@0.160.0
node audio.mjs ../../../build/emu/felucca.wasm soundtrack.wav
python3 -m http.server 8765 --bind 127.0.0.1 &              # world.html, for the browser
for k in 0 1 2 3; do node render.mjs $((k*833)) $(( k<3 ? (k+1)*833 : 3330 )) frames 1920 1080 & done; wait
ffmpeg -framerate 30 -i frames/f%05d.jpg -i soundtrack.wav -c:v libx264 -crf 20 -preset slow -pix_fmt yuv420p \
  -c:a aac -b:a 192k -shortest -movflags +faststart rainbow-island.mp4
```

The frames take about half a second each in software WebGL, so four browsers at once do the whole film in about
15 minutes. `renderAt(t)` draws any moment on its own, so `node stills.mjs st 1280 720 11.5 42.5 97` jumps straight to
those seconds for a quick look (`PAGE=halloween.html` for the second episode).

The cast is all original friends. The look-alikes stay out of it.

## Halloween

A second episode, about 1 minute 36, made at a young viewer's request "with all the spooky guys included". It's night on
the island under a big moon, with jack-o'-lanterns everywhere:

1. The Bat flies over and rings each letter of HALLOWEEN.
2. The spooky friends come out one by one: the Pumpkin lights up, the Ghost rises and glows, the Bat flaps in, the
   Spider drops on its thread, the Wolf leaps onto its rock and howls, then the Skeleton, Slimy (a loop-de-loop), the
   Flytrap (chomp) and the Scientist with a bubbling flask.
3. Ducky, Kitty, Bunny, Frog and April come trick-or-treating in the toy's hats (two wizard hats, a top hat, a crown
   and a cowboy hat). BOO! They jump, everyone laughs, and the Pumpkin throws candy.
4. Ghost's SPOOKY beat from the toy: the Skeleton, the Ghost, the Wolf, the Bat, the Flytrap and the Scientist take
   turns, then everyone plays together.
5. HAPPY HALLOWEEN, more candy, and the Owl's last hoo.

This one includes Skeleton and Slimy, which are drawn after film characters, because the request was for all of them.
Bat, Pumpkin and Spider are the toy's stand-ins (LOOK-ALIKES), so they sing in their look-alikes' sounds, as on the
toy: Bat on Skeleton's theremin, Pumpkin on Slimy's glitch, Spider on Web Hero's sync lead.

```sh
node audio.mjs ../../../build/emu/felucca.wasm halloween.wav halloween.mjs
for k in 0 1 2 3; do PAGE=halloween.html node render.mjs $((k*720)) $(((k+1)*720)) frames_h 1920 1080 & done; wait
ffmpeg -framerate 30 -i frames_h/f%05d.jpg -i halloween.wav -c:v libx264 -crf 24 -preset slow -tune animation \
  -pix_fmt yuv420p -c:a aac -b:a 160k -shortest -movflags +faststart rainbow-island-halloween.mp4
```

## The Bear and the Balloon

A third film, about 1 minute 43: the first Winnie-the-Pooh story (A. A. Milne, 1926), acted by Rainbow mode's Bear on a
new stage, a clearing in a wood. The story is Milne's (it's in the public domain in the US); nothing comes from the
Disney films. The Bear hears a buzz, climbs the honey tree, falls through the branches into the gorse bush, asks Robin
for a balloon (blue, like the sky), rolls in mud to be a little black cloud and floats up. Robin walks to and fro under
an umbrella ("tut-tut, it looks like rain"), the bees aren't fooled, Robin's popgun pops the balloon, the Bear comes down
slowly, and a butterfly lands on his nose: POOH!

New for it: Robin (a child drawn in the toy's style for the films, `kid()` in `gen_pics.py`, speaking on Flute Bird's
flute), the Bear covered in mud, the stage (the honey tree with its hole and branches, the gorse bush, Robin's cottage,
the puddle, the wood round the clearing) and the props (two balloons, an umbrella, a cork popgun, a swarm of bees).
School Bus's toms bump him down the tree, Toy Drum does the crack and the pops, the Scientist's squelch is the mud, and
Rainbow's cloud pad plays softly underneath.

`common.js` holds what the films share. The speech bubbles are laid out from the inside out: each note's head, stem,
flag and letter, then the same padding on all four sides. All the films use them.

```sh
node audio.mjs ../../../build/emu/felucca.wasm honey.wav honey.mjs
for k in 0 1 2 3; do PAGE=honey.html node render.mjs $((k*773)) $(( k<3 ? (k+1)*773 : 3090 )) frames_p 1920 1080 & done; wait
ffmpeg -framerate 30 -i frames_p/f%05d.jpg -i honey.wav -c:v libx264 -crf 24 -preset slow -tune animation \
  -pix_fmt yuv420p -c:a aac -b:a 160k -shortest -movflags +faststart the-bear-and-the-balloon.mp4
```

## Dance Party

A fourth episode, 58 seconds, to meet the dance squad (Rainbow mode's five newest friends). It's dusk on the island, and
Ducky and Kitty have a dance floor of 28 tiles that light up in the colors of the notes:

1. DANCE PARTY, a letter at a time, and Ducky's welcome.
2. The squad arrives one by one, each with its own move, as on the toy. Wobble drops in and jiggles after every note.
   The Queen Butterfly flutters in and waves her magic wand, and the disco ball comes down. Boombox lands on a hi-hat roll and
   thumps on every hit. Pom-Pom bounces in and jumps on each note. Stretch, a jack-in-the-box, pops up on its spring
   and gets taller for high notes. Then all five jump together.
3. Ducky's DANCE beat from the toy, 112 bpm. Each one takes a turn, then everyone plays the tune together while the
   camera swings from side to side.
4. DANCE SQUAD in letters, goodnight from Ducky and a giggle from Kitty.

The friends blink and open their mouths when they sing, using the eyes and mouths `gen_kid_art.py` records for the toy.
The opening (`INTRO` in `party.mjs`) is also the start of the what's-new video, drawn square with no band:
`Q="&band=0&fade=0" PAGE=party.html node render.mjs 90 738 frames_sq 864 864` (see `tools/video/record_whatsnew.mjs`).

```sh
node audio.mjs ../../../build/emu/felucca.wasm party.wav party.mjs
for k in 0 1 2 3; do PAGE=party.html node render.mjs $((k*435)) $(((k+1)*435)) frames_d 1920 1080 & done; wait
ffmpeg -framerate 30 -i frames_d/f%05d.jpg -i party.wav -c:v libx264 -crf 24 -preset slow -tune animation \
  -pix_fmt yuv420p -c:a aac -b:a 160k -shortest -movflags +faststart rainbow-island-dance-party.mp4
```

## The Christmas Sack

A fifth episode, about 1 minute 30, to meet the Christmas pack. It has two sets: the North Pole, then the island on a
snowy night, with the first film's friends asleep in a row.

1. CHRISTMAS PACK, a letter at a time, on the Sleigh's bells, over Santa's workshop at the North Pole.
2. Santa says HO HO HO (on Sax Cat's saxophone, an octave down), and the FM-1s hop out of the workshop into his sack.
   Then he reads his long list. The writing is on his side of it; we see the plain back.
3. Behind his back, the pack's friends sneak out of the workshop one by one, each with a quiet line of its own, and hop
   into the sack.
4. The sack is heavier than he thought. A rainbow comes down, and he rides it up from the Pole and down onto the island.
5. He leaves an FM-1 by each sleeping friend: the Bear, Ducky, Kitty, Frog, Bunny, the Elephant and April. Each one wakes
   and plays a little tune on it, with its own picture on the FM-1's screen.
6. No FM-1s left: he looks in, the sack wiggles, and the Christmas friends spin out and sing the start of Jingle Bells
   (James Lord Pierpont, 1857). MERRY CHRISTMAS, where to get the pack, and a short credit reel.

The pack's friends come from the pack itself: `gen_pics.py` draws them from `tools/packs/christmas.py` as
`tools/make_pack.py` does, in the order of `christmas.json`, so a friend added to the pack is in the film too. Their
sounds are the pack's, from the real thing: `audio.mjs` copies `build/packs/christmas.rbpk` into each toy, as the
installer does. Santa is drawn for the films (`santa()` in `gen_pics.py`).

```sh
python3 tools/make_pack.py christmas                       # (from the top of the repository)
node audio.mjs ../../../build/emu/felucca.wasm holiday.wav holiday.mjs
for k in 0 1 2 3; do PAGE=holiday.html node render.mjs $((k*2707/4)) $(((k+1)*2707/4)) frames_x 1920 1080 & done; wait
ffmpeg -framerate 30 -i frames_x/f%05d.jpg -i holiday.wav -c:v libx264 -crf 22 -preset slow -tune animation \
  -pix_fmt yuv420p -c:a aac -b:a 160k -shortest -movflags +faststart rainbow-island-christmas-sack.mp4
```

## The bridge films: Storybook and Prairie

Two episodes with one idea, from Josh: a rainbow joins the pack's home to Rainbow Island. The friends sing C D E F G A B,
and each note lays one stripe of the bridge in that note's color on the toy.

**The Seven-Note Bridge** (`storybook.mjs`, about 1 minute 35)

1. A big book opens on a cloud, and the Storybook pack's seven friends pop up from its pages, each with its own tune.
2. Ducky calls from Rainbow Island, a long way off. They sing the bridge, a note each. The Hare sleeps through it.
3. They cross to London Bridge. Humpty Dumpty falls off the top, and the Swan catches them.
4. The Hare wakes up and dashes over.
5. Everyone meets a friend from the island: an egg and a chick, Little Red and the Wolf, two frogs with one crown. The Cow
   jumps over the moon. They sing the end of London Bridge together.

**Home on the Range** (`prairie.mjs`, about 1 minute 40)

1. Morning on the Nebraska prairie. The Meadowlark sings from a fence post and the other seven turn up.
2. It rains, and they huddle by the Bison. When the sun comes out they sing the bridge, and the Meadowlark adds the high C.
3. They cross to Home on the Range (Brewster Higley and Daniel E. Kelley, 1870s), the Prairie Dog riding on the Bison.
4. The Sandhill Crane teaches the island its dance: a bow, a leap and a spin. Then a hoedown to Skip to My Lou.

`bridge.mjs` holds what the two stories share, `homes.js` the places (the book, the prairie, the island by day) and
`bridge.js` draws both: `bridge.html?ep=storybook` or `?ep=prairie`.

```sh
python3 tools/make_pack.py storybook                       # (from the top of the repository; or prairie, all through)
node audio.mjs ../../../build/emu/felucca.wasm storybook.wav storybook.mjs
for k in 0 1 2 3; do PAGE=bridge.html Q="&ep=storybook" node render.mjs $((k*2810/4)) $(((k+1)*2810/4)) frames_b 1920 1080 & done; wait
```

(2996 frames for the prairie.) Then `ffmpeg` as for The Christmas Sack. The copies on the site are 720p.
