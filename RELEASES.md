# Rainbow mode's releases

Each release gets a number and a friend's name. The names go through the alphabet, a letter further each time, the way
Ubuntu names its releases after animals: 1 was Axolotl, 2 Bunny, 3 Cupcake, 4 Disco Moth. Q, X and Z have no friend yet,
so those releases will have to bring one.

A whole number is a what's-new update. A fix between two of them adds .1, .2 and keeps the name (4.1 is still Disco
Moth). Felucca's own version (1.1.5) stays underneath, and the full Felucca shows both: v1.1.5-rb4.

Releases 1 to 3 were numbered later, counting back from the tour videos on the website.

## Making a release

Add a section at the top of the list below, in the same form as the others, and push. `tools/releases.py check` makes
sure the number comes next, the name starts with the right letter and is one of the toy's own friends (not a
look-alike), and the date is in order. The workflow then puts the number and the friend on the toy (hold HOME), the
website, the installer and the browser version, and makes a GitHub release with the FM-1 packages.

## 23.3 · Whale · January 1, 2027

- KNOB 2 at night: the filter has a little resonance from its first step, so night sounds a touch more like a radio. At zero
  nothing changes.
- WIGGLE (KNOB 4) starts faster: the first step wobbles at 6.3 Hz, up from about 2.5 Hz, and with about half the pitch.
  Through steps 1 to 5 the pitch stays at that half and the wobble slows down to its old speed. From step 6 the pitch
  comes back up, and at the top it is as before.

## 23.2 · Whale · January 1, 2027

- The MASTER knob goes all the way up to the grown-ups' VOLUME. Before, the top of the knob could stop short of it, or
  run past it with nothing to show. Now the grown-ups' level is full clockwise and zero is zero, with the same feel
  across the turn.

## 23.1 · Whale · December 25, 2026

- OCT- and OCT+ move the keys an octave down and up again, two each way, and the friend grows and shrinks with them. The
  staff writes 8VA or 8VB. Since release 21 there had been no way to change octaves.
- Families are on PRESETS now. Hold OCT- or OCT+ and turn PRESETS to go a family at a time. The octave stays where it was.
- The friends in a pack are one step to the left of Ducky on PRESETS.
- KNOB 1 is still the buddy, and it sings along in any octave.

## 23 · Whale · December 25, 2026

- A new friend, Pixel: a QR code with a face, in the SPACE family after the Robot. Leave it alone for a few seconds and it
  holds up a real QR code that a phone can scan. It opens the new page about the expansion packs. Any key brings Pixel
  back.
- The website has an Under the hood page. Tap any friend, the packs' too, to hear it and see what its sound is made of.
- The expansion packs have a page of their own, with every pack's friends and how to add them. It works on any phone,
  though putting a pack on still takes Chrome or Edge on a computer or an Android phone.
- A short video on that page shows how to add a pack. The installer links to it.

## 22 · Vacuum · December 25, 2026

- A third expansion pack, Prairie, with eight friends from Nebraska: a sandhill crane, a bison, a meadowlark (the state
  bird, on a fence post), a prairie dog at the door of its burrow, a prairie chicken with its orange cheeks puffed out,
  a pronghorn, a badger and a purple coneflower. The meadowlark plays a flute to a hoedown, the prairie dog yips and the
  badger growls.
- An FM-1 still holds one pack at a time, so adding Prairie takes Christmas or Storybook off. It's in the browser version
  too.

## 21 · Unicorn · December 24, 2026

- KNOB 1 brings in a buddy. Turn it up and a second, smaller friend stands beside yours and sings along with every key:
  a third above, then a fifth, then an octave. One key makes harmony, and the staff writes both notes. Turn it back down
  and your friend sings alone.
- It works in 1 FRIEND, in ACCORDION's tune and in FOLLOW, so the songs can be sung as duets. A drum friend's buddy just
  hops along.
