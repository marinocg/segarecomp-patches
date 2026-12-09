# Streets of Rage (Genesis, World): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen 16:9.** While a round is in play, the host presents the real VDP plane columns beside the 320-pixel picture. The game's own sprites are drawn there too: two typed ROM edits widen the game's sprite window exactly to what a 16:9 view can show. All 8 rounds are declared. Round 7 is a fixed-camera round with empty planes beside the picture, so it is declared for sprites only. Round 8 starts at its right end and runs leftward, so the picture is placed at the right of the view there. Game logic is unchanged: the provider writes no guest memory and reads or changes no input, and enemy creation, collision and progression are the game's own. Guest execution is not cycle-identical: the game's sprite builder now also processes and emits the margin pieces (see "Equivalence with the original game").

**Status: internal source project (version 0.1.0), not published.** [`publication.json`](../../../../publication.json) lists it as `internal`. The package stays internal until a maintainer accepts it. The measured coverage below is bounded by the routes that were played. **It is not a full-game claim.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (World), 524,288 bytes. A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 2). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` (native-c11) and `edits/sprites.edits` (a `rom-edit-set` of three typed 16-bit edits) |
| Required capabilities | `memory.read.m68k.work_ram`, `scenery.words`. No optional capability, no function hook |
| Guest memory | reads only: the main state, round and section words, and the camera x word. **No guest write** |
| Geometry claim | `aspect_max = 16:9`. Eight scenes `round-1` .. `round-8`: `scenery` + `actors`, except `round-7` (`actors` only) |
| Launcher defaults | `[presentation]`: Enhanced Widescreen with the Raw Extension. No aspect is stated, so a player's own aspect choice is never overwritten |
| Product dependencies | builds with the schema 3 / ABI 2 platform, ADR 0315 (`view_margin` / `view_left`) and ABI minor 2 (`scenery_generic_rows`). The SDK headers are the product's at `scripts/PRODUCT_REF`. Qualified on product `main` at `48eff85` (after v0.12.0) |
| Package identity | `88d36bec280d712186e992f0a238dcde61da47a6a97188f32838e7c42d91059f` (this directory; effective image `d0f490053b6932f3d307837f56b40337828f867e0772444a3010ace23ef961df`). Most qualification runs used `619854c166992baafa5faba010be634ca66dc667e004c24f841b71723540126b`, which differs only in source comments (provider, manifest and edit comments): the comment-stripped provider, the manifest's declarations and the edit data are identical, and both produce the same effective image. The final install, variant build, `diff-run` window and smoke run used this exact identity (see Verification) |

| Original image | SHA-256 |
|---|---|
| Streets of Rage (World) | `dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly, traces or screenshots.

