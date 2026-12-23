# Sonic 3 & Knuckles (Genesis, lock-on): Widescreen

> One schema 3 / native ABI 2 mod for the 4 MiB Sonic & Knuckles + Sonic 3 lock-on composite. **Widescreen up to 32:9 in every act of both halves, the Blue Spheres, the three bonus stages, competition, the title, the cutscenes, the ending and the credits**, a pause menu with every shield plus Super and Hyper, and a stage select. With the default options no guest memory is written by the provider.

**Status: candidate (version 0.3.0), not approved for release selection.** Its earlier version 0.2.0 is recorded in [`package.json`](package.json). The published widescreen package for this game is still the ABI 1 one, [`native-widescreen`](../native-widescreen/README.md).

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below. A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 7), an exact-frame provider (`frame.vdp`). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `bps/game.bps` (the image delta of the published ABI 1 package, unchanged: the game starts and draws its objects beside the old picture too), `src/provider.c`, `src/deluxe.h` (shared by the Sonic packages, byte for byte), `src/canvas.h` (the drawn margins of the special stage, shared by Sonic 2 and Sonic 3 & Knuckles) |
| Guest memory | reads: the game mode, the level, the scroll, the player, the counters, the Blue Spheres board, and 1,016 bytes of the cartridge (how what lies on that board is put together). **Writes only what the player chooses in the menu or on the title** |
| Geometry claim | `aspect_max = 32:9`; scenes `level`, `demo`, `bonus-stage`, `special-stage`, `competition`, `title`, `screen` |
| Launcher defaults | `[presentation]`: Enhanced Widescreen, side style Comfort, Dither Blending `lines` (checkerboard and stripes) |
| Recompilation map | [`maps/genesis/sonic-3-and-knuckles`](../../../../maps/genesis/sonic-3-and-knuckles/README.md): recommended, the build is several times smaller and faster |

| Original image | SHA-256 | After the image delta |
|---|---|---|
| lock-on composite (4 MiB) | `fba0677fde9f76df93f3e98d6310d8af68b9847bde16e253d73cd4dd8134ed23` | `8d31e8b6288f0f35304daaa33a8ea7431b514e4cf2f34993594a21b3d44e7c43` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly, traces or screenshots.

```sh
segarecomp mod check patches/genesis/sonic-3-and-knuckles/native-widescreen-abi2
segarecomp mod build patches/genesis/sonic-3-and-knuckles/native-widescreen-abi2 --out sonic3k-widescreen.segapatch --cc cc --sdk-dir <product>/platforms
segarecomp mod install sonic3k-widescreen.segapatch --rom <image> --library <dir> --approve <package identity>
```

This image is a lock-on cartridge: the launcher declares that by itself, a command-line build passes `--mapper lock_on`. A **Compatibility** build of this 4 MiB image needs a large compiler stack (`ulimit -s unlimited` in the shell that builds); with the recompilation map the default stack is enough.

The Patched variant opens in Enhanced Widescreen. Choose **16:9** (or 2:1, 21:9, 32:9) in the viewer's widescreen setting.

## How it works

**The level beside the picture.** The running game keeps the whole act in its work memory. For every frame the provider finds out where in that act each line of the picture lies, checks the answer against the cells the console really shows, and fills the columns beside the picture from there: the ground, and each band of the background at its own speed. Nothing is stored in the package and nothing is invented; a line the act does not explain is left to the console's own plane.

**The ends of an act.** Near the first and the last camera position the picture moves sideways inside the view, slowly and only as the camera moves, so that a wide screen does not look past the edge of the world. In the middle of an act it is centred.

**Blue Spheres.** The game draws the globe as finished pictures 320 pixels wide. The package works out the same globe from the player's place and direction and draws the rest of it: the fields go on to the horizon, with the spheres, bumpers and rings that really lie there on the game's board, and the sky with its stars above. While the player turns the globe turns with the picture. Nothing is mirrored or repeated.

**Death Egg and the last boss.** Their background is one picture exactly as wide as the original screen. The machinery goes on mirrored, the planet's horizon goes on falling as it does at the picture's edge, and the floor of the last boss, which the boss tears down behind it, goes on ahead of the player.

**Bonus stages, competition, menus.** The gumball machine, the glowing orbs and the slot machine are extended from their own maps, both halves of the competition screen as well. The wallpaper of the menus goes on; data select keeps its three slots in the middle.

