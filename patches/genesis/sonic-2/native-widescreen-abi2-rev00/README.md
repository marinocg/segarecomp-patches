# Sonic the Hedgehog 2 (Genesis): Widescreen

> One schema 3 / native ABI 2 mod for World REV00. **Widescreen up to 32:9 in every act, the half-pipe, the title, the demos and the ending, and up to 21:9 in the split screen**, a pause menu with a box of monitors and Super Sonic, and a stage select. With the default options no guest memory is written by the provider.

**Status: version 0.2.1, not released yet; it needs segarecomp v0.13.0 or later.** Version 0.2.0 is published in patches release v0.9.0.

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below. A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `bps/game.bps` (the image delta of the published ABI 1 package, unchanged: the game starts and draws its objects beside the old picture too), `src/provider.c`, `src/deluxe.h` (shared by the Sonic packages, byte for byte), `src/canvas.h` (the drawn margins of the special stage, shared by Sonic 2 and Sonic 3 & Knuckles) |
| Guest memory | reads: the game mode, the level, the scroll, the player, the counters. **Writes only what the player chooses in the menu or on the title** |
| Geometry claim | `aspect_max = 32:9`; scenes `level`, `demo`, `split-screen`, `special-stage`, `ending`, `title`, `screen` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Comfort, Dither Blending `lines` (checkerboard and stripes) |
| Recompilation map | [`maps/genesis/sonic-2`](../../../../maps/genesis/sonic-2/README.md): recommended, the build is several times smaller and faster |

| Original image | SHA-256 | After the image delta |
|---|---|---|
| World REV00 | `07329f4561044a504923eb0742894485c61fc42ebb0891eebff247ca2e086d61` | `1dc384e493b0ac53424046bcd0acc793ef0fde6427de323f1f047550dbf8ecac` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/sonic-2/native-widescreen-abi2-rev00
segarecomp mod build patches/genesis/sonic-2/native-widescreen-abi2-rev00 --out sonic2-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install sonic2-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or 2:1, 21:9, 32:9) in the viewer's widescreen setting.

## How it works

**The level beside the picture.** The running game keeps the whole act in its work memory. For every frame the provider finds out where in that act each line of the picture lies, checks the answer against the cells the console really shows, and fills the columns beside the picture from there: the ground, and each band of the background at its own speed. Nothing is stored in the package and nothing is invented; a line the act does not explain is left to the console's own plane.

**The ends of an act.** Near the first and the last camera position the picture moves sideways inside the view, slowly and only as the camera moves, so that a wide screen does not look past the edge of the world. In the middle of an act it is centred.

**Sprites that come round.** The console's sprite table keeps nine bits of a column: what the game draws far beyond the right edge comes round and shows at the left (a boss that drives off to the right, the letters of a title card). Two `before` hooks on the game's sprite routines see where each object really is, and such a sprite is left out of the presented picture. Chemical Plant's girder in front comes round on purpose, was seen on a television, and stays. The hooks only observe: the game runs as without them.

**Death Egg's two rooms.** The doors of the first one stand outside the original picture and answer to Sonic's place; during the fight both are drawn shut. In the last one the view moves with the camera so that it stays inside the walls up to 2:1 (a few columns of the corridor show at 21:9, more at 32:9), and returns to the middle slowly outside.

**The half-pipe.** The game draws the pipe as finished pictures 256 pixels wide, and nothing in the cartridge shows what lies beside them. For every frame the package follows each line that crosses the picture's edge (the rim, the stripes, the hoops) and continues it in its own direction, with the stage's own colours; the starry background goes on behind. It is a drawn continuation, not a mirror image. The counters stay where they are.

**The split screen.** Both halves are extended, each from its own camera. The pictures of this mode have twice the lines, so the same screen shape needs twice the columns: the platform's windows hold them up to 21:9 (all but the last 9 columns there); at 32:9 the outermost parts repeat.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value, A or C confirms, B or Start resumes with the game's own Start press.

| Option | Values | Effect |
|---|---|---|
| RESUME | | resume the game |
| HUD | WIDE (default), CLASSIC, OFF | score, time, rings and lives in the corner of the view, in their original place, or hidden |
| RUMBLE | ON (default), OFF | a hit, a lost life, a new life, a shield, a spring, the spin dash winding up and letting go, and turning Super |
| MONITOR | SHIELD, SPEED SHOES, STARS, 50 RINGS, 1 UP, 7 EMERALDS, SUPER SONIC | A gives what the monitor would have held. SUPER SONIC gives the emeralds and 50 rings: the next high jump does the rest. **Changes gameplay** |
| INFINITE LIVES | OFF (default), ON | a lost life is given back. **Changes gameplay** |
| INVINCIBLE | OFF (default), ON | badniks and spikes do no harm; falling, drowning and being crushed still count. **Changes gameplay** |
| WARP TO | all 20 acts in play order, SPECIAL STAGE | A goes there at once. **Changes gameplay** |

**Stage select.** On the title, **A** opens the game's own hidden level select (a small sign says so). Without that press the title behaves as always.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

They belong to the player (viewer, Video & Display, **Enhancements**) and need a build that has them. The package turns on **Dither Blending** (Checkerboard + Lines) through `[presentation]`; the others start off.

| Enhancement | Suggested | What it does here |
|---|---|---|
| Dither Blending | Checkerboard + Lines (on by default) | the striped waterfalls of Aquatic Ruin and Emerald Hill and the dotted shadows become smooth or translucent |
| Smooth Motion (FPS) | your display's rate | scrolling and sprites between two game frames |
| 3D Volume | Light | the ground stands out from the parallax background |
| Stereo 3D | off | needs coloured glasses |

## What was checked

* **On the real image**, with the SDL3 viewer and no display: all 20 acts, the special stage, the title, the demos (the split-screen one too), the options and the ending. A private explorer entered each of them and moved through it, and the pictures were looked at by eye, not measured frame by frame. No run of the final version stopped, and the provider was never switched off.
* **Every option** was used in the running game and its result looked at.
* 16:9 was looked at everywhere; 2:1, 21:9 and 32:9 in a sample of acts, the title, the special stage and the split screen.
* **Dither Blending**: the viewer's own filter was run on frames of every act; the frames it changes most were looked at with and without it. A few solid striped surfaces (grilles, shutters) are smoothed too.
* **On a fabricated level** (`tests/test_sonic_widescreen.py`, no game data): every word beside the picture at four ratios, the drawn margins of the special stage against plain geometry, the scenes, every row and value of the menu, the warp, the saved state, rumble and the manifest.
* **Version 0.2.1 against 0.2.0, over one whole run** (a tool-assisted play-through from power-on to the credits, 134,775 frames at 2:1, the same buttons for both): the same length and the same sound to the last sample. In the sampled frames the original picture is the 4:3 one in both. In Death Egg the first room's doors stay shut through the fight, and the last room shows nothing outside its walls at 16:9 and 2:1; 21:9 shows a narrow strip. 32:9 was not run on the real image for this version.

**This is not a natural-play claim.** Not tested: play by a person from start to end, a physical display, gamepad or rumble motor, Windows and macOS.

## Limitations

- With Dither Blending the viewer leaves the outermost column of the original picture unblended: in front of a wide striped waterfall a one-pixel line can show where the original picture begins or ends.
- Objects appear by the game's own rules. The image delta widens them for 16:9; at 21:9 and 32:9 some still appear or vanish inside the wide margins.
- Screens the game draws once and never scrolls (logos, results, the continue screen) have their plain border colour or wallpaper beside them, not new scenery.
- The half-pipe beside the picture is worked out from the picture alone: at 32:9 a line that bends far outside is shown straight.
