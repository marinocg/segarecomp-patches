# Namco Museum (USA): recompilation map

An **experimental** [recompilation map](../../../docs/dreamcast-recompilation-maps.md) for segarecomp. It names what of your own disc is code for the SH-4 and for the sound processor; it contains no part of the game.

| | |
|---|---|
| Disc | Dreamcast GD-ROM, USA, T-1403N, V1.010, 2000-06-23 |
| Identity (boot header and boot program) | `158f13deb1ebf10161a1a633babce38b9c776b39acb4ba8f53ac48c0e30f0cbd` |
| Boot program | `/1ST_READ.BIN;1`, 1697028 bytes, SHA-256 `3c3313cad72ba35c5b1142a8a35ee0dd5b3c5279a125b1211b4fb78b937ed654` |
| Sound driver | `/MANATEE.DRV;1`, 33568 bytes, SHA-256 `12c461d78bcf70e73dccb309979fbf2aa8534112270384fb45b0a0d1b8e85afc` |
| Map | [`usa.map.json`](usa.map.json) |

`segarecomp dreamcast map-new --disc game.chd` prints the identity of your disc.

## How far it gets

All six games in play (Pac-Man, Ms. Pac-Man, Galaga, Galaxian, Pole Position, Dig Dug), the menus, options and pause menu. Nine sessions with scripted and random input, 120,000 fields together (about 33 minutes), ran without a stop.

## Limits

* Random input does not get past the first rounds of the games.
* Experimental: needs a segarecomp build that has Dreamcast in the launcher, or `segarecomp dreamcast`. There is no memory card yet, so the game forgets its progress.
* Tested with automatic input only, not by a person playing. Code that the sessions did not reach stops the program with its address; please report it.
* Music and effects play from the game's own sound driver. Neither pictures nor sound were compared with a console.
* No memory card: nothing is saved.

## Use it

`segarecomp dreamcast build --disc game.chd --map usa.map.json --output out --runtime-dir <runtime> --cc cc`, then `out/program game.chd --instruction-budget 20000000000 --fields 3600 --sound out.wav`. No firmware image is needed.
