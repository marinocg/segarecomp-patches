# Streets of Rage (Genesis, World): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1.** While a round is in play, the host presents the real VDP plane columns beside the 320-pixel picture. The game's own sprites are drawn there too: two typed ROM edits widen the game's sprite window so they reach the wider view. All 8 rounds are declared. Round 7 is a fixed-camera round with empty planes beside the picture, so it is declared for sprites only. Round 8 starts at its right end and runs leftward, so the picture is placed at the right of the view there. Gameplay is unchanged: no guest memory is written, no input is read or changed, and enemy creation, collision, timing and progression are the game's own.

**Status: internal source project (version 0.1.0), not published.** [`publication.json`](../../../../publication.json) lists it as `internal`. The measured coverage below is bounded by the routes that were played. **It is not a full-game claim.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (World), 524,288 bytes. A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 2). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` (native-c11) and `edits/sprites.edits` (a `rom-edit-set` of three typed 16-bit edits) |
| Required capabilities | `memory.read.m68k.work_ram`, `scenery.words`. No optional capability, no function hook |
| Guest memory | reads only: the main state, round and section words, and the camera x word. **No guest write** |
| Geometry claim | `aspect_max = 2:1`. Eight scenes `round-1` .. `round-8`: `scenery` + `actors`, except `round-7` (`actors` only) |
| Product dependencies | builds with the schema 3 / ABI 2 platform, ADR 0315 (`view_margin` / `view_left`) and ABI minor 2 (`scenery_generic_rows`). The SDK headers are the product's at `scripts/PRODUCT_REF`. Measured on product `main` at `48eff85` (after v0.12.0) |

| Original image | SHA-256 |
|---|---|
| Streets of Rage (World) | `dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly, traces or screenshots.

```sh
segarecomp mod check patches/genesis/streets-of-rage/widescreen
segarecomp mod build patches/genesis/streets-of-rage/widescreen --out sor-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
```

Choose **16:9**, or a custom ratio up to **2:1**, in the viewer's widescreen setting.

## How it works

The picture stays the game's native 320 pixels. Each of the game's planes is 64 cells (512 pixels) wide, and the game keeps 12 cells (96 pixels) loaded beyond each edge of the picture in the direction it scrolls. The host's generic extension therefore presents real plane columns beside the picture.

**Provider (`src/provider.c`).** The provider works only while the main state word (0xFF00) says a round is in play (20 or 22). It reads the round word (0xFF02, 0..7 for Rounds 1..8), the section word (0xFF04) and the camera x word (0xE002). It then:

- **declares the round** as `round-<n>`;
- **marks the HUD band**, screen rows 0..31 (which the game covers with the VDP window inside the picture), so that both planes answer it beside the picture with their own name-table words (`scenery_generic_rows`). In every composed frame those rows hold no scenery, so a black band runs beside the game's HUD box;
- **places the picture in Round 8 only.** The camera starts at the level's right end (x 4800) and moves left. While the camera is near that end, the planned columns go right of the picture, never past the 96 columns the game keeps loaded. The layout then ramps slowly to centred, at most 1/6 pixel per camera pixel. The placement is a pure function of the camera, so replay, rewind and load see the same value. At 16:9 no column beyond the level is ever shown. At 2:1, up to 30 pixels of the plane's fill beyond the right end show during the first 30 camera pixels of the round.

Every other round stays centred. The provider keeps no state: the view is rebuilt from guest RAM at each frame end.

**ROM edits (`edits/sprites.edits`): presentation only.** The game's sprite builder accepts a sprite piece only when its VDP x lies in 96..479, that is screen x −32..351, so pieces beside the picture were dropped before they reached the sprite table. Two edits widen that window to 1..511 (screen −127..383), every x the VDP can hold except 0, which stays rejected because a sprite at x = 0 masks. The object test, object state, collision and timing are unchanged.

The third edit concerns the fixed HUD mask pair the builder copies into the sprite table each frame. It is two 8×32 entries on lines 0..31: the first at x 64 (screen −64), the second at x 0, which masks object pieces behind the HUD and needs a non-zero-x sprite before it. At 2:1 the first entry was visible as a stray piece of pattern 0 at the left edge of the view. It moves to x 1 (screen −127, outside every view up to 32:9), and the mask keeps its non-zero predecessor.

Each edit is checked against the original value it replaces, so any other image is refused.

**Why 2:1 and no wider.** The VDP's 9-bit sprite x reaches at most 63 pixels right of the picture, and a 2:1 view is 446 pixels (63 per side). Wider views lose the game's sprites on the right and need more than the 96 loaded columns. A 21:9 view (522 pixels) also exceeds the 512-pixel planes, which would need authored scenery. The measurements below show the generic margins start to differ beyond 63 pixels.

## Widescreen coverage (per round)

**How every round was reached.** A private, never-published explorer selected the round, kept the player alive and drove a scripted walk. It wrote the game's own round word between the title and the round card, and the game loaded the round itself. The explorer is not part of the package. The verification set combined the explorer with this package's ROM edits and a read-only frame verifier. The verifier compared every plane name-table word beside the picture (both planes, rows 4..27) with the word of the same world cell inside the picture, unwrapping the per-row scroll frame by frame:

