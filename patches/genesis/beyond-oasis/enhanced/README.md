# Beyond Oasis (Genesis, USA): Enhanced

> One schema 3 / native ABI 2 mod. **Widescreen with authored scenery:** at 16:9, on **174 of the game's 179 maps** (the opening beach and the first village included), the columns beside the 320-pixel picture are rebuilt from the map the running game itself decompressed into work RAM, checked against the produced frame every frame, and the view is placed inside the map. **Options, all OFF by default:** auto-repeat B, B/C swap, reduced damage and a practice restore of hit points, with a small on-screen notice. The package writes **one** declared guest word (the player's hit points) and only when the reduced-damage or practice option is ON; it has no access to the cartridge SRAM: the game's own save routine is the only writer of the battery save. Menus, the slot screen, name entry, cutscenes, the game-over screen and the five declined maps keep the original presentation.

> **Requires segarecomp v0.11.0 or later.** Older releases, v0.10.0 included, can still list, install and run this package, because the catalog format has no minimum-version field and their launcher cannot refuse it; there it does not run as documented (no frame-aligned controller input, so the options-OFF equivalence below does not hold, and no VDP shadow/highlight, so the save-slot screen is lit wrongly). Update segarecomp first.

**Status: published in the patches release [v0.6.0](https://github.com/marinocg/segarecomp-patches/releases/tag/v0.6.0) as version 0.1.1 (SEG-153-T055, delivery W05; published by SEG-153-T025).** Version 0.1.0 was recorded but never released; 0.1.1 has the same sources and differs only in its version and in naming v0.11.0 as the minimum product release. The coverage below is measured on bounded walks of every map, not on a full play-through: **it is not a full-game widescreen or playability claim.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA, 8 KiB battery SRAM on the odd lane declared by its header). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (`abi.minor = 1`: the exact-frame render view of product ADR 0320). Trusted native C11 source: executable, **not sandboxed**; the user approves this exact package identity |
| Required capabilities | `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram`, `overlay.rgba`, `scenery.words`, `state.mod`. No SRAM capability, no function hook, no ROM edit |
| Guest memory | reads: the current map word, two map-loaded words, the hit points and their maximum. **Writes: only the hit points (one declared word, 0x1A72), only by the practice restore and the reduced-damage option.** The widescreen path writes nothing: it reads the frame's own copies of work RAM and VRAM |
| Geometry claim | `aspect_max = 16:9`, 19 scenes `region-NN` (`scenery`, `actors`) covering the 174 verified maps |
| Product dependencies | builds with the schema 3 / ABI 2 platform and the exact-frame render view (the SDK headers are the product's at `scripts/PRODUCT_REF`). **Requires segarecomp v0.11.0 or later**: the first release with product tasks SEG-153-T056 (frame-aligned pad input: the vanilla equivalence below) and SEG-153-T057 (VDP shadow/highlight: the save-slot screen). The measurements below were taken on product `main` at `96b53f1`, which v0.11.0 contains (v0.11.0 differs from it only in CI files). v0.10.0 and earlier lack both corrections: no compatibility with them is claimed. |

| Original image | SHA-256 |
|---|---|
| Beyond Oasis (USA) | `eb19bda4982366a2fd43d65ab8a7f9709d83a8cc902c14a682c088c16359c263` |

You must supply the original image yourself. No game data (ROM bytes, maps, graphics, tables, disassembly, traces, screenshots, save files) is in this repository, and the package embeds none: every scenery word it presents is read from the running game's memory at the frame being produced.

```sh
segarecomp mod check patches/genesis/beyond-oasis/enhanced
segarecomp mod build patches/genesis/beyond-oasis/enhanced --out beyond-oasis-enhanced.segapatch --cc cc --sdk-dir <product>/platforms
```

## Controls and options (every one OFF in every session and after every reset)

Hold **A + B + C together with one direction on pad 1 for 8 frames** while a map is loaded and the player has hit points (any map, verified for widescreen or not). The option is chosen when the hold completes (once per hold); while the chord is held the game sees neither the chord nor the direction.

| Chord | Effect | Gameplay-changing |
|---|---|---|
| A+B+C + **Left** | toggle **auto-repeat B**: B held is delivered as B pressed every other frame | yes (input) |
| A+B+C + **Right** | toggle **B and C swapped** | yes (input) |
| A+B+C + **Down** | toggle **reduced damage**: half of the hit points lost are kept, the odd one is carried; a drop to 0 is always charged in full (never a revival) | yes |
| A+B+C + **Up** | **practice restore** (once per hold): hit points to their maximum. A player at 0 is never revived | yes |

**Indicator.** A small notice at the bottom-left corner of the picture (black box, white text, drawn with the existing `overlay.rgba` capability into the host's fixed HUD overlay, which is 128 pixels wide: every line is at most 15 characters) shows a change for two seconds (`AUTO-REPEAT ON`, `B/C SWAP OFF`, `HALF DAMAGE ON`, `RESTORED`, ...), and while A+B+C is held it shows the current set on four short lines (`<REPEAT OFF`, `>B/C SWAP ON`, `vHALF DMG OFF`, `^RESTORE`) so the player can check it without changing anything. Nothing is drawn when no option is being changed or inspected. (Final validation found that the earlier one-line notice, centred across the 320-pixel picture, was clipped by the host to its first characters; this version fits the overlay and a unit test keeps every line inside it.) The notice never reaches guest memory; its timer is part of the mod state, so save states, rewind and replay show it at the same frame. The options are part of the mod state (save states, rewind and replay carry them) and reset to OFF, with the notice, at a game reset.

**Hit points (the earlier contradiction resolved).** An earlier version of this README listed health as "not located" while its own gate already read 0x1A72. Measured: the word at work RAM 0x1A72 is the player's hit points (200 at the start, 0 on the game-over, title and slot screens), the word before it (0x1A70) is their maximum (the status screen shows the pair), and 0x1842 is a display copy. 0x1A72 is the authoritative value: a write to it is kept by the game, which then charges its own damage against it. In the game, on a map where a 600-frame walk costs 120 hit points with the options OFF, reduced damage costs 60 (exactly half), the practice restore returns the hit points to the maximum, and toggling reduced damage twice gives the original outcome.

## Widescreen: authored scenery

The game decompresses the current map into work RAM when it enters a map (its loader puts every map after a 4-byte header) and keeps, for each of the two planes, a scroll record: the camera, the scroll values it writes to the VDP, the map's address, width, height and row stride, and a flag that says whether the plane is drawn from the map or filled with one blank tile. It copies map words to the plane verbatim and wraps around the map, but **it draws only the 41 x 29 cells around the picture**, so the cells beside the picture hold the previous map's leftovers. That is why the generic extension failed on the beach and the village and on most maps (the earlier measurement: 112 maps with stale margins).

This provider rebuilds those cells from the same map and hands them to the host as **two scenery windows per plane** (16 x 30 cells each, left and right of the picture) through the existing `scenery.words` capability; the host composites them and the sprites the game already submitted. It is generic over the game's own map format: no map, tile or table of the game is in the package, no map is special-cased, and the decoder is the game's own (the provider reads its output).

**Self-check against the produced frame (exact-frame render).** Everything is read from the frame view of the frame being produced (its work-RAM copy and VRAM, product ADR 0320). Before anything is declared, every visible cell of both planes must equal what the model predicts: the 40 x 28 cells of a cell-aligned scroll, and up to 41 x 29 when the scroll is not cell-aligned (the partially visible edge column and row are checked too). Both the horizontal and the vertical scroll must be one value for the whole picture (no per-line scroll, no per-column vertical scroll, no raster write to VSRAM), and the registers the model reads (the plane A and B name tables, scroll modes, display width and interlace, horizontal scroll table, plane size and window) must hold one value on every line. After the view is placed, the provider checks that its two windows per plane hold every cell the host will look up beside the picture for that placement, left and right alike: an asymmetric placement puts up to 2 x 40 pixels on one side at 16:9, which the 16-column windows hold with room to spare, and a placement they could not cover is declined rather than served partly. The work-RAM copy can be one camera step ahead of the frame's VRAM, so the record's offset and its eight neighbours are tried and the frame itself decides. A frame that fails (a fade, a transition, the game-over screen, an effect the model does not describe) declares nothing and keeps the original presentation for that frame.

**Placement.** The game clamps its camera to the map ([0, (width - 40) x 8]), so every map column is world the game itself can show. The view is placed inside the map: aligned left at the first column, right at the last, centred in the middle, with a slow ramp in between (at most 1/6 pixel per camera pixel). A map narrower than the 16:9 view is declined.

## Widescreen coverage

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

**The beach (`0x001B`)**, on the natural new-game route (8,000 frames): declared in 5,017 of the 5,033 frames on the map (99.7 %; the others are the entry fade and two self-check fallbacks); the shoreline, fences and boats continue seamlessly into both margins. **The first village (`0x0001`)**: declared in all five walks with no rejection after the entry fade; the houses and fences continue across both margins in every entry history (the view placement follows the camera, so the HUD sits where the game draws it in the picture).

**21:9 is not declared.** A 21:9 view needs 101 pixels per side and the windows carry at most 100 (16 columns with slack); it is a package version bump with a wider window and new verification, not a redesign, and it was deferred until 16:9 is accepted.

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

## Persistence (the three cases of the G05 specification, all measured with the final package)

The mod never writes cartridge SRAM (no capability exists). That is necessary, not sufficient; the cases:

1. **Options OFF, same route and save timing (the T049 route including SAVE, 12,003 frames).** On product `96b53f1` (frame-aligned pad input, SEG-153-T056, merged), the modded program's battery save is **byte-identical to the vanilla program's and to a no-op mod's**, and so are the final frame, the audio and the full work RAM at the end of the route, at two host slice sizes.
   **Shutdown and restart:** a new process started with that battery file shows Diary 1 populated on the slot screen; continuing lands in the saved game (map `0x001B`, 200 of 200 hit points) without the name entry and opening scenes a fresh start shows, and the battery file is unchanged by the load.
2. **Options ON.** With auto-repeat enabled on the beach before the ring menu, the in-game SAVE (B, UP, B) succeeds and the written save is **byte-identical** to the options-OFF and vanilla saves (the option changes input timing only, not saved state).
3. **Cross-variant.** The vanilla program and the modded program each load the vanilla-written save and the options-ON save: the four slot screens are identical (Diary 1 populated), the four continued games are identical (same frame, work RAM, map, position and hit points), and every file is unchanged by the load. An option that makes a save unusable by vanilla does not exist in this package.

## Verification (aggregate; the commercial image, frames and traces stay local)

* **Vanilla equivalence, options OFF (product `96b53f1`): met.** Vanilla, a no-op reference mod and this package with its options OFF give the **same final frame, audio, battery save and full work RAM** on the T049 save route (12,003 frames), at the slot screen of that route (frame 704) and on the 8,000-frame beach route, each at two host slice sizes (500 and 777): one result per checkpoint across the six runs. The earlier delta was the product's (the viewer applied the pad at host-slice boundaries inside a guest frame, so input timing depended on the slicing; product task SEG-153-T056, merged in `b2b1fef`). No title-specific timing workaround is involved.
* **Save-slot screen (shadow/highlight, product task SEG-153-T057).** The slot screen with Diary 1 populated shows the selected diary highlighted and the others shadowed: 107,406 shadow/highlight-level pixels in the captured frame, against 0 on a product build without T057. The frame is identical for vanilla, the no-op mod and this package at 4:3, and identical for vanilla and this package at 16:9, where the slot screen keeps the original presentation (no map loaded: nothing is declared).
* **Options in the game** (on map `0x0018`, reached through the private selector build whose option code is this package's): a 600-frame walk costs 140 hit points with the options OFF and 70 with reduced damage (exactly half); holding the chord without a direction changes nothing (identical frame); the practice restore returns the hit points from 80 to 200 within 20 frames.
* **Save state, rewind, replay (final package, product `96b53f1`):** a run that toggled B/C swap off and then loaded a state taken with it on shows the same option list, frame, audio and work RAM as the run that never toggled, and differs from the run that toggled without loading; two rewinds restore without a fault and two identical runs with rewinds give identical frame, audio and work RAM; every route above repeated gives identical digests.
* **Unit tests:** `tests/test_beyond_oasis_enhanced.py` (26 tests on fabricated RAM and a fabricated frame through the mock ABI 2 host: both planes populated from their own maps and independently scrolled (unaligned in both axes), the partially visible edge cells in the self-check, a raster change of the vertical scroll or of a layout register refused (and an unrelated register ignored), every asymmetric 16:9 placement covered by the windows and an uncoverable one declined, every notice inside the 128-pixel HUD overlay, the verified list against the manifest's regions, the windows built from the map at the frame's own offset, the one-step calibration and the rejection of a larger offset, a frame that disagrees with the model, per-line scroll, unverified maps, the game-over screen and the original presentation declined, the hit-point options, the notice and its timer in the state, the state codec).
* **Performance (unthrottled, 12,003 frames of the T049 route; relative cost only):** vanilla about 35.1 s, modded 4:3 about 43.7 s, 16:9 about 43.6 s (authored scenery included), 21:9 (host path only, nothing declared) about 56.5 s: about 0.7 ms per frame at 4:3 and 16:9 against a 16.7 ms frame at 60 Hz; the scenery itself costs no measurable time beyond the host's scheduled-mod path.

## Limitations and deferred features

* 174 of 179 maps at 16:9; five declined with the measured reason above; single-frame fallbacks to the original presentation at about 0.1 % of frames (0.092 % after a map's first declaration in the final re-measurement; fail-closed by design). Bounded walks of every map, not a full play-through: maps whose content changes with story state were checked at the story state the selector reached.
* 21:9 is deferred (above). Objects appear when the original game creates them, so pop-in at the wider edges is a documented limitation.
* **Deferred, with the reason:** spirit refill (the spirit scalar was not confirmed by a write), HUD numerics (the native HUD is sufficient), ring-menu or inventory convenience (not located), direct save features (non-goal: the mod never writes SRAM).
* Other regions and revisions fail closed (the identity is the SHA-256 above).
