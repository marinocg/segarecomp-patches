# Shinobi III: Return of the Ninja Master (Genesis, USA): Enhanced

> One schema 3 / native ABI 2 mod. **Widescreen:** at 16:9, in the verified scrolling stage class (the first round's scrolling levels), the host presents real VDP plane columns and the sprites the game already submitted beside the 320-pixel picture, and this provider places the picture in that wider view (left-aligned at the level's first column, centred in the middle, right-aligned at the last). **Options, all OFF by default:** auto-repeat attack, B/C swap, reduced damage and a practice restore of life, shuriken and ninjutsu. Everything else (menus, round cards, cutscenes, every round that was not reached) keeps the original presentation.

**Status: unpublished source project (SEG-153-T022, delivery W05).** `publication.json` lists it as `candidate`; publication is the separate task SEG-153-T025. The measured coverage below is bounded by the routes that were played: **it is not a full-game widescreen or playability claim.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA), 1,048,576 bytes. A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2. Trusted native C11 source: executable, **not sandboxed**; the user approves this exact package identity |
| Required capabilities | `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram`, `scenery.words`, `state.mod`. No optional capability, no function hook, no ROM edit |
| Guest memory | reads: the camera clamp record, the camera, the player's resources. **Writes: only the practice restore and the reduced-damage option, four declared ranges** (shuriken and ninjutsu bytes, life byte and its maximum, the HUD block's copy of the life). The widescreen path writes nothing |
| Geometry claim | `aspect_max = 16:9`, one scene `round1-scroller` (`scenery`, `actors`). 21:9 and wider are **not** declared (see "Widescreen coverage") |
| Product dependencies | a `segarecomp` with the schema 3 / ABI 2 platform and ADR 0315 (`view_margin` / `view_left`); the SDK headers are the product's (see `scripts/PRODUCT_REF`) |

| Original image | SHA-256 |
|---|---|
| Shinobi III: Return of the Ninja Master (USA) | `e0c50ed80fa1b75325344c2260a26841936d077e2ae1689c2522e3cc484739e3` |

You must supply the original image yourself. No game data (ROM bytes, maps, graphics, tables, disassembly, traces, screenshots) is in this repository.

```sh
segarecomp mod check patches/genesis/shinobi-iii/enhanced
segarecomp mod build patches/genesis/shinobi-iii/enhanced --out shinobi3-enhanced.segapatch --cc cc --sdk-dir <product>/platforms
```

## Controls and options (every one OFF in every session and after every reset)

Hold **A + B + C together with one direction on pad 1 for 8 frames** while a verified stage runs. The option is chosen when the hold completes (once per hold); while the chord is held the game sees neither the chord nor the direction, and outside a verified stage nothing is touched.

| Chord | Effect | Gameplay-changing |
|---|---|---|
| A+B+C + **Left** | toggle **auto-repeat attack**: B held is delivered as B pressed every other frame (a 50-frame hold throws 3 shuriken instead of 1 in the measured run) | yes (input) |
| A+B+C + **Right** | toggle **B and C swapped** (attack on C, jump on B) | yes (input) |
| A+B+C + **Down** | toggle **reduced damage**: half of the life segments lost are kept; the odd one is carried, so single-segment hits alternate between costing one and nothing | yes |
| A+B+C + **Up** | **practice restore** (once per hold): life to its maximum, shuriken to at least 50, ninjutsu to at least 1. A player at 0 life is never revived | yes |

There is **no on-screen indicator** of which options are on (the product has no persisted per-mod configuration and an overlay was not added); toggle the chord again to switch an option off. The options are part of the mod state: they are carried by save states, rewind and replay, and they reset to OFF with a game reset.

## Widescreen: how it works

