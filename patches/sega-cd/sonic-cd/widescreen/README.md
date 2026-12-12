# Sonic CD (Sega CD, USA): authored widescreen foreground (experimental, SEG-148-T017)

> The first slice of a Sonic CD widescreen package: the foreground of **Palmtree Panic act 1, Present** is drawn into the widescreen margins from the game's own level data. Presentation only: the game is not changed. Internal: it has no package pin, is not selected by any release and is not eligible for publication.

| | |
|---|---|
| Platform | Sega CD (Mega-CD) |
| Disc | Sonic CD (USA), single-BIN image: `segarecomp.disc.v1` identity `f616ea18f5d37aa24be84aeb48635f1fc1d6890f23347612ce0fab0bb2239b92` |
| BIOS | required, never packaged: Sega-CD Model 2 V2.00W (USA), SHA-256 `b1c2036b79467514eaaa69c76e5ba83801621e821059caa53cb921a0b21e3af4` |
| Package schema / ABI | schema 3, native ABI 2 minor 7 (`native-c11`; capabilities `frame.vdp`, `frame.work_ram`, `frame.word_ram`, `memory.read.main.word_ram` (two declared main Word RAM ranges, 65,044 bytes), `scenery.words`) |
| Product | needs a segarecomp with Sega CD presentation output (product ADR 0358, ABI 2 minor 7). The product revision this repository pins (`scripts/PRODUCT_REF`) predates it: the pin must move before this project can be checked, packed or built by CI |
| Scope | the foreground (plane A) beside the picture in the running stage of Palmtree Panic act 1 Present; picture centred; verified at 16:9 only (`aspect_max = "16:9"`) |
| Not in scope | the background (plane B, left to the product's generic extension), objects and enemies beyond the original 320-pixel view (the game does not draw them), every other stage and time period, special stages, title, menus, cut scenes, D.A. Garden, demos; these are presented as the original picture or the generic extension |

## What the provider does

The provider (`src/provider.c`) runs once per presented frame, against copies of that frame (the exact-frame `render` callback). It never writes guest memory and keeps no state between frames.

* **Foreground cells.** For every plane A cell the host asks beside the picture, it builds the name-table word the game would have drawn there: level layout (main work RAM) to 256 x 256 chunk (main Word RAM: the live copy the stage plays from, which the game modifies during play) to 16 x 16 block (main work RAM) to name-table word, with the game's priority, palette and flip rules. The cells are aligned with the frame's own horizontal and vertical scroll (one scenery window per side and the per-row origin delta, ABI 2 minor 3). Tiles are the ones already in VRAM.
* **Scene identification, from the game's state and the frame's own VDP state.** A frame is served only when: main Word RAM belongs to the main processor at the frame's end and holds a stage program; the stage is running (not initialising, not warping, not a demo); zone, act and time period are those of the verified scope; the frame's VDP configuration is the stage's (H40, 224 lines, 64 x 32 planes, per-line horizontal and full-screen vertical scroll, no window); and the scroll the VDP applied agrees with the game's camera. Everything else is declined (`UNSUPPORTED_SCENE`, `BAD_STATE` or `BAD_SCROLL`) and shown by the host as the original picture with its generic extension.
* **Load generation.** The foreground layout must have the fingerprint of the verified stage file (a 32-bit hash of its foreground layout, computed from the user's own disc; no layout byte is stored here), and every plane A cell of the visible picture must equal the reconstruction exactly, so layout, blocks and chunks are proven to be the ones the game drew the picture from. The one exemption is the picture's boundary 16-pixel blocks (the block columns containing its first and last pixel column, and the block rows containing its first and last line): the game draws the block column or row a camera move exposes in its vertical-blank routine, which can still be running when the frame's display starts, so the frame-start name table may still hold the plane's previous content there. A stale or different load, or a block the game replaced during the active display, is declined (`BAD_STATE` / `MISMATCH`).
* **No guessing.** A margin cell that cannot be derived unambiguously (left of the level's first column, beyond its last chunk, a blank chunk whose block-0 art is not blank) declines the frame's scenery.

## Limitations

* Experimental. Only the scope above; the background beside the picture is the generic extension, which can repeat or omit parallax content; objects are not drawn beyond the original view.
* Near the left end of the level (camera within the margin of the first column) the frames are declined, so the margins show the generic extension there.
* Native code is trusted code, compiled into the program: it is not sandboxed.
* Needs the product revision with Sega CD presentation output (see Product above). The launcher does not present Sega CD mods; presentation is reached through the product's headless and viewer routes.

## Tests

`tests/test_sonic_cd_widescreen.py` compiles the provider as strict C11 against the product SDK and drives it through a mock Sega CD host on a **fabricated** stage (layout, chunks, blocks and name table generated from arithmetic patterns; no disc, BIOS or game data), checking every asked margin cell against an independent model, the declines for every out-of-scope or inconsistent state, the declared Word RAM ranges and the absence of guest writes. Verification against the real disc is local and recorded only as aggregate outcomes.
