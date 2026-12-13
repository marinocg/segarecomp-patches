# Sonic CD (Sega CD, USA): widescreen stages with objects in the margins (experimental, gameplay-changing, SEG-148-T018)

> The presentation of [the presentation-only widescreen package](../widescreen/README.md) (level scenery in the 16:9 margins, HUD at the left edge) plus in-place code patches of the game's stage programs, so that sprites, rings and other objects are drawn, and count as on screen, in the margins too. **This changes gameplay.** Internal: it has no package pin, is not selected by any release and is not eligible for publication. It does not build with the current product (see Product).

| | |
|---|---|
| Platform | Sega CD (Mega-CD) |
| Disc | Sonic CD (USA), single-BIN image: `segarecomp.disc.v1` identity `f616ea18f5d37aa24be84aeb48635f1fc1d6890f23347612ce0fab0bb2239b92` |
| BIOS | required, never packaged: Sega-CD Model 2 V2.00W (USA), SHA-256 `b1c2036b79467514eaaa69c76e5ba83801621e821059caa53cb921a0b21e3af4` |
| Package schema / ABI | schema 3: the presentation provider (native ABI 2 minor 7, identical bytes) and 77 `disc-extent-edit` main-CPU code patches (446 replacement bytes) |
| Product | product ADRs 0328, 0361 (main-CPU code patches of file-first stage files), 0358 and 0360. **`sega-cd build` accepts at most 64 `--file-first-witness` / `--file-first-bind` files and this package patches 73, so `mod disc-build` of the current product refuses it** (`E_DISC_BUILD`). It was verified with a locally built CLI whose limit is raised to 128 and no other change |
| Scope | the 70 stage program files and the 3 demo files; presentation scope as in the presentation-only package |

The provider (`src/provider.c`) is native code: it is executable host code and is not sandboxed. The package also patches the game's own stage code.

## What is patched

The patches are applied by `segarecomp mod disc-build` to a patched **copy** of your own disc; nothing of the disc is stored in this repository (each edit records the SHA-256 of the bytes it replaces, and each payload holds only new instruction bytes, plus the displacement of the shortened branch).

* **Object draw routine** (one per stage or demo file). It skips an object when `x + width < 0` or `x - width >= 320` in screen coordinates. The width it tests with is widened by 53 pixels: `beq.w` becomes `beq.s` and the two freed bytes hold `moveq #53,d0`; the following `move.b width(a0),d0` becomes `add.b width(a0),d0`. Same length, same cycle count on both paths.
* **Quartz Quadrant act 3** (two files): a projectile has its own on-screen test and deletes itself when off screen; it is widened the same way.

`scripts/gen_sonic_cd_widescreen_gameplay.py --cue <your disc.cue>` regenerates `disc/` and the generated part of `mod.toml` (`--check` compares); it finds each routine by the digest of the whole routine window and refuses a disc on which it does not find exactly the expected ones.

## Margin and its limits

* **53 pixels** is exactly the 16:9 margin (426 columns wide). Nothing wider is offered.
* **Known defect: wide objects can wrap to the left margin.** Sprite X is a 9-bit field (screen x -128..383). Objects with a large width (64 to 127 pixels, for example the light beams of Stardust Speedway) have pieces beyond 383 when their centre is near the right limit; those pieces reappear in the left margin. The presentation-only package can already show this (the game itself wraps them outside its 320-pixel picture); widening the right limit makes it much more frequent. No same-length patch can treat wide objects differently. The game's own sprite builder never writes the masking value 0.
* **Level ends:** where the level ends, the presentation places the picture off centre, so one side shows up to 106 columns. Objects are widened by 53 pixels only, so the outer columns of that side show scenery without objects until they come within reach; beyond screen x 383 the hardware could not place them anyway.

## Gameplay changes

The draw routine also sets the object's on-screen flag, which game logic reads: objects in the margins animate, collide, attack and start their behaviour up to 53 pixels earlier than in the original. More sprites are on each line and in the 80-entry sprite table, so per-line sprite limits can drop sprites that the original would show. Recorded demos play with the same patches and can play differently. Saved states belong to the variant.

## Verification (local, USA disc, aggregate)

With the locally built CLI: `mod disc-build` patched 73 files (77 edits, 446 bytes); both builds proved every file and no run stopped. Bounded sweeps of all 70 stage files reached each stage with no typed stop. Margin sprite entries in the sampled frames rose from about 17,600 (presentation only) to 47,900. Entries that look like wrapped sprites: 156 (28 without the patches), in 10 of the 70 sweeps. Frames over the per-line sprite limits (sampled 1 in 10): 26 of 63,850 patched, 17 without; the 80-entry table is filled in both. On a natural route the native 320-pixel picture differs by at most 18 pixels (right edge) until one extra lag frame, after which the run diverges. The Palmtree Panic demo playback diverges after 1,160 of 2,086 frames; the next demo matched for the 641 frames run; the third demo was not reached. Save state, load and continue gave the same guest state. HUD overlays were identical to the unpatched ones on every compared frame before the divergence.

Not verified: playing through levels or boss fights (sweeps move the player through each level), whether the second Quartz Quadrant on-screen test was executed, the third demo, any disc or BIOS other than the ones above, listening or real-hardware comparison.

## Tests

`tests/test_sonic_cd_widescreen_gameplay.py` checks that the provider is the presentation package's byte for byte, the manifest differs only by identity and disc patches, the payloads are only the new instructions, and runs the generator on a fabricated disc. The patches against the repository bounds are checked by `tests/test_lint_layout.py`. Verification against the real disc is local and recorded only as aggregate outcomes.
