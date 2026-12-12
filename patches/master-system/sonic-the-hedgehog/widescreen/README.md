# Sonic the Hedgehog Widescreen (Master System)

> Authored widescreen for Sonic the Hedgehog (Master System, 1991), **presentation only**. A read-only native provider rebuilds the columns left and right of the native 256-pixel picture from the game's own level data, and serves a frame only after it has reproduced that frame's visible name table from the same data. Every frame it cannot account for (title, map, act tally, any scene it does not describe) keeps the original presentation with a stated reason. The game itself runs unchanged: no ROM edit, no write to guest state.

| | |
|---|---|
| Platform | Sega Master System |
| Revision | the one image below (USA/Europe/Brazil). A title, region or file name is never an identity |
| Package | `sonic-sms-widescreen` 0.1.0, schema 3 (`mod.toml`), native ABI 2 (minor 7). Trusted native C11 source: executable, **not sandboxed**; the user approves this exact package identity |
| Required capabilities | `frame.sms_vdp`, `frame.work_ram`, `memory.read.z80.rom`, `overlay.rgba`, `scenery.words`. No ROM edit, no guest write, no virtual sprites |
| Guest memory | reads the frame's work RAM (the floor layout, the camera and its limits, the level number and the zone's table pointers) and two declared cartridge ranges (24,655 bytes: the block attribute tables, and the block mappings with the level headers), read from your own image at run time. **Writes nothing** |
| Geometry | **16:9 is the acceptance target**; 21:9 and 32:9 are served by the same rules but are **experimental** (not separately qualified). 192-line frames only; Original and 4:3 present the unchanged picture. The Master System host does not yet enforce a manifest `[geometry]` range, so none is declared |
| Product dependencies | Master System ABI 2 minor 7: the exact-frame raster journal, provider scenery windows and placement (ADR 0356) and provider reads of declared ROM ranges (ADR 0357) |
| Publication | internal (unpublished source project, see `publication.json`) |

| Original image | SHA-256 |
|---|---|
| Sonic the Hedgehog (USA, Europe, Brazil) | `6ad738965ece231427ee046b9905cfee470d5c01220afdd934da4673e4a2458b` |

Anything else is refused by digest. The package contains no game data: the declared ranges are offsets and lengths, and every byte is read from your own image when a frame is drawn.

## How it works

The Master System name table is 32 cells wide, exactly the native picture: the game keeps no scenery beyond it. The provider therefore does not wait for the game to stream anything; it rebuilds the world:

