# Beyond Oasis (Genesis, USA): Enhanced

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 with authored scenery** on 174 of the game's 179 maps, **palace arcades** wherever a screen has nothing beside the picture, the health gauge (and a boss's) at the edges of the view, an options menu over the game's own item ring, and gamepad rumble. One native provider: no ROM edit and no guest code. With the default options no guest memory is written, and the package has no access to the cartridge SRAM: the game's own save routine is the only writer of the battery save.

**Status: version 0.2.0, not in a release yet; it needs segarecomp v0.13.0 or later.** Version 0.1.1 (16:9 scenery and the chords, segarecomp v0.11.0 or later) is published in patches release [v0.6.0](https://github.com/marinocg/segarecomp-patches/releases/tag/v0.6.0).

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA, 8 KiB battery SRAM on the odd lane declared by its header). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**; the user approves this exact package identity |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram`, `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble`. No SRAM capability, no function hook, no ROM edit |
| Guest memory | reads: the current map word, two map-loaded words, the ring's flag, the hit points and their maximum. **Writes: only the hit points (one declared word, 0x1A72), only by RESTORE HEALTH and the DAMAGE option.** The widescreen path writes nothing: it reads the frame's own copies of work RAM and VRAM |
| Geometry claim | `aspect_max = 2:1`, 19 scenes `region-NN` (`scenery`, `actors`) covering the 174 verified maps |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Comfort, Dither Blending `checkerboard` |

| Original image | SHA-256 |
|---|---|
| Beyond Oasis (USA) | `eb19bda4982366a2fd43d65ab8a7f9709d83a8cc902c14a682c088c16359c263` |

You must supply the original image yourself. No game data (ROM bytes, maps, graphics, tables, disassembly, traces, screenshots, save files) is in this repository, and the package embeds none: every scenery word it presents is read from the running game's memory at the frame being produced.

```sh
segarecomp mod check patches/genesis/beyond-oasis/enhanced
segarecomp mod build patches/genesis/beyond-oasis/enhanced --out beyond-oasis-enhanced.segapatch --cc cc --sdk-dir <product>/platforms
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## New in 0.2.0

- Scenery up to 2:1 instead of 16:9 only.
- Arcades beside every screen without scenery (the title, menus, story scenes, the five other maps, GAME OVER), where 0.1.1 showed the original presentation.
- A map narrower than the view stands still in its middle between two arcades. Maps that are stored wider than they are drawn end where their drawing ends.
- The health gauge at the edge of the view, on the side the game chooses; a boss's gauge at the other.
- An options menu, a no-damage option and rumble. The chords of 0.1.1 still work.

A save state taken with 0.1.1 cannot be loaded with 0.2.0; the game's own diaries can.

## Options menu

**START** opens the game's item ring, as always. **Hold START** for a moment, or hold it in the open ring, and the options menu opens over it. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value, A or C confirms, B or START closes the menu and the ring.

| Option | Values | Effect |
|---|---|---|
| RESUME | | back to the game |
| HEALTH GAUGE | WIDE (default), CLASSIC | at the edge of the view, or where the game draws it |
| RUMBLE | ON (default), OFF | gamepad rumble for a hit, a defeat and a recovery |
| AUTO-REPEAT B | OFF (default), ON | B held is delivered as B pressed every other frame. **Changes gameplay** |
| SWAP B AND C | OFF (default), ON | the two buttons change places |
| DAMAGE | NORMAL (default), HALF, NONE | HALF: half of the hit points lost are kept, the odd one is carried. NONE: they are written back. A drop to 0 always counts in full: never a revival. **Changes gameplay** |
| RESTORE HEALTH | | hit points to their maximum; never revives. **Changes gameplay** |

**The chords.** Hold A + B + C together with one direction for 8 frames: Left toggles auto-repeat, Right the swap, Down half damage, Up restores the health. The game sees neither the chord nor the direction. A small notice at the bottom left shows a change for two seconds, and the list while the chord is held.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Widescreen: authored scenery