- Every friend gets a little bigger on low keys and a little smaller on high ones.
- KNOB 1 used to move the keys up and down an octave, which OCT- and OCT+ did too until release 20. The keys now always
  play their own notes. SQUEAKY and GIANT still take the friend an octave up or down.
- With a buddy, Robot uses his robot sound instead of saying the letters.

## 20 · Triceratops · December 24, 2026

- The friends live in families now: Ducks, Pets, Farm, Zoo, Birds, Pond, Ocean, Dinos, Garden, Food, Monsters, Magic,
  Heroes, Space, Things That Go, The Band and the Dance Squad. OCT+ jumps to the next family and OCT- to the one before,
  with the family's name on the screen. No more turning past 80 friends to get to the fire truck.
- PRESETS still goes one friend at a time, family by family. A pack is a family of its own, so Christmas is one press of
  OCT- from Ducky.
- OCT- and OCT+ used to make the friend bigger and smaller. KNOB 1 still does that.
- Songs you wrote keep their friends.

## 19 · Snowman · December 19, 2026

- Expansion packs work on the SMK-37 too. Its flash has room for only two sample slots, so a pack goes in a space of
  its own there, the 40 KB after them that the SMK-37's own firmware leaves unused. Its samples stay as they are.
- The colorful sparkle a key sent up is gone. It didn't work well enough to keep.

## 18 · Rainbow · December 19, 2026

- The Christmas pack has an eighth friend: a rainbow tree, striped red, orange, yellow, green, blue and purple from the
  star down, with little lights that glow. It plays a bell tree (it had to) to a dance beat under a rainbow sky.
- The candy cane is a peppermint now: a round red and white mint in its wrapper, with a face in the middle. Songs written
  with the candy cane play with the peppermint.
- Already have the Christmas pack? Add it again from the installer to get both.

## 17 · Queen Butterfly · December 18, 2026

- A second expansion pack, Storybook, with seven friends from old nursery rhymes and fairy tales: Humpty Dumpty on his
  wall, Little Red with her basket, Goldilocks and her porridge, the hare from the race with the tortoise, the frog
  prince with his golden ball, the cat with the fiddle from Hey Diddle Diddle, and the ugly duckling, grown into a swan.
  The cat plays a hoedown, of course.
- An FM-1 holds one pack at a time for now, so adding Storybook takes Christmas off, and the other way round. Both are
  in the browser version too.

## 16.1 · Penguin · December 18, 2026

- The installer page works again. Since 16 it showed empty boxes and its buttons did nothing: two pieces of its code had
  the same name, and that stopped the whole page.
- A new look for the installer, in the colors of the rest of the site, laid out like Rainbow Wave's: one card to
  install, one for the expansion packs, one for the name, and the help underneath. Thanks to Charles Vestal, whose
  fm1-base installer it follows.
- Before an install, a box asks you to back up first and tick that you did, instead of a pop-up.
- Expansion packs have a shop of their own on the installer: each pack with its picture, how many friends, Add, Remove
  and Try. New packs show up there by themselves.
- "What's on my FM-1?" under the packs asks the FM-1 which pack it has and shows how many of its 16 pack friends are
  in use, on a bar. It checks again by itself after Add or Remove. The FM-1 needs 16.1 for this.
- The download note no longer says the Install button backs up the FM-1. It doesn't; the editor does.

## 16 · Penguin · December 17, 2026

- Expansion packs: extra friends you can add to an FM-1 from the installer page, over USB in a few seconds, and remove
  again. They come after the others in PRESETS, with their own pictures, sounds, skies, beats and names in every
  language. A song written with them keeps its notes if the pack goes.
- The first pack is Christmas: a reindeer, a gingerbread friend, a snowy owl, a candy cane, a stocking, a sleigh and a
  Christmas tree. Try them in the browser version too.

## 15 · Owl · December 17, 2026

Ten new little moves for the friends:

