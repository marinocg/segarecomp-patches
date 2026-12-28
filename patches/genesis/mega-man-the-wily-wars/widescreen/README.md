# Mega Man: The Wily Wars (Mega Drive): Widescreen

> One schema 3 / native ABI 2 mod. **Widescreen up to 2:1 in all fifty stages** of the three games and the Wily Tower, the energy at the left end of the view, steel walls beside a room that stands alone, a pause menu, a stage choice on the title and gamepad rumble. It also makes this European image **run**, on a console of any region.

**Status: version 0.1.1, selected for patches release v0.9.0; it needs segarecomp v0.13.0 or later.**

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below (Europe). A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` (native-c11), `edits/the-wily-wars.edits` (typed edits) and `src/world.asm` (guest-asm, in the image's unused bytes at `0x14A350`) |
| Capabilities | required: `frame.vdp`, `frame.work_ram`, `input.intercept`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram` (the options only), `overlay.rgba`, `scenery.words`, `state.mod`. Optional: `output.rumble` |
| Guest memory | reads: what the game is doing, the stage, the camera, the energy, the lives, the weapon menu and the columns the guest routine drew. **Writes only what the player chooses**: the energy (INVINCIBLE, REFILL), the lives (INFINITE LIVES, the chooser), the weapons (ENDLESS WEAPONS, REFILL, the chooser), the stage and the way into it (GO TO, the chooser) |
| Geometry claim | `aspect_max = 2:1`; 4 scenes (`game-1` .. `game-4`: the three games and the Wily Tower), each `scenery` + `actors` + `hud` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Raw, Dither Blending `checkerboard` |

| Original image | SHA-256 |
|---|---|
| Mega Man: The Wily Wars (Europe) | `98f36274e4d73feefaba0e812024a6cecda2d864a2cbed7363b9d357f2e6a582` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes beyond the few values the typed edits check, no maps, graphics, disassembly or traces.

