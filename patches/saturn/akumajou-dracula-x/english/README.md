# Akumajou Dracula X (Saturn): English text

> Dialogue, menus, items, enemies, the encyclopedia and the save screens in English. The voices stay Japanese. Works together with [widescreen](../widescreen-hud/README.md).

**Status: version 0.1.0, not released yet. It needs a segarecomp newer than v0.14.0. Once it is in a patches release, the launcher offers it on the game's Mods tab and on the Mods page.**

| | |
|---|---|
| Platform | Sega Saturn |
| Copy | Akumajou Dracula X: Gekka no Yasoukyoku (Japan), T-9527G: data track `1902b428c12b7cc2b095a05667d6f546f742340eff7ef726fa348f833d972c43` |
| BIOS | 1.00 (Japan), the one the [recompilation map](../../../../maps/saturn/akumajou-dracula-x/README.md) needs |
| Package | schema 3, 115 edits of files on the disc. No script, no native code, no capabilities |

## Use it

In the launcher, open the game's **Mods** tab, install this mod and **Dracula X: widescreen with the status display at the edges**, and turn both on. Each also works alone. By hand:

```sh
segarecomp mod pack patches/saturn/akumajou-dracula-x/english --out dracula-x-english.segapatch
segarecomp mod pack patches/saturn/akumajou-dracula-x/widescreen-hud --out dracula-x-wide-hud.segapatch
segarecomp saturn build --disc <disc> --firmware <bios> --map maps/saturn/akumajou-dracula-x/bios-1.00-j.map.json --output out --runtime-dir <runtime> --cc cc \
  --mod-package dracula-x-english.segapatch --mod-identity <identity> --mod-package dracula-x-wide-hud.segapatch --mod-identity <identity>
```

`mod pack` prints each identity. Your disc image is only read: the edits go into the copy inside the game's build folder.

## What is in English

* **All dialogue**, in step with the voices, and the names over the portraits.
* **Menus**: the pages of the menu, the settings, the button page, the relics and skills with their descriptions.
* **Names and descriptions** of weapons, armour, items, spells, familiars and enemies, and the encyclopedia of the library.
* **Messages** during play, the library's shop, and the title's screens for saved games.

The English text was written for this package, from the Japanese. It is not the text of any released English version, so some names may differ from the ones you know.

## What stays Japanese

* The voices.
* The logo on the title screen and the title card of the prologue.
* The letters you can choose when you enter a name.

## Tested

With automatic input: the title and its save screens, Richter's prologue with its dialogue, the way to the castle, Alucard's first rooms, and the pages for equipment, skills, relics, system, buttons and window colour; also in one program with the widescreen package.
Later scenes, the library and the encyclopedia were only looked at as drawn pages, not seen during play. Cape lining, cape colour, time attack and the page of the familiars open later in the game and were not seen either. Nobody has played through yet: if a line is cut off or
sounds wrong, please open an issue.

## Changing the text

The texts are plain files in [`text/`](text), and the font is one too. After a change, make the edits again from your own disc:

```sh
python3 scripts/gen_dracula_x_english.py --disc <disc.cue>
```

The script says which line is too wide or has no room. Its head explains how the game keeps its words.