- A new friend slides in from the side you turned PRESETS toward, with a hop.
- After a minute with nothing played, the friend dozes off: eyes shut, slow breaths and Zs floating up. A key wakes it.
- Every friend squishes a little on a low key and stretches a little on a high one.
- Each key sends a sparkle up in its note's color (friends without a mouth send their music notes as before).
- A wrong answer in GUESS, HIGH OR LOW, ECHO BEAT or COPY ME gets a quick shake of the head.
- A win gets two big hops and a spin, on top of the confetti.
- The eyes glance toward the key, left for low notes and right for high ones.
- A hat lands a moment after the hop, and floats up a little on the way down.
- The star you win flies up to the top corner.
- In 3 FRIENDS, the two friends at the sides lean in while they sing.

## 14 · Noodle · December 17, 2026

- Rainbow mode in Russian, thanks to Undiy on GitHub: everything on the screen in Cyrillic capitals, the notes as ДО РЕ
  МИ, the friends' names in Russian, and two Russian songs in FOLLOW, Ёлочка and Во поле берёза стояла. The other
  versions play them too, with a Russian flag.
- The installer and the FM-1 say Rainbow mode, not only Felucca, so it's clear what you're putting on it. Thanks to
  mentoc3000 on GitHub.
- The site keeps working if a firmware build fails: the pages show only the links that work, and the browser version
  is always there. Thanks to mentoc3000 too.

## 13 · Mango · December 17, 2026

- A new friend: Mango, an eager puppy with a mango-orange coat, floppy ears and its ball. Every note is a happy yip,
  and its tail wags while it sings.
- The Strawberry is one smooth berry now: round on top, tapering to a soft point, lit from one side, with a crown of
  leaves.

## 12.1 · Ladybug · December 17, 2026

- Noodle has some shading now, in the same shape as the drawing: lit from the top left, with a rounded head and body,
  a little shine on top of the head, and shadow on the far side.

## 12 · Ladybug · December 16, 2026

- Flats: a chord is spelled the way musicians write it, so C D# G is C Eb G, a C minor chord, and the staff writes
  flats too, so it agrees with the band. A black key on its own is a flat (Eb). Thanks to kbrooks on GitHub. Robot
  goes along: a black key says its flat's letter (Eb says E).
- Saved songs keep their friends and beats. Each friend and beat has a number of its own now, so a song you wrote
  still has the same band after new friends join the list. Opening WRITE with a full band no longer swaps one of them
  out for the friend you came in with. Thanks to mentoc3000 on GitHub.

## 11.1 · Kitty · December 16, 2026

- Mouths in the right place: Skeleton's opens at its grin now, not over its nose, and the Frog's, the Penguin's, Beat
  Bot's, the Monkey's and the Sheep's are centered between their eyes. Sax Cat (the sax is in its mouth) and Noodle
  (its tongue is out) send music notes up instead.

## 11 · Kitty · December 16, 2026

- Robot talks! On each key it says the letter, in a voice like an old Speak & Spell, at the note's pitch: C, D, E, F, G,
  A, B. A black key says the letter below it. It talks when the keys play one note each, in English with C D E. The
  voice is from Mutable Instruments Plaits by Emilie Gillet, by way of Aaron Grando's Plaits port for the FM-1. The
  shorter loops and tighter pictures in 10.1 made room for it.
- A new friend: Noodle, a black pup drawn by a 9-year-old after her family's dog (zreese on GitHub sent it in). Every
  note is a giant dog's yawn that slides up into a whine and lands on its key.
- The Dutch version reads better, thanks to rondlite on GitHub: some names were fixed (one had a rude double meaning in
  Dutch), and some lines were finished or made grammatical.

## 10.1 · Jellyfish · December 16, 2026

- Room for new sounds: the friends' pictures are packed tighter, and the flute's and sax's held notes loop over a
  shorter stretch of the recording. The firmware is 53 KB smaller. Nothing looks different, and Flute Bird and Sax Cat
  sound the same. Rainbow is a little quieter, because its cloud of sound is made from the same recordings.

## 10 · Jellyfish · December 16, 2026

