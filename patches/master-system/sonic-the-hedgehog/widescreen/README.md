# Sonic the Hedgehog Widescreen (Master System)

> Authored widescreen for Sonic the Hedgehog (Master System, 1991), **presentation only**. A read-only native provider rebuilds the columns left and right of the native 256-pixel picture from the game's own level data, and serves a frame only after it has reproduced that frame's visible name table from the same data. Every frame it cannot account for (title, map, act tally, any scene it does not describe) keeps the original presentation with a stated reason. The game itself runs unchanged: no ROM edit, no write to guest state.

| | |
|---|---|
| Platform | Sega Master System |
| Revision | the one image below (USA/Europe/Brazil). A title, region or file name is never an identity |
| Package | `sonic-sms-widescreen` 0.1.0, schema 3 (`mod.toml`), native ABI 2 (minor 7). Trusted native C11 source: executable, **not sandboxed**; the user approves this exact package identity |
| Required capabilities | `frame.sms_vdp`, `frame.work_ram`, `memory.read.z80.rom`, `scenery.words`. No ROM edit, no guest write, no virtual sprites, no overlay |
| Guest memory | reads the frame's work RAM (the floor layout, the camera and its limits, the level number and the zone's table pointers) and two declared cartridge ranges (24,655 bytes: the block attribute tables, and the block mappings with the level headers), read from your own image at run time. **Writes nothing** |
| Geometry | any aspect the product plans (validated: 16:9, 21:9, 32:9); 192-line frames; Original and 4:3 present the unchanged picture |
| Product dependencies | Master System ABI 2 minor 7: the exact-frame raster journal, provider scenery windows and placement (ADR 0355) and provider reads of declared ROM ranges (ADR 0356) |
| Publication | internal (unpublished source project, see `publication.json`) |

| Original image | SHA-256 |
|---|---|
| Sonic the Hedgehog (USA, Europe, Brazil) | `6ad738965ece231427ee046b9905cfee470d5c01220afdd934da4673e4a2458b` |

Anything else is refused by digest. The package contains no game data: the declared ranges are offsets and lengths, and every byte is read from your own image when a frame is drawn.

## How it works

The Master System name table is 32 cells wide, exactly the native picture: the game keeps no scenery beyond it. The provider therefore does not wait for the game to stream anything; it rebuilds the world:

