# Sonic CD (Sega CD, USA): widescreen stages with objects in the margins (experimental, gameplay-changing, SEG-148-T018)

> The presentation of [the presentation-only widescreen package](../widescreen/README.md) (level scenery in the 16:9 margins, HUD at the left edge, with the view kept inside the columns objects are drawn in; see Margin) plus in-place code patches of the game's stage programs, so that sprites, rings and other objects are drawn, and count as on screen, in the margins too. **This changes gameplay.** Internal: it has no package pin, is not selected by any release and is not eligible for publication. It needs a product that builds more than 64 patched files (see Product).

| | |
|---|---|
| Platform | Sega CD (Mega-CD) |
| Disc | Sonic CD (USA), single-BIN image: `segarecomp.disc.v1` identity `f616ea18f5d37aa24be84aeb48635f1fc1d6890f23347612ce0fab0bb2239b92` |
| BIOS | required, never packaged: Sega-CD Model 2 V2.00W (USA), SHA-256 `b1c2036b79467514eaaa69c76e5ba83801621e821059caa53cb921a0b21e3af4` |
| Package schema / ABI | schema 3: the presentation provider in its gameplay variant (native ABI 2 minor 7) and 72 `disc-extent-edit` main-CPU code patches, each a BPS1 delta under `disc/` (3,932 new instruction bytes in all) |
| Product | product ADRs 0328, 0361 (main-CPU code patches of file-first stage files), 0358 and 0360, and `sega-cd build` accepting up to 256 named stage files (SEG-148-T015, product pull request 299; earlier builds refuse more than 64 and this package patches 72) |
| Scope | the 70 stage program files; the three demo files are not patched; presentation scope as in the presentation-only package |

The provider (`src/provider.c`) is native code: it is executable host code and is not sandboxed. It is generated from [the presentation-only package's](../widescreen/src/provider.c) by changing one line, `#define SCD_OBJECT_COLUMNS 0` to `53` (`scripts/gen_sonic_cd_widescreen_gameplay.py --provider`, no disc needed; `--provider --check` compares); edit only the original. There is no runtime switch. The package also patches the game's own stage code.

## What is patched

The patches are applied by `segarecomp mod disc-build` to a patched **copy** of your own disc; nothing of the disc is stored in this repository. Each edit records the SHA-256 of the range it replaces. Its BPS1 delta only keeps unchanged bytes (SourceRead) and carries new instruction bytes (TargetRead), plus the displacement of the shortened branch and the CRC-32 footer the format requires; `lint_layout.py` decodes every delta and refuses anything else. One delta per routine is used because the product's `mod.toml` reader accepts at most 1,024 keys (and 64 KiB, and a package at most 256 entries): one inline edit per changed place would need several hundred edits.

* **Object draw test** (one per stage file). It skips an object when `x + width < 0` or `x - width >= 320` in screen coordinates. Both limits move 53 pixels out (`moveq #53,d1`, `add.w d3,d1`, `cmpi.w #373,d1`; `beq.w` becomes `beq.s` to make room). Word arithmetic, same length, same cycle count. An earlier form added 53 to the object width in 8 bits, which overflowed for widths of 203 and more (width 208 occurs in the stage files).
* **Sprite builder** (all four flip variants). The game stored each piece's screen x with `andi.w #$1FF`, so a piece outside the 9-bit X field (screen -128..383) reappeared on the other side of the view. Each variant now calls a 24-byte routine placed in an unused block beside it (the game's dead "no Y radius check" code; that it is unused rests on static analysis only: a few stage files hold absolute jumps into it that look stale, and they are not proven dead at run time): a piece whose x does not fit gets sprite Y 0, above the picture, instead of wrapping. In range the stored entry, `d0` and the condition codes are as before. The decision uses the piece's exact coordinate before any truncation; a legitimate piece left of the picture (x 0..511 in the field) is untouched.
* **Quartz Quadrant act 3** (two files): a projectile has its own on-screen test and deletes itself when off screen; it is widened the same way.

`scripts/gen_sonic_cd_widescreen_gameplay.py --cue <your disc.cue>` regenerates `disc/` and the generated part of `mod.toml` (`--check` compares); it finds each routine by the digest of the whole routine window and refuses a disc on which it does not find exactly the expected ones.

## Margin and its limits