- Every friend sings with its face now. Their mouths open while their sound plays, ducks through their beaks. The friends
  that had their mouths drawn wide open, like the Monsters, the Ghost and the T-Rex, now smile and open up to sing.
- A friend with no mouth, like the train, the helicopter or the scissors, sends little rainbow music notes floating up
  instead.
- The Rocket has a little pilot looking out of its window, pink cheeks and all.
- The Rocket's sound plays every note now. Above F it used to stay on F.
- Crab wears its hat on top of its eyes, not over them.

## 9 · Ice Cream · December 9, 2026

- Two new games on ALGORITHM, from Rainbow Wave. ECHO BEAT: the friend plays a rhythm and writes it on the staff as it
  goes, quarters and eighths and dotted quarters, so it can be read as well as heard. Then your kid taps it back on any
  key, at their own speed, and each note tapped turns green. The rhythms get harder as they get them right.
- HIGH OR LOW: two notes play, then OCT+ if the second was higher, OCT- if lower. An octave apart at first, then
  closer, down to a half step. No key lights up while the notes play, so the keys never give the answer away.
- Both are on every language's version.

## 8.2 · Hot Dog · December 9, 2026

- GUESS's question mark is now the same one Rainbow Wave uses, so the two match.

## 8.1 · Hot Dog · December 9, 2026

- The cards that explain each game when ALGORITHM turns now look like Rainbow Wave's: a box in the friend's own color,
  with a white edge and white letters.
- GUESS's picture has a clearer question mark, with a proper hook, stem and dot.

## 8 · Hot Dog · December 7, 2026

- Favorite songs for FOLLOW, an idea from u/recore_87 on Reddit. Hold HOME for a second and keep holding it: SEQ goes
  through every song, and REC puts a heart on the one showing, or takes it off. Let go of HOME, and SEQ goes through
  only the hearted songs. With no hearts, it goes through all 102 as before. The hearts stay after power-off, and on
  the same songs when a later release adds more.

## 7 · Giraffe · December 3, 2026

- A new friend, the Hot Dog, in its bun with mustard and ketchup. It plays a kazoo-ish voice and loves a polka. A fan
  in Norway asked for it: their first song on the piano, 30 years ago, was Pølser her, the Norwegian Hot Cross Buns,
  which is all about hot dogs with ketchup and mustard.
- The Norwegian version has 14 songs now, from the same fan's list of the ones kids there learn first: Pølser her,
  Lisa gikk til skolen, Lille Petter edderkopp, Gratulerer med dagen, Sov i ro, Veldig glad, Alle fugler and the ones
  it had. Pølser her shows the Hot Dog.
- Every version now has 102 songs, with Lisa gikk til skolen joining the other versions' songs under the Norwegian
  flag.

## 6 · Flute Bird · December 3, 2026

- Every version has all the songs now, 101 in each. FOLLOW plays the version's own songs first, then the songs from
  the other languages, each tune once, with a little flag at the corner of its picture to show where it's from. The
  idea came from u/comsK and u/Competitive_Tank_150 on Reddit.
- In the Japanese version, the songs from the other languages show their names in capitals, and the Japanese songs
  show theirs in romaji everywhere else.

## 5.2 · Elephant · December 2, 2026

- Fixes from Felucca 1.8.4. The biggest is for the screen: some newer FM-1s showed washed-out colors, no reds or a
  blank screen. The toy now sets the screen up the way the FM-1's own firmware does.
- Friends that use TRIO don't click any more when a note plays again before the last one has faded.
- Smaller fixes from Felucca for MIDI over the TRS jack, the Felucca editor, FX LATCH and LOFI's tone at extreme
  settings. The names of everyone who made them are in CREDITS.md.

## 5.1 · Elephant · December 1, 2026

- In WRITE, the keys for the notes in the yellow column light up, so a child can see what's written there. While the
  song plays, the keys light along with it (@mentoc3000 on GitHub, as are the next two).
