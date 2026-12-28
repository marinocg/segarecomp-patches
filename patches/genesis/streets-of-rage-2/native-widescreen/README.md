# Streets of Rage 2 (Genesis): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 in all eight stages**, the status bar at the two ends of the view, brick walls at night where there is no street, a pause menu, a stage choice on the title and gamepad rumble. One native provider and six typed 16-bit edits; with the default options no guest memory is written.

**Status: version 0.2.0, selected for patches release v0.9.0; it needs segarecomp v0.13.0 or later.** It replaces the experiment 0.1.0 (16:9 in some areas, with edits to the game's own streaming code), which was never published.

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (USA). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` (native-c11) and `edits/sprites.edits` (a typed edit set of six 16-bit values) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.rom`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram` (the options only), `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: the state of the game, the stage and its area, the two cameras, the pause flag, the clock, the energy and lives of the fighters and the foes, and two tables of the image: the map of every area and how far its camera goes. **Writes only what the player chooses**: the energy (INVINCIBLE, REFILL ENERGY), the lives (INFINITE LIVES), the clock (STOP THE CLOCK), the stage and the state that loads it (GO TO STAGE, the chooser) |
| Geometry claim | `aspect_max = 2:1`; 8 scenes (`stage-1` .. `stage-8`), each `scenery` + `actors` + `hud` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard`. Raw, because the package draws every row beside the picture itself; Comfort would darken the rows behind the status bar |

| Original image | SHA-256 |
|---|---|
| Streets of Rage 2 (USA) | `4a314edbfee92282850fe95c4c764921916efd9d3c2277fdec2581279b1369b1` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/streets-of-rage-2/native-widescreen
segarecomp mod build patches/genesis/streets-of-rage-2/native-widescreen --out streets-of-rage-2-native-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install streets-of-rage-2-native-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The street beside the picture.** The game keeps only a few columns loaded beyond the television picture. But every area is a map of blocks of 256 x 256 pixels, and the cells of all its blocks stay in the game's work RAM. The package reads the cells beside the picture from there. Nothing of the game's own streaming is changed. A row of cells is taken from the map only when the picture's own cells of that row agree with it; a backdrop that moves at its own speed keeps the VDP's words.

**The ends of a street.** The view stays inside the area: near an end the picture moves sideways in the view. An area ends where its map leaves blank columns, not where its last block does. So nothing is shown behind the clearing at the end of Stage 6.

**The castle behind the forest.** At the end of Stage 6 the castle is seen between the trees only, as in the original game. Its backdrop is one picture wide and goes on as its own mirror image, which has no seam.

**Lifts and rooms of one screen.** They stand in the middle of the view between two walls: the game has nothing beside them.

**Fighters beside the picture.** The game drops every sprite piece that lies outside the television picture. Six typed edits, two in each of its three builders, widen that window to what the VDP can hold. Where and when the game creates its enemies is unchanged.

**The status bar.** Player 1 stands at the left end of the view, the time in the middle, player 2 at the right end. CLASSIC keeps the game's own place.

**Brick walls.** The title, the menus, the story and rooms of one screen have nothing beside the picture. A brick wall at night stands there. It is drawn by the package's own code, it is no asset, and it follows the brightness of the game's palette: it fades in and out with the picture.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value, A or C confirms, B or Start resumes with the game's own Start press. The menu belongs to player 1: a pause by player 2 is the game's own plain pause.

| Option | Values | Effect |
|---|---|---|
| RESUME | | resume the game |
| GO TO STAGE | the eight stages | A leaves for that stage through the game's own setup. **Changes gameplay** |
| STATUS BAR | WIDE (default), CLASSIC | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a hit, a blow that lands, a lost life, a new life and a meal |
| INFINITE LIVES | OFF (default), ON | a lost life is written back. **Changes gameplay** |
| INVINCIBLE | OFF (default), ON | a hit that does not empty the energy is written back. **Changes gameplay** |
| STOP THE CLOCK | OFF (default), ON | the time stands still. **Changes gameplay** |
| REFILL ENERGY | | full energy; never revives. **Changes gameplay** |

**Choose a stage.** On the title, **C** opens a chooser: Left and Right change the stage, A takes it, B leaves it. The next game starts there. A small line at the foot of the title says so, at 4:3 too; it is the only thing the package draws into a 4:3 picture before you open its menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`, and a change in the menu wins and is saved for this package. With this game shadows and lights that are drawn as a pattern of dots become translucent. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/streets-of-rage-2/README.md).

| Check | Result |
|---|---|
| Every stage played from its start by a script at 2:1, with other random input each time, 12,000 to 16,000 frames | 24 runs, no stop, no fault. Eight of them with two players |
| The same at 16:9, 9,000 to 14,000 frames | 16 runs, no stop, no fault. Eight of them with two players |
| Pictures of these runs, one in 640 frames | a sample from every stage looked at: no gap, no repeated scenery, no cut fighter seen beside the picture. The duel of two players was looked at once. |
| The patched game against the unpatched one at 4:3 | six of the eight stages: 21,000 pictures, 18 differ by a few pixels where the VDP runs out of room for sprites. In Stages 2 and 5 one frame of the game falls differently once, because the wider sprite lists take a little more time; from there on the same script runs one frame apart, so the pictures cannot be compared |
| The provider's own tests, in [`tests/`](../../../../tests) | the options, the menu, the chooser, the walls, the status bar, the rumble and the edges of the stages |

**This is not a natural-play claim**: the fighter had full energy, the foes were weak and were brought to the fighter, and nobody played the game from start to end by hand. Not tested: a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- The view is moved by at most 78 pixels to one side, so at the two ends of a street a 2:1 view has 50 pixels of wall. 16:9 never needs a wall in a street.
- With many fighters in one place, a sprite beside the picture can take the VDP's room for a piece of another one inside it, for a frame.
- Enemies are still created by the game's own rules, so some appear inside a margin of a wide view.
- Rooms of one screen have walls beside them, not scenery: the game has none there.
- For the USA image only. Other releases are other programs.