```sh
segarecomp mod check patches/genesis/streets-of-rage/widescreen
segarecomp mod build patches/genesis/streets-of-rage/widescreen --out sor-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install sor-widescreen.segapatch --rom <World image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** in the viewer's widescreen setting.

## How it works

The picture stays the game's native 320 pixels. Each of the game's planes is 64 cells (512 pixels) wide, and the game keeps 12 cells (96 pixels) loaded beyond each edge of the picture in the direction it scrolls. The host's generic extension therefore presents real plane columns beside the picture: 39 pixels per side at 16:9.

**Provider (`src/provider.c`).** The provider works only while the main state word (0xFF00) says a round is in play (20 or 22). It reads the round word (0xFF02, 0..7 for Rounds 1..8), the section word (0xFF04) and the camera x word (0xE002). It then:

- **declares the round** as `round-<n>`;
- **marks the HUD band**, screen rows 0..31 (which the game covers with the VDP window inside the picture), so that both planes answer it beside the picture with their own name-table words (`scenery_generic_rows`). In every composed frame those rows hold no scenery, so a black band runs beside the game's HUD box;
- **places the picture in Round 8 only.** The camera starts at the level's right end (x 4800) and moves left. While the camera is near that end, the planned columns go right of the picture (up to 78 pixels on the left, never past the 96 columns the game keeps loaded). The layout then ramps slowly to centred, at most 1/6 pixel per camera pixel. The placement is a pure function of the camera, so replay, rewind and load see the same value. No column beyond the level is ever shown.

Every other round stays centred. The provider keeps no state: the view is rebuilt from guest RAM at each frame end.

**ROM edits (`edits/sprites.edits`): presentation only.** The game's sprite builder accepts a sprite piece only when its VDP x lies in 96..479, that is screen x −32..351, so pieces beside the picture were dropped before they reached the sprite table. Two edits move that window to 19..486 (screen −109..358). That is every piece that can reach a 16:9 view: 39 pixels beside a centred picture, up to 78 pixels on the left of Round 8's placed view, and pieces up to 32 pixels wide. Pieces no 16:9 view can show stay rejected, as before, so they never take a line's sprite or dot budget from the original picture. The object test, object state and collision are unchanged. Guest execution is not cycle-identical: the builder now processes and emits the margin pieces (see "Sprite capacity" and "Equivalence with the original game").

The third edit concerns the fixed HUD mask pair the builder copies into the sprite table each frame. It is two 8×32 entries on lines 0..31: the first at x 64 (screen −64), the second at x 0, which masks object pieces behind the HUD and needs a non-zero-x sprite before it. In Round 8's placed view the first entry was visible as a stray piece of pattern 0 at the left edge. It moves to x 1 (screen −127, outside every view), and the mask keeps its non-zero predecessor.

Each edit is checked against the original value it replaces, so any other image is refused.

**Why 16:9 and not 2:1.** 2:1 was reassessed with the full sprite window (every x the VDP can hold) and the same verifier. The deciding problem is geometric, not the sprite limits. Round 8 starts with the camera at the level's right end. A 2:1 view needs 128 pixels beside the picture, but the game keeps only 96 loaded on the left. So at the round's start 32 pixels must sit right of the picture, beyond the level's end, where the planes hold fill the original game never shows as part of this level. In the measured run it stayed visible throughout the opening fight (all 67 sampled in-play frames over about 2,000 frames), because the camera does not move until that fight ends. The existing placement mechanism can only choose where the picture sits, not narrow the view, and replacing those columns would need invented scenery. 2:1 is therefore not declared, and 16:9 shows no column beyond the level.

The sprite window was narrowed to match: pieces no 16:9 view can show stay rejected as in the original game. This is not a capacity measure; the additional sprite overflow inside 16:9 is accepted (see "Sprite capacity"). A 21:9 view (522 pixels) would also exceed the 512-pixel planes. A view wider than 16:9 is not declared; asked for one, the host presents the Original picture (verified at 21:9).

## Widescreen coverage (per round, 16:9, final package)

**How every round was reached.** A private, never-published explorer selected the round and walked it with exploration aids: player HP and the timer held, one-hit enemies, and enemies moved in front of the player when the camera waited too long. The game loaded each round itself. The explorer is not part of the package. The verification set combined the explorer with a private read-only verifier. The verifier presents exactly what this package presents (the same provider behaviour and the same three ROM edits, checked byte for byte by its tests) and measures every frame in play:

- **Scenery.** Every plane cell the presented 16:9 view shows beside the picture, on every produced line, on both planes and both sides. Each one is compared with the word of the same world cell inside the picture, unwrapping each line's horizontal and vertical scroll frame by frame:
  - a trailing cell against what the picture showed earlier;
  - an upcoming cell against what the picture shows when it arrives;
  - raster-split rows line by line.
- **Classes.** **verified** (equal); **animated** (a word the picture itself showed for that cell, which changes inside the picture); **mismatch** (a word the picture did not show within 240 frames); **unverified** (the cell never reached the picture before the round, the camera's direction or the measurement ended, or a 240-frame window was still running then); **open** (still undecided when the run's last report was written, for a run stopped inside a round). Counts below are cell observations of the presented view (both sides, every side width the placement used), written verified / animated / mismatch / unverified / open.
- **Cases not compared.** Lines where the verifier cannot use the cell-for-cell comparison are counted and skipped, not classed: lines fully covered by the game's window plane (the plane A HUD band) and lines with column vertical scroll (unsupported by the verifier). Cells of a line only partly covered by the window plane are skipped without being counted. Frames without a frame-start VRAM snapshot are counted but still classed; none occurred. Plane rows split by a mid-frame horizontal scroll change (raster split) are not skipped: they are compared line by line. Where a cell changed more often than the verifier's per-cell history holds, the extra pending observations are counted as unverified (pending overflow). The table after the round table lists these per round.
- **Sprites.** The whole sprite table every frame and a per-line simulation of the VDP's 20-sprite / 320-dot limits, run with and without the pieces the original window would have rejected. **Margin-caused loss** counts the lines (and frames) where a piece inside the original picture is not fully drawn only because of the margin pieces. **Game's own loss** counts the lines where an in-picture piece is lost even without the margin pieces (on the first Round 3 route this equals a vanilla run's count exactly: 413).

| Round | Scene | Reached (camera x) | Plane A v / a / m / u / o | Plane B v / a / m / u / o | Margin-caused loss (lines / frames) vs game's own loss (lines) | Result |
|---|---|---|---|---|---|---|
| 1 | `round-1` | 768..3520, sections 0..3, round end | 8,599,820 / 0 / 0 / 855,740 / 0 | 8,605,920 / 0 / 0 / 861,840 / 0 | 0 / 0 vs 0 | **verified** |
| 2 | `round-2` | 768..3520, sections 0..3, round end | 10,141,618 / 0 / 0 / 940,074 / 0 | 9,964,272 / 0 / 0 / 1,151,256 / 0 | 0 / 0 vs 4 (another route: 12 / 4 vs 0) | **verified** |
| 3 | `round-3` | 768..3520, sections 0..3, round end | 12,671,382 / 0 / 0 / 849,214 / 0 | 10,873,384 / 1,272,505 / 584 / 1,381,309 / 0 | 20 / 4 vs 413 (another route: 64 / 14 vs 192) | **verified**; plane B animated; 584 mismatch observations unexplained (see below) |
| 4 | `round-4` | 768..3520, sections 0..3, round end | 9,877,755 / 0 / 0 / 716,955 / 0 | 17,088,576 / 0 / 0 / 8,988,261 / 0 | 0 / 0 vs 0 | **verified** |
| 5 | `round-5` | 768..5056, sections 0..5, round end | 18,005,288 / 0 / 0 / 4,236,626 / 0 | 14,394,848 / 0 / 0 / 2,089,262 / 0 | 4 / 2 vs 33 | **verified** |
| 6 | `round-6` | 768..3407, sections 0..3 (section 3 only up to camera 3407) | 21,045,484 / 0 / 0 / 480 / 7,440,486 | 24,039,100 / 0 / 0 / 234,314 / 7,510,312 | 0 / 0 vs 0 | **verified up to camera x 3407** (no mismatch); the run was stopped inside the round, so its last observations stayed open. **Experimental coverage:** camera x 3407 onward, the later sections and the round's end are declared but not verified (see Limitations) |
| 7 | `round-7` (`actors`) | fixed camera at 768, sections 0..5 | 0 / 0 / 0 / 842,320 / 0 | 0 / 0 / 0 / 16,592,960 / 0 | 0 / 0 vs 88 | **sprites only**: no horizontal scroll, so no margin cell ever reaches the picture (all unverified); the planes are empty beside the picture (black margins); the game's sprites are shown there |
| 8 | `round-8` | 4800 down to 128, sections 0..6, left end | 25,534,843 / 0 / 0 / 113,035 / 0 | 25,615,712 / 0 / 0 / 159,520 / 0 | 0 / 0 vs 2 | **verified**, including the right-end placement (left 39..78 px) |

Unverified observations are cells beside the picture that the camera never brought into it: behind the start, past the end, or on the far side when the camera's direction stays fixed. They are not errors and are not claimed as verified.

| Round | Window-plane lines skipped (A / B) | Column-vscroll lines skipped | Raster-split lines compared line by line (A / B) | Pending overflow (A / B) | Frames without frame-start VRAM |
|---|---|---|---|---|---|
| 1 | 9,760 / 0 | 0 | 0 / 0 | 0 / 0 | 0 |
| 2 | 5,552 / 0 | 0 | 0 / 0 | 0 / 0 | 0 |
| 3 | 4,304 / 0 | 0 | 0 / 0 | 0 / 488,557 | 0 |
| 4 | 7,752 / 0 | 0 | 0 / 1,795,160 | 0 / 0 | 0 |
| 5 | 246,528 / 0 | 0 | 0 / 0 | 0 / 0 | 0 |
| 6 | 0 / 0 | 0 | 0 / 23,488 | 0 / 0 | 0 |
| 7 | 0 / 0 | 0 | 0 / 0 | 0 / 0 | 0 |
| 8 | 73,358 / 0 | 0 | 0 / 0 | 0 / 0 | 0 |

No round used column vertical scroll, so that unsupported case skipped nothing.

**Round 3, plane B.** Inside the picture the game itself rewrites plane B cells on its bottom rows as time passes: 1,776 cells changed about 745,000 times, nearly always back to an earlier word. Margin observations of those cells are classed **animated**. 584 observations (0.004 % of plane B's) showed a word the picture did not show for that cell within the 240-frame window. *Hypothesis, not demonstrated:* these are animation states whose cycle is longer than the window. The composed frames inspected showed no stale or wrong scenery. The same rewriting overflowed the verifier's per-cell history 488,557 times; those observations are counted as unverified, not verified. Plane A is equal everywhere.

**Sprite capacity (accepted limitation).** Where margin-caused loss occurs, a piece inside the original picture is partly missing on a few lines of a single frame, beside a margin piece on the same line. This is the VDP limit that any 16:9 view with the game's real sprites must share. It is rare (at most 14 frames in a 48,000-frame Round 3 route) and far below the game's own overflow on the same routes. The builder's own 80-entry limit is a second, separate effect. In Round 3 the vanilla game itself fills its table on 16 and 20 frames of the two routes; with the margin pieces it fills on 22 and 24 of the same frames (out of about 50,000 each). On those few extra frames the last pieces in the builder's order are not emitted for that frame. Which pieces they were was not measured, so an in-picture piece missing for one frame there cannot be ruled out. No other round reached the limit, with or without the package. No margin piece was removed and the game's sprite builder was not changed beyond the window. This extra overflow is accepted for this package: a presentation-only way to show more margin sprites without either limit (the game's 80-entry table and the VDP's per-line budgets) is left to a dedicated future delivery.

**Natural transitions.** The round card's "ROUND n START" text slides in from both sides of the screen; in the wider view it becomes visible a little earlier, at the edges. This is the game's own art, not a reconstruction. Round ends were reached in Rounds 1 to 5 and Round 8 (its left end): the margin beyond the final camera position shows the level's own cells, verified like every other margin cell.

| Other screen | Presentation |
|---|---|
| Logo, title, menus, player select, story, round card, round clear | not declared (Original) |
| Combat HUD (one or two players) | stays in the picture; beside it, the planes' own (empty) HUD-band rows show as a black band. No HUD extension is claimed |

## Equivalence with the original game

The requirement is gameplay and perceptual equivalence, not cycle-identical execution. Guest execution is not cycle-identical, and the evidence below is sampled: windows and runs on the routes played, not the whole game. Vanilla and Patched builds were compared under the same scripted input with `segarecomp mod diff-run` (64-frame windows, always with an instruction budget). Long runs used the runtime's existing frame, work-RAM and audio captures.

**Demonstrated:**

- **Original 4:3 picture, sampled.** In every compared window (frames 6000, 12000 and 19000 one-player, and 6000 two-player combat) every Original 4:3 frame digest is identical: 256 of 256 frames. This is sampled equivalence: 4:3 frames were compared in these windows only, not over the whole game.
- **Game state.** The object table, the main state words and the camera are identical in every window. The only work-RAM differences are the sprite builder's per-frame bookkeeping (its entry count, remaining slots and table write cursor, reset at the start of every frame) and the sprite table it builds. These hold more entries because margin pieces are now accepted.
- **Long natural play.** In a natural single-player run with a private input-only autopilot (the game's own damage, deaths and timer) through Round 1 to its boss, over 175,000 frames, the state, round and camera logs were identical. Work-RAM page hashes differed only in the three pages holding the sprite structures, the sprite-table buffer and the builder's bookkeeping. With the same instruction budget the Patched build reached 175,300 frames and the vanilla build 175,312: the margin pieces cost about 0.007 % more guest instructions.
- **Audio, 19,063 frames with the same input** (all counts equal in both builds):
  - 33,302 sound commands from the 68000 to the Z80 with the same values and the same order, shifted at most ±0.25 ms;
  - 21,154 PSG writes identical, shifted at most ±0.55 ms;
  - 170,121 FM register writes (DAC samples excluded) identical except 20 local reorders of adjacent writes;
  - no missing command and no sound fault; the same output length, with no overall lag (music tempo unchanged);
  - short-time loudness differs by at most 0.80 dB in any 93 ms window (99.9 % of windows within 0.48 dB);
  - third-octave band levels within 4.4 dB in 99 % of windows; 15 of 3,297 windows have a band above 6 dB.
  The output samples are not bit-identical.
- **Frame pacing.** Both builds publish the same number of frames for the same input, with identical Original frames, identical game state and the same runtime frame notes. Guest instruction dispatches differ by at most 0.002 % (the builder processes more pieces). The runtime has no per-frame deadline monitor, so the absence of overruns, missed interrupts and slowdown rests on these equalities, not on a direct measurement.
- **Determinism.** Repeated Patched runs, including save/load and rewind runs, produce identical frames (96 of 96 each).

**Accepted consequence.** The non-identical audio samples are accepted as a consequence of the sprite-window edits, within the behaviour measured above. **Hypothesis, not demonstrated:** the extra guest work of accepting margin pieces moves the timing of 68000→Z80 bus exchanges by fractions of a millisecond. The Z80 then fetches its sample data slightly earlier or later, which explains the non-identical audio samples. This is a legitimate consequence of extending the presentation; no timing compensation was added.

## Lifecycle

| Check | Result |
|---|---|
| Quick save, then quick load | ok; the first frames after the load equal the straight run's frames at the save point |
| Rewind (two moments, confirmed) | ok; the frames after the restore equal the straight run's at the restored moment |
| Replay determinism | identical frames on repeat, with save/load and with rewind |
| Two players | the second player joins in play; one-player and two-player windows are equivalent to vanilla |
| A view wider than 16:9 (21:9 requested) | the host presents the Original picture; no partial or stretched presentation |
| Install and variant | `mod install` (native approval) and `mod variant` succeed for this exact identity |

After a load or a rewind, the host shows the first frame in the Original layout with its notice "current game state not verified". This is the product's generic rule that a stale widescreen surface is never shown; the next frame is widescreen again.

## Limitations and deferred features

- 16:9 only. 2:1 is not declared because of Round 8's start; wider views are not declared (see "Why 16:9 and not 2:1").
- **Round 6 remainder is experimental coverage.** Round 6 was verified in sections 0 to 3, up to camera x 3407; the private explorer could not get past a camera lock in section 3 within the bounded attempt. The rest of section 3 beyond camera x 3407, every later section and the round's end are declared (the whole round is one scene) but were not verified. The open observations of the stopped run are undecided, not verified.
- Round 7 has black margins: its planes are empty beside the picture. It is declared for sprites only.
- Beside a crowded fight, a margin sprite can occasionally make the VDP drop part of an in-picture sprite on a few lines for one frame. In Round 3 the builder's 80-entry table also fills on a handful of extra frames (see "Sprite capacity").
- The audio output is not bit-identical to the original, for the reason above. No audible degradation, missing command or tempo change was measured.
- Enemy and object creation, spawn distance, collision and progression are the game's own. Enemies waiting just off screen can be visible at the wider edges before the original game would show them.
- Other regions and revisions fail closed: the identity is the SHA-256 above, and every ROM edit asserts the original value it replaces.
- **Deferred:** sprite capacity beyond the game's 80-entry table and the VDP's per-line budgets (a dedicated future delivery); authored scenery beyond the 512-pixel planes (21:9); the product's generic centred HUD once that product change is accepted (no game-specific HUD renderer).

## Verification (aggregate; the commercial image, frames, audio and traces stay local)

- **Real image, product `main` at `48eff85`**, package identity `619854c1…126b` (comment-only predecessor of `88d36bec…059f`, see above). Every run used `--instruction-budget` and a wall-clock timeout.
  - The per-round sweep above (8 runs, up to 165,600 frames each; Round 6 measured again with an improved private explorer).
  - Four `diff-run` windows and a 19,063-frame audio comparison.
  - A natural autopilot run.
  - Save/load, rewind and repeat runs; a 21:9 request.
  - The package reported no fault in any run.
- **Final identity `88d36bec…059f`** (this directory, as committed), product `main` at `48eff85`:
  - `mod install` (native approval) and `mod variant` succeed; effective image `d0f49005…61df`, as for the qualified identity;
  - a one-player `diff-run` window at frame 6000 with audio: 64 of 64 Original 4:3 frames identical (and 64 of 64 on the modded repeat); watched work RAM differs on 12 frames, first in the builder's entry count and remaining-slot bytes; PCM not bit-identical (accepted above); no mod fault;
  - a smoke run with the installed package loaded: no fault, and the frame compared at 5000 is identical to the qualified build's.
- **Unit tests:** `tests/test_streets_of_rage_widescreen.py` runs on fabricated work RAM through the mock ABI 2 host, extended with the minor 2 generic-row call. It checks:
  - every round declared in play and nothing outside play;
  - out-of-range round and section;
  - the HUD-band mask on both planes;
  - Round 7 sprites only;
  - Round 8 placement against an independent reference;
  - no placement elsewhere;
  - no guest write or input change;
  - the empty state;
  - the manifest's scene table, geometry, capabilities and launcher defaults;
  - the three typed edits and the 16:9 window bounds.
