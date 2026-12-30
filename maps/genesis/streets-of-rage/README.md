# Streets of Rage (World): recompilation map

An **experimental** [recompilation map](../../../docs/genesis-recompilation-maps.md) for segarecomp. It lists where the game's code starts in your own cartridge image; it contains no part of the game, and it changes nothing in it.

| | |
|---|---|
| Cartridge | Genesis / Mega Drive, World, product MK 00001019-00, 512 KiB |
| Cartridge SHA-256 | `dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0` |
| Map | [`world.map.json`](world.map.json): 1,726 code starts |
| Console regions | USA and Japan, both NTSC. The same cartridge shows STREETS OF RAGE on one and BARE KNUCKLE on the other |

It is independent of the [widescreen patch](../../../patches/genesis/streets-of-rage/widescreen/README.md): use the map, the patch, both or neither.

## What it saves

| Build | Generated C | Program |
|---|---|---|
| Compatibility | 158.6 MB | 33.2 MB |
| **Map, with the patch** | **37.6 MB** | **9.8 MB** |

4.2 times less C and a 3.4 times smaller program, although the second build contains the patch as well. Both contain the small tool that drove the measurements. Build times were not compared. The table was measured with the first version of this map; this version adds about 0.3 MB of C and 0.1 MB of program.

## How it was made and checked

* The code starts were found by analysis of the image: the tables, pointers and registers the game jumps through, also those in code that only play reaches.
* Recorded play adds the addresses the running game jumps to: 84 recordings over all rounds with one and two players, the title, the menus and the story, with 17,799 different addresses.
* With the finished map and the patch, every round was then played by a script three more times, once with one player and twice with two: 24 runs of 9,000 to 12,000 frames. None stopped. An earlier map did stop once, in Round 3 with two players; the code starts it lacked, and the others of the same tables, are in this one.
* At 4:3 the map build draws what the Compatibility build draws: pictures from the start of each round, compared pixel for pixel, without one difference.

## Second version: Japanese title, Mr. X and the endings

The first version left out code, and a program built from it stopped at these places:

* on a **Japanese** console, at the BARE KNUCKLE title logo;
* in Round 8, when Mr. X appears to make his offer (seen on a US console; the Japanese one uses the same code);
* in the staff roll (seen on a US console; the same code again).

This version has every code start of the first and the ones that were missing, 533 instructions more in all. A second search of the same tables finds nothing further. It was checked by script on both consoles, USA and Japan, and no program stopped:

* opening story, title, demo and high scores: the same pictures as the Compatibility build (42 compared for USA, 48 for Japan);
* every round played by the script for 8,200 frames, Round 8 also for 20,000;
* the rounds in order, each one cleared by the tool, Round 8 on through the name entry and the staff roll; the staff roll separately, back to the SEGA logo;
* the talk with Mr. X, with both answers: yes sends the player back to Round 6, no starts the fight. The tool started this scene;
* the bad ending, started by the tool;
* the widescreen patch 0.2.0 with this map: title and Round 1.

## Limits

* Nobody has played the game from start to finish with it. Code that only a rare situation reaches may be missing: the program then stops with a named reason, and the launcher starts the game again in Compatibility.
* The second version was checked with one player. The scene in which two players give Mr. X different answers was not run.
* A European (PAL) console was not checked.
* For this exact image only. An image that another tool has already patched is another cartridge, and this map is refused for it.

## Use it

Prepare the game in **Optimized** in the segarecomp launcher: the map is found by itself. By hand: `segarecomp build --rom <image> --recompilation-map world.map.json --output out --runtime-dir <runtime> --cc cc`, or with the patch `segarecomp mod set build <patch>.segapatch --rom <image> --recompilation-map world.map.json ...`.
