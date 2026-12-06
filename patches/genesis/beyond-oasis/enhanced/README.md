# Beyond Oasis (Genesis, USA): Enhanced

> One schema 3 / native ABI 2 mod. **Widescreen:** at 16:9, in the verified beach class, the host presents real VDP plane columns and the sprites the game already submitted beside the 320-pixel picture. **Options, all OFF by default:** auto-repeat B and B/C swap. The package **never writes guest memory** and has no access to the cartridge SRAM: the game's own save routine is the only writer of the battery save. Menus, the slot screen, name entry, cutscenes and every map that was not verified keep the original presentation.

**Status: unpublished source project (SEG-153-T055, delivery W05).** `publication.json` lists it as `candidate`; publication is the separate task SEG-153-T025. The measured coverage below is bounded by the routes that were played: **it is not a full-game widescreen or playability claim.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA, 8 KiB battery SRAM on the odd lane declared by its header). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2. Trusted native C11 source: executable, **not sandboxed**; the user approves this exact package identity |
| Required capabilities | `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `scenery.words`, `state.mod`. No write capability, no SRAM capability, no function hook, no ROM edit |
| Guest memory | **reads only**: the mode word and the player's screen-relative position (two declared read-only ranges) |
| Geometry claim | `aspect_max = 16:9`, one scene `beach` (`scenery`, `actors`) |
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

Hold **A + B + C together with one direction on pad 1 for 8 frames** while a controllable player is on screen (any map). The option is chosen when the hold completes (once per hold); while the chord is held the game sees neither the chord nor the direction.

| Chord | Effect |
|---|---|
| A+B+C + **Left** | toggle **auto-repeat B**: B held is delivered as B pressed every other frame |
| A+B+C + **Right** | toggle **B and C swapped** |

There is no on-screen indicator; toggle again to switch off. The options are part of the mod state (save states, rewind and replay carry them) and reset to OFF with a game reset. They change only the input the game sees, never the game's memory.

## Widescreen: how it works and what it recognises

The picture stays the game's native 320 pixels; the host's generic extension presents the plane columns beside it (the planes are 64 x 32 cells) and the sprites the game already submitted, centred (no placement is requested: no camera, map edge or bounds record was located). The provider only declares the class it has verified, which it recognises by the game's mode word (work RAM 0x035C: the two values observed on the beach, 0x0903 in play and 0x0D03 in the opening) together with a controllable player on screen. Every other value is declined.

**Beach seams, attributed before any scenery was authored.** Two frames of the earlier survey showed a visible water-edge seam near the margin. Measured: the plane A margin columns equal the same plane columns when they become visible, in every valid comparison at 16:9 (56 of 56 and 140 of 140 cells) and at 21:9 (56 of 56 and 168 of 168), including after a leftward and a rightward walk from the seam frame, so the margins are **not** stale or wrong plane data; plane B is not scrolled (hscroll 0), so its margin is its own wrapped content. A pixel profile of the margin against the native picture of a state with a shifted camera matches to the baseline (86 to 99 % per column; the control inside the picture is 91 %), except in the animated shoreline band (the rows around the water edge change colour between frames) and under sprites. The seams therefore lie in the animated shoreline band, not in plane data; the animation phase was **not** separately proven. Because plane data is correct, **no authored scenery was written**; the generic extension is used.

## Widescreen coverage (per scene class and aspect)

| Scene class | 16:9 | 21:9 | Evidence |
|---|---|---|---|
| Beach / outdoor (opening beach and the area north of it, the T049 route, 12,003 frames) | **verified** | **not declared** | composed frames at 6 route points; plane margin comparisons above; the gauge HUD (sprites) stays inside the original 320 pixels, drawn on the side opposite the player, acceptable; the ring menu over the beach is shown with the extension |
| Village / indoor, cave, dungeon | **unverified: declined** | unverified | the T049 route does not reach them (the opening cave scene shows a different mode word and is declined); no map-select exists; they fall back to the original presentation |
| Title, slot screen, name entry, cutscenes | declined (original presentation) | declined | composed frames at the slot screen, the name entry and the title show the original 4:3 picture |
| Map edges | unverified | unverified | no edge record was located; the centred view may show wrapped plane content beyond a world edge |

21:9 is not declared for lack of its own pass (the extension at 21:9 was run on the route and is presented by the host, but no per-class verification was done beyond the plane comparisons above). The default feature writes no guest memory and does not change enemy or object creation, spawn distance, collision, timing or progression.

## Persistence (the three cases of the G05 specification, all measured)

The mod never writes cartridge SRAM (no capability exists). That is necessary, not sufficient; the cases:

1. **Options OFF, same route and save timing (the T049 route including SAVE, 12,003 frames).** The modded program's battery save is **byte-identical to the one written by a no-op reference mod** (same host path), and differs from the vanilla program's save in 6 bytes (three bytes stored in two copies; not attributed, consistent with play-time fields). The same difference exists with the no-op mod, so it comes from the product's scheduled-mod-host path, not from this provider; see "Vanilla equivalence" below. This case's byte-equality criterion against the vanilla program is therefore **not met**; the measured delta is recorded, not hidden.
2. **Options ON.** With auto-repeat enabled before the ring menu, the in-game SAVE (B, UP, B) succeeds, the program shuts down cleanly (`commit stored`), and the restart reads the save back: the game's slot screen shows Diary 1 populated (Rank 1, HP 200/200, play time 0:02) and Diaries 2 to 4 "New Data"; selecting it resumes in the opening area. The written save equals the options-OFF save in this run (the option only changes input timing, not saved state).
3. **Cross-variant.** A controlled copy of each program's save file into the other program's save directory (a test action, not a product behaviour; the product's per-variant save isolation is untouched): the modded program loads the vanilla-written save and the vanilla program loads the modded-written one; the slot screens are identical to each other and to the same-program restart, and both files are unchanged by the load. An option that makes a save unusable by vanilla does not exist in this package (it writes nothing).

## Verification (aggregate; the commercial image, frames and traces stay local)

* **Vanilla equivalence, options OFF: partial, with a recorded host-path delta.** The modded program is bit-identical (final frame at the two checkpoints compared, 8,000 and 12,003; audio and save at 12,003) to a **no-op reference mod** on the T049 route, so the provider adds nothing beyond the host's scheduled-mod path. Against the vanilla viewer build, the final frame is identical at 4 of 10 checkpoints (3,000, 6,100, 7,000, 10,200) and at the end of the route (12,003), and differs at the others (animation-phase differences; the audio digest also differs). This is a product-level observation (**named consumer: Beyond Oasis Enhanced; reproducible with any no-op provider on this image; smallest correction: unknown, needs a product investigation of the scheduled-mod-host frame path; not part of this package**), recorded under the G06 contract and not worked around here.
* **Save state, rewind, replay:** a run that toggled the option off and then loaded a state taken with it on gives the same final frame as the run that never toggled, and differs from the run that toggled without loading; one rewind restore, no fault; two identical runs give identical digests, audio and save.
* **Unit tests:** `tests/test_beyond_oasis_enhanced.py` (10 tests on fabricated RAM through the mock ABI 2 host, including that the manifest requests no write capability and no writable range).
* **Performance (unthrottled, 12,003 frames of the T049 route; relative cost only):** vanilla about 34.6 s, modded 4:3 about 43.9 s, 16:9 about 42.9 s, 21:9 about 55.5 s, that is about 0.8 ms per frame at 4:3 and 16:9 and about 1.7 ms at 21:9, against a 16.7 ms frame at 60 Hz (the host ran about 3.6 times faster than real time at 21:9).

## Limitations and deferred features

* Only the beach class, 16:9, centred view; no authored scenery; no placement (no camera or bounds record was located); no per-map verification of village, cave or dungeon classes.
* **Deferred, with the measured reason:** practice and accessibility (health and spirit refill, damage scale: the player's health and spirit scalars were not located within the step 0 budget), HUD numerics (same), ring-menu or inventory convenience (not located), direct save features (non-goal: the mod never writes SRAM). Nothing was emulated by guesswork.
* There is no on-screen indicator for the options. The vanilla-equivalence delta above is a product-level limitation.
* Other regions and revisions fail closed (the identity is the SHA-256 above).