* **World model** (`src/provider.c`): the game decompresses each act's floor layout into work RAM, one block number per 32 × 32-pixel block, rows as wide as the floor. Each block is 4 × 4 cells; the provider reads the block's 16 pattern bytes from the zone's block mappings and its priority bit from the zone's attribute table, both through the declared `z80.rom` ranges, using the pointers the game itself holds in work RAM. Any pointer outside those ranges is a scene the provider does not describe.
* **Self-verification**: before serving, the provider predicts every fully visible cell of the frame's name table (pattern, palette, flips and priority) from the camera in work RAM and the frame's scroll, and compares the prediction with the name table the frame was drawn from. If the camera's own alignment does not reproduce it, the 81 alignments within four cells either way are tried; **exactly one** must reproduce it. The game redraws a few cells one frame after it changes the layout (a collected ring's 2 × 2 cells, the edge of a fast vertical scroll), so an alignment may disagree on **at most 8 cells**; two alignments within that bound are ambiguous and the frame is declined (`mismatch`). The widened columns then come from the same layout the check confirmed.
* **Scroll**: a frame is served only when every line has the same horizontal and vertical scroll and the display on (otherwise `bad_scroll`). Line-based palette effects (the labyrinth water) keep working: colours always come from each line's own palette.
* **Placement**: the widened view stays inside the act's horizontal camera extent, taken from the level header when that header describes the act in work RAM (same block mappings, attribute table and floor width, and the camera inside its extent), else from the game's current camera limits. Some acts lock the camera (autoscroll, boss arenas); the static extent keeps the widened view on the act's real world there. The picture is centred when both sides fit, otherwise moved as little as needed (`view_left`); an area narrower than the widened view is declined.
* **Scene tokens**: `green-hill-1` … `sky-base-3`, `special-stage`, `other-level` (the ending's level numbers) and `other` (anything that is not a level the model reproduces).

## Coverage (16:9)

Measured on the private image with the product's headless runner (bounded frames and cycle budget): each level was entered by setting the level number in work RAM of a **research-only** build (not part of this package), then played by a scripted route (hold right, periodic jumps) for 3,000 frames. "Served" counts frames of that level whose scenery was served; the rest of each run (title, map, act tally, game over) is `other` and keeps the original picture.

| Level | Frames | Served | Declined |
|---|---|---|---|
| green-hill-1 / 2 / 3 | 2,446 / 2,545 / 1,390 | all | 0 |
| bridge-1 / 2 / 3 | 2,499 / 2,453 / 2,012 | all | 0 |
| jungle-1 / 2 / 3 | 1,737 / 1,241 / 2,405 | all | 0 |
| labyrinth-1 / 2 / 3 | 2,548 / 1,378 / 2,501 | all | 0 |
| scrap-brain-1 / 2 / 3 | 1,316 / 1,408 / 1,348 | all | 0 |
| sky-base-1 / 2 / 3 | 2,548 / 1,897 / 2,450 | all but one | 1 (`mismatch`, sky-base-2) |
| special stages 1-8 | 2,223 / 2,547 × 5 / 2,209 / 2,240 | all | 0 |

55,529 level frames, 55,528 served, no provider fault. 21:9 and 32:9 give the same counts on the levels checked (green-hill-1, bridge-2, labyrinth-1, sky-base-2, special stage 3). The routes do not finish every act; parts of acts the route does not reach (later sections, every boss arena) are not measured.

## Validation

* **Vanilla isolation**: on the same input, the unpatched build and the patched build at Original, 16:9 and 32:9 produce the same guest state, per-frame native picture hashes, final framebuffer and audio. The provider changes only what is presented beside the picture.
* **Save and restore**: a state saved at frame 1,500 (verified by the host's capture/restore round trip) and restored in a new run gives the same per-frame picture hashes, RAM, VRAM and the same final widened frame as the uninterrupted run. The provider keeps no state of its own (its block cache is cleared every frame).
* **Install path**: `segarecomp mod install` (refused without approval, then approved by identity) and `segarecomp mod variant` on the final package.
* **ROM-free provider tests** (`tests/test_sonic_sms_widescreen.py`): a fabricated level (invented layout, mappings, attributes and header) through a mock host that serves cartridge reads only in `render` and only inside a range of this `mod.toml`. It covers centred and moved placement, the static extent, the narrow-area decline, alignment search, the late-cell tolerance and its limit, split scroll, display off, an unknown table, scene tokens and range enforcement. It needs `SEGARECOMP_SDK_DIR` pointing at a product with Master System ABI 2 minor 7.
* **Performance** (headless runner, 3,000 frames, one core): unpatched 1.05 ms per frame; patched 2.8 ms at Original, 3.1 ms at 16:9, 4.4 ms at 32:9. Most of the headless difference is the runner's evidence hashing of every presented frame; in a profile of the patched 16:9 run the widescreen composer and presentation are about 12 % of the instructions.

## Limitations

* **Presentation only.** The game processes and draws objects only near its own 256-pixel view, so enemies, monitors and moving platforms appear at the edge of the native picture, not in the widened columns. Rings and everything else built into the level's blocks are shown, and a collected ring disappears from the sides too.
* The HUD stays where the game draws it, at the top left of the native picture.
* Only 192-line frames with one scroll for the whole frame are served; the title, map, act tally, ending and game-over screens keep the original presentation.
* A frame whose name table cannot be reproduced uniquely is declined, so a rare frame can briefly show the original presentation inside a level (one frame on the measured routes).
* Not validated: the windowed viewer (no display was available), complete play-throughs, boss arenas, other aspect ratios beyond 16:9, 21:9 and 32:9, rewind in the viewer.
* A gameplay-enhanced variant (objects activated and drawn beyond the native view) is not part of this package.

## Build and install

```sh
segarecomp mod pack patches/master-system/sonic-the-hedgehog/widescreen --out sonic-sms-widescreen.segapatch
segarecomp mod install sonic-sms-widescreen.segapatch --rom <your image> --library <library> --approve <package identity>
segarecomp mod variant --library <library> --identity <package identity> --rom <your image> --cc cc --sdk-dir <segarecomp>/platforms
```

`mod pack` prints the package identity; approve only that identity. The product needs Master System native ABI 2 minor 7.
