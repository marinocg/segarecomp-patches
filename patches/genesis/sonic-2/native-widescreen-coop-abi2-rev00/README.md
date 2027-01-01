# Sonic the Hedgehog 2 (Genesis): Widescreen + Two Players Apart

> The [widescreen mod](../native-widescreen-abi2-rev00/README.md) for World REV00, and a second player who can go their own way: Tails no longer vanishes when he leaves Sonic's picture. **Each player has a camera and a picture of their own**, online or on one screen. Alone it plays as the widescreen mod does.

**Status: version 0.2.0, experimental, not published.** It needs a segarecomp build with native ABI 2 minor 10, newer than v0.13.0.

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below. A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 10). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` (the widescreen provider with one more menu row), `src/coop.h` (the second player's rules and picture), `src/backdrop.h` (the backdrop for the second camera), `src/two_views.asm` and `edits/two_views.edits` (the world loaded around two cameras, and the widescreen package's image changes), `src/deluxe.h` and `src/canvas.h` (the widescreen package's, byte for byte) |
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
| One screen, both in the picture | one picture in widescreen |
| One screen, apart | two widescreen pictures, one above the other |
| One screen, apart, in a window of 8:3 or wider | two widescreen pictures side by side |
| One screen, apart, with widescreen off | two 4:3 pictures side by side |

**Video & Display > Other Player** chooses one of these yourself, small, or hidden. Side by side in a 16:9 window both pictures are 4:3; the status displays are complete. An arrow in the second player's picture points to Sonic.

**Sky Chase, Wing Fortress and Death Egg.** The game leaves Tails out of these. Online he is there from the start; on one screen he joins with the first button of controller 2. Alone they are as they were. In Sky Chase and at both ends of
Wing Fortress you see two of him, because the game has its own one fly the plane. In Death Egg the second player cannot run far ahead of Sonic, as the fights follow Sonic's camera.

**Bosses.** When one begins, or an act ends, and Tails is outside, he comes flying in beside Sonic.

**OWN SCREENS** in the pause menu (on by default) turns all of this off: Tails follows as in the original game. Everything else in the menu is described in the [widescreen mod's page](../native-widescreen-abi2-rev00/README.md).

## How it works

- The game loads its objects from left of the left camera to right of the right one, builds a second list of sprites for the second camera, and keeps the second player's rings as its split screen does.
- The second player's backdrop scrolls for their own camera in each act, and under water their picture has the colours under water from its own surface down.
- What lies between the two and out of reach of both stands still. Without that the console falls to 30 frames a second.
- The second picture is drawn from the act in work memory, the second sprite list and the game's own tiles and colours.
- While the second controller is not used the provider writes nothing to the game. The few tests that were added are paid for by a shorter sprite routine.

## What was checked

On the real image, on one Linux computer, played by a simple script and without a display:

* **Alone, against the widescreen mod**, both with the same buttons, picture by picture and byte by byte: about 1,000 to 1,500 frames of each of the 20 acts at 16:9. The game's state stayed the same in all of them, apart from single bytes that
  one of the two had written a moment earlier and that were equal again one or two frames later. The pictures too, apart from a few frames of the viewer's own notices.
* **The second player's picture against the picture the game itself makes at that place**: the same, or nearly, in every zone. In Metropolis small differences remain in motion.
* **Every boss, with Tails left at the start of the act.** He came flying in each time. Emerald Hill 2 and Casino Night 2 went on through the capsule and the results to the next zone, Wing Fortress through the flight to the ship and on to Death
  Egg, and Death Egg through both fights to the ending. A script carried Sonic to the boss and won, so this is no play-through.
* **Two programs online** with about 100 ms there and back: Sky Chase, Wing Fortress and Death Egg, with lives lost and a game over. The two never differed.
* **The layouts** at 16:9 and 32:9.
* On a fabricated level (`tests/test_sonic_widescreen.py`, no game data): all tests of the widescreen package, the same output as that package with one player, the second camera and its picture against the level's own words, sprites in the margins,
  the colours under water, and Tails joining, flying in and staying near.

Not tested: a play-through by people, the internet, a physical display or gamepad, Windows and macOS.

## Limitations

- World REV00 only. The places differ in REV01.
- **Objects in wide margins.** The game builds them up to 64 pixels beside the first player's 4:3 picture, as in the widescreen mod, and up to 128 beside the second player's. Further out they appear and vanish inside the picture. At 16:9 that
  is not seen; it is at 21:9 and 32:9, and so also in two pictures one above the other.
- Some effects still follow the first camera: for example waterfalls in the distance, and Hill Top's clouds and lava.
- Far apart in a busy act the console has two places to run, and the game skips frames: about 1 in 10 in Casino Night 1 and 1 in 20 in Chemical Plant 1 and Aquatic Ruin 1 as measured, none in Emerald Hill 1, Hill Top 1,
  Oil Ocean 1 and Metropolis 1. One player loses none by it.
- With very many objects between the players the game's list can fill up; the rest is loaded later.
- Rings, score, time and lives are shared.