The game decompresses the current map into work RAM when it enters a map (its loader puts every map after a 4-byte header) and keeps, for each of the two planes, a scroll record: the camera, the scroll values it writes to the VDP, the map's address, width, height and row stride, and a flag that says whether the plane is drawn from the map or filled with one blank tile. It copies map words to the plane verbatim and wraps around the map, but **it draws only the 41 x 29 cells around the picture**, so the cells beside the picture hold the previous map's leftovers. That is why the generic extension failed on the beach and the village and on most maps (the earlier measurement: 112 maps with stale margins).

This provider rebuilds those cells from the same map and hands them to the host as **two scenery windows per plane** (20 x 30 cells each, left and right of the picture) through `scenery.words`; the host composites them and the sprites the game already submitted. It is generic over the game's own map format: no map, tile or table of the game is in the package, no map is special-cased, and the decoder is the game's own (the provider reads its output).

**Self-check against the produced frame (exact-frame render).** Everything is read from the frame view of the frame being produced (its work-RAM copy and VRAM, product ADR 0320). Before anything is declared, every visible cell of both planes must equal what the model predicts: the 40 x 28 cells of a cell-aligned scroll, and up to 41 x 29 when the scroll is not cell-aligned (the partially visible edge column and row are checked too). Both the horizontal and the vertical scroll must be one value for the whole picture (no per-line scroll, no per-column vertical scroll, no raster write to VSRAM), and the registers the model reads (the plane A and B name tables, scroll modes, display width and interlace, horizontal scroll table, plane size and window) must hold one value on every line. After the view is placed, the provider checks that its two windows per plane hold every cell the host will look up beside the picture for that placement, left and right alike: an asymmetric placement puts up to 2 x 40 pixels on one side at 16:9, which the 16-column windows hold with room to spare, and a placement they could not cover is declined rather than served partly. The work-RAM copy can be one camera step ahead of the frame's VRAM, so the record's offset and its eight neighbours are tried and the frame itself decides. A frame that fails (a fade, a transition, the game-over screen, an effect the model does not describe) declares nothing and keeps the original presentation for that frame.

**Placement.** The game clamps its camera to the map, so every map column is world the game itself can show. The view is placed inside the map: aligned left at the first column, right at the last, centred in the middle, with a slow ramp in between (at most 1/6 pixel per camera pixel). A map that is narrower than the view does not move at all: it stands in the middle, and arcades cover what is beyond it.

**Between two maps.** The game changes its map word a few frames before it fades the old map out. As long as the picture is still the declared one, cell for cell, the view stays as it was; after that the arcades come up from black over 16 frames. So a map change never flashes.

**Arcades.** Tiled columns with lamps under a starry sky, drawn by the package's own code: no asset. They follow the brightness of the game's palette, so they fade with the picture.

**The gauges.** The package finds their sprites in the frame's sprite table, draws them with the frame's own tiles and palette at the edge of the view and asks the host to leave the originals out. When the hero crosses the picture the game slides its gauge to the other side; the wide view shows the same slide.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, and a change in the menu wins and is saved for this package. The other enhancements start off and were not judged with this game.

## Measured results of 0.2.0

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/beyond-oasis/README.md).

| Run | Result |
|---|---|
| A tour of 119 of the game's 163 map records at 2:1, each entered directly in a run of its own and walked in all directions | 119 of 119 ran to the end, no typed stop, no provider fault; every map was looked at. The other maps have no direct entry and were not visited one by one |
| The options menu in the running game, at 16:9 | RESTORE HEALTH took 50 hit points to 200; HALF turned a loss of 80 into 40; NONE wrote a loss back; the gauge changed place at once; the ring closed with the menu |
| 4:3 with the package against the original game, 66 pictures from power-on into play | the same pixels |

**This is not a natural-play claim**: maps were entered directly and nobody played the game from start to end. Not tested: a physical display, a gamepad or its rumble motor, Windows and macOS.

## Which maps are verified (measured for 0.1.1, at 16:9)

The list of verified maps and the self-check are unchanged in 0.2.0.

