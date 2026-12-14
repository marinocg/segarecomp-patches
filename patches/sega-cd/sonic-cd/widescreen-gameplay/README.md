# Sonic CD (Sega CD, USA): widescreen stages with objects in the margins (experimental, gameplay-changing, SEG-148-T018)

> The presentation of [the presentation-only widescreen package](../widescreen/README.md) (level scenery in the 16:9 margins, HUD at the left edge, a view that never passes a level's ends) plus in-place code patches of the game's stage programs, so that sprites, rings and other objects are drawn, and count as on screen, anywhere the view can reach. **This changes gameplay.** Internal: it has no package pin, is not selected by any release and is not eligible for publication. It needs a product that builds more than 64 patched files (see Product).

| | |
|---|---|
| Platform | Sega CD (Mega-CD) |
| Disc | Sonic CD (USA), single-BIN image: `segarecomp.disc.v1` identity `f616ea18f5d37aa24be84aeb48635f1fc1d6890f23347612ce0fab0bb2239b92` |
| BIOS | required, never packaged: Sega-CD Model 2 V2.00W (USA), SHA-256 `b1c2036b79467514eaaa69c76e5ba83801621e821059caa53cb921a0b21e3af4` |
| Package schema / ABI | schema 3: the presentation provider in its gameplay variant (native ABI 2 minor 7) and 72 `disc-extent-edit` main-CPU code patches, each a BPS1 delta under `disc/` (3,232 new instruction bytes in all) |
| Product | product ADRs 0328, 0361 (main-CPU code patches of file-first stage files), 0358 and 0360, and `sega-cd build` accepting up to 256 named stage files (SEG-148-T015, product pull request 299; earlier builds refuse more than 64 and this package patches 72) |
| Scope | the 70 stage program files; the three demo files are not patched; presentation scope as in the presentation-only package |

The provider (`src/provider.c`) is native code: it is executable host code and is not sandboxed. It is generated from [the presentation-only package's](../widescreen/src/provider.c) by changing one line, `#define SCD_OBJECT_COLUMNS 0` to `106` (`scripts/gen_sonic_cd_widescreen_gameplay.py --provider`, no disc needed; `--provider --check` compares); edit only the original. There is no runtime switch. The package also patches the game's own stage code.

## What is patched

The patches are applied by `segarecomp mod disc-build` to a patched **copy** of your own disc; nothing of the disc is stored in this repository. Each edit records the SHA-256 of the range it replaces. Its BPS1 delta only keeps unchanged bytes (SourceRead) and carries new instruction bytes (TargetRead), plus the displacement of the shortened branch and the CRC-32 footer the format requires; `lint_layout.py` decodes every delta and refuses anything else. One delta per routine is used because the product's `mod.toml` reader accepts at most 1,024 keys (and 64 KiB, and a package at most 256 entries): one inline edit per changed place would need several hundred edits.

* **Object draw test** (one per stage file). It skips an object when `x + width < 0` or `x - width >= 320` in screen coordinates. Both limits move 106 pixels out (`moveq #106,d1`, `add.w d3,d1`, `cmpi.w #426,d1`; `beq.w` becomes `beq.s` to make room): one whole 16:9 extension, which is all on one side at a level's end. Word arithmetic, same length, same cycle count.
* **Sprite builder** (all four flip variants). The game stored each piece's screen x with `andi.w #$1FF`, so a piece outside the 9-bit X field (screen -128..383) reappeared on the other side of the view. That instruction becomes a call of a 22-byte routine placed in an unused block beside the builder (the game's dead "no Y radius check" code; that it is unused rests on static analysis only: a few stage files hold absolute jumps into it that look stale, and they are not proven dead at run time); the game's own store follows unchanged. In range, `d0` and the condition codes are as before. A piece whose x does not fit keeps its **whole** x word and gets its Y word rotated right by three bits, which the VDP reads as a line above or below the picture: nothing wraps and nothing is lost. The provider reads both coordinates back from the frame's sprite table and draws the pieces the view reaches as virtual sprites (the frame's own tiles and per-line palettes, the game's link order and priority bit).
* **Quartz Quadrant act 3** (two files): a projectile has its own on-screen test and deletes itself when off screen; it is widened the same way.

`scripts/gen_sonic_cd_widescreen_gameplay.py --cue <your disc.cue>` regenerates `disc/` and the generated part of `mod.toml` (`--check` compares); it finds each routine by the digest of the whole routine window and refuses a disc on which it does not find exactly the expected ones.

## Margin and its limits

* **View.** Placed as in the presentation package: never past a level's end, the picture at one edge there and centred mid-level. At 16:9 a side shows 0 to 106 columns, and the patched draw test covers 106 on each side. A margin wider than 53 per side refuses the frame's scenery.
* **Pieces beyond the sprite X field** (screen 384..425 on the right, -137..-129 reaching the far left) are drawn by the provider, only on a frame whose scenery it serves, and at most 64 pieces (the rest are left out). Where virtual and hardware sprites overlap near x 384, a virtual low-priority piece is drawn above a hardware low-priority sprite whatever their list order. A piece under a masking sprite's lines is left out whole.
* **No wrapped sprite pieces**, on any frame: a piece that does not fit the field is never shown at another place, only drawn where it belongs or not at all (for example on a declined frame).
* **Sprite collection order, spawning.** The game's object loader already loads objects well beyond the widened test (it was not changed).

## Gameplay changes

The draw test also sets the object's on-screen flag, which game logic reads: objects up to 106 columns beside the picture animate, collide, attack and start their behaviour earlier than in the original, on both sides, also while the view shows fewer columns on a side (mid-level it shows 53). More sprites are on each line and in the 80-entry sprite table, and more objects in the draw queues, so sprites can be dropped that the original would show, and the game can take lag frames the original does not. Each piece inside the X field costs the main CPU 48 extra cycles, a hidden one about 94. A piece outside the X field that the original wrapped into its own 320-pixel picture is no longer shown there either. Recorded demos use their own program files, which are not patched, so they play the original game. Time attack uses the patched stage files. Saved states belong to the variant.

## Verification (local, USA disc, aggregate)

* Build: `mod disc-build` of a product with SEG-148-T015 patched 70 files (72 edits). The disc runs used a private navigation build carrying this package's provider and disc edits unchanged.
* Instruction conformance (synthetic cartridge, generated native code, no disc): the draw test at 12,220 boundary cases over every width 0..255; the sprite routine for every 16-bit x, with the entry's Y word set to the same value, at all four sites against the original instruction (entry, `d0` and condition codes in range; exact x and rotated Y out of range). Two controls (an 8-bit draw test; no sprite routine) fail as they must.
* Bounded sweeps of all 70 stage files, forced positions, patched and unpatched, sprite table sampled 1 frame in 8 (41,421 frames): no typed stop (four Stardust Speedway files reached the 40,000-frame limit before their sweep ended). 31,006 entries were kept off screen by the new routine, none of them visible to the VDP; 1,494 reached the view and were drawn; at most 15 virtual sprites in a frame, no set rejected. The unpatched game wrote no sprite x word of 0x200 or more. Frames over a per-line sprite limit: 65 against 19; frames with a full sprite table: 28 against 16; no draw queue filled in either. Sprite entries in the margins: 86,096 against 40,929.
* View and scenery: starts and ends seen in captured frames of Palmtree Panic, Tidal Tempest and Collision Chaos act 1 (left-aligned start, ramp, centred, right-aligned end with no column beyond the level); the independent margin check of the presentation package (same provider code) compared 191,873,600 foreground margin pixels over the 70 files, the only 19,534 differences being leftover plane cells in the reference.
* Natural route (12,000 frames from a fixed input): the native 320-pixel picture differs by at most 18 pixels until frame 2745, where the runs part (the patched game falls behind) and then differ.
* Attract loop, 36,000 frames with no input (title and demo stages): every native picture, camera position and the final work RAM are identical patched and unpatched.

Not verified: playing through levels or boss fights, time travel and special stages with this variant, the D.A. Garden, intro, ending and credits, the water-line palette split on the real disc (tested on a fabricated stage only), the interactive viewer and its side styles with these virtual sprites, whether the second Quartz Quadrant on-screen test was executed, saved states and rewind with this variant, any disc or BIOS other than the ones above, listening or real-hardware comparison.

## Tests

`tests/test_sonic_cd_widescreen_gameplay.py` checks that the provider is the presentation package's with exactly the generated variant line, the manifest differs only by identity, the `actors` scene component and disc patches, the deltas carry only the new instructions, the sprite routine's behaviour for every x and every Y word (a small model of its instructions), and runs the generator on a fabricated disc. The placement, the pieces drawn beyond the X field and the cases where nothing is drawn are tested in `tests/test_sonic_cd_widescreen.py`. The patches against the repository bounds are checked by `tests/test_lint_layout.py`. Verification against the real disc is local and recorded only as aggregate outcomes.