* **World model** (`src/provider.c`): the game decompresses each act's floor layout into work RAM, one block number per 32 × 32-pixel block, rows as wide as the floor. Each block is 4 × 4 cells; the provider reads the block's 16 pattern bytes from the zone's block mappings and its priority bit from the zone's attribute table, both through the declared `z80.rom` ranges, using the pointers the game itself holds in work RAM. Any pointer outside those ranges is a scene the provider does not describe.
* **Self-verification**: before serving, the provider predicts every fully visible cell of the frame's name table (pattern, palette, flips and priority) from the camera in work RAM and the frame's scroll, and compares the prediction with the name table the frame was drawn from. The camera's own alignment is taken when it matches **exactly** (without testing its neighbours: a picture that also matches one cell away, such as a uniform screen, is served at the camera's alignment). Otherwise the work RAM copy (taken after the frame) may lead the drawn frame by one camera step, so **exactly one** of the 8 alignments one cell away must match exactly; none or two or more is declined (`mismatch`). There is no tolerance count. Two transitions of this game that the layout does not describe are explained cell by cell, each bounded, and nothing else:
  * **ring**: a collected ring's four cells (fc fd / fe ff) still in the name table where the layout already holds the empty block, as a whole 2 × 2 group only (cells of the group just outside the checked area are read too), at most 16 explained cells per frame inside the checked area (a group at its edge counts only its checked cells);
  * **flower** (Green Hill only): the game animates its flowers by rewriting name-table cells; a 2-cell row pair shows another flower pose (flower head, stem or empty) than the layout's, only as a whole pair whose shown and layout halves are both flower pairs, at most 16 explained cells per frame inside the checked area.
  Every other difference (the Bridge's unexplained 2-cell pair, title text, an unknown pattern) declines the frame. The margins always show the layout (the ring gone, the flower in its layout pose). The widened columns then come from the same layout the check confirmed.
* **Exact frame**: the check reads the frame's name table at its last active line, so the frame is declined (`bad_state`) unless the name-table base and the sprite registers held on every line (`SEGA_SMS_FRAME_REGISTERS_STABLE`) and none of the 56 name-table units was written during the display (`vram_units`). Patterns the game streams mid-frame (the player's animation) do not matter: the host composes every margin line from the patterns in effect on that line.
* **Scroll**: a frame is served only when every line has the same horizontal and vertical scroll and the display on (otherwise `bad_scroll`). Line-based palette effects (the labyrinth water) keep working: colours always come from each line's own palette.
* **Placement**: the widened view never leaves the act's horizontal extent, taken from the level header when that header describes the act in work RAM (same block mappings, attribute table and floor width, and the camera inside its extent), else from the game's current camera limits. Inside that hard bound it follows the game's *current* camera limits: at the start of an act, and where the game stops the camera at the end of an act (the sign post), in a boss arena or behind an autoscroll, the picture moves to the side so that the widened view shows the level up to the place where the game's own view stops and no further, and what lies beyond stays off screen. Elsewhere the picture is centred (`view_left`). When the current limits leave less room than the widened view (a locked camera), the right edge of the view stays at the lock and the extra columns show the part of the act behind it, as far as the act's extent allows. Where the act's extent does not allow it (the start of an autoscroll at the act's left edge, a stage whose camera is frozen at its left edge), the frame is declined: the view never shows what lies past the place where the game's own view stops. An act narrower than the widened view is declined too.
* **HUD** (`overlay.rgba`): the game draws its HUD with hardware sprites at fixed places of the native picture (the ring and time counters at the top left, the lives counter at the bottom left). On a served frame whose picture is not already at the left edge of the view, the provider redraws those sprites, from the frame's own VRAM and line palettes, at the same inset from the left edge of the widened view, and covers exactly the pixels where the native picture shows a HUD sprite with what it would show without it. The selection follows the platform renderer line by line: the sprite table up to its terminator, the first 8 sprites of each line in table order (sprite y + 1, wrapping at 256), 8 × 16 pattern pairs, the pattern base, the left shift, the first opaque sprite in front, background priority cells in front of every sprite, the blanked left column. A sprite or background pixel in front of the HUD is never covered. A box stays where the game drew it when its provenance is not exact: a line of the box with a 9th sprite, sprite zoom, sprite bits that change between lines, or a sprite-table, HUD-pattern or background-pattern unit written during the display. A sprite moves only if its place and its pattern belong to the HUD layout and its box holds a key pattern (the ring icon or the time colon; the lives icon). Both HUD layers carry `SEGA_SMS_LAYER_WITH_SCENERY`: on any frame whose scenery the host does not serve, the move and its cover are dropped together and the game's own HUD stays. The special stages' centred timer stays where it is.
* **Scene tokens**: `green-hill-1` … `sky-base-3`, `special-stage`, `other-level` (the ending's level numbers) and `other` (anything that is not a level the model reproduces).

## Coverage (16:9)

Measured on the private image with the product's headless runner (bounded frames and cycle budget): each level was entered by setting the level number in work RAM of a **research-only** build (not part of this package), then played by a scripted route (hold right, periodic jumps) for 3,000 frames. "Served" counts frames of that level whose scenery was served; the rest of each run (title, map, act tally, game over) is `other` and keeps the original picture.

| Level | Served | Declined `bad_state` (name table or registers rewritten during the display) | Declined `mismatch` |
|---|---|---|---|
| green-hill-1 / 2 / 3 | 2,435 / 2,547 / 1,390 | 14 / 1 / 0 | 0 / 0 / 0 |
| bridge-1 / 2 / 3 | 2,399 / 2,442 / 2,012 | 21 / 11 / 0 | 79 / 0 / 0 |
| jungle-1 / 2 / 3 | 1,730 / 1,241 / 2,405 | 7 / 0 / 0 | 0 / 0 / 0 |
| labyrinth-1 / 2 / 3 | 2,514 / 1,378 / 2,501 | 34 / 0 / 0 | 0 / 0 / 0 |
| scrap-brain-1 / 2 / 3 | 1,316 / 1,407 / 1,348 | 0 / 1 / 0 | 0 / 0 / 0 |
| sky-base-1 / 2 / 3 | 2,546 / 1,897 / 2,450 | 2 / 0 / 0 | 0 / 119 / 0 |
| special stages 1-8 | 2,214 / 2,542 / 2,520 / 2,541 / 2,529 / 2,541 / 2,184 / 2,229 | 9 / 5 / 27 / 6 / 18 / 6 / 25 / 11 | 0 / 0 / 0 / 0 / 0 / 0 / 0 / 0 |

55,654 level frames (frames the provider reached a level and checked), **55,258 served**, 198 declined `bad_state`, 198 declined `mismatch` (79 on bridge-1: a 2-cell tile pair the layout does not describe; 119 on sky-base-2), no provider fault. **Margin truth** (private verifier, same production provider): every served margin cell that later came into the game's own picture, at an exactly reproduced alignment from a name table every line used, was compared with what the game drew there: 436,194 agree, **0 differ** (114 more had their layout block changed in between, e.g. a collected ring). The previous tolerance-based provider served 55,528 frames on the same routes; the 270 fewer are frames it should not have served or could not verify (mid-frame name-table or register writes, unexplained cells). 21:9 and 32:9 are experimental: not re-measured with this provider. The routes do not finish every act; parts of acts the route does not reach (later sections, every boss arena) are not measured.

## Validation

* **Vanilla isolation** (re-run on this provider, 3,000 frames of scripted play through the title and Green Hill 1): on the same input, the unpatched build and the patched build at Original, 16:9 and 32:9 produce the same guest state, per-frame native picture hashes, final framebuffer and audio. The provider changes only what is presented beside the picture.
* **Save and restore** (re-run on this provider at 16:9): a state saved at frame 1,500 (verified by the host's capture/restore round trip) and restored in a new run gives the same per-frame picture hashes, RAM, VRAM and the same final widened frame as the uninterrupted run. The provider keeps no state of its own (its block cache is cleared every frame).
* **Visual sweep** (16:9, every act and special stage): presented frames at four points of each scripted run, and the last screen of every act reached by moving Sonic to the end of the act in a research-only build, were inspected. Checked: seamless scenery on both sides, the picture moved to the side at the start and at the end of each act (nothing beyond the act's ends is shown), the HUD at the left edge of the widened view with its native place covered, and the original presentation on every non-level screen.
* **Install path**: `segarecomp mod install` (stored unapproved first, then approved by its identity) and `segarecomp mod variant` on the final package.
* **ROM-free provider tests** (`tests/test_sonic_sms_widescreen.py`): a fabricated level (invented layout, mappings, attributes and header) through a mock host that serves cartridge reads only in `render` and only inside a range of this `mod.toml`. It covers centred and moved placement, the static extent, the narrow-area decline, the camera lag (unique exact neighbour; two cells, a whole plane away, ambiguous repeating worlds and repeated tiles), every unexplained cell, the ring and flower rules and their bounds and adversarial variants (partial groups, wrong places, a ring the layout still has, the wrong zone, split or foreign pairs), name-table and register writes during the display (including a unit restored to its first bytes), unrelated VRAM writes and palette-only changes that stay served, split scroll, display off, an unknown table, scene tokens, range enforcement, placement at the current camera limits, and the HUD move (masks, colours, cover, sprites in front, a 9th sprite on a line, the terminator, zoom, per-line sprite size, background priority, a wrapped sprite, HUD pattern and sprite-table writes, the pattern base). It needs `SEGARECOMP_SDK_DIR` pointing at a product with Master System ABI 2 minor 7.
* **Performance** (headless runner, one pinned core of a 4-core container, host time per frame over 2,400 level frames on each of green-hill-1, labyrinth-1, sky-base-2 and a special stage; median / p95 in ms, range over the four levels): unpatched 0.98-1.10 / 1.23-1.41; patched at Original 2.63-2.81 / 3.09-3.34; 16:9 3.02-3.26 / 3.52-4.42; 21:9 3.27-3.80 / 4.17-4.43; 32:9 4.27-4.78 / 5.19-5.65. The NTSC frame is 16.7 ms. Much of the patched cost is the headless runner's evidence (journal, hashing of every presented frame), not the provider; in an earlier profile of the 16:9 run the widescreen composer and presentation were about 12 % of the instructions.

## Limitations

* **Presentation only.** The game processes and draws objects only near its own 256-pixel view, so enemies, monitors and moving platforms appear at the edge of the native picture, not in the widened columns. Rings and everything else built into the level's blocks are shown, and a collected ring disappears from the sides too.
* Only 192-line frames with one scroll for the whole frame are served; the title, map, act tally, ending and game-over screens keep the original presentation.
* A frame whose name table cannot be reproduced uniquely is declined, so a rare frame can briefly show the original presentation inside a level (one frame on the measured routes).
* Not validated: the windowed viewer (no display was available), complete play-throughs, other aspect ratios beyond 16:9, 21:9 and 32:9, rewind in the viewer.
* A gameplay-enhanced variant (objects activated and drawn beyond the native view) is not part of this package.

## Build and install

```sh
segarecomp mod pack patches/master-system/sonic-the-hedgehog/widescreen --out sonic-sms-widescreen.segapatch
segarecomp mod install sonic-sms-widescreen.segapatch --rom <your image> --library <library> --approve <package identity>
segarecomp mod variant --library <library> --identity <package identity> --rom <your image> --cc cc --sdk-dir <segarecomp>/platforms
```

`mod pack` prints the package identity; approve only that identity. The product needs Master System native ABI 2 minor 7.
