# Golden Axe III (Japan, English): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, Japan, English, product 00004093-00, 1 MiB |
| Cartridge SHA-256 | `bee1df2f62794c14eedbf8bd0a61da5d9944c0a8e01807fdd3cad812e02638c7` |
| Map | [`japan-en.map.json`](japan-en.map.json): 1,958 code starts |

It is independent of the [widescreen patch](../../../patches/genesis/golden-axe-3/widescreen/README.md): use the map, the patch, both or neither.

## What it saves

| Build | Generated C | Program |
|---|---|---|
| Compatibility | 265.6 MB | 58.0 MB |
| **Map** | **37.4 MB** | **11.4 MB** |

7.1 times less C and a 5.1 times smaller program. Both contain the widescreen patch and the small tool that drove the measurements. Build times were not compared.

## How it was made and checked

* The code starts were found by analysis of the image: the tables, pointers and registers the game jumps through, also those in code that only play reaches.
* Recorded play adds the addresses the running game jumps to: 40 recordings over all 13 places of both routes with one and two players, the title, the menus, the story and the ending, with 1,122 different addresses.
* With the finished map and the patch, every place was then played by a script again, with one and with two players: 18 runs of 8,000 to 45,000 frames, one of them through both last fights to the end of the credits. None stopped. An earlier map had stopped in the ending; the tool that writes the map was corrected, and the ending was played again.
* At 4:3 the map build draws what the Compatibility build draws: 26,490 frames over all places, compared pixel for pixel, without one difference.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp build --rom <image> --recompilation-map japan-en.map.json --output out --runtime-dir <runtime> --cc cc`, or with the patch `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map japan-en.map.json ...`.