**Pause menu.** Start pauses the game as always; once the game's own pause flag is set a menu opens over the picture. While it is open the game receives no button. Up and Down choose a row, Left and Right change a value, A or C confirms, B or Start resumes with the game's own Start press.

| Option | Values | Effect |
|---|---|---|
| RESUME | | resume the game |
| HUD | WIDE (default), CLASSIC, OFF | score, time, rings and lives in the corner of the view, in their original place, or hidden |
| RUMBLE | ON (default), OFF | a hit, a lost life, a new life, a shield, a spring or cannon, the spin dash winding up and letting go, and turning Super |
| MONITOR | FIRE SHIELD, LIGHTNING, BUBBLE, SPEED SHOES, STARS, 50 RINGS, 1 UP, GO SUPER, GO HYPER | A gives what the monitor would have held. GO SUPER and GO HYPER give the emeralds and 50 rings: jump, then press jump again in the air. **Changes gameplay** |
| INFINITE LIVES | OFF (default), ON | a lost life is given back. **Changes gameplay** |
| INVINCIBLE | OFF (default), ON | badniks and spikes do no harm; falling, drowning and being crushed still count. **Changes gameplay** |
| WARP TO | all acts in play order, LAVA REEF BOSS, BLUE SPHERES, GUMBALLS, GLOWING ORBS, SLOT MACHINE | A goes there at once. The Blue Spheres and the bonus stages lead back to the place the player left, as a big ring or a star post does. **Changes gameplay** |

**Stage select.** On the title, **A** opens the game's own hidden level select (a small sign says so). Without that press the title behaves as always.

The options are mod state: save states, rewind and replay carry them, and a reset restores the defaults.

## Suggested enhancements

They belong to the player (viewer, Video & Display, **Enhancements**) and need a build that has them. The package turns on **Dither Blending** (Checkerboard + Lines) through `[presentation]`; the others start off.

| Enhancement | Suggested | What it does here |
|---|---|---|
| Dither Blending | Checkerboard + Lines (on by default) | the striped waterfalls of Hydrocity, the water of Launch Base, the striped shadows of Sandopolis and the dotted skies and clouds become smooth or translucent; the waterfalls of Angel Island only in part |
| Smooth Motion (FPS) | your display's rate | scrolling and sprites between two game frames |
| 3D Volume | Light | the ground stands out from the parallax background |
| Stereo 3D | off | needs coloured glasses |

## What was checked

* **On the real image**, with the SDL3 viewer and no display: every act of both halves, Hidden Palace, the Lava Reef boss, the Death Egg's last boss, the Doomsday, the Blue Spheres, the three bonus stages, three of the five competition courses, the title, data select, the competition menus, the level select, the continue screen, the special-stage results, the ending and the start of the credits. A private explorer entered each of them and moved through it, and the pictures were looked at by eye, not measured frame by frame. No run of the final version stopped, and the provider was never switched off.
* **Every option** was used in the running game and its result looked at.
* 16:9 was looked at everywhere; 2:1, 21:9 and 32:9 in a sample (the first act, the Blue Spheres, the title, the last boss, the ending).
* The Blue Spheres ran in all eight stages with random play, two of them watched to the emerald (their end was set off early).
* **Dither Blending**: the viewer's own filter was run on frames of every act; the frames it changes most were looked at with and without it. A few solid striped surfaces (grilles, shutters) are smoothed too.
* **On a fabricated level** (`tests/test_sonic_widescreen.py`, no game data): every word beside the picture at four ratios, the drawn margins of the special stage against plain geometry, the scenes, every row and value of the menu, the warp, the saved state, rumble and the manifest.

**This is not a natural-play claim.** Not tested: a play-through from start to end, a physical display, gamepad or rumble motor, Windows and macOS.

## Limitations

- With Dither Blending the viewer leaves the outermost column of the original picture unblended: in front of a wide striped waterfall a one-pixel line can show where the original picture begins or ends.
- Objects appear by the game's own rules. The image delta widens them for 16:9; at 21:9 and 32:9 some still appear or vanish inside the wide margins.
- Screens the game draws once and never scrolls (logos, results, the continue screen) have their plain border colour or wallpaper beside them, not new scenery.
- The spheres, bumpers and rings beside the picture are drawn from the board, without the sparkle of a ring being taken.
- Data select shows its wallpaper in the picture only.
- The credits were followed for about three minutes, not to their end.
