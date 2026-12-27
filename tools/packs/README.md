# Expansion packs

A pack is more friends for the families who want them. It goes into one of the FM-1's user sample slots (USR3) from
the installer page, over USB, and Rainbow mode adds its friends after the built-in ones in PRESETS, as a family of
their own (PRESETS with OCT- or OCT+ held), named by the pack's `name`. Removing it (the installer's Remove) erases the slot's header,
and the friends go with it.

## Making one

1. `tools/packs/NAME.json`: the pack's `name` (ASCII, 16 letters at most), its `title` and `blurb` for the installer's
   shop (and `ja_title` and `ja_blurb` for its Japanese page, if wanted; and `video`, its film's file in `landing/`,
   which the shop plays, with its poster in `landing/packs/ID-film.jpg`), and for each friend its `key`, `save_id`,
   its `names` in all twelve languages (en pt de fr es it nl sv no da ja ru, 20 letters at most, capitals, the band's
   font), its `sound` (`eng`, the engine's number; `preset`, one of that engine's presets by name; `level`; `sky` and
   `beat` as kid.c's `KS_*` and `KB_*`; and if wanted `vib`, `glide`, `dist`, `kit` and `tw`, tweaks as
   `[["P_E0", 3], ...]`), and if wanted `glow` (colours that glow) and `sing` (`[x, y, half width, big]` for a face drawn
   without a `smile()`, in the drawing's own coordinates).
2. `tools/packs/NAME.py`: `PICTURES`, each friend's drawing, with `gen_kid_art.py`'s `Pic`, as the built-in friends are.
   15 colours at most.
3. `python3 tools/make_pack.py NAME` writes `build/packs/NAME.rbpk` and `NAME.png`. `tools/build.py` builds every pack,
   and the site's publish puts them at `/packs/`.

The band shows the pack's `name` as its family's. To have it in every language, add it to `KID_PACK_FAMILY` in `kid.c`
and to `WORDS` in each `tools/lang/LL.py`.

A pack friend can use only what the firmware has: its engines and presets, skies, beats and the moves every friend
gets. Its Japanese and Russian names are drawn with that build's letters, and `gen_kid_lang.py` adds the packs' names
to them; a pack made after a release, with a letter that release lacks, shows the English name there.

## Save IDs

WRITE keeps a song's band by these numbers, so each friend's is its own forever, never used by another pack, even
after a pack is retired. Built-in friends have 1 to 127 (`SAVE_ID` in `gen_kid_art.py`), packs 128 to 255.

| IDs | Pack |
| --- | --- |
| 128 to 134 | Christmas: reindeer, gingerbread, snowy owl, peppermint (once a candy cane), stocking, sleigh (with Santa in it since 23.2), Christmas tree |
| 135 to 141 | Storybook: Humpty Dumpty, Little Red, Goldilocks, hare, frog prince, fiddle cat, swan |
| 142 | Christmas: rainbow tree |
| 143 to 150 | Prairie: sandhill crane, bison, meadowlark, prairie dog, prairie chicken, pronghorn, badger, coneflower |
