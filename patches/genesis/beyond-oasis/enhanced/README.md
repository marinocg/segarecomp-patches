# Beyond Oasis (Genesis, USA): Enhanced

> One schema 3 / native ABI 2 mod. **Widescreen:** at 16:9, on the 42 maps (of 179) that passed per-map verification, the host presents real VDP plane columns and the sprites the game already submitted beside the 320-pixel picture. **Options, all OFF by default:** auto-repeat B and B/C swap. The package **never writes guest memory** and has no access to the cartridge SRAM: the game's own save routine is the only writer of the battery save. Every other map (including the opening beach and the first village, which fail), menus, the slot screen, name entry, cutscenes and the game-over screen keep the original presentation.

**Status: unpublished source project (SEG-153-T055, delivery W05).** `publication.json` lists it as `candidate`; publication is the separate task SEG-153-T025. The measured coverage below is bounded by the routes that were played: **it is not a full-game widescreen or playability claim.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA, 8 KiB battery SRAM on the odd lane declared by its header). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2. Trusted native C11 source: executable, **not sandboxed**; the user approves this exact package identity |
| Required capabilities | `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `scenery.words`, `state.mod`. No write capability, no SRAM capability, no function hook, no ROM edit |
| Guest memory | **reads only**: the current map word, two map-loaded words and the player's hit points (four declared read-only ranges) |
| Geometry claim | `aspect_max = 16:9`, 11 scenes `region-NN` (`scenery`, `actors`) covering the 42 verified maps |
| Product dependencies | a `segarecomp` with the schema 3 / ABI 2 platform (see `scripts/PRODUCT_REF`) |

| Original image | SHA-256 |
|---|---|
| Beyond Oasis (USA) | `eb19bda4982366a2fd43d65ab8a7f9709d83a8cc902c14a682c088c16359c263` |

You must supply the original image yourself. No game data (ROM bytes, maps, graphics, tables, disassembly, traces, screenshots, save files) is in this repository.

```sh
segarecomp mod check patches/genesis/beyond-oasis/enhanced
segarecomp mod build patches/genesis/beyond-oasis/enhanced --out beyond-oasis-enhanced.segapatch --cc cc --sdk-dir <product>/platforms
```

## Controls and options (every one OFF in every session and after every reset)

Hold **A + B + C together with one direction on pad 1 for 8 frames** while a map is loaded and the player has hit points (any map, verified for widescreen or not). The option is chosen when the hold completes (once per hold); while the chord is held the game sees neither the chord nor the direction.

| Chord | Effect |
|---|---|
| A+B+C + **Left** | toggle **auto-repeat B**: B held is delivered as B pressed every other frame |
| A+B+C + **Right** | toggle **B and C swapped** |

There is no on-screen indicator; toggle again to switch off. The options are part of the mod state (save states, rewind and replay carry them) and reset to OFF with a game reset. They change only the input the game sees, never the game's memory.

## Widescreen: how it works and what it recognises

The picture stays the game's native 320 pixels; the host's generic extension presents the plane columns beside it (the planes are 64 x 32 cells) and the sprites the game already submitted, centred. The provider declares a scene only on the **42 maps that passed verification** (below): the current map is the word at work RAM 0x0E40 (region in the high byte, map in the low byte; the game's own map-entry routine at ROM 0xC8AA stores it), and the player must have hit points (work RAM 0x1A72 > 0), which closes the gate on the game-over screen (the map word keeps its value there) and on the title and slot screens. The scene id is the map's region (`region-02`, ...), because a manifest declares at most 32 scenes; the per-map list is in the provider. Every other map, and every screen without a map, keeps the original presentation. The ring-menu, ITEM, STATUS and MAP screens are drawn over the live map and keep its presentation.

## How every map was reached

The game has 20 map regions; every map change goes through one routine (ROM 0xC90E, called only by the warp code) that turns a map id into the map's record. A **private, never-published** tool replaced that routine with a hook that hands the game a chosen map id, its record and the spawn position taken from one of the game's own exit records, so the game's normal warp loads the chosen map. The exit records list **178 destination maps**; the starting beach (`0x001B`) was added: **179 maps**. The tool is not part of this package.

## Method per map (16:9)

The generic extension can only be correct where the plane cells beside the picture were written by the game for the current map. A cell the game never writes keeps whatever the previous map left there. So each map was entered **from three different previous maps** (directly from the beach, via map `0x0002`, via map `0x0C05`; chosen so that no plane cell holds the same value in all three) and the player was held still; then the same entry was repeated with **four scripted walks** (right, left, down then right, up then left). For each state, a margin pixel counts as **stale** if its plane cell differs between the three histories **and** the pixel would be seen (plane A on top unless transparent, plane B where A is transparent or where B has priority over a low-priority A; computed from the saved tile data). A map is **verified** only if no stale pixel is visible at entry or after any walk that could be compared, and no other measurement contradicts it (a single-history motion comparison; maps where it disagreed are listed as unverified). The real provider was then run on every map: it opened its gate on exactly the 42 verified maps and on no other (179 of 179 as intended), and closed it on the game-over screen.

**Result: 42 verified, 112 declined, 25 unverified.** Most maps fail because their background plane (B) is drawn only for the 320-pixel picture: the cells beside it are the previous map's leftovers and show through the transparent parts of plane A (the median map has 90 % of its plane-B margin cells stale). **The beach, measured this way, fails too:** 526 of 17,472 margin pixels at entry (3 %) and up to 1,311 after walking are stale plane-B cells seen through plane A; these are the two water-edge seams of the earlier survey. It is declined (an earlier version of this package declared it). Making the failing maps correct needs authored scenery, which needs the map's tile-block data: it is not in work RAM (searched), and the provider can read at most 4,096 bytes of ROM per revision at render time (product ADR 0321). 21:9 is not declared for any map (every plane is 512 px; a 21:9 view is 522 px).

| Region | Maps | Verified | Declined | Unverified |
|---|---|---|---|---|
| 0 | 27 | 0 | 27 | 0 |
| 1 | 4 | 0 | 4 | 0 |
| 2 | 9 | 1 | 8 | 0 |
| 3 | 7 | 2 | 4 | 1 |
| 4 | 1 | 0 | 1 | 0 |
| 5 | 15 | 3 | 10 | 2 |
| 6 | 17 | 9 | 4 | 4 |
| 7 | 6 | 1 | 4 | 1 |
| 8 | 8 | 0 | 8 | 0 |
| 9 | 13 | 4 | 7 | 2 |
| 10 | 19 | 9 | 7 | 3 |
| 11 | 16 | 2 | 4 | 10 |
| 12 | 24 | 7 | 15 | 2 |
| 13 | 1 | 0 | 1 | 0 |
| 14 | 5 | 0 | 5 | 0 |
| 15 | 2 | 2 | 0 | 0 |
| 16 | 1 | 0 | 1 | 0 |
| 17 | 2 | 2 | 0 | 0 |
| 19 | 1 | 0 | 1 | 0 |
| 20 | 1 | 0 | 1 | 0 |

<details><summary>Every map: verdict and measured reason (179 rows)</summary>

| Map | Region | Map in region | 16:9 | Measured reason |
|---|---|---|---|---|
| `0x0001` | 0 | 1 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0002` | 0 | 2 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0003` | 0 | 3 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0004` | 0 | 4 | declined | entry: 17472 of 17472 margin pixels (100.0%) are stale leftovers that differ between entry histories and would be visible |
| `0x0005` | 0 | 5 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0006` | 0 | 6 | declined | entry: 9023 of 17472 margin pixels (51.6%) are stale leftovers that differ between entry histories and would be visible |
| `0x0008` | 0 | 8 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0009` | 0 | 9 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x000A` | 0 | 10 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x000B` | 0 | 11 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x000C` | 0 | 12 | declined | entry: 8767 of 17472 margin pixels (50.2%) are stale leftovers that differ between entry histories and would be visible |
| `0x000D` | 0 | 13 | declined | entry: 8736 of 17472 margin pixels (50.0%) are stale leftovers that differ between entry histories and would be visible |
| `0x000E` | 0 | 14 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x000F` | 0 | 15 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0010` | 0 | 16 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0011` | 0 | 17 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0012` | 0 | 18 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0013` | 0 | 19 | declined | entry: 8736 of 17472 margin pixels (50.0%) are stale leftovers that differ between entry histories and would be visible |
| `0x0014` | 0 | 20 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0015` | 0 | 21 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0016` | 0 | 22 | declined | entry: 6405 of 17472 margin pixels (36.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0017` | 0 | 23 | declined | entry: 13821 of 17472 margin pixels (79.1%) are stale leftovers that differ between entry histories and would be visible |
| `0x0018` | 0 | 24 | declined | entry: 13645 of 17472 margin pixels (78.1%) are stale leftovers that differ between entry histories and would be visible |
| `0x0019` | 0 | 25 | declined | entry: 8508 of 17472 margin pixels (48.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x001A` | 0 | 26 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x001B` | 0 | 27 | declined | entry: 526 of 17472 margin pixels (3.0%) are stale leftovers that differ between entry histories and would be visible |
| `0x001C` | 0 | 28 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0101` | 1 | 1 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0102` | 1 | 2 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0108` | 1 | 8 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0109` | 1 | 9 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0200` | 2 | 0 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0201` | 2 | 1 | declined | entry: 12466 of 17472 margin pixels (71.3%) are stale leftovers that differ between entry histories and would be visible |
| `0x0202` | 2 | 2 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0203` | 2 | 3 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0204` | 2 | 4 | declined | entry: 11875 of 17472 margin pixels (68.0%) are stale leftovers that differ between entry histories and would be visible |
| `0x0205` | 2 | 5 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0206` | 2 | 6 | **verified** | entry: 0 stale visible pixels of 17472; 3 walks compared across histories, 0 stale visible pixels |
| `0x0207` | 2 | 7 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0208` | 2 | 8 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0300` | 3 | 0 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0301` | 3 | 1 | unverified | not reachable by redirect: the map sends the player to a neighbouring map on entry at this story state, or never landed |
| `0x0302` | 3 | 2 | **verified** | entry: 0 stale visible pixels of 17472; 3 walks compared across histories, 0 stale visible pixels |
| `0x0303` | 3 | 3 | **verified** | entry: 0 stale visible pixels of 17472; 4 walks compared across histories, 0 stale visible pixels |
| `0x0304` | 3 | 4 | declined | entry: 320 of 17472 margin pixels (1.8%) are stale leftovers that differ between entry histories and would be visible |
| `0x0305` | 3 | 5 | declined | entry: 270 of 17472 margin pixels (1.5%) are stale leftovers that differ between entry histories and would be visible |
| `0x0306` | 3 | 6 | declined | entry: 15736 of 17472 margin pixels (90.1%) are stale leftovers that differ between entry histories and would be visible |
| `0x0400` | 4 | 0 | declined | entry: 10304 of 17472 margin pixels (59.0%) are stale leftovers that differ between entry histories and would be visible |
| `0x0500` | 5 | 0 | declined | entry: 14688 of 17472 margin pixels (84.1%) are stale leftovers that differ between entry histories and would be visible |
| `0x0501` | 5 | 1 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0502` | 5 | 2 | declined | entry: 8774 of 17472 margin pixels (50.2%) are stale leftovers that differ between entry histories and would be visible |
| `0x0503` | 5 | 3 | **verified** | entry: 0 stale visible pixels of 17472; 3 walks compared across histories, 0 stale visible pixels |
| `0x0504` | 5 | 4 | unverified | entry and walks clean across histories, but the single-history motion comparison disagreed (plane A 1.0, plane B 0.9801) |
| `0x0505` | 5 | 5 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0506` | 5 | 6 | unverified | entry and walks clean across histories, but the single-history motion comparison disagreed (plane A 0.5185, plane B 0.0247) |
| `0x0507` | 5 | 7 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0508` | 5 | 8 | **verified** | entry: 0 stale visible pixels of 17472; 3 walks compared across histories, 0 stale visible pixels |
| `0x0509` | 5 | 9 | **verified** | entry: 0 stale visible pixels of 17472; 3 walks compared across histories, 0 stale visible pixels |
| `0x050A` | 5 | 10 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x050B` | 5 | 11 | declined | entry: 86 of 17472 margin pixels (0.5%) are stale leftovers that differ between entry histories and would be visible |
| `0x050C` | 5 | 12 | declined | entry: 79 of 17472 margin pixels (0.5%) are stale leftovers that differ between entry histories and would be visible |
| `0x050D` | 5 | 13 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x050E` | 5 | 14 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0600` | 6 | 0 | unverified | entry and walks clean across histories, but the single-history motion comparison disagreed (plane A 0.0, plane B None) |
| `0x0601` | 6 | 1 | **verified** | entry: 0 stale visible pixels of 17472; 3 walks compared across histories, 0 stale visible pixels |
| `0x0602` | 6 | 2 | unverified | entry and walks clean across histories, but the single-history motion comparison disagreed (plane A 0.1077, plane B None) |
| `0x0603` | 6 | 3 | unverified | not reachable by redirect: the map sends the player to a neighbouring map on entry at this story state, or never landed |
| `0x0604` | 6 | 4 | **verified** | entry: 0 stale visible pixels of 17472; 3 walks compared across histories, 0 stale visible pixels |
| `0x0605` | 6 | 5 | declined | walks: up to 3864 visible stale pixels after scrolling |
| `0x0606` | 6 | 6 | declined | entry: 155 of 17472 margin pixels (0.9%) are stale leftovers that differ between entry histories and would be visible |
| `0x0607` | 6 | 7 | **verified** | entry: 0 stale visible pixels of 17472; 3 walks compared across histories, 0 stale visible pixels |
| `0x0608` | 6 | 8 | **verified** | entry: 0 stale visible pixels of 17472; 3 walks compared across histories, 0 stale visible pixels |
| `0x0609` | 6 | 9 | **verified** | entry: 0 stale visible pixels of 17472; 3 walks compared across histories, 0 stale visible pixels |
| `0x060A` | 6 | 10 | **verified** | entry: 0 stale visible pixels of 17472; 4 walks compared across histories, 0 stale visible pixels |
| `0x060B` | 6 | 11 | unverified | not reachable by redirect: the map sends the player to a neighbouring map on entry at this story state, or never landed |
| `0x060C` | 6 | 12 | declined | entry: 6832 of 17472 margin pixels (39.1%) are stale leftovers that differ between entry histories and would be visible |
| `0x060D` | 6 | 13 | **verified** | entry: 0 stale visible pixels of 17472; 4 walks compared across histories, 0 stale visible pixels |
| `0x060E` | 6 | 14 | **verified** | entry: 0 stale visible pixels of 17472; 4 walks compared across histories, 0 stale visible pixels |
| `0x060F` | 6 | 15 | **verified** | entry: 0 stale visible pixels of 17472; 3 walks compared across histories, 0 stale visible pixels |
| `0x0610` | 6 | 16 | declined | entry: 7611 of 17472 margin pixels (43.6%) are stale leftovers that differ between entry histories and would be visible |
| `0x0700` | 7 | 0 | **verified** | entry: 0 stale visible pixels of 17472; 3 walks compared across histories, 0 stale visible pixels |
| `0x0701` | 7 | 1 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0702` | 7 | 2 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0703` | 7 | 3 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0704` | 7 | 4 | unverified | entry clean, but no walk could be compared across histories (the camera differed between histories) |
| `0x0705` | 7 | 5 | declined | entry: 112 of 17472 margin pixels (0.6%) are stale leftovers that differ between entry histories and would be visible |
| `0x0800` | 8 | 0 | declined | entry: 8736 of 17472 margin pixels (50.0%) are stale leftovers that differ between entry histories and would be visible |
| `0x0801` | 8 | 1 | declined | entry: 8736 of 17472 margin pixels (50.0%) are stale leftovers that differ between entry histories and would be visible |
| `0x0802` | 8 | 2 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0803` | 8 | 3 | declined | entry: 9480 of 17472 margin pixels (54.3%) are stale leftovers that differ between entry histories and would be visible |
| `0x0804` | 8 | 4 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0805` | 8 | 5 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0806` | 8 | 6 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0807` | 8 | 7 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0900` | 9 | 0 | **verified** | entry: 0 stale visible pixels of 17472; 3 walks compared across histories, 0 stale visible pixels |
| `0x0901` | 9 | 1 | unverified | entry and walks clean across histories, but the single-history motion comparison disagreed (plane A 0.8139, plane B None) |
| `0x0902` | 9 | 2 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0903` | 9 | 3 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0904` | 9 | 4 | **verified** | entry: 0 stale visible pixels of 17472; 2 walks compared across histories, 0 stale visible pixels |
| `0x0905` | 9 | 5 | declined | entry: 8736 of 17472 margin pixels (50.0%) are stale leftovers that differ between entry histories and would be visible |
| `0x0906` | 9 | 6 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0907` | 9 | 7 | unverified | not reachable by redirect: the map sends the player to a neighbouring map on entry at this story state, or never landed |
| `0x0908` | 9 | 8 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0909` | 9 | 9 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x090A` | 9 | 10 | **verified** | entry: 0 stale visible pixels of 17472; 4 walks compared across histories, 0 stale visible pixels |
| `0x090B` | 9 | 11 | **verified** | entry: 0 stale visible pixels of 17472; 4 walks compared across histories, 0 stale visible pixels |
| `0x090C` | 9 | 12 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0A00` | 10 | 0 | declined | entry: 430 of 17472 margin pixels (2.5%) are stale leftovers that differ between entry histories and would be visible |
| `0x0A01` | 10 | 1 | unverified | not reachable by redirect: the map sends the player to a neighbouring map on entry at this story state, or never landed |
| `0x0A02` | 10 | 2 | declined | entry: 9480 of 17472 margin pixels (54.3%) are stale leftovers that differ between entry histories and would be visible |
| `0x0A03` | 10 | 3 | unverified | not reachable by redirect: the map sends the player to a neighbouring map on entry at this story state, or never landed |
| `0x0A04` | 10 | 4 | unverified | entry and walks clean across histories, but the single-history motion comparison disagreed (plane A 0.2143, plane B None) |
| `0x0A05` | 10 | 5 | **verified** | entry: 0 stale visible pixels of 17472; 3 walks compared across histories, 0 stale visible pixels |
| `0x0A06` | 10 | 6 | **verified** | entry: 0 stale visible pixels of 17472; 3 walks compared across histories, 0 stale visible pixels |
| `0x0A07` | 10 | 7 | **verified** | entry: 0 stale visible pixels of 17472; 2 walks compared across histories, 0 stale visible pixels |
| `0x0A08` | 10 | 8 | **verified** | entry: 0 stale visible pixels of 17472; 2 walks compared across histories, 0 stale visible pixels |
| `0x0A09` | 10 | 9 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0A0A` | 10 | 10 | **verified** | entry: 0 stale visible pixels of 17472; 3 walks compared across histories, 0 stale visible pixels |
| `0x0A0B` | 10 | 11 | declined | entry: 71 of 17472 margin pixels (0.4%) are stale leftovers that differ between entry histories and would be visible |
| `0x0A0C` | 10 | 12 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0A0D` | 10 | 13 | **verified** | entry: 0 stale visible pixels of 17472; 3 walks compared across histories, 0 stale visible pixels |
| `0x0A0E` | 10 | 14 | **verified** | entry: 0 stale visible pixels of 17472; 3 walks compared across histories, 0 stale visible pixels |
| `0x0A0F` | 10 | 15 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0A10` | 10 | 16 | **verified** | entry: 0 stale visible pixels of 17472; 3 walks compared across histories, 0 stale visible pixels |
| `0x0A11` | 10 | 17 | **verified** | entry: 0 stale visible pixels of 17472; 3 walks compared across histories, 0 stale visible pixels |
| `0x0A12` | 10 | 18 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0B00` | 11 | 0 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0B01` | 11 | 1 | unverified | not reachable by redirect: the map sends the player to a neighbouring map on entry at this story state, or never landed |
| `0x0B02` | 11 | 2 | unverified | not reachable by redirect: the map sends the player to a neighbouring map on entry at this story state, or never landed |
| `0x0B03` | 11 | 3 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0B04` | 11 | 4 | unverified | not reachable by redirect: the map sends the player to a neighbouring map on entry at this story state, or never landed |
| `0x0B05` | 11 | 5 | **verified** | entry: 0 stale visible pixels of 17472; 2 walks compared across histories, 0 stale visible pixels |
| `0x0B06` | 11 | 6 | unverified | not reachable by redirect: the map sends the player to a neighbouring map on entry at this story state, or never landed |
| `0x0B07` | 11 | 7 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0B08` | 11 | 8 | unverified | not reachable by redirect: the map sends the player to a neighbouring map on entry at this story state, or never landed |
| `0x0B09` | 11 | 9 | unverified | not reachable by redirect: the map sends the player to a neighbouring map on entry at this story state, or never landed |
| `0x0B0A` | 11 | 10 | unverified | not reachable by redirect: the map sends the player to a neighbouring map on entry at this story state, or never landed |
| `0x0B0B` | 11 | 11 | unverified | not reachable by redirect: the map sends the player to a neighbouring map on entry at this story state, or never landed |
| `0x0B0C` | 11 | 12 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0B0D` | 11 | 13 | unverified | not reachable by redirect: the map sends the player to a neighbouring map on entry at this story state, or never landed |
| `0x0B0E` | 11 | 14 | unverified | not reachable by redirect: the map sends the player to a neighbouring map on entry at this story state, or never landed |
| `0x0B0F` | 11 | 15 | **verified** | entry: 0 stale visible pixels of 17472; 4 walks compared across histories, 0 stale visible pixels |
| `0x0C00` | 12 | 0 | **verified** | entry: 0 stale visible pixels of 17472; 4 walks compared across histories, 0 stale visible pixels |
| `0x0C01` | 12 | 1 | **verified** | entry: 0 stale visible pixels of 17472; 4 walks compared across histories, 0 stale visible pixels |
| `0x0C02` | 12 | 2 | declined | entry: 15808 of 17472 margin pixels (90.5%) are stale leftovers that differ between entry histories and would be visible |
| `0x0C03` | 12 | 3 | **verified** | entry: 0 stale visible pixels of 17472; 4 walks compared across histories, 0 stale visible pixels |
| `0x0C04` | 12 | 4 | **verified** | entry: 0 stale visible pixels of 17472; 2 walks compared across histories, 0 stale visible pixels |
| `0x0C05` | 12 | 5 | **verified** | entry: 0 stale visible pixels of 17472; 3 walks compared across histories, 0 stale visible pixels |
| `0x0C06` | 12 | 6 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0C07` | 12 | 7 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0C08` | 12 | 8 | **verified** | entry: 0 stale visible pixels of 17472; 2 walks compared across histories, 0 stale visible pixels |
| `0x0C09` | 12 | 9 | declined | entry: 8736 of 17472 margin pixels (50.0%) are stale leftovers that differ between entry histories and would be visible |
| `0x0C0A` | 12 | 10 | declined | entry: 14349 of 17472 margin pixels (82.1%) are stale leftovers that differ between entry histories and would be visible |
| `0x0C0B` | 12 | 11 | declined | entry: 9087 of 17472 margin pixels (52.0%) are stale leftovers that differ between entry histories and would be visible |
| `0x0C0C` | 12 | 12 | unverified | not reachable by redirect: the map sends the player to a neighbouring map on entry at this story state, or never landed |
| `0x0C0D` | 12 | 13 | unverified | not reachable by redirect: the map sends the player to a neighbouring map on entry at this story state, or never landed |
| `0x0C0E` | 12 | 14 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0C0F` | 12 | 15 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0C10` | 12 | 16 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0C11` | 12 | 17 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0C12` | 12 | 18 | declined | entry: 14176 of 17472 margin pixels (81.1%) are stale leftovers that differ between entry histories and would be visible |
| `0x0C13` | 12 | 19 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0C14` | 12 | 20 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0C15` | 12 | 21 | **verified** | entry: 0 stale visible pixels of 17472; 4 walks compared across histories, 0 stale visible pixels |
| `0x0C16` | 12 | 22 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0C17` | 12 | 23 | declined | entry: 82 of 17472 margin pixels (0.5%) are stale leftovers that differ between entry histories and would be visible |
| `0x0D00` | 13 | 0 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0E00` | 14 | 0 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0E01` | 14 | 1 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0E02` | 14 | 2 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0E03` | 14 | 3 | declined | entry: 8736 of 17472 margin pixels (50.0%) are stale leftovers that differ between entry histories and would be visible |
| `0x0E04` | 14 | 4 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x0F00` | 15 | 0 | **verified** | entry: 0 stale visible pixels of 17472; 4 walks compared across histories, 0 stale visible pixels |
| `0x0F01` | 15 | 1 | **verified** | entry: 0 stale visible pixels of 17472; 3 walks compared across histories, 0 stale visible pixels |
| `0x1000` | 16 | 0 | declined | entry: 12952 of 17472 margin pixels (74.1%) are stale leftovers that differ between entry histories and would be visible |
| `0x1100` | 17 | 0 | **verified** | entry: 0 stale visible pixels of 17472; 4 walks compared across histories, 0 stale visible pixels |
| `0x1101` | 17 | 1 | **verified** | entry: 0 stale visible pixels of 17472; 4 walks compared across histories, 0 stale visible pixels |
| `0x1300` | 19 | 0 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |
| `0x1400` | 20 | 0 | declined | entry: 15680 of 17472 margin pixels (89.7%) are stale leftovers that differ between entry histories and would be visible |

</details>

## Persistence (the three cases of the G05 specification, all measured)

The mod never writes cartridge SRAM (no capability exists). That is necessary, not sufficient; the cases:

1. **Options OFF, same route and save timing (the T049 route including SAVE, 12,003 frames).** The modded program's battery save is **byte-identical to the one written by a no-op reference mod** (same host path), and differs from the vanilla program's save in 6 bytes (three bytes stored in two copies; not attributed, consistent with play-time fields). The same difference exists with the no-op mod, so it comes from the product's scheduled-mod-host path, not from this provider; see "Vanilla equivalence" below. This case's byte-equality criterion against the vanilla program is therefore **not met**; the measured delta is recorded, not hidden.
2. **Options ON.** With auto-repeat enabled before the ring menu, the in-game SAVE (B, UP, B) succeeds, the program shuts down cleanly (`commit stored`), and the restart reads the save back: the game's slot screen shows Diary 1 populated (Rank 1, HP 200/200, play time 0:02) and Diaries 2 to 4 "New Data"; selecting it resumes in the opening area. The written save equals the options-OFF save in this run (the option only changes input timing, not saved state).
3. **Cross-variant.** A controlled copy of each program's save file into the other program's save directory (a test action, not a product behaviour; the product's per-variant save isolation is untouched): the modded program loads the vanilla-written save and the vanilla program loads the modded-written one; the slot screens are identical to each other and to the same-program restart, and both files are unchanged by the load. An option that makes a save unusable by vanilla does not exist in this package (it writes nothing).

## Verification (aggregate; the commercial image, frames and traces stay local)

* **Vanilla equivalence, options OFF: partial, with a recorded host-path delta.** The modded program is bit-identical (final frame at the two checkpoints compared, 8,000 and 12,003; audio and save at 12,003) to a **no-op reference mod** on the T049 route, so the provider adds nothing beyond the host's scheduled-mod path. Against the vanilla viewer build, the final frame is identical at 4 of 10 checkpoints (3,000, 6,100, 7,000, 10,200) and at the end of the route (12,003), and differs at the others (animation-phase differences; the audio digest also differs). This is a product-level observation (**named consumer: Beyond Oasis Enhanced; reproducible with any no-op provider on this image; smallest correction: unknown, needs a product investigation of the scheduled-mod-host frame path; not part of this package**), recorded under the G06 contract and not worked around here.
* **Save state, rewind, replay:** a run that toggled the option off and then loaded a state taken with it on gives the same final frame as the run that never toggled, and differs from the run that toggled without loading; one rewind restore, no fault; two identical runs give identical digests, audio and save.
* **Unit tests:** `tests/test_beyond_oasis_enhanced.py` (12 tests on fabricated RAM through the mock ABI 2 host: every verified map declared under its region and the manifest listing exactly those regions, unverified maps and screens without a map declined, the game-over screen declined, the manifest requesting no write capability and no writable range, the options, the state codec).
* **Performance (unthrottled, 12,003 frames of the T049 route; relative cost only):** vanilla about 34.6 s, modded 4:3 about 43.9 s, 16:9 about 42.9 s, 21:9 about 55.5 s, that is about 0.8 ms per frame at 4:3 and 16:9 and about 1.7 ms at 21:9, against a 16.7 ms frame at 60 Hz (the host ran about 3.6 times faster than real time at 21:9).

## Limitations and deferred features

* Only the 42 verified maps are declared, 16:9 only, centred; no authored scenery; no placement (no camera or bounds record was located). 112 maps fail with measured stale margins (including the opening beach and the first village) and 25 could not be verified (16 send the player to a neighbouring map on entry at this story state, others were contradicted or could not be compared); they keep the original presentation. On the normal new-game route nothing is extended until the first verified map is reached.
* **Deferred, with the measured reason:** practice and accessibility (health and spirit refill, damage scale: the player's health and spirit scalars were not located within the step 0 budget), HUD numerics (same), ring-menu or inventory convenience (not located), direct save features (non-goal: the mod never writes SRAM). Nothing was emulated by guesswork.
* There is no on-screen indicator for the options. The vanilla-equivalence delta above is a product-level limitation.
* Other regions and revisions fail closed (the identity is the SHA-256 above).
