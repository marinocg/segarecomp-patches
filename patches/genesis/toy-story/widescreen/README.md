# Toy Story (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 in all 18 levels**, the race on the road too, the status sprites at the ends of the view, a sky with clouds beside the title and the story, a pause menu with any level, a level choice on the title and gamepad rumble. One native provider, guest routines and typed edits; with the default options the provider writes no guest memory.

**Status: version 0.1.0, published in patches release v0.9.0; it needs segarecomp v0.13.0 or later.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` and `src/kit.h` (native-c11), `src/widescreen.asm` (guest-asm) and `edits/widescreen.edits` (typed edits) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram`, `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: the level and its place in the order, the stars, the lives, the health, a demonstration, a scene that runs by itself and the pauses. **Writes only what the player chooses**: a level, the lives and the health; the title's countdown while the chooser is open; and, for the dog, how far the view reaches beyond the picture, in a word that the game does not use there |
| Geometry claim | `aspect_max = 2:1` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard` |

| Original image | SHA-256 |
|---|---|
| Toy Story (USA) | `6f6557ad20811d377606264a9c616a88ffc72e0299b18dac1cb1f3388566d587` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/toy-story/widescreen
segarecomp mod build patches/genesis/toy-story/widescreen --out toy-story-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install toy-story-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The level beside the picture.** The game keeps only the columns of its own picture in video memory. The provider reads the others from the game's own map of the level in work memory, line by line where a rug or a road lies in perspective. The view stays inside the level: near an end the picture moves sideways in it.

**The backdrop.** A wall or a sky comes around by itself. The floor of a room repeats a short pattern on each line, and the provider goes on with it.

**The dog.** The dog of ROLLER BOB is drawn only from its shoulders on; the original keeps the flat end at the left edge of its picture. In the wide view it runs at the edge of the view instead, and it bites where its nose is seen. At 4:3 nothing changes.

**What moves.** Guest routines wake the toys 64 pixels earlier on each side and show them there, as long as their patterns have their place in video memory for themselves. The sides of posts, shelves and boxes are loaded further out as well.

**The race and the maze.** The race of DAY-TOY-NA is 256 pixels wide: its road, sky and houses go on beside it, the hedges as in a mirror. The maze in the machine is 256 pixels wide too and has nothing beyond: it stands between the posts of a cabinet with lamps. The box of THE CLAW, a little wider than the screen, goes on as in a mirror.

**The status sprites.** The lives and the stars stand at the left end of the view, the hat at the right one. CLASSIC keeps the game's own places, OFF hides them.

**Pictures without scenery.** The title, the story and the cards stand in a blue sky with clouds. When a level fades out, its own sides fade with it. It is drawn by the package's own code, it is no asset, and it follows the brightness of the game's palette.

**Pause menu.** Start pauses the game as always; once the game's own pause is on, a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value (held, they run through a long list), A or C confirms, B or Start resumes with the game's own Start press.

| Option | Values | Effect |
|---|---|---|
| RESUME |  | resume the game |
| GO TO | all 18 levels | A leaves for that level, the way a finished level leads to the next one, without the count of the stars. **Changes gameplay** |
| STATUS SPRITES | WIDE (default), CLASSIC, OFF | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a hit, a lost life, a new life, health and a star |
| INFINITE LIVES | OFF (default), ON | a lost life is written back. **Changes gameplay** |
| INVINCIBLE | OFF (default), ON | lost health is written back. **Changes gameplay** |
| REFILL HEALTH |  | full health. **Changes gameplay** |

**Choose a level.** On the title, **C** opens a chooser: Left and Right change the level, A takes it, B leaves it. The next game starts there. A small line in the picture says so, at 4:3 too; it is the only thing the package draws into a 4:3 picture before you open its menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, and a change in the menu wins and is saved for this package. With this game it smooths the checkered shade of walls, floors and rendered toys. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/toy-story/README.md).

| Check | Result |
|---|---|
| Every one of the 18 levels started at 2:1 and walked through by a script with health kept full, 4,300 frames each | 18 runs, no stop, no fault; a picture of each looked at |
| The game left alone at 2:1 for 6,600 frames: title, story and a demonstration | no stop, no fault |
| The dog of ROLLER BOB at 4:3, 16:9 and 2:1, the same scripted play | at 4:3 the same 1,501 frames as before this change; wider, its flat end stands at the edge of the view, and it bites within 3 pixels of its nose |
| GO TO, REFILL HEALTH and the status sprites used in the running game, in a level and in the race | the chosen levels were reached, among them the race, the maze and the last level |
| The patched game against the unpatched one at 4:3 in a reference emulator, the same random play, 1,200 frames of every level | the same frames in 12 of the 18 levels; in the others toys that wake up earlier make the play differ |
| The provider's own tests, in [`tests/`](../../../../tests) | the menu, every option, the chooser, the side pictures, the view's place, the rumble and the saved state |

**This is not a natural-play claim**: nobody played the game from start to end by hand. Not tested: a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- Toys wake up to 64 pixels earlier than in the original, so what they do can differ from it. Two that share a place in video memory are not shown at once: then the one further out comes later.
- The maze has the drawn cabinet beside it and the title, story and cards the drawn sky, not scenery: the game has none there.
- Without the package, segarecomp before [segarecomp#366](https://github.com/marinocg/segarecomp/pull/366) draws a part of the floors wrongly (the address of a routine for the picture's lines stands in work memory). The package leads it to the cartridge and works with segarecomp before and after that change.
- For the one image above only.
- Measured with a segarecomp build newer than v0.13.0; v0.13.0 itself, the first version that takes this package, was not tried.
