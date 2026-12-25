# Earthworm Jim Special Edition (Sega CD, USA): widescreen levels (experimental)

> The level beside the picture is drawn from the game's own level data, at 16:9. Presentation only: the game is not changed. Internal: it has no package pin, is not selected by any release and is not eligible for publication.

| | |
|---|---|
| Platform | Sega CD (Mega-CD) |
| Disc | Earthworm Jim - Special Edition (USA) (RE): `segarecomp.disc.v1` identity `df37b55d74514b23eb755e5175795d5fe79a6c8c47b72f8184664de40fc52333` |
| BIOS | required, never packaged: Sega-CD Model 2 V2.00W (USA), SHA-256 `b1c2036b79467514eaaa69c76e5ba83801621e821059caa53cb921a0b21e3af4` |
| Package | schema 3, native ABI 2 minor 8 (`frame.sub_ram`, `frame.vdp`, `memory.read.sub.prg_ram`, `overlay.rgba`, `scenery.words`) |
| Product | needs a segarecomp with `frame.sub_ram` (product ADR 0405) |

## What it does

* In the scrolling levels, builds the plane A cells beside the picture from the level's block map and block table, aligned with the frame's horizontal scroll (per line) and vertical scroll (whole plane or per column; a slope is continued outwards).
* Serves a frame only when those tables reproduce the plane A cells the picture itself shows (99% or more).
* Does not show past the first or last column of the level: there the picture moves off centre.
* Leaves out the game's column of black sprites over the left 16 pixels, which would otherwise be a gap inside the wider picture.
* In a band the game holds still while the playfield scrolls (a sky picture one screen wide), fills empty margin cells by mirroring the picture's own and reports those rows as approximate.

## Limitations

* Experimental, 16:9 at most.
* Menus, title, loading, continue and cut scenes are not widened by this package.
* The far background (plane B) is left to the product's generic extension. Where it is a picture one screen wide, the margins show the backdrop or other parts of that plane.
* Mirrored sky bands are visibly mirrored.
* The game decides which objects exist and which sprites it draws; the package adds none, so enemies and items can appear or vanish beside the original picture.
* The status display stays where the 4:3 picture had it.

## What was checked

Levels were reached by writing the level number into the game's memory in a private build, then played by a fixed input pattern, at 16:9 with the console BIOS. 31 level entries were started:

* Widescreen was served and frames were looked at in 24 of them.
* 7 (entries 12 and 23 to 28) went from loading to the continue screen with no playable frame, so they are **not verified**.
* Each level was seen only for the first few seconds of play, not to its end. Bosses, the ending and the cut scenes were not inspected.

This is not full coverage of the game, and it is not a claim that every margin is right.

## Tests

`tests/test_earthworm_jim_se_widescreen.py` compiles the provider as strict C11 against the product SDK and runs it on an invented level: margin words against an independent model, the view stopping at the level's edge, refusal of a picture the tables do not explain or with a VDP window on it, and the black sprite column. Scroll bands, per-column scroll and mirroring are not covered by it.
