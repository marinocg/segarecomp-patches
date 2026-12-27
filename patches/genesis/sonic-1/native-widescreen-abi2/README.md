# Sonic the Hedgehog (Genesis): Widescreen

> One schema 3 / native ABI 2 mod for USA/Europe REV00. **Widescreen up to 32:9 in every act, the special stage, the title, the demos, the ending and the credits**, a pause menu with a box of monitors, a spin dash the original never had, and a stage select. With the default options no guest memory is written by the provider.

**Status: internal source project (version 0.3.0), not published.** The published widescreen package for this game is still the ABI 1 one, [`native-widescreen`](../native-widescreen/README.md).

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below. A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `bps/game.bps` (the image delta of the published ABI 1 package, unchanged: the game starts and draws its objects beside the old picture too), `src/provider.c`, `src/deluxe.h` (shared by the Sonic packages, byte for byte) |
| Guest memory | reads: the game mode, the level, the scroll, the player, the counters, and 1,935 bytes of the cartridge (the shapes of the special stage's blocks). **Writes only what the player chooses in the menu or on the title** |
| Geometry claim | `aspect_max = 32:9`; scenes `level`, `demo`, `ending`, `special-stage`, `title`, `screen` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Comfort, Dither Blending `lines` (checkerboard and stripes) |
| Recompilation map | [`maps/genesis/sonic-1`](../../../../maps/genesis/sonic-1/README.md): recommended, the build is several times smaller and faster |

| Original image | SHA-256 | After the image delta |
|---|---|---|
| USA/Europe REV00 | `46160baa06362c711c9f1a5017cb7371026444936c8af5e93a78996cf32ff2a6` | `985d25fff81cf1506072869e013e7eabb0b26572061cf6c5aa4b5383091d2b7f` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/sonic-1/native-widescreen-abi2
segarecomp mod build patches/genesis/sonic-1/native-widescreen-abi2 --out sonic1-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install sonic1-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or 2:1, 21:9, 32:9) in the viewer's widescreen setting.

## How it works

**The level beside the picture.** The running game keeps the whole act in its work memory. For every frame the provider finds out where in that act each line of the picture lies, checks the answer against the cells the console really shows, and fills the columns beside the picture from there: the ground, and each band of the background at its own speed. Nothing is stored in the package and nothing is invented; a line the act does not explain is left to the console's own plane.

**The ends of an act.** Near the first and the last camera position the picture moves sideways inside the view, slowly and only as the camera moves, so that a wide screen does not look past the edge of the world. In the middle of an act it is centred.

**The special stage.** The maze is made of sprites, and the game only builds the blocks inside its own 320-pixel picture. The package works out the blocks beside it from the game's own rotated grid, checks that grid against the frame's sprite table and draws the missing blocks with the game's own art. The birds, fish and clouds behind it go on too.

**Title, ending, credits.** Green Hill scrolls past behind the title across the whole view. The ending's meadow is extended like any act.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value, A or C confirms, B or Start resumes with the game's own Start press.

| Option | Values | Effect |
|---|---|---|
| RESUME | | resume the game |
| HUD | WIDE (default), CLASSIC, OFF | score, time, rings and lives in the corner of the view, in their original place, or hidden |
| RUMBLE | ON (default), OFF | a hit, a lost life, a new life, a shield, a spring, and the spin dash winding up and letting go |
| SPIN DASH | OFF (default), ON | hold Down and press a jump button to wind up, press again for more speed, let go of Down to dash. **Changes gameplay** (see below) |
| MONITOR | SHIELD, SPEED SHOES, STARS, 50 RINGS, 1 UP, 6 EMERALDS | A gives what the monitor would have held. **Changes gameplay** |
| INFINITE LIVES | OFF (default), ON | a lost life is given back. **Changes gameplay** |
| INVINCIBLE | OFF (default), ON | badniks and spikes do no harm; falling, drowning and being crushed still count. **Changes gameplay** |
| WARP TO | all 19 acts in play order, SPECIAL STAGE | A goes there at once. **Changes gameplay** |

**The spin dash** follows Sonic 2: it starts at 8 pixels a frame and reaches up to 12 after a few quick presses, and the charge fades while nothing is pressed. Winding up counts as rolling, so badniks are destroyed, not Sonic. Their shots, and the spiked parts of a caterkiller or an orbinaut, do no harm to him from the first press until he stops rolling; those he passes stay harmless. Spikes, lava and other traps still hurt. Afterwards the speed runs down by itself instead of being cut to the game's top speed as soon as he stands up or steers in the air.

**Stage select.** On the title, **A** opens the game's own hidden level select (a small sign says so). Without that press the title behaves as always.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

They belong to the player (viewer, Video & Display, **Enhancements**) and need a build that has them. The package turns on **Dither Blending** (Checkerboard + Lines) through `[presentation]`; the others start off.

| Enhancement | Suggested | What it does here |
|---|---|---|
| Dither Blending | Checkerboard + Lines (on by default) | the dotted water of Labyrinth, the striped waterfalls of Green Hill and the glass of Marble become smooth or translucent |
| Smooth Motion (FPS) | your display's rate | scrolling and sprites between two game frames |
| 3D Volume | Light | the ground stands out from the parallax background |
| Stereo 3D | off | needs coloured glasses |

## What was checked

* **On the real image**, with the SDL3 viewer and no display: all 19 acts from Green Hill 1 to the Final Zone, the special stage, the title, the demos, the ending and the credits. A private explorer entered each of them and moved through it, and the pictures were looked at by eye, not measured frame by frame. No run of the final version stopped, and the provider was never switched off.
* **Every option** was used in the running game and its result looked at.
* **The spin dash** was wound up and let go beside enemies at 40 places in all six zones, with the work memory read after every frame. In the 30 runs that reached a full wind-up no badnik and no enemy shot hurt Sonic while he wound up or rolled; stage traps did. Speed, jump, steering and the return to the game's own top speed were followed the same way in Green Hill 1.
* 16:9, 2:1, 21:9 and 32:9 were looked at; 16:9 in every act, the others in a sample of acts and the title.
* **Dither Blending**: the viewer's own filter was run on frames of every act; the frames it changes most were looked at with and without it. A few solid striped surfaces (grilles, shutters) are smoothed too.
* **On a fabricated level** (`tests/test_sonic_widescreen.py`, no game data): every word beside the picture at four ratios, the scenes, every row and value of the menu, the warp, the spin dash, the saved state, rumble and the manifest.

**This is not a natural-play claim.** Not tested: a play-through from start to end, a physical display, gamepad or rumble motor, Windows and macOS.

## Limitations

- With Dither Blending the viewer leaves the outermost column of the original picture unblended: in front of a wide striped waterfall a one-pixel line can show where the original picture begins or ends.
- Objects appear by the game's own rules. The image delta widens them for 16:9; at 21:9 and 32:9 some still appear or vanish inside the wide margins.
- Screens the game draws once and never scrolls (logos, results, the continue screen) have their plain border colour or wallpaper beside them, not new scenery.
- The credits are white on black: there is nothing beside them.
