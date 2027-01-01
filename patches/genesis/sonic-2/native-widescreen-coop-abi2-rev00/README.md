# Sonic the Hedgehog 2 (Genesis): Widescreen + Two Players Apart

> The [widescreen mod](../native-widescreen-abi2-rev00/README.md) for World REV00, and a second player who can go their own way: Tails no longer vanishes when he leaves Sonic's picture. **Each player has a camera and a picture of their own**, online or on one screen. Alone it plays as the widescreen mod does.

**Status: version 0.4.0, experimental, not published.** It needs a segarecomp build with native ABI 2 minor 10, newer than v0.13.0.

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below. A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 10). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` (the widescreen provider with two more menu rows), `src/coop.h` (the second player's rules and picture), `src/backdrop.h` (the backdrop for the second camera), `src/two_views.asm` and `edits/two_views.edits` (the world loaded around two cameras, and the widescreen package's image changes), `src/deluxe.h` and `src/canvas.h` (the widescreen package's, byte for byte) |
| Recompilation map | [`maps/genesis/sonic-2`](../../../../maps/genesis/sonic-2/README.md): recommended |

| Original image | SHA-256 |
|---|---|
| World REV00 | `07329f4561044a504923eb0742894485c61fc42ebb0891eebff247ca2e086d61` |

You must supply the original image yourself. No game data is in this repository: no ROM bytes, maps, graphics, tables, disassembly or traces.

```sh
segarecomp mod check patches/genesis/sonic-2/native-widescreen-coop-abi2-rev00
segarecomp mod build patches/genesis/sonic-2/native-widescreen-coop-abi2-rev00 --out sonic2-widescreen-coop.segapatch --cc cc --sdk-dir <product>/platforms
```

Use it **instead of** the widescreen package, not beside it: both change the same places.

## Two players

Start a normal game with Sonic and Tails. From the first button of controller 2 in an act, Tails is the second player's.

| How you play | What is shown |
|---|---|
| Online | each player has their own picture in widescreen, and the other's small (4:3) in the corner |
| One screen | two widescreen pictures, one above the other, from the first button of controller 2 on and from the start of each later act |
| One screen, in a window of 8:3 or wider | two widescreen pictures side by side |
| One screen, with widescreen off | two 4:3 pictures side by side |

**Video & Display > Other Player** chooses one of these yourself, small, or hidden. Side by side in a 16:9 window both pictures are 4:3; the status displays are complete. An arrow in the second player's picture points to Sonic.

**Sky Chase, Wing Fortress and Death Egg.** The game leaves Tails out of these. Online he is there from the start; on one screen he joins with the first button of controller 2. Alone they are as they were. In Sky Chase and at both ends of
Wing Fortress you see two of him, because the game has its own one fly the plane. In Death Egg the second player cannot run far ahead of Sonic, as the fights follow Sonic's camera.

**JOIN VIEW** in the pause menu, **off by default**, makes one picture of the two on one screen when the players meet near its middle, and two again when one leaves it. The change is a plain cut. Online it does nothing.

**Bosses.** When one begins, or an act ends, and Tails is outside, he comes flying in beside Sonic.

**OWN SCREENS** in the pause menu (on by default) turns all of this off: Tails follows as in the original game. Everything else in the menu is described in the [widescreen mod's page](../native-widescreen-abi2-rev00/README.md).

## How it works

- The widescreen part is that of the widescreen package 0.2.1: sprites that come round to the wrong side of the picture are left out, and Death Egg's first doors stay shut and its last room stays inside its walls, here for each camera.
- The game loads its objects from left of the left camera to right of the right one, builds a second list of sprites for the second camera, and keeps the second player's rings as its split screen does.
- The second player's backdrop scrolls for their own camera in each act, and under water their picture has the colours under water from its own surface down.
- What lies between the two and out of reach of both stands still.
- While two play, the mod asks for a processor at 140 % of the console's speed, because two places to run are more than the original one finishes in a frame in the busy acts. Online both computers do so at the same frame. With one player it is the console's own.
- The second picture is drawn from the act in work memory, the second sprite list and the game's own tiles and colours. On one screen the first player's is made the same way, so that both halves have their objects equally far to the sides.
- When the console does not finish a picture in time it shows the last one again. The mod does the same: it keeps the memory of the last finished picture, and no half-built one is shown.
- While the second controller is not used the provider writes nothing to the game. The few tests that were added are paid for by a shorter sprite routine.

## What was checked

On the real image, on one Linux computer, played by a simple script and without a display:

* **Alone, against the widescreen mod**, both with the same buttons, picture by picture and byte by byte: about 900 to 1,500 frames of each of the 20 acts at 16:9. The game's state stayed the same apart from single bytes that one of the two
  had written a moment earlier, and apart from Chemical Plant's tower in front of the level, which has other columns on purpose: it no longer appears in the middle of the margin. In the pictures, the backdrops of Aquatic Ruin, Chemical Plant
  and Metropolis no longer have a strip missing at the left, and the viewer's own notices differ.
* **The first player's picture on one screen against the game's own**, 77 pictures in each of 12 acts: the same in 65 to 77 of them in ten acts. In Aquatic Ruin 51 were the same and the rest differed by a few hundred pixels at the water.
  In Emerald Hill 2 the game's own picture has a wrong last line that this one does not have. Other differences are sprites that the console leaves out at its limits.
* **The second player's picture against the picture the game itself makes at that place**: the same, or nearly, in every zone. In Metropolis small differences remain in motion.
* **Every boss, with Tails left at the start of the act.** He came flying in each time. Emerald Hill 2 and Casino Night 2 went on through the capsule and the results to the next zone, Wing Fortress through the flight to the ship and on to Death
  Egg, and Death Egg through both fights to the ending. A script carried Sonic to the boss and won, so this is no play-through.
* **Two programs online** with about 100 ms there and back: Sky Chase, Wing Fortress and Death Egg, with lives lost and a game over. The two never differed.
* **The layouts** at 16:9 and 32:9.
* **Frames that the console skips**: in a recording of Emerald Hill 2 with both players apart, no picture on or after one of them showed a half-built scene. Before 0.3.0 that was seen as flicker.
* **Frames the game skips because it is not done**, both players running apart, for 15 to 22 seconds of each act in 17 acts on one screen: none in any of them. Before 0.4.0 it was up to 31 % (Aquatic Ruin 2), 27 % (Metropolis 2), 25 % (Chemical Plant 2)
  and 12 % (Casino Night 1). Online, in Chemical Plant 2 and Aquatic Ruin 2 with about 110 ms there and back: none after the start; before, about one picture in three was a repeated one. The fights of Emerald Hill 2, Wing Fortress and Death Egg run through to
  the results and the ending at the faster speed.
* On a fabricated level (`tests/test_sonic_widescreen.py`, no game data): all tests of the widescreen package, the same output as that package with one player, the second camera and its picture against the level's own words, sprites in the margins,
  the colours under water, and Tails joining, flying in and staying near.

Not tested: a play-through by people, the internet, a physical display or gamepad, Windows and macOS.

## Limitations

- World REV00 only. The places differ in REV01.
- **Wide pictures on one screen** go on for 128 pixels beside the 4:3 picture, as far as the game builds its objects then. What a wider window has beside that is black, so nothing appears in the middle of a picture. In a 16:9 window that is so with
  one picture above the other.
- **Objects online and alone** are built up to 64 pixels beside the 4:3 picture, as in the widescreen mod. At 16:9 that is enough; at 21:9 and 32:9 they appear and vanish inside the picture.
- Some effects still follow the first camera: for example waterfalls in the distance, and Hill Top's clouds and lava.
- With very many objects between the players the game's list can fill up; the rest is loaded later.
- Rings, score, time and lives are shared.