- **Left margin:** compared with what the picture showed earlier.
- **Right margin:** the first observation in each distance bucket compared with what the picture shows when the cell arrives.

Counts are cell comparisons, summed over both sides. "≤ 39" is the 16:9 margin, "40..63" the extra columns of 2:1.

| Round | Scene | Reached (camera x) | Plane A ≤ 39 / 40..63 | Plane B ≤ 39 / 40..63 | Result |
|---|---|---|---|---|---|
| 1 | `round-1` | 768 to past 1987, sections 0..2 | 9,351,504 / 5,596,344, all equal | 9,351,504 / 5,596,344, all equal | **verified**; start, middle and section 2 inspected |
| 2 | `round-2` | 768..1216 | 9,349,200 / 5,594,040, all equal | 9,292,464 / 5,508,936, all equal | **verified**, start and middle inspected |
| 3 | `round-3` | 768..3520, sections 0..3, round end | 7,370,120 / 4,405,504, all equal | 87 % / 87 % equal: plane B is animated (see below) | **verified**, start, middle and end inspected |
| 4 | `round-4` | 768..3520, round end | 9,351,504 / 5,596,344, all equal | 5,227,294 / 3,016,078, all equal | **verified**, start, middle and end inspected |
| 5 | `round-5` | 768..5056, sections 0..5, round end | 6,235,748 / 3,730,933, all equal | 6,998,168 / 4,212,582, all equal | **verified**; start and middle inspected, the end measured |
| 6 | `round-6` | 768..905 | 9,561,192 / 5,720,400, all equal | 7,938,716 / 951,912, all equal | **verified** for the part reached; start inspected |
| 7 | `round-7` (`actors`) | fixed camera at 768, sections 0..5 | not measurable: no horizontal scroll | not measurable | **sprites only**: the planes are empty beside the picture (black margins); the game's sprites are shown there |
| 8 | `round-8` | 4800 down to 2816, sections 0..2 | 9,384,528 / 5,610,552, all equal | 9,359,664 / 5,581,848, all equal | **verified**, start (right end, placement, final package at 16:9 and 2:1) and middle inspected |

**Round 3, plane B.** Inside the picture the game rewrites plane B cells of the same world position as time passes: about 1.3 % of the in-picture re-observations of a cell changed, against none on plane A. Margin cells are compared over longer intervals, so more of them differ. The margins show the planes' current words, the same VRAM the picture shows, and the composed frames show no stale or wrong scenery. Plane A is equal everywhere.

**Sprites.** With the ROM edits, the sprite table held pieces at screen x −127..−1 and 320..383 in every scrolling round (the measurement logged them per round). No other entry outside the picture was found after the HUD mask entry moved.

**Natural transitions.** The round card's "ROUND n START" text slides in from both sides of the screen. In the wider view it becomes visible a little earlier, at the edges. This is the game's own art, not a reconstruction. Round ends were reached and inspected in Rounds 3 and 4: the right margin at the final camera position shows the level's own continuation. Round 5's end was reached and measured, but not inspected.

| Other screen | Presentation |
|---|---|
| Logo, title, menus, player select, story, round card, round clear | not declared |
| Combat HUD | stays in the picture; beside it, the planes' own (empty) HUD-band rows show as a black band |

## Limitations and deferred features

- 16:9 and up to 2:1. 21:9 and wider are not declared: the sprites cannot reach past 63 pixels on the right, and the planes are 512 pixels wide.
- Rounds 1, 2 and 6 were walked only part of the way (Round 6's scripted walk did not get past its first section). Their remaining sections and right ends, the left end of Round 8, two-player play and the ending were not covered.
- Round 7 has black margins: its planes are empty beside the picture. It is declared for sprites only.
- Round 8 at 2:1 shows up to 30 pixels of the plane's fill beyond the level's right end during the first 30 camera pixels of the round.
- Enemy and object creation, spawn distance, collision, timing and progression are the game's own. Enemies waiting just off screen can be visible at the wider edges before the original game would show them.
- Other regions and revisions fail closed: the identity is the SHA-256 above, and every ROM edit asserts the original value it replaces.
- **Deferred:** authored scenery beyond the 512-pixel planes (21:9), virtual sprites beyond the VDP's x range, and filling the HUD band beside the HUD box.

## Verification (aggregate; the commercial image, frames and traces stay local)

- **Real image, product `main` at `48eff85`:** for each of the 8 rounds, a scripted run of up to 600 seconds (always with `--instruction-budget`), measured as described above. Composed frames were inspected at 21:9 (raw margins, for the measurement), 2:1 and 16:9 with this package. The package reported no fault in any of the 11 runs with it.
- **Unit tests:** `tests/test_streets_of_rage_widescreen.py` runs on fabricated work RAM through the mock ABI 2 host, extended with the minor 2 generic-row call. It checks:
  - every round declared in play and nothing outside play;
  - out-of-range round and section;
  - the HUD-band mask on both planes;
  - Round 7 sprites only;
  - Round 8 placement against an independent reference, at 16:9 and 2:1;
  - no placement elsewhere;
  - no guest write or input change;
  - the empty state;
  - the manifest's scene table, geometry and capabilities;
  - the three typed edits.
