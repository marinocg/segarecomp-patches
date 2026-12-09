# Streets of Rage 2 Native Widescreen

> Native widescreen for Streets of Rage 2 (Genesis, USA), **16:9 only, fail-closed**. Small typed edits make the game itself keep a wider band of both background planes current and submit the sprites beside the picture. A read-only native provider shows that band in a frame only when it can prove that every cell beside the picture is the world cell the frame's own scroll puts there. Every other frame (transitions, fades, fixed arenas, parallax bands, backward camera movement) keeps the original presentation. The measured coverage below is bounded by the routes that were played: **it is not a full-game widescreen claim.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA). A title, region or file name is never an identity |
| Package | `streets-of-rage-2-native-widescreen` 0.1.0, schema 3 (`mod.toml`), native ABI 2 (minor 2). Trusted native C11 source: executable, **not sandboxed**; the user approves this exact package identity |
| Required capabilities | `frame.vdp`, `frame.work_ram`, `memory.read.m68k.rom`, `memory.read.m68k.work_ram`, `scenery.words`, `state.mod`. No function hook, no virtual sprites, no authored scenery |
| Guest memory | the provider **reads** two declared ranges (a 136-byte work-RAM block with the game mode, stage, area, plane scrolls and streamer records; a 522-byte ROM table with each area's camera limit) and **writes nothing** |
| Geometry claim | `aspect_max = 16:9`, eight scenes `stage-1` … `stage-8` (`scenery`, `actors`), served per frame only when proven. 21:9, 32:9 and 2:1 are **not** declared |
| Presentation | Enhanced Gameplay, side style Comfort (the margins of a declined frame are filled by the host) |
| Product dependencies | schema 3 / ABI 2 platform with ADR 0315 placement (`view_left`) and the ADR 0320 generic scenery rows. With product task SEG-153-T073 (ADR 0353) the status-bar HUD stays centred in the view whatever the placement; older hosts show it at the placed picture's top edge. Measured on product `a6d886b` (SEG-153-T073) |
| Publication | internal (unpublished source project, see `publication.json`) |

| Original image | SHA-256 |
|---|---|
| Streets of Rage 2 (USA) | `4a314edbfee92282850fe95c4c764921916efd9d3c2277fdec2581279b1369b1` |

Anything else is refused by digest. The package contains no game data: the edits name sites and their original values, and the build reads every byte from your own image. `header_repair = "genesis-checksum"` keeps the header checksum consistent with the edited image.

## How it works

The Genesis planes are 512 pixels wide, wider than the 320-pixel picture, but the original game keeps current only the columns it is about to show. The edits change what the game streams; the provider decides, frame by frame, whether the result may be shown.

* **Column streamer** (`edits/stream.edits`, `src/stream.asm` `column_a`/`column_b`): each of the two call sites of the game's column streamer calls a routine that first streams the column 0x1A0 pixels right of the plane's scroll (80 pixels beyond the original lookahead), then makes **the original call with the original inputs, last**. The streamer itself is not edited. The original column (0x150) is therefore always written as in the original game, after the added one.
* **Row streamer** (`row_origin_a`/`row_origin_b`): vertical scrolling writes its rows in two passes, from 88 pixels left of the camera (never left of the area's world x 0) and from 32 pixels right of it (inside the camera's 256-pixel chunk), so the rows cover the same band.
* **Chunk guard** (`chunk_d1`/`chunk_d2`/`chunk_d3`): every chunk number the row streamer reads from the layout is bounded to the level's 21-entry chunk pointer table. This is **memory safety only**: a lookahead read past an area's grid would otherwise make the game build cells from a pointer read past the table. A bounded number writes a blank-chunk cell; the provider never shows such a cell, because it never shows anything right of the area's grid or right of the world the game shows at the area's largest camera position.
* **Sprite clip**: the horizontal clip of the three sprite-piece builders becomes the hardware's usable range `[0x20, 0x200)` instead of `[0x60, 0x1C0)`, so the game itself submits sprites beside the picture: at most 64 pixels right of it (the sprite x is 9 bits) and 96 left of it. No virtual sprites.
* **Provider** (`src/provider.c`, read-only): keeps, per plane driver, a table of which world cell each plane cell last received (the stream tags). The tags are a pure function of the streamers' own records, scrolls and the area changes it saw at the frame ends. Between two frame ends it first takes the **union of every cell a streaming call may have written** (each intermediate column and row the records passed through, every camera the call may have used) and invalidates it, then tags only the **intersection of the writes that are certain** (the final column, and the row cells written for every camera between the two frame ends). A possible write whose world cell equals the cell's existing tag keeps it. A full redraw is assumed on entering an area whose table asks the game to redraw a plane, and on entering one that does not only the columns and rows the original game shows are kept; on the entry frame a write is trusted only inside that window. The model rests on stated assumptions (below, "Stream-tag assumptions"); where a frame end cannot satisfy them (a record jump wider than one plane, a row call over a camera interval wider than 16 pixels, a camera left of world zero during a row call), the affected cells are invalidated rather than guessed. A frame is served only if (1) the game is in a running stage and area of this image, and the two latest frame ends both describe that area; (2) the plane layout registers are steady over the picture, the planes are 64 × 32 cells, and vertical scroll is not per column; (3) both VDP planes are shown by two distinct drivers; (4) **every cell of the native picture, on every line, is the world cell the tags predict in both of the two latest frame ends** (a transition, fade, parallax band or backward move fails here); (5) a placement exists whose left side lies within the band both planes hold and within 96 pixels, and whose right side lies within the band, within 64 pixels (the sprite limit) and within the world the game shows at the area's largest camera position. The picture is centred when both sides fit and otherwise moved as little as needed; if no placement fits, the frame is declined. A served frame answers every off-picture cell with the plane's own word (ADR 0320 `scenery_generic_rows`).
* **Stream-tag assumptions** (established by static analysis of the four streamer call sites and by recorded routes; no game data in this repository): (a) the streamers are called only from the two plane drivers' scroll routines, which record the scroll they streamed for; (b) each driver runs its routine at most once per frame wait, so the records a frame end sees summarise every call since the previous frame end, and within one frame end each driver moves in one direction (the B driver one pixel per run, right and down only; the A driver by any amount); (c) `ROW_SLACK = 16`: a row call is claimed only when the camera interval between the two frame ends is at most 16 pixels, so both passes stay inside one 64-cell plane row (472 + 16 + 1 < 512 pixels); the recorded routes never move a camera more than 2 pixels per frame end. A frame end that moves a record by a plane width or more, or whose row interval is wider than `ROW_SLACK`, invalidates instead of tagging. One observed record change is **not** assumed to be one streaming event: every intermediate call is accounted for.
* **HUD**: the status bar is the VDP window plane over the top five cell rows. With ADR 0353 the host keeps it centred while the scenery behind it follows the picture.

## Coverage (16:9)

Four classes are kept apart. **Explored**: reached on a private exploration route (stage select, area skip, no fights). **Ground-truth checked**: frames of that route fed through this provider and checked against the game's own planes (see below). **Visually verified**: composed 16:9 frames of the final package inspected. **Gameplay-validated**: reached by deterministic combat play with the final edits and compared with the vanilla game.

**Ground truth.** On every frame of the routes, each off-picture cell the provider served was compared with what the original picture shows for the same world cell of the same area whenever the camera brings it on screen (settled frames only: two frame ends after an area change, display on, palette not black, VDP scroll equal to the game's camera). A served frame is **unsound** if any served margin cell contradicts that evidence. Result on the final package: **0 unsound frames** on the exploration routes of all eight stages (23,969 frames) and on the 13,377-frame combat route.

Served frames per area on the exploration routes (the rest are declined and keep the original presentation):

| Stage | Areas explored | Served (share of the area's frames) | Declined whole |
|---|---|---|---|
| 1 | 0-6 | 0: 67 %, 1: 40 %, 4: 17 %, 5: 83 % | 2, 3, 6 |
| 2 | 0-6 | 0: 56 %, 4: 26 %, 5: 7 % | 1, 2, 3, 6 (fixed arenas) |
| 3 | 0-8 | 0: 60 %, 2: 50 %, 3: 74 %, 4: 4 %, 5: 34 %, 6: 8 % | 1, 7, 8 |
| 4 | 0-11 | 0: 44 %, 3: 8 % | 1, 2, 4-11 (including the elevator shaft, areas 5-10, a 320-pixel room). **Area 8 lasts a few frames and is not verified** |
| 5 | 0-5 | 0: 9 %, 2: 9 % | 1, 3, 4, 5 |
| 6 | 0-5 | none | all: per-line parallax bands in plane A cannot be proven current. The final arena's sky (area 5) is plane A content the game never streams beside the picture: declined |
| 7 | 0-9 | none | all |
| 8 | 0-5 | none | all |

The dominant decline reasons are fixed arenas (the camera does not move, so the game never streams the band), per-line parallax (lines whose scroll is not the camera's), vertical-scroll rows that have not been streamed yet, backward camera movement and every area's first two frame ends. An area's widescreen therefore appears after the camera has moved forward by about the margin.

Visual verification and gameplay validation: see "Verification".

## Gameplay

The provider writes no guest memory. The edits change which background columns and rows the game streams and which sprite pieces it submits; enemy creation, spawn distance, collision, damage, timing and progression are the game's own. Enemies the original game creates off-screen can now be seen in the margins before they walk in; that is a documented consequence, not hidden.

**This package is not gameplay-identical to the original under heavy load.** Two effects were measured (see "Verification"):

* **Sprite-limit drops inside the picture.** The wider sprite-piece clip submits the pieces of actors in the margins as hardware sprites. They count against the VDP's per-line sprite limit like any other sprite, so on a busy line a piece inside the original 320-pixel picture can be dropped where the original shows it (first seen on the combat route at frame 21,929: one line, 32 pixels of one actor).
* **Occasional extra lag frames.** The added work (the second column-streamer call, the row passes and the extra sprite pieces) can push an already heavy frame over its budget. The game then skips one update, as it does on any lag frame, and play continues from a different state. On the 30,000-frame combat route this happened first at frame 21,922 with all edits, and at frame 22,237 with the streaming edits alone (no sprite widening): the streaming work by itself also costs frame time, so no edit set here is lag-free on every frame.

Both were accepted to keep scenery streamed and actors visible in the margins; the original clip shows none in the right margin and only 32 pixels in the left.

## Verification (aggregate; the commercial image, frames and traces stay local)

* **Edits alone, combat route (14,000 frames, stage 1 areas 0-1).** A private deterministic bot (reads the game's object table, approaches the nearest enemy and attacks; no invincibility, no forced knock-outs, no area skip; it also pauses and resumes once) drove the vanilla game and the game with this package's edits. The native 4:3 picture is identical in **every** frame (0 frames with a differing visible name-table cell on either plane), the final frame is identical, and every object slot, the stage, area and mode words are identical in every frame. The work-RAM differences are confined to the sprite-attribute buffer and its count, the streamer scratch word, bytes of the stack area (the added routines call deeper), and two single-frame transients in work buffers that are restored the next frame. Two runs of the same program are identical.
* **Audio is not bit-identical.** Over the first 3,000 frames of the route both programs issue the same sound commands (identical counts of FM key, timer and operator writes and bank switches), but the 68000 pauses the Z80 148 fewer times (61,359 against 61,507) and the Z80 makes 154 fewer DAC writes (0.06 % of 268,914). That moves sample-level timing of the DAC-driven sounds from about 8 seconds in; the PCM streams stay spectrally close (correlation 0.89-0.95 per second) but are not equal, and their digests over frames 600-13,600 differ.
* **Combat route, 30,000 frames.** All edits: the first lag frame not present in the original is frame 21,922; streaming edits alone: frame 22,237 (see "Gameplay"). Up to there the frame-indexed game state is identical; afterwards the two runs play differently.
* **Guest edits.** The column routines save and restore what the original call relies on (the original call runs last with its original inputs); the streamer saves and restores the status register itself. The row routines and chunk guard were read back from the applied image. Cost: one extra column streamer call per 8-pixel step of each plane and one extra row pass per row step; no frame of the first 14,000 was lost; on the longer route the cost produced lag frames (see above).
* **Viewer (16:9, Enhanced Gameplay, Comfort).** Two viewer sessions of the same build show byte-identical frames. A rewind restores a state whose frames equal the uninterrupted session's, pixel for pixel outside the host's notices (the measured rewind landed in a paused stretch, so this is weak evidence). Quick save is refused for a `mod set build` of this package ("no verified identity"), so save-state restore was not exercised in the viewer; the provider's own state round trip is covered by the unit tests. A vanilla build of the same image loads nothing of this package and runs the original image.
* **Launcher path.** `mod build`, `mod install --approve` and `mod variant` succeed for the exact image; `mod variant` records the variant (no executable is compiled there), and the played programs were built with `mod set build` from the same package identity.
* **Stream-tag falsifiers:** `tests/test_sor2_stream_falsifiers.py` (7 tests): an independent ground-truth model of both plane drivers (what the streamers write into each physical cell) drives the provider through fabricated, seeded routes, and every served frame is checked cell by cell against the plane at the latest and the previous frame end: circular name-table reuse on a 1200-pixel walk, frame ends inside a scroll run and lag (two runs per frame end), backward non-streaming jumps and returns, A-driver bursts of several runs per frame end, A steps of up to 24 pixels either way, and a reduced case in which an intermediate call overwrites a previously valid cell. The provider of the previous package revision (`982ff8c`) fails four of them; this one serves no stale cell in any.
* **Unit tests:** `tests/test_sor2_native_widescreen.py` (25 tests on fabricated RAM, ROM and VDP views through the mock ABI 2 host): manifest, centred placement, no request, wider than 16:9, invalid mode, stage and area, failed reads, the area-entry wait, area start at world x 0, area end, stale and latest-frame-end columns, backward camera, leaving the stage, vertical rows, row claims under camera motion, name-table swap, per-line scroll, raster layout changes, the grid bound, fixed arenas, an unexplained picture, area changes without a redraw, reset, save/restore equal to the uninterrupted run, and rejection of a state of another shape.

## Known limitations

* Only the exact USA image is covered, at 16:9. 21:9, 32:9 and 2:1 are not declared: the right margin is limited to 64 pixels by the 9-bit sprite x.
* Most areas are only partly served, and stages 6-8 not at all (see "Coverage"); declined frames keep the original presentation.
* Stage 4 area 8 lasts a few frames and is not verified. Two-player play, the ending and the final boss fight were not played.
* Stage-clear tallies slide in from beyond the picture; when a frame is served, their text is visible earlier than in the original.

## Build

```sh
segarecomp mod check patches/genesis/streets-of-rage-2/native-widescreen
segarecomp mod build patches/genesis/streets-of-rage-2/native-widescreen --out streets-of-rage-2-native-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
```

Native code is host code: the launcher asks you to approve the exact package identity before it builds the patched program.
