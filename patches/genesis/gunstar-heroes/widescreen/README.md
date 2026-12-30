# Gunstar Heroes (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 in every stage**, the status bar across the whole view, hangar doors beside the screens that have no scenery, a pause menu with weapons and any stage, a stage choice for a new game and gamepad rumble. It also brings back picture effects that a recompiled program loses. One native provider, one guest routine and typed edits; with the default options the provider writes no guest memory.

**Status: version 0.1.1, prepared for patches release v0.11.0 (0.1.0 is in v0.9.0); it needs segarecomp v0.13.0 or later.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` and `src/kit.h` (native-c11), `src/raster.asm` (guest-asm) and `edits/widescreen.edits` (typed edits) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram`, `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: the state of the game, the stage, the pause, the fade, the shaking of the picture, both players' vitality. **Writes only what the player chooses**: a stage, the vitality and player 1's weapons |
| Geometry claim | `aspect_max = 2:1` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard` |

| Original image | SHA-256 |
|---|---|
| Gunstar Heroes (USA) | `f177810ce614be21c1a9214c0ca4d8f8d357b04a497c02fae185e4b2f97b6b87` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/gunstar-heroes/widescreen
segarecomp mod build patches/genesis/gunstar-heroes/widescreen --out gunstar-heroes-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install gunstar-heroes-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The stage beside the picture.** The game keeps its planes current for 64 pixels and more on both sides of the picture and draws its sprites there, so the viewer shows them. Where the view stands at the end of a stage and looks further, and on the deck of the airship and in deep space, where the planes end with the picture, the columns come from the game's own map of the stage in memory. The view stays inside the stage. On the pyramid of the first stage it goes back to the middle at the top, because the map holds nothing right of the steps; along the hull of the airship it does the same while the picture rises to the deck. The steps themselves and the walls of the railway's shafts end in the map a little beside the picture; they go on with their own stones and panels.

**Backdrops.** The sky of the space port, the starship that takes off there and the halls of the last fortress are only as wide as the picture. They go on as their own mirror image.

**The fight on the aeroplane.** The game scrolls that plane in columns, and the console shows garbage in the first one; the game hides it under black pieces. The wide view has the whole column, so the package leaves those pieces out.

**The status bar.** Its left half stands at the left end of the view, its right half at the right end, the bar's own empty cell between them. CLASSIC keeps the halves where the game has them, and only makes the bar longer.

**Effects that are back.** The game copies a short routine into work memory and lets the picture's line interrupt run it there. A recompiled program has no code in work memory, so without this package the story after the logos and the split screens lose their effect. `src/raster.asm` runs the cartridge's own copy of the same routine. This works at 4:3 too.

**Things beside the picture.** Shots, soldiers and pieces live until 96 pixels beside the picture, no longer 16. Enemies that come from the side start 88 pixels further out, and the stage calls the next ones 88 pixels earlier, so they walk into the view instead of appearing inside it. The invisible things in the stage's list, such as the makers of the waves of enemies, begin where they always did: some of them wait for a lock of the camera. This holds in every shape of the picture: at 4:3 too, enemies from the side arrive a moment later than in the original and what the stage calls wakes a moment earlier.

**The hangar.** The logos stand on black; the title, the options, the story, the ending and the rooms of one screen have steel doors beside them. They are drawn by the package's own code, they are no asset, and they follow the brightness of the game's palette.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value (held, they run through a long list), A or C confirms, B or Start resumes with the game's own Start press. The menu belongs to player 1.

| Option | Values | Effect |
|---|---|---|
| RESUME |  | resume the game |
| GO TO | 13 places: the stages, and the last part of most | A leaves for that place through the game's own loading. **Changes gameplay** |
| STATUS BAR | WIDE (default), CLASSIC | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a hit, a lost life and whatever shakes the picture |
| WEAPON 1, WEAPON 2 | AS PICKED (default), NONE, FORCE, LIGHTNING, CHASER, FIRE | puts a weapon into player 1's slot once; a weapon picked up later stays. **Changes gameplay** |
| FULL VITALITY | OFF (default), ON | a hit is written back, for both players. **Changes gameplay** |
| REFILL VITALITY |  | 100 again for both players; never revives. **Changes gameplay** |

**Choose a stage.** On the title, **C** opens a chooser: Left and Right change the place, A takes it, B leaves it. After the choice of player and weapon the next game starts there. A small line at the foot of the title says so, at 4:3 too; it is the only thing the package draws into a 4:3 picture before you open its menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Changes

- **0.1.1**: enemies of the first two stages no longer appear inside the wide picture; the pyramid is no longer cut off at the right; the walls of the railway's shafts go on beside the picture. In the other stages: soldiers of the fourth stage and enemies of deep space no longer appear inside the wide picture; the airship is no longer cut off at the right, and the fight on the aeroplane has no black strip and no leftovers beside it; the space port has no black boxes in the sky and no gap at the starship; the room around the screen of the last stage goes on at its start.
- **0.1.0**: first version.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, and a change in the menu wins and is saved for this package. With this game it smooths the checkered shade in skies, smoke and metal; figures stay sharp. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/gunstar-heroes/README.md).

| Check | Result |
|---|---|
| Every one of the 13 places played by a script at 2:1, the vitality kept (0.1.0: 9,000 frames each; 0.1.1: 6,000) | 13 runs each, no stop, no fault; pictures of each looked at with 0.1.0 |
| 0.1.1: the first two stages from start to end at 2:1, played by a search that tries inputs ahead, 42,100 frames, one life, no option changed | 179 of 188 enemies began outside the 2:1 view; 5 more began inside the original picture and 4 at or beside its edges: soldiers that part from others already there, and passengers at the windows of a train. The walls and the pyramid reach the ends of the view in the pictures looked at |
| 0.1.1: the whole game at 2:1, from the title through all seven stages to the credits, one unbroken game played by the same kind of search, about 190,000 frames, one life, no option changed | finished. In the first five stages 444 of 450 enemies in scrolling places began outside the 2:1 view, 4 in its outer parts and 2 inside the original picture; in deep space 15 began outside, 2 in the outer parts and 84 in the middle, most of them the columns the game makes there; in the last fortress 12 began outside, 4 at the edge of the monitor that frames its rooms and 17 in the middle. The scenery reaches both ends in the pictures looked at from every stage |
| GO TO, WEAPON 1, FULL VITALITY and the status bar used in the running game | the place was reached, the weapon was there, a hit came back in the next frame |
| Line interrupts that found no code | none; the unpatched program loses thousands in the story |
| The patched game against the unpatched one at 4:3, 3,586 frames up to the choice of a stage | the same pictures but for the story, which the package brings back, and what follows runs a few frames apart |
| The provider's own tests, in [`tests/`](../../../../tests) | the menu, every option, the chooser, the side pictures, the view's place, the rumble and the saved state |

**This is not a natural-play claim**: nobody played the game from start to end by hand. Not tested: a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- Rooms of one screen have doors beside them, not scenery: the game has none there.
- The backdrops named above are mirrored, not continued.
- At the very start and end of a stage the whole margin, 128 pixels at 2:1, is on one side: something can still appear in its outer part there. In deep space the game itself makes columns of enemies in the middle of the picture.
- WEAPON 1 and WEAPON 2 are for player 1; player 2 was not tested in play.
- For the USA image only. The Japanese and European releases are other programs.
- Measured with a segarecomp build newer than v0.13.0; v0.13.0 itself, the first version that takes this package, was not tried.
