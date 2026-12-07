# Shinobi III: Return of the Ninja Master (Genesis, USA): Enhanced

> One schema 3 / native ABI 2 mod. **Widescreen:** at 16:9, in the 22 verified stage classes (of the game's 32 round/act/sub-stage combinations, across all 7 rounds), the host presents real VDP plane columns and the sprites the game already submitted beside the 320-pixel picture, and this provider places the picture in that wider view (left-aligned at the level's first column, centred in the middle, right-aligned at the last). **Options, all OFF by default:** auto-repeat attack, B/C swap, reduced damage and a practice restore of life, shuriken and ninjutsu. Everything else (menus, round cards, cutscenes, the 10 stage classes that could not be verified) keeps the original presentation.

> **Requires segarecomp v0.11.0 or later.** Older releases, v0.10.0 included, can still list, install and run this package, because the catalog format has no minimum-version field and their launcher cannot refuse it; there it does not run as documented (no frame-aligned controller input, so the options-OFF equivalence below does not hold). Update segarecomp first.

**Status: published in the patches release [v0.6.0](https://github.com/marinocg/segarecomp-patches/releases/tag/v0.6.0) as version 0.1.1 (SEG-153-T022, delivery W05; published by SEG-153-T025).** Version 0.1.0 was recorded but never released; 0.1.1 has the same sources and differs only in its version and in naming v0.11.0 as the minimum product release. The measured coverage below is bounded by the routes that were played: **it is not a full-game widescreen or playability claim.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA), 1,048,576 bytes. A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2. Trusted native C11 source: executable, **not sandboxed**; the user approves this exact package identity |
| Required capabilities | `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram`, `overlay.rgba` (the option notice only), `scenery.words`, `state.mod`. No optional capability, no function hook, no ROM edit |
| Guest memory | reads: the camera clamp record, the camera, the stage-state bytes, the player's resources. **Writes: only the practice restore and the reduced-damage option, four declared ranges** (shuriken and ninjutsu bytes, life byte and its maximum, the HUD block's copy of the life). The widescreen path writes nothing |
| Geometry claim | `aspect_max = 16:9`, 22 scenes `stage-<round>-<act>-<sub>` (`scenery`, `actors`). 21:9 and wider are **not** declared (see "Widescreen coverage") |
| Product dependencies | builds with the schema 3 / ABI 2 platform and ADR 0315 (`view_margin` / `view_left`); the SDK headers are the product's at `scripts/PRODUCT_REF`. **Requires segarecomp v0.11.0 or later**: the first release with product task SEG-153-T056 (frame-aligned pad input: the vanilla equivalence below). The measurements below were taken on product `main` at `96b53f1`, which v0.11.0 contains (v0.11.0 differs from it only in CI files). v0.10.0 and earlier lack the correction: no compatibility with them is claimed. |

| Original image | SHA-256 |
|---|---|
| Shinobi III: Return of the Ninja Master (USA) | `e0c50ed80fa1b75325344c2260a26841936d077e2ae1689c2522e3cc484739e3` |

You must supply the original image yourself. No game data (ROM bytes, maps, graphics, tables, disassembly, traces, screenshots) is in this repository.

```sh
segarecomp mod check patches/genesis/shinobi-iii/enhanced
segarecomp mod build patches/genesis/shinobi-iii/enhanced --out shinobi3-enhanced.segapatch --cc cc --sdk-dir <product>/platforms
```

## Controls and options (every one OFF in every session and after every reset)

Hold **A + B + C together with one direction on pad 1 for 8 frames** while a stage runs (verified for widescreen or not). The option is chosen when the hold completes (once per hold); while the chord is held the game sees neither the chord nor the direction, and outside a running stage nothing is touched.

| Chord | Effect | Gameplay-changing |
|---|---|---|
| A+B+C + **Left** | toggle **auto-repeat attack**: B held is delivered as B pressed every other frame (a 50-frame hold throws 3 shuriken instead of 1 in the measured run) | yes (input) |
| A+B+C + **Right** | toggle **B and C swapped** (attack on C, jump on B) | yes (input) |
| A+B+C + **Down** | toggle **reduced damage**: half of the life segments lost are kept; the odd one is carried, so single-segment hits alternate between costing one and nothing | yes |
| A+B+C + **Up** | **practice restore** (once per hold): life to its maximum, shuriken to at least 50, ninjutsu to at least 1. A player at 0 life is never revived | yes |