**How every map was reached.** The game has 20 map regions; every map change goes through one routine that turns a map id into the map's record. A **private, never-published** development build replaced that routine with a hook that hands the game a chosen map id, its record and a spawn position taken from one of the game's own exit records, so the game's normal warp loads the chosen map. The exit records list **178 destination maps**; the starting beach (`0x001B`) was added: **179 maps**. The selector is not part of the package.

**Method.** A development build of this provider (the same scenery code, plus the selector and a per-frame decision log) entered every map and walked it in five scripted ways (standing, right, left, down then right, up then left): 895 walks. A map is **verified** when it was declared in every walk that landed on it and the self-check never rejected it persistently. Then: (1) **three-history regression:** every map entered again from three different previous maps (directly from the beach, via `0x0002`, via `0x0C05`); the windows are a pure function of the decompressed map and the camera, and that map is byte-identical in all histories for 164 of the 165 verified maps that landed in at least two of them (the exception, `0x0004`, is a map whose own buffer the game changes; the windows follow the live buffer and are checked every frame); (2) **model check:** on representative states the model predicts the visible cells of 202 of 204 measured map-planes exactly, and the rebuilt margin cells equal the cells the game itself draws when the camera later reaches them in 99.2 % of 2.13 million compared cells (the remainder are the game's own animated tiles); (3) **flicker:** across 60 maps with any rejection after entry, steady-state single-frame fallbacks to the original presentation occur in 0.13 % of frames (excluding the declined `0x0B0F`); (4) **visual inspection** of composed 16:9 frames of the beach, the village and maps of every region.

**Result: 174 verified (97.2 %), 5 declined.** Before this refinement: 42 verified, 112 declined, 25 unverified (generic extension).

**Re-measured on the corrected product (`96b53f1`) with the final self-check (W05 final validation).** The self-check now also covers the partially visible edge column and row of an unaligned scroll, refuses a raster change of the vertical scroll or of the plane layout, and checks that the windows hold every cell of an asymmetric placement (above). The same 895 walks were repeated with a development build of the final provider: **all 179 maps landed and all 174 verified maps were declared in every walk that reached them: 174 of 179 at 16:9, unchanged.** No placement was ever refused for window coverage (0 frames), so the 16:9 windows are sufficient in every walked position. After a map's first declaration, 458 of 498,429 eligible frames (0.092 %) fell back to the original presentation for one frame each; 11 maps (`0x0301`, `0x0304`, `0x0305`, `0x0501`, `0x0506`, `0x0907`, `0x0A04`, `0x0A08`, `0x0A0E`, `0x0A10`, `0x1000`) that were previously steady now decline exactly one frame shortly after entry (the stricter plane-A check; fail-closed, one frame per entry). On the natural new-game route, the beach was declared on every eligible frame after its first declaration (4,976 of the first 4,992 eligible frames; the 16 others are the entry frames before the map's record is readable). The per-map table below is the earlier measurement; the re-measurement agrees with it map by map on which maps are declared.

| Region | Maps | Verified | Declined |
|---|---|---|---|
| 0 | 27 | 26 | 1 |
| 1 | 4 | 4 | 0 |
| 2 | 9 | 9 | 0 |
| 3 | 7 | 7 | 0 |
| 4 | 1 | 1 | 0 |
| 5 | 15 | 15 | 0 |
| 6 | 17 | 17 | 0 |
| 7 | 6 | 6 | 0 |
| 8 | 8 | 7 | 1 |
| 9 | 13 | 13 | 0 |
| 10 | 19 | 19 | 0 |
| 11 | 16 | 14 | 2 |
| 12 | 24 | 24 | 0 |
| 13 | 1 | 0 | 1 |
| 14 | 5 | 5 | 0 |
| 15 | 2 | 2 | 0 |
| 16 | 1 | 1 | 0 |
| 17 | 2 | 2 | 0 |
| 19 | 1 | 1 | 0 |
| 20 | 1 | 1 | 0 |

<details><summary>Every map: verdict and measured evidence (179 rows)</summary>