Scenery and actor coverage are not the same:

* **Actors: 53 pixels** beside the original picture on each side, exactly the 16:9 margin (426 columns wide) of a centred view. Nothing wider is offered.
* **No wrapped sprite pieces.** A piece that does not fit the sprite X field (screen -128..383) is not drawn instead of reappearing on the other side. This includes wide objects such as the Stardust Speedway light beams.
* **No scenery beyond the actors.** Unlike the presentation-only package, the view is not moved off centre at a level end: at 16:9 the picture stays centred, so neither side shows more than 53 columns (a narrower margin moves it only as far as keeps both sides within 53). A margin wider than 53 refuses the frame's scenery.
* **Beside a level end** (camera x below 53 at a level's left end) there is no level on part of one side. The foreground there is the game's own empty cell, and the background is what the presentation-only package's rules give for those columns (approximate and marked so, never counted as authored, when the layout cannot prove it). If block 0 is not a blank cell there, the frame's scenery is refused.

## Gameplay changes

The draw test also sets the object's on-screen flag, which game logic reads: objects in the margins animate, collide, attack and start their behaviour up to 53 pixels earlier than in the original. More sprites are on each line and in the 80-entry sprite table, so the hardware's per-line sprite limits can drop sprites that the original would show. Each sprite piece costs the main CPU 54 extra cycles (about 70 for a hidden piece; up to about 3% of a frame with a full sprite table), which can add lag frames. A piece outside the X field that the original wrapped into its own 320-pixel picture is no longer shown there either. Recorded demos use their own program files, which are not patched, so they play the original game. Time attack uses the patched stage files. Saved states belong to the variant.

## Verification (local, USA disc, aggregate)

* Build: `mod disc-build` of a product with SEG-148-T015 patched 70 files (72 edits); every file was proven, no run stopped.
* Instruction conformance (synthetic cartridge, generated native code, no disc): the draw test at 12,208 boundary cases over every width 0..255, and the sprite routine for every 16-bit x at all four sites, against the original instruction forms (registers, stored entry, condition codes). Two controls (the earlier 8-bit form; no sprite routine) fail as they must.
* Bounded sweeps of all 70 stage files, forced positions, patched and unpatched, sprite table sampled 1 frame in 10: every stage reached, no typed stop. No sprite entry on screen carried a truncated (wrapped) x. 4,175 pieces were hidden by the new routine, 1,718 of which would have wrapped into the wide view and 225 of those into the original 320 columns (horizontal position only; their height is not recorded), in 9 sweeps. Margin sprite entries: 57,281 patched, 17,637 unpatched. Frames over a per-line sprite limit: 29 against 17; frames with a full sprite table: 10 against 5.
* Natural route (4,500 frames, Palmtree Panic): the native 320-pixel picture differs by at most 18 pixels until frame 2746, where the patched game takes one extra lag frame (its picture equals the unpatched frame before it); the runs then diverge.
* Attract loop, 36,000 frames with no input (title and three demo stages): every field of the guest report is identical patched and unpatched.
- A camera x below 53 occurred in about one sampled sweep frame in eight; sweeps start at level starts, so this is not a share of normal play.
- View placement (explorer walks and a sweep, Palmtree Panic and Stardust Speedway, forced positions, 36,400 presented frames): the picture stayed centred in every frame, including the stage starts, where the margin left of the level shows the background only. Light beams seen in the left margin in sampled Stardust Speedway frames continue across the picture's edge; no detached copy was seen.

Not verified: playing through levels or boss fights, time travel and special stages with this variant, the D.A. Garden, intro, ending and credits, whether the second Quartz Quadrant on-screen test was executed, saved states and rewind with this variant, any disc or BIOS other than the ones above, listening or real-hardware comparison.

## Tests

`tests/test_sonic_cd_widescreen_gameplay.py` checks that the provider is the presentation package's with exactly the generated variant line, the manifest differs only by identity and disc patches, the deltas carry only the new instructions, the sprite routine's behaviour for every x (a small model of its eight instructions), and runs the generator on a fabricated disc. The variant's view placement and the cells beyond the level are tested in `tests/test_sonic_cd_widescreen.py`. The patches against the repository bounds are checked by `tests/test_lint_layout.py`. Verification against the real disc is local and recorded only as aggregate outcomes.
