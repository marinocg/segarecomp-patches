# After Burner Complete (Japan, USA): recompilation map

An **experimental** [recompilation map](../../../docs/32x-recompilation-maps.md) for segarecomp. It names where the code of the 68000, both SH-2 and the sound processor lies in your own cartridge image; it contains no part of the game.

| | |
|---|---|
| Cartridge | 32X, Japan, USA, product MK-84507; also sold as After Burner (Japan), the same cartridge |
| Size | 2097152 bytes |
| SHA-256 of the image | `5225e4a73a893bd40579b6fedd6f50fe294b06be23b8ab928024498ed6f633f3` |
| Map | [`japan-usa.map.json`](japan-usa.map.json) |

**Needs a segarecomp build with 32X support** (`segarecomp 32x`, product ADR 0421). No 32X boot ROM is needed.

## How far it gets

The title, and flights through the first stages to the refuelling between them, with automatic input. Sessions of 12,000 frames with random input, and one of 24,000 frames without any input, ran without a stop.

## Limits

* Tested with automatic input only, not by a person playing through. Later parts of the game were not seen.
* The map was made from recorded runs and from following the code from there. Code that neither found stops the program with its address; please report it.
* The sound was not listened to. Neither pictures nor sound were compared with an emulator reference or a console.

## Use it

Add the cartridge to the segarecomp launcher and prepare it: the map is found by itself. By hand: `segarecomp 32x build --rom <cartridge> --map japan-usa.map.json --output out --runtime-dir <runtime> --cc cc`.