```sh
segarecomp mod check patches/genesis/mega-man-the-wily-wars/widescreen
segarecomp mod build patches/genesis/mega-man-the-wily-wars/widescreen --out mega-man-the-wily-wars-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install mega-man-the-wily-wars-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or up to **2:1**) in the viewer's widescreen setting.

## How it works

**The rooms beside the picture.** A stage is a map of rooms of 256 pixels, and the picture is one room wide. The game fills only its picture. A guest routine sets out the blocks beside it in the same plane, up to 112 pixels at each side or 192 at one side near an end, through the game's own drawing routines: when the stage begins, column by column as the picture moves, and row by row when it climbs or falls into the next room.

**Doors and bosses.** The game sets out a door, and what starts a boss behind the last one, as soon as an edge of its own picture is in the room of the door, also in the room past the end of a section. The guest routines ask for exactly those two rooms, every frame, as the game does.

**The ends of a section.** The view stays inside the rooms that are open to each other. Near an end the picture moves sideways in the view, through a door it goes back to the middle, and on a ladder it stands still.

**Figures beside the picture.** The game creates its enemies at the edge of the television picture and forgets them outside it. Edits move both borders out to the edge of the view, so an enemy walks in from there. Enemies therefore wake earlier than in the original, also at 4:3.

**Steel walls.** A room that stands alone, as most boss rooms and many of the ladders' rooms do, has nothing beside it; nor have the title, the files and the stage select. A wall of riveted steel plates stands there. It is drawn by the package's own code, it is no asset, and it follows the brightness of the game's palette: it fades in and out with the picture. It opens and closes softly when a wide section follows.

**The bars and the score.** The energy, the weapon's and the boss's bar stand at the left end of the view, the score in its middle. CLASSIC keeps the game's own places.

**So that it runs.** The image asks for a European console and stops on another one; an edit answers that question. The picture has 224 lines on a 50 Hz console too, not 240 with sixteen empty ones. Three routines that a build refuses are corrected, and the sound program is restarted in a way a build can follow. The game's own check of its first 8 KiB is left out, because these edits are inside them.

**Pause menu.** Start opens the game's own weapon menu; once that is open this package's menu stands over it. To change the weapon, open it with **A** as always. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value, A or C confirms, B or Start resumes with the game's own Start press.

| Option | Values | Effect |
|---|---|---|
| RESUME | | resume the game |
| GO TO | the fifty stages: `1`, `2` and `3` for the three games, `TOWER` for the Wily Tower | A leaves for that stage through the game's own start of a stage. **Changes gameplay** |
| STATUS BAR | WIDE (default), CLASSIC | see above |
| RUMBLE | ON (default), OFF | gamepad rumble for a hit (the harder, the stronger), a lost life, a new life, energy found and the way through a door |
| INFINITE LIVES | OFF (default), ON | a lost life is written back. **Changes gameplay** |
| INVINCIBLE | OFF (default), ON | a hit that does not empty the energy is written back. **Changes gameplay** |
| ENDLESS WEAPONS | OFF (default), ON | what a weapon used is written back. **Changes gameplay** |
| REFILL ENERGY AND WEAPONS | | full energy and full weapons; never revives. **Changes gameplay** |

**Choose a stage.** On the title, **C** opens a chooser: Left and Right change the stage, A takes it, B leaves it. The next game starts there as soon as a file is chosen, with all the weapons of that game, full. For a stage of the Wily Tower, where the game would ask which weapons to take, a set of eight weapons and three tools is taken when none has been chosen. A small line at the foot of the title says so, at 4:3 too; it is the only thing the package draws into a 4:3 picture before you open its menu.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Changes

- **0.1.1**: the doors at the end of a section are there again, and a boss begins as in the original, with its entrance, its music and its energy filling up. In 0.1.0 nothing past the end of a section was set out: no door, and the fight began at once.
- **0.1.0**: first version.

## Suggested enhancements

The segarecomp viewer has an **Enhancements** section in Video & Display. They belong to the player; the package turns on **Dither Blending** (Checkerboard) by itself through `[presentation]`; a change in the menu wins and is saved for this package. In a wide view it needs a segarecomp with marinocg/segarecomp#352; up to v0.13.0 the viewer leaves this picture unblended there. The other enhancements start off and were not judged with this game.

## Measured results

The real SDL3 viewer without a display, scripted input, on builds from the game's [recompilation map](../../../../maps/genesis/mega-man-the-wily-wars/README.md).

| Check | Result |
|---|---|
| Every stage played by a script with random input and every weapon | 0.1.1: 50 runs at 2:1 (6,000 frames); 0.1.0: 50 at 2:1 (7,000) and 50 at 16:9 (6,000): no stop, no fault |
| Every stage entered at 2:1 and looked at | 50 stages: no gap seen beside the picture |
| The seven stages of the Wily Tower from the chooser, with the weapon menu | the menu opened in all seven; weapons and tools chosen and used in two |
| From the last checkpoint before a boss, random input at 4:3 | 29 stages in which the script went through the boss's door; the door scroll ran in all of them |
| Two bosses side by side with a build that keeps the game's own routines for figures | the door, the entrance, the energy filling up and the music are there; in one of the two the pictures looked at are the same |
| Every option of the menu, 16:9 and the original aspect | used in the running game |
| The provider's own tests, in [`tests/`](../../../../tests) | the options, the menu, the chooser, the walls, the status bar, the rumble and the edges of the view |

**This is not a natural-play claim**: the player had full energy and a stage was entered directly, and nobody played the game from start to end by hand. Not tested: a physical display, a gamepad or its rumble motor, Windows and macOS.

## Limitations

- Enemies wake up to 192 pixels earlier than in the original game, at 4:3 too.
- The chooser and GO TO open stages of the later parts without the parts before them. What the game writes into a file afterwards is its own.
- Rooms that stand alone have walls beside them, not scenery: the game has none there.
- For the European image only. The Japanese release and later reissues are other programs.
