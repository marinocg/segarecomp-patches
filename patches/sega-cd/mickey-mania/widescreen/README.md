# Mickey Mania (Sega CD, USA): widescreen (experimental)

The levels at 16:9, with actors drawn beside the original picture and the two counters at the ends of the view. The level beside the picture is drawn from the game's own level data.

> Internal: this package has no release pin yet, is not selected by any release and is not eligible for publication.

| | |
|---|---|
| Platform | Sega CD (Mega-CD) |
| Disc | Mickey Mania (USA): `segarecomp.disc.v1` identity `f641e9a40fd7fb75265e1627849d66ad50ef49be51261fcfc343b8e27df1057b` |
| Firmware | the built-in segarecomp firmware (no BIOS), or Sega-CD Model 2 V2.00W (USA), SHA-256 `b1c2036b79467514eaaa69c76e5ba83801621e821059caa53cb921a0b21e3af4`; only the built-in firmware was checked |
| Package | schema 3, native ABI 2 minor 8 |
| Product | needs a segarecomp newer than product pull request 358 (NTSC timing and controller register writes) |

## What you get

* **Widescreen levels.** The view stops where the game's own camera stops.
* **Actors beside the picture.** The game dropped sprites outside its 320-pixel screen. Its screen tests in all 27 level programs now reach the edges of the 16:9 view; the patched disc is built from your own disc (`disc-build`, `scripts/gen_mickey_mania_widescreen.py`) and never published.
* **Counters at the sides.** Lives at the top left, marbles at the top right.
* **Level intro frame** (the film strips) at the two edges.
* **Dither blending** starts on (`[presentation]`), because the game shades with checkerboards. You can turn it off in the viewer.

The package writes no game memory. A picture the level data does not explain is left at 4:3.

## Limitations

* 16:9 at most. Title, menus and cut scenes are not widened.
* The tower sections (6 and 22), the forward-running chase (11) and the dark section (13) stay at 4:3. Sections 5, 8 and 23 widen only part of the time.
* Section 21 stops the program, with or without this package.
* The game still decides when an object exists: an enemy or item can appear or vanish beside the original picture. The game has several sprite emitters and not all of them were widened, so some things may still stop at the original edges.
* No pause menu, level choice or rumble.
* The package is native code that you approve by its exact identity; it is not sandboxed.

## What was checked

With the built-in firmware, each of the 26 sections was started directly (in a private build) and played by a fixed input pattern at 16:9. Frames from the first part of each were looked at. Sections were **not played to their end**.

With the actor patches, only the start of the first section was compared with the unpatched game: the player and level sprites are where they were, and an enemy and music notes now show beside the picture. The other sections were not looked at with the patches.

## Tests

`tests/test_mickey_mania_widescreen.py` compiles the provider as strict C11 against the product SDK and runs it on an invented level, through a host that serves only the memory `mod.toml` declares: the margin cells, the camera limits, the column scroll rule, refusals and the two counters.