| Map | Region | Map in region | 16:9 | Measured evidence |
|---|---|---|---|---|
| `0x0001` | 0 | 1 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0002` | 0 | 2 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 1440 steady frames |
| `0x0003` | 0 | 3 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 1440 steady frames |
| `0x0004` | 0 | 4 | **verified** | declared in 5 of 5 walks; map data differs between 3 entry histories (the game's own buffer changes; the windows follow it and are checked every frame) |
| `0x0005` | 0 | 5 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 2 single-frame self-check fallbacks in 1440 steady frames |
| `0x0006` | 0 | 6 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0008` | 0 | 8 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 1 single-frame self-check fallbacks in 1440 steady frames |
| `0x0009` | 0 | 9 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 1439 steady frames |
| `0x000A` | 0 | 10 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 2 single-frame self-check fallbacks in 1440 steady frames |
| `0x000B` | 0 | 11 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 960 steady frames |
| `0x000C` | 0 | 12 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 3 single-frame self-check fallbacks in 1440 steady frames |
| `0x000D` | 0 | 13 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 1440 steady frames |
| `0x000E` | 0 | 14 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 1 single-frame self-check fallbacks in 1440 steady frames |
| `0x000F` | 0 | 15 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0010` | 0 | 16 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 1440 steady frames |
| `0x0011` | 0 | 17 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 959 steady frames |
| `0x0012` | 0 | 18 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 1440 steady frames |
| `0x0013` | 0 | 19 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 600 steady frames |
| `0x0014` | 0 | 20 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 1440 steady frames |
| `0x0015` | 0 | 21 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 1 single-frame self-check fallbacks in 960 steady frames |
| `0x0016` | 0 | 22 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0017` | 0 | 23 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 3 single-frame self-check fallbacks in 1440 steady frames |
| `0x0018` | 0 | 24 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0019` | 0 | 25 | declined | plane B is a fixed backdrop (its camera stays at 0 while plane A scrolls): a wider view needs backdrop columns left of its first column, which the map does not have (view outside the map, every frame) |
| `0x001A` | 0 | 26 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x001C` | 0 | 28 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0101` | 1 | 1 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0102` | 1 | 2 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 1438 steady frames |
| `0x0108` | 1 | 8 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0109` | 1 | 9 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0200` | 2 | 0 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0201` | 2 | 1 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 960 steady frames |
| `0x0202` | 2 | 2 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0203` | 2 | 3 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 960 steady frames |
| `0x0204` | 2 | 4 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0205` | 2 | 5 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 1438 steady frames |
| `0x0206` | 2 | 6 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0207` | 2 | 7 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0208` | 2 | 8 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0300` | 3 | 0 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0301` | 3 | 1 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0302` | 3 | 2 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0303` | 3 | 3 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0304` | 3 | 4 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0305` | 3 | 5 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0306` | 3 | 6 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 2 single-frame self-check fallbacks in 1440 steady frames |
| `0x0400` | 4 | 0 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 8 single-frame self-check fallbacks in 1436 steady frames |
| `0x0500` | 5 | 0 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0501` | 5 | 1 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0502` | 5 | 2 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 600 steady frames |
| `0x0503` | 5 | 3 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0504` | 5 | 4 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0505` | 5 | 5 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0506` | 5 | 6 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0507` | 5 | 7 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0508` | 5 | 8 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0509` | 5 | 9 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x050A` | 5 | 10 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 5 single-frame self-check fallbacks in 1439 steady frames |
| `0x050B` | 5 | 11 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x050C` | 5 | 12 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x050D` | 5 | 13 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x050E` | 5 | 14 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0600` | 6 | 0 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0601` | 6 | 1 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0602` | 6 | 2 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0603` | 6 | 3 | **verified** | declared in 5 of 5 walks; only the selector route landed at this story state (one history); 0 single-frame self-check fallbacks in 0 steady frames |
| `0x0604` | 6 | 4 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0605` | 6 | 5 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0606` | 6 | 6 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0607` | 6 | 7 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0608` | 6 | 8 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0609` | 6 | 9 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x060A` | 6 | 10 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x060B` | 6 | 11 | **verified** | declared in 5 of 5 walks; map data identical in 2 of 2 entry histories |
| `0x060C` | 6 | 12 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x060D` | 6 | 13 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x060E` | 6 | 14 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x060F` | 6 | 15 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0610` | 6 | 16 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0700` | 7 | 0 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0701` | 7 | 1 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 1 single-frame self-check fallbacks in 1440 steady frames |
| `0x0702` | 7 | 2 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 2 single-frame self-check fallbacks in 1440 steady frames |
| `0x0703` | 7 | 3 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 2 single-frame self-check fallbacks in 1440 steady frames |
| `0x0704` | 7 | 4 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 39 single-frame self-check fallbacks in 471 steady frames |
| `0x0705` | 7 | 5 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0800` | 8 | 0 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 1440 steady frames |
| `0x0801` | 8 | 1 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 1080 steady frames |
| `0x0802` | 8 | 2 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 1 single-frame self-check fallbacks in 1440 steady frames |
| `0x0803` | 8 | 3 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0804` | 8 | 4 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 1438 steady frames |
| `0x0805` | 8 | 5 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0806` | 8 | 6 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0807` | 8 | 7 | declined | neither plane is drawn from a map (both are filled with the blank tile): a screen the game builds another way; nothing to rebuild |
| `0x0900` | 9 | 0 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0901` | 9 | 1 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0902` | 9 | 2 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 960 steady frames |
| `0x0903` | 9 | 3 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0904` | 9 | 4 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0905` | 9 | 5 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0906` | 9 | 6 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0907` | 9 | 7 | **verified** | declared in 5 of 5 walks; only the selector route landed at this story state (one history) |
| `0x0908` | 9 | 8 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0909` | 9 | 9 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x090A` | 9 | 10 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x090B` | 9 | 11 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x090C` | 9 | 12 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0A00` | 10 | 0 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0A01` | 10 | 1 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 1 single-frame self-check fallbacks in 960 steady frames |
| `0x0A02` | 10 | 2 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0A03` | 10 | 3 | **verified** | declared in 5 of 5 walks; only the selector route landed at this story state (one history) |
| `0x0A04` | 10 | 4 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0A05` | 10 | 5 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0A06` | 10 | 6 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0A07` | 10 | 7 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0A08` | 10 | 8 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0A09` | 10 | 9 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 959 steady frames |
| `0x0A0A` | 10 | 10 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0A0B` | 10 | 11 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0A0C` | 10 | 12 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 1 single-frame self-check fallbacks in 960 steady frames |
| `0x0A0D` | 10 | 13 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0A0E` | 10 | 14 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0A0F` | 10 | 15 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 1438 steady frames |
| `0x0A10` | 10 | 16 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0A11` | 10 | 17 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0A12` | 10 | 18 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0B00` | 11 | 0 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 960 steady frames |
| `0x0B01` | 11 | 1 | **verified** | declared in 5 of 5 walks; only the selector route landed at this story state (one history); 0 single-frame self-check fallbacks in 480 steady frames |
| `0x0B02` | 11 | 2 | declined | a pass-through at this story state (the game moves the player on to 0x0B03 at once); while it is shown the wider view would leave the map |
| `0x0B03` | 11 | 3 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0B04` | 11 | 4 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0B05` | 11 | 5 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0B06` | 11 | 6 | **verified** | declared in 5 of 5 walks; only the selector route landed at this story state (one history); 0 single-frame self-check fallbacks in 600 steady frames |
| `0x0B07` | 11 | 7 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 960 steady frames |
| `0x0B08` | 11 | 8 | **verified** | declared in 5 of 5 walks; only the selector route landed at this story state (one history); 0 single-frame self-check fallbacks in 0 steady frames |
| `0x0B09` | 11 | 9 | **verified** | declared in 5 of 5 walks; map data identical in 2 of 2 entry histories |
| `0x0B0A` | 11 | 10 | **verified** | declared in 5 of 5 walks; only the selector route landed at this story state (one history); 0 single-frame self-check fallbacks in 0 steady frames |
| `0x0B0B` | 11 | 11 | **verified** | declared in 5 of 5 walks; only the selector route landed at this story state (one history) |
| `0x0B0C` | 11 | 12 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0B0D` | 11 | 13 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0B0E` | 11 | 14 | **verified** | declared in 5 of 5 walks; only the selector route landed at this story state (one history) |
| `0x0B0F` | 11 | 15 | declined | plane B disagrees with the model in every frame after entry (the game changes that plane beyond the map data); the self-check rejects it |
| `0x0C00` | 12 | 0 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0C01` | 12 | 1 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0C02` | 12 | 2 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 5 single-frame self-check fallbacks in 1440 steady frames |
| `0x0C03` | 12 | 3 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0C04` | 12 | 4 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0C05` | 12 | 5 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0C06` | 12 | 6 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0C07` | 12 | 7 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 1440 steady frames |
| `0x0C08` | 12 | 8 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0C09` | 12 | 9 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 1080 steady frames |
| `0x0C0A` | 12 | 10 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 1440 steady frames |
| `0x0C0B` | 12 | 11 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0C0C` | 12 | 12 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 600 steady frames |
| `0x0C0D` | 12 | 13 | **verified** | declared in 5 of 5 walks; map data identical in 2 of 2 entry histories; 0 single-frame self-check fallbacks in 720 steady frames |
| `0x0C0E` | 12 | 14 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0C0F` | 12 | 15 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 720 steady frames |
| `0x0C10` | 12 | 16 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0C11` | 12 | 17 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0C12` | 12 | 18 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 1440 steady frames |
| `0x0C13` | 12 | 19 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0C14` | 12 | 20 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0C15` | 12 | 21 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0C16` | 12 | 22 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0C17` | 12 | 23 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0D00` | 13 | 0 | declined | neither plane is drawn from a map (both are filled with the blank tile): a screen the game builds another way; nothing to rebuild |
| `0x0E00` | 14 | 0 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 1439 steady frames |
| `0x0E01` | 14 | 1 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 1440 steady frames |
| `0x0E02` | 14 | 2 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 0 single-frame self-check fallbacks in 1439 steady frames |
| `0x0E03` | 14 | 3 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0E04` | 14 | 4 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0F00` | 15 | 0 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x0F01` | 15 | 1 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x1000` | 16 | 0 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x1100` | 17 | 0 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x1101` | 17 | 1 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories |
| `0x1300` | 19 | 0 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 3 single-frame self-check fallbacks in 1439 steady frames |
| `0x1400` | 20 | 0 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 2 single-frame self-check fallbacks in 1440 steady frames |
| `0x001B` | 0 | 27 | **verified** | declared in 5 of 5 walks; map data identical in 3 of 3 entry histories; 3 single-frame self-check fallbacks in 1758 steady frames |

</details>

## The battery save (measured for 0.1.1)

The mod never writes cartridge SRAM: no such capability exists. With the options off, the save route of 12,003 frames gave a battery file byte-identical to the original game's; with auto-repeat on, the written save was identical too; and the original and the modded program each continued from the other's file. 0.2.0 adds no writer: its only guest write is still the hit points.

## Limitations

- 174 of 179 maps have scenery; the five others have arcades, for the measured reasons in the table. A frame that fails the self-check (about 0.1 % of frames) shows arcades that start from black.
- Maps whose content changes with the story were checked in the state the tour reached, not in a full play-through.
- Five maps (`0x0400`, `0x0B03`, `0x0C07`, `0x0C09`, `0x0C0A`) show a flat ground colour at one side of a wide view: the game stores it there, and nothing in the map says that its camera never goes that far.
- Objects appear when the original game creates them, so some appear inside a margin of a wide view.
- 21:9 is not declared: the viewer shows the original presentation there.
- Other regions and revisions are refused (the identity is the SHA-256 above).
