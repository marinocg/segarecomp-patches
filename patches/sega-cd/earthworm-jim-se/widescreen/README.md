# Earthworm Jim Special Edition (Sega CD, USA): widescreen (experimental)

The levels at 16:9, with actors drawn beside the original picture, the status figures at the ends of the view, a pause menu, a level choice on the title and gamepad rumble. The level beside the picture is drawn from the game's own level data.

> Internal: this package has no release pin yet (it needs a segarecomp release with the capabilities below), is not selected by any release and is not eligible for publication.

| | |
|---|---|
| Platform | Sega CD (Mega-CD) |
| Disc | Earthworm Jim - Special Edition (USA) (RE): `segarecomp.disc.v1` identity `df37b55d74514b23eb755e5175795d5fe79a6c8c47b72f8184664de40fc52333` |
| Firmware | the built-in segarecomp firmware (no BIOS), or Sega-CD Model 2 V2.00W (USA), SHA-256 `b1c2036b79467514eaaa69c76e5ba83801621e821059caa53cb921a0b21e3af4`; with the built-in firmware only the first level was looked at |
| Package | schema 3, native ABI 2 minor 8 |
| Product | needs a segarecomp with product ADRs 0405, 0406 and 0409 (`frame.sub_ram`, `memory.write.sub.prg_ram`, `output.rumble`, second-processor code patches) |

## What you get

* **Widescreen levels.** The view stops at the first and last column of a level, so there the picture sits off centre. A picture the level data does not explain is left at 4:3.
* **Actors beside the picture.** The game dropped every sprite piece right of its 320-pixel screen. The limit in all 18 level programs now reaches the edge of the 16:9 view; the patched disc is built from your own disc (`disc-build`, `scripts/gen_earthworm_jim_se_widescreen.py`) and never published.
* **Side art** beside four screens that have nothing more to show: the loading card before a level, the second loading picture, the sky of For Pete's Sake and the asteroid levels' tunnel. It is new art made for this package (no game pixels), with AI-generated textures finished by hand-level pixel work. The picture stays centred where art is drawn, and platforms and game sprites stay in front. **Side art** in the pause menu turns it off.
* **Status figures at the sides.** Lives at the top left, ammunition at the bottom left, energy at the top right. In the bungee levels the two rope meters go to the sides; in the tube race the gauge and the counter stay together at the left.
* **Pause menu** (over the game's own pause): Resume, Go to level, Status bar (wide or classic), Rumble, Infinite lives, Invincible, Endless ammo, Refill, Side art. Up/Down move, Left/Right change, A or C select, B or Start resume.
* **Level choice on the title:** C opens it, Left/Right choose, A takes it, Start begins there.
* **Rumble** on damage, death, shooting and pickups (optional capability; without it the package runs the same).
* **Dither blending** starts on (`[presentation]`), because the game shades with checkerboards. You can turn it off in the viewer.

With the default options the package writes no game memory. Go to level, the title choice, the cheats and Refill write it, only when you use them. Go to level uses the game's own continue screen, so you arrive with a fresh set of lives.

## Limitations

* 16:9 at most. Title, continue and cut scenes are not widened (the title and continue screens have a plain background that fills the view).
* The game still decides when an object exists: an enemy or item can appear or vanish beside the original picture.
* Where a background is one screen wide, the margins are filled by mirroring it, and this can be seen.
* The side art is still: its stars and clouds do not move with the game's picture, and a join can be seen at the picture's edge. It is plainest in the tunnel, whose rings are animated by palette rotation and pass from a brighter picture into the darker margin.
* For Pete's Sake: the art covers the sky down to the platforms; lower down, a margin with no level beside it can show a plain dark area.
* The package is native code that you approve by its exact identity; it is not sandboxed.

## What was checked

With the console BIOS, a game was started from the title and each of the 31 level entries was loaded by writing the level number in a private build, then played by a fixed input pattern at 16:9. All 31 loaded and ran without a mod fault. Frames from the first part of each were looked at.

* Levels were **not played to their end**. Bosses late in a level, endings and cut scenes were not inspected.
* The menu, the status bar choice, the title choice and one level jump were exercised with scripted input.
* Rumble was not felt on a real gamepad, and save states of the mod's options were only covered by the tests here.

With the actor patches, one object was seen in the margin of the first level that the unpatched game does not draw there. The other levels were not looked at with the patches.

## Tests

`tests/test_earthworm_jim_se_widescreen.py` compiles the provider as strict C11 against the product SDK and runs it on an invented level, through a host that serves only the memory `mod.toml` declares: the margin cells, the edge of the level, refusals, the black sprite column, the status figures, that nothing is written by default, the pause menu, the title choice, the level jump the side art of an asteroid level and its menu switch, and save/load of the options. The art on loading screens and the sky, scroll bands, per-column scroll and mirroring are not covered.