The picture stays the game's native 320 pixels. The host's generic extension presents the VDP plane columns beside it (the game's planes are 64 cells = 512 pixels wide) and the sprites the game already submitted; this provider declares the scene it verified and, through the ADR 0315 placement, chooses how many of the planned extra columns lie left of the picture. The camera is a pair of longs in work RAM; the game's own follow code clamps it to a record of minimum and maximum x and y that this provider reads. The scene is declared only while that record equals the verified first-round record (x 0..3776, y -24..288) and the camera lies inside it, so a title, menu, round card, cutscene, another round or any other record is declined and the host shows the original picture. **The default feature writes no guest memory and does not change enemy or object creation, spawn distance, collision, timing or progression.** Objects appear exactly when the original game creates them, so pop-in at the wider edges is a documented limitation, not something that is hidden.

The placement is a pure function of the camera (replay, rewind and load see the same value for the same camera). It ramps slowly (at most 1/6 pixel per camera pixel) so the game's parallax layers do not drift visibly.

## Widescreen coverage (per scene class and aspect)

Method: `E2` plane-margin comparison (the margin columns of a state against the same plane columns where they are visible in a state with a nearby camera; only geometrically valid pairs are counted), image inspection of composed frames, and the host's own placement trace. Route: the G04 route (2,473 frames) plus scripted walks of the first round (camera 0 to about 2,200 of 3,776).

| Scene class | 16:9 | 21:9 | Evidence / measured reason |
|---|---|---|---|
| Round 1 scrolling stage, camera 0 to about 2,200 | **verified** | **not verified, infeasible with the generic extension** | 16:9: 481 valid pair comparisons, 38,360 cells, 99.6 % equal (the 4 differing pairs all involve camera 1,027 to 1,092, 158 cells); 12 composed frames inspected at the level start, middle and deeper positions, scenery continuous, enemies drawn in the margin. 21:9: the planes are 512 px wide and a 21:9 view is 522 px, so 10 px wrap onto the opposite side; the same measure falls to 96.5 % (507 pairs, 84,056 cells, 138 differing pairs). Authored scenery would be required; it was not written |
| Level start (camera 0) | verified (picture left-aligned, scenery continuous to the picture edge) | not verified | composed frames at the first column |
| Level end (camera 3,776) | **unverified** | unverified | the end of the level was not reached by any route; the right-aligned placement is defined by the same function but was not observed |
| Boss arena, vehicle / auto-scroll, bonus stage, vertical sections, rounds 2 and later, ending / credits | **unverified: declined** | unverified | never reached (no level select was built; the natural route reaches camera 2,200 at most); they carry a different clamp record, so the host shows the original picture |
| Title, menus, round card | declined (original presentation) | declined | composed frames at the title, the round card and the stage start show the original 4:3 picture |
| Combat HUD | stays in the picture | | measured acceptable: scenery fills the corners above it |

The declaration is `aspect_max = 16:9` with the one scene. Adding a class or an aspect later is a package version bump with new verification, not a redesign.

## Practice and assist facts (work RAM of this image; found by state differences and confirmed by one write)

The player's resources are bytes at 0x37CF (shuriken), 0x37D0 (ninjutsu), 0x37E9 (life segments: the byte the game's own damage code reads and writes), 0x37E8 (their maximum) and 0x37D2 (the HUD block's copy of the life, kept consistent). The shuriken byte was confirmed by writing 30 and observing 29 after one throw; the life byte by the restore persisting (9 to 16) and the reduced-damage option changing the outcome of the same input. Lives were located (0x37CC) but are never written.

## Verification (aggregate; the commercial image, frames and traces stay local)

* **Vanilla equivalence, options OFF:** the modded program and the vanilla program give identical final-frame digests and identical audio digests at 5 checkpoints of the played routes (G04 route frames 1,500 and 2,473; walk route frames 3,000, 5,200 and 7,000) at 4:3, with 0 committed guest writes.
* **Options in the real game:** auto-repeat 3 shuriken versus 1 (original) and B/C swapped 0 for the same 50-frame B hold; reduced damage: life 15 versus 11 at frame 3,000 and the player alive (lives 2) where the original run lost a life by frame 7,000; restore: life 9 to 16 within 3 frames of the chord and still 16 at the next samples.
* **Save state, rewind, replay:** the option set is saved and loaded with the state: a run that toggled reduced damage off and then loaded a state taken with it on gives the same final frame as the run that never toggled, and differs from the run that toggled and did not load. The viewer rewind restored twice without a fault. The mod state codec round-trips on the mock host. Two identical runs give identical digests (the program is deterministic).
* **Unit tests:** `tests/test_shinobi_enhanced.py` (17 tests on fabricated RAM through the mock ABI 2 host: scene gating, placement, option logic, write ranges, state codec).
* **Performance (unthrottled, 7,000 frames of the walk route; relative cost only):** vanilla about 22 s, modded 4:3 about 28 s, 16:9 about 27 s, 21:9 about 35 s, that is about 0.9 ms per frame at 4:3 and 16:9 and about 1.9 ms per frame at 21:9 on the reference host, against a 16.7 ms frame at 60 Hz (the host ran 3.3 times faster than real time at 21:9). Memory was not measured separately.

## Limitations and deferred features

* Only the first round's scrolling stage class is declared, 16:9 only. 21:9 needs authored scenery (a 10 px wrap), the level end and every other class were not reached or verified.
* **Deferred:** fast retry (the stage variables were not located within the budget), a combat HUD overlay (the native HUD is acceptable and no numeric state beyond the bar was needed), a level select or free-fly (not required), any change of enemy activation (non-goal of the default feature), slowdown fixes, two-player specifics.
* There is no on-screen indicator for the options; reduced damage can prevent a death that the original would have had; the practice restore changes the game's resources and is a cheat by design (default OFF).
* Other regions and revisions fail closed (the identity is the SHA-256 above).
