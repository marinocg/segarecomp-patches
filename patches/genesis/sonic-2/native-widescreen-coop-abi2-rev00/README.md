# Sonic the Hedgehog 2 (Genesis): Widescreen + Two Players Apart

> The [widescreen mod](../native-widescreen-abi2-rev00/README.md) for World REV00, and a second player who can go their own way: Tails no longer vanishes when he leaves Sonic's picture. **Each player has a camera and a picture of their own**, online or on one screen. Alone it plays as the widescreen mod does.

**Status: version 0.1.0, experimental, not published.** It needs a segarecomp build with native ABI 2 minor 10, newer than v0.13.0.

| | |
|---|---|
| Platform | Sega Genesis / Mega Drive |
| Revision | the one image below. A title, region or file name is never an identity |
| Package schema / ABI | schema 3, native ABI 2 (minor 10). Trusted native C11 source: executable, **not sandboxed**. The user approves this exact package identity |
| Sources | `src/provider.c` (the widescreen provider with one more menu row), `src/coop.h` (the second player's rules and picture), `src/two_views.asm` and `edits/two_views.edits` (the world loaded around two cameras, and the widescreen package's image changes), `src/deluxe.h` and `src/canvas.h` (the widescreen package's, byte for byte) |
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
| One screen, apart | two 4:3 pictures side by side |

**Video & Display > Other Player** chooses small, side by side or hidden instead. An arrow in the second player's picture points to Sonic.

**OWN SCREENS** in the pause menu (on by default) turns all of this off: Tails follows as in the original game. Everything else in the menu is described in the [widescreen mod's page](../native-widescreen-abi2-rev00/README.md).

## How it works

- The game loads its objects from left of the left camera to right of the right one, builds a second list of sprites for the second camera, and keeps the second player's rings as its split screen does.
- What lies between the two and out of reach of both stands still. Without that the console falls to 30 frames a second.
- The second picture is drawn from the act in work memory, the second sprite list and the game's own tiles and colours.
- While the second controller is not used the provider writes nothing to the game, and the added code costs a few tests a frame.

## What was checked

On the real image, on one Linux computer, played by a simple script and without a display:

* **Alone, against the widescreen mod**, both with the same buttons, picture by picture and byte by byte: 1,000 to 1,300 frames of each of the 20 acts at 16:9, the special stage, the title and the demos. The game's state was the same throughout. The pictures too, apart from the new menu row, the viewer's own notices, and a few frames in which up to 22 pixels of a single line differed (a colour change in the middle of the picture, a moment earlier or later). The work for a frame was the same within the noise of the measurement.
* **Two on one screen**: the first 10 seconds or so of the acts, looked at in samples. In the short Sky Chase, Wing Fortress and Death Egg samples there was one picture only.
* **Two programs online** with about 100 ms there and back: Emerald Hill 1 for about 20 seconds at 16:9, 21:9 and 32:9. The two never differed.
* Turning OWN SCREENS off and on in the middle of an act.
* On a fabricated level (`tests/test_sonic_widescreen.py`, no game data): all tests of the widescreen package, the same output as that package with one player, the second camera, and the second picture against the level's own words.

Not tested: a play-through, the end of an act, bosses with two players apart, the internet, a physical display or gamepad, Windows and macOS.

## Limitations

- World REV00 only. The places differ in REV01.
- The second player's backdrop is the first player's; only in Emerald Hill does it move for the second. Under water the colours are the first player's.
- At 21:9 and 32:9 objects appear and vanish inside the second player's wide margins, as in the widescreen mod.
- Some objects ask for the first camera themselves (a few projectiles and platforms).
- With very many objects between the players the game's list can fill up; the rest is loaded later.
- Rings, score, time and lives are shared.
- Online with **side by side** chosen, both pictures are 4:3 and the second one's status display is cut at the left.
