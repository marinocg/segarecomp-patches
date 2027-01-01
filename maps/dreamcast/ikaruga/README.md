# Ikaruga (Japan): recompilation map

An **experimental** [recompilation map](../../../docs/dreamcast-recompilation-maps.md) for segarecomp. It names what of your own disc is code for the SH-4 and for the sound processor; it contains no part of the game.

| | |
|---|---|
| Disc | Dreamcast GD-ROM, Japan, T-38706M, V1.002, 2002-07-15 |
| Identity (boot header and boot program) | `7e3e6f897ea0e3f092832a8aea2233de91df3e2ec13511941946d98828624abd` |
| Boot program | `/1ST_READ.BIN;1`, 1027892 bytes, SHA-256 `b3c9a2b98a4893a9de9436618c4bdeea3edaa9d774714ff05f8f47942ed855de` |
| Sound driver | `/MANATEE.DRV;1`, 36960 bytes, SHA-256 `8c4a4d3b2b91fcd961e3b4e50c58084cadad6e4cd434bf17492280e56e39c4d1` |
| Map | [`japan.map.json`](japan.map.json) |

`segarecomp dreamcast map-new --disc game.chd` prints the identity of your disc.

## How far it gets

Chapter 1 to its middle; the title, game modes, pause menu, game over, continue, ranking, tutorial, configuration (the turned screen included), appendix and the demonstration. Thirteen sessions with scripted and random input, 167,000 fields together (about 46 minutes), ran without a stop.

## Limits

* Later chapters were not seen.
* Without any button the game stays at its first screen, a logo.
* Experimental: needs a segarecomp build that has Dreamcast in the launcher, or `segarecomp dreamcast`. There is no memory card yet, so the game forgets its progress.
* Tested with automatic input only, not by a person playing. Code that the sessions did not reach stops the program with its address; please report it.
* Music and effects play from the game's own sound driver. Neither pictures nor sound were compared with a console.
* No memory card: nothing is saved.

## Use it

`segarecomp dreamcast build --disc game.chd --map japan.map.json --output out --runtime-dir <runtime> --cc cc`, then `out/program game.chd --instruction-budget 20000000000 --fields 3600 --sound out.wav`. No firmware image is needed.