**Indicator.** A small notice at the bottom-left corner of the picture (black box, white text, drawn with the existing `overlay.rgba` capability into the host's fixed HUD overlay, which is 128 pixels wide: every line is at most 15 characters) shows a change for two seconds (`AUTO-REPEAT ON`, `B/C SWAP OFF`, `HALF DAMAGE ON`, `RESTORED`, ...), and while A+B+C is held it shows the current set on four short lines (`<REPEAT OFF`, `>B/C SWAP ON`, `vHALF DMG OFF`, `^RESTORE`) so the player can check it without changing anything. Nothing is drawn when no option is being changed or inspected. (Final validation found that the earlier one-line notice, centred across the 320-pixel picture, was clipped by the host to its first characters; this version fits the overlay and a unit test keeps every line inside it.) The notice is presentation only (it never reaches guest memory) and its timer is part of the mod state, so a save state, rewind or replay shows the same notice at the same frame. The options are part of the mod state: they are carried by save states, rewind and replay, and they reset to OFF with a game reset (the notice is cleared with them). Reduced damage never turns a loss into a revival: a drop to 0 life is always charged in full.

## Widescreen: how it works

The picture stays the game's native 320 pixels. The host's generic extension presents the VDP plane columns beside it (the game's planes are 64 cells = 512 pixels wide) and the sprites the game already submitted; this provider declares the stage class it verified and, through the ADR 0315 placement, chooses how many of the planned extra columns lie left of the picture. The camera is a pair of longs in work RAM; the game's own follow code clamps it to a record of minimum and maximum x and y that this provider reads, and the stage state is three bytes (round, act, sub-stage). **A scene is declared only when the three state bytes and the four record words equal those of one verified class and the camera lies inside the record** (a camera up to 16 pixels outside it, which the game's follow code produces for a frame or two at a stage start, is tolerated and clamped; without that tolerance the first measured stage start flickered between the wide and the original presentation): the record alone is not enough, because several stages never rewrite it (a first version keyed on the record alone would have accepted the horse-riding stage as the first forest stage). Every other class, and the title, menus, round cards, cutscenes and transitions, is declined and the host shows the original picture. **The default feature writes no guest memory and does not change enemy or object creation, spawn distance, collision, timing or progression.** Objects appear exactly when the original game creates them, so pop-in at the wider edges is a documented limitation, not something that is hidden.

The placement is a pure function of the camera (replay, rewind and load see the same value for the same camera). It ramps slowly (at most 1/6 pixel per camera pixel) so the game's parallax layers do not drift visibly.

## Widescreen coverage (per stage class and aspect)

**How every stage was reached.** A private, never-published level selector (a provider that writes the three stage-state bytes while the first round card is shown; the state bytes are the ones the game's own camera code indexes its tables with) reached every round, act and sub-stage the game has: **7 rounds, 32 valid round/act/sub-stage combinations** (a round 8 selection produces no stage). The selector is not part of the package. The round number shown below is the internal index plus one; the mapping of the later rounds to their on-screen names was not read from the game.

**Method per class.** Four scripted walks (right, left, up, down) of 300 to 400 frames from the class start, six saved states per walk, and the plane-margin comparison (`E2`, 39-pixel margin: the margin columns of a state against the same plane columns where they are visible in a state with a nearby camera; only geometrically valid pairs are counted); composed 16:9 frames at the class start and after each walk, inspected; and the real provider (not a stand-in) run on every class to prove that exactly the verified ones are accepted under their own class name and the others are declined (32 of 32 as intended). **A class is verified only if both planes were measurable and every comparison was equal (at least 99.5 %).** A plane that is not scrolled or a camera that does not move leaves nothing to compare, and such a class is **not** claimed. **Two-dimensional comparison (added in this refinement):** the same 24 states per class compared pairwise in both axes (a margin cell of one state against the same plane cell where another state shows it on screen, in x or y) make the vertically scrolling and the unscrolled-plane classes measurable; three more classes pass on both planes and on visual inspection of their composed 16:9 frames, and are added (`stage-2-1-0`, `stage-3-2-0`, `stage-6-1-1`). Per-line scroll classes (hscroll mode 3: 5.1.0, 5.1.1) were compared on one scanline, so their E2 numbers are weaker evidence; their composed frames were inspected.

**21:9 and wider: not declared for any class, infeasible with the generic extension.** Every plane of every stage is 64 x 64 cells (512 px) and a 21:9 view is 522 px, so 10 px wrap onto the opposite side; authored scenery would be required and was not written (round 1 measured 96.5 % at 21:9 against 99.6 % at 16:9).

| Round | Act | Sub | Scene id | Clamp record | 16:9 | Evidence / measured reason |
|---|---|---|---|---|---|---|
| 1 | 0 | 0 | `stage-0-0-0` | x 0..3776, y -24..288 | **verified** | both planes measured, every valid comparison equal (plane A 58 pairs, 7336 cells, 100.00%; plane B 56 pairs, 3864 cells, 100.00%) |
| 1 | 0 | 1 | `stage-0-0-1` | x 0..3776, y -24..288 | **verified** | both planes measured, every valid comparison equal (plane A 25 pairs, 3360 cells, 100.00%; plane B 25 pairs, 2268 cells, 100.00%) |
| 1 | 1 | 0 | `stage-0-1-0` | x 0..3776, y -24..288 | **verified** | both planes measured, every valid comparison equal (plane A 46 pairs, 5964 cells, 100.00%; plane B 56 pairs, 5292 cells, 100.00%) |
| 1 | 1 | 1 | `stage-0-1-1` | x 0..3776, y -24..288 | **verified** | both planes measured, every valid comparison equal (plane A 10 pairs, 1120 cells, 100.00%; plane B 10 pairs, 420 cells, 100.00%) |
| 1 | 2 | 0 | `stage-0-2-0` | x 0..192, y 288..288 | **verified** | both planes measured, every valid comparison equal (plane A 62 pairs, 7784 cells, 100.00%; plane B 54 pairs, 4144 cells, 100.00%) |
| 2 | 0 | 0 | `stage-1-0-0` | x 0..3776, y -24..288 | **verified** | both planes measured, every valid comparison equal (plane A 120 pairs, 15344 cells, 100.00%; plane B 120 pairs, 16128 cells, 100.00%) |
| 2 | 1 | 0 | `stage-1-1-0` | x 0..2240, y -24..288 | **verified** | both planes measured, every valid comparison equal (plane A 80 pairs, 9604 cells, 100.00%; plane B 72 pairs, 2744 cells, 100.00%) |
| 2 | 1 | 1 | `-` | x 0..192, y -24..1824 | unverified: declined | no measurable scroll (vertical or static camera: no valid margin comparison exists) |
| 2 | 2 | 0 | `-` | x 0..192, y 288..288 | unverified: declined | plane B not measurable in either axis; plane A 220 pairs, 23800 cells, 100.00% (two-dimensional); one plane is not enough |
| 3 | 0 | 0 | `stage-2-0-0` | x 0..3776, y -24..288 | **verified** | both planes measured, every valid comparison equal (plane A 86 pairs, 10612 cells, 100.00%; plane B 80 pairs, 5376 cells, 100.00%) |
| 3 | 0 | 1 | `stage-2-0-1` | x 0..3776, y -24..288 | **verified** | both planes measured, every valid comparison equal (plane A 10 pairs, 1344 cells, 99.55%; plane B 32 pairs, 2240 cells, 100.00%) |
| 3 | 1 | 0 | `stage-2-1-0` | x 0..3776, y -24..288 | **verified** | two-dimensional comparison: plane A 468 pairs, 52950 cells, 100.00%; plane B 330 pairs, 14560 cells, 100.00%; composed frames inspected |
| 3 | 2 | 0 | `-` | x 0..0, y -24..280 | unverified: declined | two-dimensional comparison: plane A not measurable (no pair), plane B 358 pairs, 28662 cells, 100.00%; one plane is not enough |
| 4 | 0 | 0 | `stage-3-0-0` | x 0..3776, y -24..288 | **verified** | both planes measured, every valid comparison equal (plane A 80 pairs, 11200 cells, 100.00%; plane B 120 pairs, 15120 cells, 100.00%) |
| 4 | 1 | 0 | `stage-3-1-0` | x 0..3776, y -24..288 | **verified** | both planes measured, every valid comparison equal (plane A 34 pairs, 4564 cells, 100.00%; plane B 32 pairs, 1512 cells, 100.00%) |
| 4 | 1 | 1 | `stage-3-1-1` | x 0..3776, y -24..288 | **verified** | both planes measured, every valid comparison equal (plane A 20 pairs, 2660 cells, 100.00%; plane B 20 pairs, 980 cells, 100.00%) |
| 4 | 2 | 0 | `stage-3-2-0` | x 0..3776, y -24..288 | **verified** | two-dimensional comparison: plane A 386 pairs, 41980 cells, 100.00%; plane B 332 pairs, 47180 cells, 100.00%; composed frames inspected |
| 5 | 0 | 0 | `stage-4-0-0` | x 0..3776, y -24..288 | **verified** | both planes measured, every valid comparison equal (plane A 28 pairs, 3808 cells, 100.00%; plane B 28 pairs, 1988 cells, 100.00%) |
| 5 | 0 | 1 | `stage-4-0-1` | x 0..3776, y -24..288 | **verified** | both planes measured, every valid comparison equal (plane A 26 pairs, 3500 cells, 100.00%; plane B 24 pairs, 1260 cells, 100.00%) |
| 5 | 1 | 0 | `stage-4-1-0` | x 0..1728, y -24..288 | **verified** | both planes measured, every valid comparison equal (plane A 24 pairs, 2772 cells, 100.00%; plane B 20 pairs, 2156 cells, 100.00%) |
| 5 | 1 | 1 | `stage-4-1-1` | x 0..1728, y -24..288 | **verified** | both planes measured, every valid comparison equal (plane A 10 pairs, 560 cells, 100.00%; plane B 5 pairs, 140 cells, 100.00%) |
| 5 | 2 | 0 | `-` | x 0..128, y 272..272 | declined | plane B 360 pairs, 45360 cells, 97.60% (two-dimensional; 98.73 % one-dimensional) is below the 99.5% bar |
| 6 | 0 | 0 | `-` | x 0..192, y -24..3872 | unverified: declined | no measurable scroll (vertical or static camera: no valid margin comparison exists) |
| 6 | 0 | 1 | `-` | x 0..192, y -24..32 | unverified: declined | no measurable scroll (vertical or static camera: no valid margin comparison exists) |
| 6 | 1 | 0 | `stage-5-1-0` | x 0..192, y -24..288 | **verified** | both planes measured, every valid comparison equal (plane A 20 pairs, 2800 cells, 100.00%; plane B 16 pairs, 1512 cells, 100.00%) |
| 6 | 1 | 1 | `stage-5-1-1` | x 0..704, y -24..288 | **verified** | both planes measured, every valid comparison equal (plane A 72 pairs, 8204 cells, 100.00%; plane B 48 pairs, 6216 cells, 100.00%) |
| 6 | 2 | 0 | `-` | x 0..192, y -24..288 | unverified: declined | no measurable scroll (vertical or static camera: no valid margin comparison exists) |
| 7 | 0 | 0 | `stage-6-0-0` | x 0..2752, y -24..288 | **verified** | both planes measured, every valid comparison equal (plane A 24 pairs, 3024 cells, 100.00%; plane B 32 pairs, 4480 cells, 100.00%) |
| 7 | 0 | 1 | `-` | x 0..192, y -24..1824 | unverified: declined | two-dimensional comparison: plane A not measurable, plane B 288 pairs, 48384 cells, 100.00%; one plane is not enough |
| 7 | 1 | 0 | `-` | x 0..3776, y -24..288 | declined | two-dimensional comparison: plane A 126 pairs, 8404 cells, **56.51 %** (stale margin cells); plane B 262 pairs, 24626 cells, 100.00% |
| 7 | 1 | 1 | `stage-6-1-1` | x 0..3776, y -24..288 | **verified** | two-dimensional comparison: plane A 418 pairs, 49028 cells, 100.00%; plane B 466 pairs, 25841 cells, 100.00%; composed frames inspected |
| 7 | 2 | 0 | `-` | x 0..192, y 272..272 | declined | two-dimensional comparison equal on both planes (A 392 pairs, B 496 pairs, 100.00%), but the composed 16:9 frames show the arena background covering only part of the margins: fails visual inspection |

**Natural transitions and right-hand boundaries (walked in this refinement).** Long walks (about 6,000 frames per class, right with periodic jumps, through a development build that logs the class and camera the provider sees) crossed natural sub-stage and act transitions inside a round: `stage-2-0-0` to `stage-2-0-1` switches the declared class at the transition with the original picture for the transition frames in between, and `stage-0-0-1` into sub-stage 2 of the same act (not one of the 32 enumerated combinations) is declined. The right-hand end of the level, where the placement must align the view to the last column, was reached and inspected in `stage-0-2-0`, `stage-2-0-1`, `stage-5-1-0` and `stage-5-1-1` (right-aligned, no column beyond the record shown). The first walk exposed a one-frame flicker at a stage start (camera 8 pixels outside its record), fixed by the 16-pixel tolerance above. **Not covered:** the right end of the longest classes (the walks are bounded), the round transition cards (the level selector replaces them; the stage-state bytes in the gate prevent a stale record from being accepted under another class), the ending and credits, two-player. They keep the original presentation unless they match a verified class.

| Other scene | 16:9 | Evidence |
|---|---|---|
| Title, menus, first round card | declined | composed frames show the original 4:3 picture |
| Combat HUD | stays in the picture | measured acceptable: scenery fills the corners above it |

The declaration is `aspect_max = 16:9` with the 22 verified scenes. Adding a class or an aspect later is a package version bump with new verification, not a redesign.

## Practice and assist facts (work RAM of this image; found by state differences and confirmed by one write)

The player's resources are bytes at 0x37CF (shuriken), 0x37D0 (ninjutsu), 0x37E9 (life segments: the byte the game's own damage code reads and writes), 0x37E8 (their maximum) and 0x37D2 (the HUD block's copy of the life, kept consistent). The shuriken byte was confirmed by writing 30 and observing 29 after one throw; the life byte by the restore persisting (9 to 16) and the reduced-damage option changing the outcome of the same input. Lives were located (0x37CC) but are never written.

## Verification (aggregate; the commercial image, frames and traces stay local)

* **Vanilla equivalence, options OFF (product `96b53f1`, which contains the frame-aligned pad input of product task SEG-153-T056):** the final package with its options OFF is **bit-identical to the vanilla program in final frame, audio and full work RAM** at frame 6,000 of the G04 route, at two host slice sizes (500 and 777). Earlier, on the product before T056: the modded and vanilla programs gave identical final-frame and audio digests at 5 checkpoints of the played routes at 4:3 with 0 committed guest writes, and in 8 other stage classes the package with its options OFF was bit-identical (final frame and audio) to a baseline that has only the private level selector.
* **Widescreen re-walk on product `96b53f1`:** the long walks of all 32 round/act/sub-stage combinations were repeated with a development build of the final provider (its gating code is the package's): no fault, and the provider's decisions (declared class and camera samples) are identical to the earlier walks in 31 of 32 combinations, including the `stage-2-0-0` to `stage-2-0-1` switch, the declined sub-stage 2 after `stage-0-0-1` and the four right-hand ends; the one difference, `stage-6-0-0`, is the stage-start flicker of the earlier walk, which the 16-pixel tolerance removed. Composed 16:9 frames of the final package in round 1 show the scenery and the option notices in full.
* **Options in the real game:** auto-repeat 3 shuriken versus 1 (original) and B/C swapped 0 for the same 50-frame B hold (earlier measurement). Re-measured with the final package on product `96b53f1` (round 1, a right walk with jumps): at frame 3,000 the life is 13 of 16 with the options OFF and 15 of 16 with reduced damage; the practice restore returns it to 16 of 16 (13 without it); shuriken and ninjutsu stay at or above 50 and 1.
* **Save state, rewind, replay (final package, product `96b53f1`):** a run that toggled an option off and then loaded a state taken with it on shows the same option list, frame, audio and work RAM as the run that never toggled, and differs from the run that toggled without loading; two rewinds restore without a fault, and two identical runs with rewinds give identical frame, audio and work RAM. The mod state codec round-trips on the mock host.
* **Unit tests:** `tests/test_shinobi_enhanced.py` (25 tests on fabricated RAM through the mock ABI 2 host: every notice inside the 128-pixel HUD overlay, the class table against the manifest, every class recognised only under its own state and record, scene gating, the camera tolerance, placement, option logic (including that a drop to 0 is never softened), the notice and its timer in the state, write ranges, state codec).
* **Performance (unthrottled, 7,000 frames of the walk route; relative cost only):** vanilla about 22 s, modded 4:3 about 28 s, 16:9 about 27 s, 21:9 about 35 s, that is about 0.9 ms per frame at 4:3 and 16:9 and about 1.9 ms per frame at 21:9 on the reference host, against a 16.7 ms frame at 60 Hz (the host ran 3.3 times faster than real time at 21:9). Memory was not measured separately.

## Limitations and deferred features

* 22 of the 32 stage classes are declared, 16:9 only. Of the other 10, three fail (round 7 act 1 sub 0: stale plane-A margins; round 7 act 2: visual inspection; round 5 act 2: below the bar) and seven could not be verified on both planes (vertical climbs and fixed-camera arenas); they stay original. 21:9 needs authored scenery (a 10 px wrap) in every class. The right-hand end was reached and inspected in four classes (`stage-0-2-0`, `stage-2-0-1`, `stage-5-1-0`, `stage-5-1-1`, see "Natural transitions and right-hand boundaries"); the right ends of the other, longer classes, the round transition cards, the ending and two-player were not reached by the bounded walks.
* **Deferred:** fast retry (the stage variables were not located within the budget), a combat HUD overlay (the native HUD is acceptable and no numeric state beyond the bar was needed), a public level select or free-fly (the private selector used for coverage is not part of the package), any change of enemy activation (non-goal of the default feature), slowdown fixes, two-player specifics.
* Reduced damage can prevent a death that the original would have had; the practice restore changes the game's resources and is a cheat by design (default OFF).
* Other regions and revisions fail closed (the identity is the SHA-256 above).