- A song in WRITE keeps its tempo. Before, turning only SELECT and nothing else lost the new speed at the next save.
- The browser version open in two tabs can't wipe a saved song any more. One tab saves, and the other says its changes
  are only for now.

## 5 · Elephant · November 30, 2026

- Twelve effects on the top row, two on each button: a tap for the first, another tap for the second, another for off.
  The second one's light blinks. The new ones are BUZZ, CAVE, UNDERWATER, MAGIC, ROBOT and RADIO.
- The effects change the friend's sound only. The beat plays on as it was, and night still darkens all of it.
- An effect stays on until it's tapped off or the FM-1 is switched off. SLEEPY doesn't wake up by itself any more.
- HICCUP, BUZZ and BACKWARDS follow the friend's notes and stop a moment after it goes quiet. FREEZE still holds what
  it caught.
- The Disco Moth is now the Queen Butterfly, with a crown and a magic wand, at a young fan's request. Same sound, and
  her sparkles, crown and wand glint.

## 4.1 · Disco Moth · November 29, 2026

- Stretch has a new look: a jack-in-the-box on a spring, in a jester's hat with a bell on each point. Same swoopy sound,
  and it still springs up for the high notes and squashes into its box for the low ones.
- In seven languages its name was "long neck". Now it's FEDERMANN, FJEDER, SPRETTEN, STUDSEN, RESSORT, MOLLA and
  VEERTJE.

## 4 · Disco Moth · November 29, 2026

- The dance squad: Wobble, the Disco Moth, Boombox, Pom-Pom and Stretch, five new friends with their own sounds and
  moves. That makes 100 friends.
- Friends blink, and they open their mouths when they sing. The Butterfly, the Disco Moth and the Bat flap their wings,
  the Bee, the Firefly and the Ghost hover, and the Firefly's light glows.
- A low-battery sign at the band's top right, only when the battery is low. A long name moves over to make room for it.
- Hold HOME and the band shows this release: its friend, its number and its name.
- A new one-minute video on the front page, starting with the dance squad's arrival from a short film.

## 3 · Cupcake · November 17, 2026

- FM-1s sold from autumn 2026 have a new flash chip (UC25HQ80). Rainbow mode now knows it, so they can save and be
  updated, and the installer walks a stuck one through a rescue.
- A Peacock, with a shimmer that runs across its tail (u/Quaglek's daughter's idea).
- Ten more songs to learn in FOLLOW, 34 in all, each with a friend's picture so a child who can't read yet knows which
  song it is (u/jrej). SEQ lights up where it picks the song.
- KEY, for grown-ups: hold HOME, then turn SELECT to move the whole toy up or down, like a capo.
- CHORDS plays every chord in full on every friend (@eyeball226 on YouTube).
- The front page counts installs and plays.

## 2 · Bunny · November 5, 2026

- Rainbow mode in ten more languages, each its own firmware: Portuguese (u/Competitive_Tank_150), Spanish, French,
  Italian, German, Dutch, Swedish, Norwegian, Danish and Japanese.
- Note names as DO RE MI, for the grown-ups to switch on (u/Competitive_Tank_150).
- Hats that fit every friend's head.
- 3 FRIENDS plays a major chord on every key.
- Seven more songs to learn in FOLLOW, and a card that says how each ALGORITHM setting plays.
- A switch for the staff, and KNOB 3 and KNOB 4 (ECHO and WIGGLE) work again.
- Every control on one page of the website, and a check in the installer before it writes anything.

## 1 · Axolotl · October 21, 2026

- 18 more friends, in sets: 94 in all.
- Ten hats, and three friends that play real recordings.
- COPY ME, a memory game: the friend plays a pattern and the child plays it back.
- Stars for every game won, and secrets at 10, 25 and 50 stars: a hat, the northern lights and a secret friend.
- Seven more beats, and a break beat played from Felucca's own drum loop.
- WRITE loops, with a new friend on each layer.
- Nine more songs to learn in FOLLOW, four more skies, a cheer when something is won, and a warmer sound for small
  speakers and children's headphones.
