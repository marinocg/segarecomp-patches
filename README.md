# segarecomp Patches

Game-specific widescreen patches for [segarecomp](https://github.com/marinocg/segarecomp), the experimental static recompiler and launcher for Sega console software.

This repository holds the reviewed **source, metadata and documentation** of each patch. The installable `.segapatch` files are published as [GitHub Release](https://github.com/marinocg/segarecomp-patches/releases) assets. **No game images are included, and you need your own legally obtained copy of each game.**

## What is segarecomp?

segarecomp translates a supported Sega game ahead of time into portable C11 and compiles it, together with a native implementation of the console hardware, into a program for your computer. An **emulator** interprets (or JIT-compiles) the original CPU instructions while the game runs. A **static recompiler** does that translation once, before running, so the generated program contains no interpreter and no runtime opcode decoder. This is an experimental project and not a general replacement for an emulator.

## What is a `.segapatch`?

A `.segapatch` is a small ZIP archive that describes one optional modification of one exact game image. segarecomp verifies it against your image (full SHA-256, never a title or region label) and builds a separate **Patched** variant beside the untouched **Vanilla** one. Two kinds exist today:

| Kind | Contents | Trust |
|---|---|---|
| **Schema 1: BPS only** | one verified BPS delta | data only: segarecomp never executes anything from it |
| **Schema 2: BPS + native C11 source** | optional BPS and one `provider.c` written against segarecomp's public native patch SDK | **deprecated native ABI 1, [still supported](docs/abi1-retention.md)**; **trusted executable code**: compiled into the Patched program and **not sandboxed**. SHA-256 digests prove the bytes are unchanged, not who wrote them |

The format is documented in the [product's patch package guide](https://github.com/marinocg/segarecomp/blob/main/docs/product/patch-packages.md) and the [native patch SDK guide](https://github.com/marinocg/segarecomp/blob/main/docs/product/native-patch-sdk.md).

## Recompilation maps

A recompilation map is not a patch: it changes nothing in a game. It lists where the game's code lies, by offset and digest and with no bytes of the game, and the launcher finds the map of your exact copy by itself. Maps and patches are separate.

* **[Genesis cartridges](docs/genesis-recompilation-maps.md)**: optional. segarecomp compiles the listed code instead of everything in the cartridge that could be code. The program plays the same, is several times smaller and much faster to prepare. Use a map, a patch, both or neither.
* **[Saturn discs](docs/recompilation-maps.md)**: needed. Nothing on a disc says which of its files hold code and where, so segarecomp cannot build one without a map.
* **[32X cartridges](docs/32x-recompilation-maps.md)**: needed, for the same reason. The launcher looks the map up by the digest of your cartridge.
* **[Dreamcast discs](docs/dreamcast-recompilation-maps.md)**: needed, for every game. The launcher finds the map of a disc by itself.

| Game | Copy | State |
|---|---|---|
| [**Dynamite Headdy**](maps/genesis/dynamite-headdy/README.md) (Genesis) | USA, Europe | experimental |
| [**Golden Axe**](maps/genesis/golden-axe/README.md) (Genesis) | World, v1.1 | experimental |
| [**Golden Axe II**](maps/genesis/golden-axe-2/README.md) (Genesis) | World | experimental |
| [**Golden Axe III**](maps/genesis/golden-axe-3/README.md) (Genesis) | Japan, English | experimental |
| [**Kid Chameleon**](maps/genesis/kid-chameleon/README.md) (Genesis) | Japan, USA, Europe | experimental |
| [**Sonic the Hedgehog Spinball**](maps/genesis/sonic-spinball/README.md) (Genesis) | USA | experimental |
| [**Gunstar Heroes**](maps/genesis/gunstar-heroes/README.md) (Genesis) | USA | experimental |
| [**Sonic 3D Blast Director's Cut**](maps/genesis/sonic-3d-blast-directors-cut/README.md) (Genesis) | Director's Cut | experimental |
| [**Ecco the Dolphin**](maps/genesis/ecco-the-dolphin/README.md) (Genesis) | USA, Europe | experimental |
| [**Ecco: The Tides of Time**](maps/genesis/ecco-the-tides-of-time/README.md) (Genesis) | USA | experimental |
| [**Toy Story**](maps/genesis/toy-story/README.md) (Genesis) | USA | experimental |
| [**Rocket Knight Adventures**](maps/genesis/rocket-knight-adventures/README.md) (Genesis) | USA | experimental |
| [**Sparkster**](maps/genesis/sparkster/README.md) (Genesis) | USA | experimental |
| [**Ristar**](maps/genesis/ristar/README.md) (Genesis) | USA, Europe, September 1994 | experimental |
| [**Altered Beast**](maps/genesis/altered-beast/README.md) (Genesis) | USA, Europe | experimental |
| [**Sunset Riders**](maps/genesis/sunset-riders/README.md) (Genesis) | USA | experimental |
| [**Contra: Hard Corps**](maps/genesis/contra-hard-corps/README.md) (Genesis) | USA, Korea | experimental |
| [**Aladdin**](maps/genesis/aladdin/README.md) (Genesis) | USA | experimental |
| [**The Lion King**](maps/genesis/the-lion-king/README.md) (Genesis) | USA, Europe, Japan | experimental |
| [**Castle of Illusion starring Mickey Mouse**](maps/genesis/castle-of-illusion/README.md) (Genesis) | USA, Europe | experimental |
| [**Thunder Force II**](maps/genesis/thunder-force-ii/README.md) (Genesis) | USA, one image (see its README) | experimental |
| [**Thunder Force III**](maps/genesis/thunder-force-iii/README.md) (Genesis) | USA, one image (see its README) | experimental |
| [**Thunder Force IV**](maps/genesis/thunder-force-iv/README.md) (Genesis) | Japan, one image (see its README) | experimental |
| [**Castlevania: Bloodlines**](maps/genesis/castlevania-bloodlines/README.md) (Genesis) | USA | experimental |
| [**Beyond Oasis**](maps/genesis/beyond-oasis/README.md) (Genesis) | USA | experimental |
| [**Comix Zone**](maps/genesis/comix-zone/README.md) (Genesis) | USA | experimental |
| [**Earthworm Jim 2**](maps/genesis/earthworm-jim-2/README.md) (Genesis) | USA | experimental |
| [**Mega Man: The Wily Wars**](maps/genesis/mega-man-the-wily-wars/README.md) (Genesis) | Europe | experimental |
| [**Streets of Rage**](maps/genesis/streets-of-rage/README.md) (Genesis) | World | experimental |
| [**Streets of Rage 2**](maps/genesis/streets-of-rage-2/README.md) (Genesis) | USA | experimental |
| [**Streets of Rage 3**](maps/genesis/streets-of-rage-3/README.md) (Genesis) | USA | experimental |
| [**Magical Night Dreams: Cotton 2**](maps/saturn/cotton-2/README.md) (Saturn) | Japan, T-9904G | experimental |
| [**NiGHTS into Dreams...**](maps/saturn/nights-into-dreams/README.md) (Saturn) | USA and Brazil, MK-81020 | experimental, needs segarecomp v0.14.0 or later |
| [**Panzer Dragoon**](maps/saturn/panzer-dragoon/README.md) (Saturn) | Japan, GS-9015 | experimental, needs segarecomp v0.14.0 or later |
| [**Sonic 3D Blast**](maps/saturn/sonic-3d-blast/README.md) (Saturn) | USA, MK-81062 | experimental, needs segarecomp v0.14.0 or later |
| [**Akumajou Dracula X: Gekka no Yasoukyoku**](maps/saturn/akumajou-dracula-x/README.md) (Saturn) | Japan, T-9527G | experimental, needs a segarecomp newer than v0.14.0 |
| [**Daytona USA**](maps/saturn/daytona-usa/README.md) (Saturn) | USA, MK-81200 | experimental, needs a segarecomp newer than v0.14.0 |
| [**Panzer Dragoon Saga**](maps/saturn/panzer-dragoon-saga/README.md) (Saturn) | USA, MK-81307, four discs | experimental, needs a segarecomp newer than v0.14.0 |
| [**Sega Rally Championship**](maps/saturn/sega-rally-championship/README.md) (Saturn) | USA, MK-81207 | experimental, needs a segarecomp newer than v0.14.0 |
| [**Street Fighter Zero 3**](maps/saturn/street-fighter-zero-3/README.md) (Saturn) | Japan, T-1246G | experimental, needs a segarecomp newer than v0.14.0 |
| [**After Burner Complete**](maps/32x/after-burner-complete/README.md) (32X) | Japan, USA | experimental, needs a segarecomp build with 32X support |
| [**Knuckles' Chaotix**](maps/32x/knuckles-chaotix/README.md) (32X) | Japan, USA | experimental, needs a segarecomp build with 32X support |
| [**Pitfall: The Mayan Adventure**](maps/32x/pitfall-the-mayan-adventure/README.md) (32X) | USA | experimental, needs a segarecomp build with 32X support |
| [**Star Wars Arcade**](maps/32x/star-wars-arcade/README.md) (32X) | USA | experimental, needs a segarecomp build with 32X support |
| [**Ikaruga**](maps/dreamcast/ikaruga/README.md) (Dreamcast) | Japan, T-38706M | experimental, needs a segarecomp build with Dreamcast in the launcher |
| [**Namco Museum**](maps/dreamcast/namco-museum/README.md) (Dreamcast) | USA, T-1403N | experimental, needs a segarecomp build with Dreamcast in the launcher |

## Generic widescreen versus game-specific patches

segarecomp can widen any supported Genesis game by itself (the pause menu's *Widescreen Mode*, *Widescreen Width* and *Side Presentation* options). That generic presentation can only show what the game already draws; for scenery it repeats or wraps what is on screen. A **game-specific patch** adds knowledge the engine does not have:

* **Native providers** (Sonic 1, Sonic 2, Sonic 3 & Knuckles) rebuild scenery beyond the picture from the game's own level data and redraw the original HUD at the edge of the wide picture. The engine contains no game-specific code; it lives in the package.
* **Actor-coverage changes** (Sonic 1, Sonic 2, Sonic 3 & Knuckles, Streets of Rage 2) make the game submit actors beside the original picture. Each page says whether gameplay can differ.

Patches are distributed separately so the core stays free of game-specific code and patch authors can release independently of the engine.

## Published patches

One current package for each game (Sonic the Hedgehog 2 has one for each of its two revisions). Each works with one exact image, which its page names.

| Game | What it adds | Package | Needs segarecomp |
|---|---|---|---|
| [**Aladdin**](patches/genesis/aladdin/widescreen/README.md) (Genesis) | All eleven levels in 16:9, with a level select and optional cheats. | `aladdin-widescreen` 0.1.0 | v0.13.0 |
| [**Beyond Oasis**](patches/genesis/beyond-oasis/enhanced/README.md) (Genesis) | Rebuilt scenery in 16:9 on nearly every map, with optional helpers. | `beyond-oasis-enhanced` 0.2.0 | v0.13.0 |
| [**Castle of Illusion Starring Mickey Mouse**](patches/genesis/castle-of-illusion/widescreen/README.md) (Genesis) | Every stage and the castle hall in widescreen, with a stage choice and rumble. | `castle-of-illusion-widescreen` 0.1.0 | v0.13.0 |
| [**Castlevania: Bloodlines**](patches/genesis/castlevania-bloodlines/widescreen/README.md) (Genesis) | All six stages in widescreen, with a stage choice, optional helpers and rumble. | `castlevania-bloodlines-widescreen` 0.1.0 | v0.13.0 |
| [**Comix Zone**](patches/genesis/comix-zone/widescreen/README.md) (Genesis) | All six comic pages in widescreen, with a page choice and rumble. Brings the sound back. | `comix-zone-widescreen` 0.1.1 | v0.13.0 |
| [**Dynamite Headdy**](patches/genesis/dynamite-headdy/widescreen/README.md) (Genesis) | Every scrolling stage in 16:9, with theatre curtains beside one-screen rooms. | `dynamite-headdy-widescreen` 0.1.0 | v0.13.0 |
| [**Earthworm Jim 2**](patches/genesis/earthworm-jim-2/widescreen/README.md) (Genesis) | All seventeen levels in widescreen, with a level choice, optional helpers and rumble. | `earthworm-jim-2-widescreen` 0.1.1 | v0.13.0 |
| [**Earthworm Jim Special Edition**](patches/sega-cd/earthworm-jim-se/widescreen/README.md) (Sega CD) | Widescreen levels with side art, a pause menu, a level choice and rumble. | `earthworm-jim-se-widescreen` 0.1.0 | v0.14.0 |
| [**Ecco the Dolphin**](patches/genesis/ecco-the-dolphin/widescreen/README.md) (Genesis) | All 23 levels in widescreen, with a level choice, endless health or air and rumble. | `ecco-the-dolphin-widescreen` 0.1.0 | v0.13.0 |
| [**Ecco: The Tides of Time**](patches/genesis/ecco-the-tides-of-time/widescreen/README.md) (Genesis) | Every level in widescreen, with a level choice, optional helpers and rumble. | `ecco-the-tides-of-time-widescreen` 0.1.0 | v0.13.0 |
| [**Golden Axe**](patches/genesis/golden-axe/widescreen/README.md) (Genesis) | All eight stages in widescreen, with a stage choice, optional helpers and rumble. | `golden-axe-widescreen` 0.1.0 | v0.13.0 |
| [**Golden Axe II**](patches/genesis/golden-axe-2/widescreen/README.md) (Genesis) | All seven stages in widescreen, with a stage choice, optional helpers and rumble. | `golden-axe-2-widescreen` 0.1.0 | v0.14.0 |
| [**Golden Axe III**](patches/genesis/golden-axe-3/widescreen/README.md) (Genesis) | Every stage of both routes in widescreen, with a stage choice, helpers and rumble. | `golden-axe-3-widescreen` 0.1.0 | v0.14.0 |
| [**Gunstar Heroes**](patches/genesis/gunstar-heroes/widescreen/README.md) (Genesis) | Every stage in widescreen, with a stage choice, any weapon, helpers and rumble. | `gunstar-heroes-widescreen` 0.1.1 | v0.13.0 |
| [**Kid Chameleon**](patches/genesis/kid-chameleon/widescreen/README.md) (Genesis) | All 103 levels in widescreen, with a level choice, any helmet, helpers and rumble. | `kid-chameleon-widescreen` 0.1.0 | v0.13.0 |
| [**Mega Man: The Wily Wars**](patches/genesis/mega-man-the-wily-wars/widescreen/README.md) (Genesis) | All fifty stages in widescreen, with a stage choice and rumble. Runs on any region. | `mega-man-the-wily-wars-widescreen` 0.1.1 | v0.13.0 |
| [**Mickey Mania**](patches/sega-cd/mickey-mania/widescreen/README.md) (Sega CD) | Widescreen levels drawn from the game's own data, with the counters at the edges. | `mickey-mania-widescreen` 0.1.0 | v0.14.0 |
| [**Ristar**](patches/genesis/ristar/widescreen/README.md) (Genesis) | All 21 stages in widescreen, with a stage choice, optional helpers and rumble. | `ristar-widescreen` 0.1.0 | v0.13.0 |
| [**Rocket Knight Adventures**](patches/genesis/rocket-knight-adventures/widescreen/README.md) (Genesis) | Every section in widescreen, with a stage choice, optional helpers and rumble. | `rocket-knight-adventures-widescreen` 0.1.0 | v0.13.0 |
| [**Shinobi III: Return of the Ninja Master**](patches/genesis/shinobi-iii/enhanced/README.md) (Genesis) | All seven rounds in 16:9, with optional auto-repeat attack and less damage. | `shinobi-iii-enhanced` 0.1.1 | v0.11.0 |
| [**Sonic 3 & Knuckles**](patches/genesis/sonic-3-and-knuckles/native-widescreen-abi2/README.md) (Genesis) | Every act and bonus stage in widescreen, with a menu of shields and a stage select. | `sonic3k-native-widescreen-abi2` 0.3.0 | v0.13.0 |
| [**Sonic 3D Blast Director's Cut**](patches/genesis/sonic-3d-blast-directors-cut/widescreen/README.md) (Genesis) | All 22 stages in widescreen, with a stage choice, optional helpers and rumble. | `sonic-3d-blast-directors-cut-widescreen` 0.1.0 | v0.13.0 |
| [**Sonic CD**](patches/sega-cd/sonic-cd/widescreen-gameplay/README.md) (Sega CD) | All seven zones in 16:9, with objects and rings past the old edges. Experimental. | `sonic-cd-widescreen-gameplay` 0.1.1 | v0.13.0 |
| [**Sonic the Hedgehog**](patches/genesis/sonic-1/native-widescreen-abi2/README.md) (Genesis) | Every act and the special stages in widescreen, with a spin dash and a stage select. | `sonic1-native-widescreen-abi2` 0.3.0 | v0.13.0 |
| [**Sonic the Hedgehog 2**](patches/genesis/sonic-2/native-widescreen-abi2-rev00/README.md) (Genesis) | Real level scenery on both sides, with the score at the edge. | `sonic2-native-widescreen-abi2-rev00` 0.2.1 | v0.13.0 |
| [**Sonic the Hedgehog 2**](patches/genesis/sonic-2/native-widescreen-abi2-rev01/README.md) (Genesis) | Real level scenery on both sides, with the score at the edge. | `sonic2-native-widescreen-abi2-rev01` 0.2.1 | v0.13.0 |
| [**Sonic the Hedgehog Spinball**](patches/genesis/sonic-spinball/widescreen/README.md) (Genesis) | All four tables in widescreen, with a table choice, optional helpers and rumble. | `sonic-spinball-widescreen` 0.1.0 | v0.13.0 |
| [**Sparkster**](patches/genesis/sparkster/widescreen/README.md) (Genesis) | Every section in widescreen, with a stage choice, optional helpers and rumble. | `sparkster-widescreen` 0.1.0 | v0.13.0 |
| [**Streets of Rage**](patches/genesis/streets-of-rage/widescreen/README.md) (Genesis) | All eight rounds in 16:9, with the game's own scenery and fighters. | `streets-of-rage-widescreen` 0.2.0 | v0.13.0 |
| [**Streets of Rage 2**](patches/genesis/streets-of-rage-2/native-widescreen/README.md) (Genesis) | All eight stages in widescreen, with a stage choice, optional helpers and rumble. | `streets-of-rage-2-native-widescreen` 0.2.0 | v0.13.0 |
| [**Streets of Rage 3**](patches/genesis/streets-of-rage-3/widescreen/README.md) (Genesis) | Every round in widescreen, with a round choice, optional helpers and rumble. | `streets-of-rage-3-widescreen` 0.1.0 | v0.13.0 |
| [**The Lion King**](patches/genesis/the-lion-king/widescreen/README.md) (Genesis) | Nine of the ten levels in 16:9, and painted sides on the title and bonus games. | `lion-king-widescreen` 0.1.0 | v0.13.0 |
| [**Thunder Force II**](patches/genesis/thunder-force-ii/widescreen/README.md) (Genesis) | All nine stages in widescreen, with a stage choice, optional helpers and rumble. | `thunder-force-ii-widescreen` 0.1.0 | v0.13.0 |
| [**Thunder Force III**](patches/genesis/thunder-force-iii/widescreen/README.md) (Genesis) | All eight stages in widescreen, with a stage choice, optional helpers and rumble. | `thunder-force-iii-widescreen` 0.1.0 | v0.13.0 |
| [**Thunder Force IV**](patches/genesis/thunder-force-iv/widescreen/README.md) (Genesis) | All ten stages in widescreen, with a stage choice, optional helpers and rumble. | `thunder-force-iv-widescreen` 0.1.0 | v0.13.0 |
| [**Toy Story**](patches/genesis/toy-story/widescreen/README.md) (Genesis) | All 18 levels in widescreen, with a level choice, optional helpers and rumble. | `toy-story-widescreen` 0.1.0 | v0.13.0 |

The files are attached to the [releases](https://github.com/marinocg/segarecomp-patches/releases) of this repository, and the [catalog](https://marinocg.github.io/segarecomp-patches/catalog/) lists every version with its file name and SHA-256 digest. Packages that a newer one replaced stay downloadable there. The pictures the catalog and the launcher show are in `catalog/screenshots/`. Your own presentation choice is kept for each installed package. Nothing here promises universal widescreen support, complete coverage of every game, or unchanged gameplay.

## Install in short

1. Download the `.segapatch` for your exact game image and check it against `SHA256SUMS`.
2. In the segarecomp launcher open the game's **Details** page, **Patches / Variants**, **Install patch...**.
3. For a native (schema 2) package, read the approval sheet and approve only a package you trust.
4. **Build patched version**, then **Play Patched**.

Details, command-line verification and troubleshooting: [docs/installation.md](docs/installation.md). Compatibility: [docs/compatibility.md](docs/compatibility.md). Release process: [docs/releases.md](docs/releases.md). Writing a patch: [docs/creating-patches.md](docs/creating-patches.md).

segarecomp needs a build that includes the patch installer and native patch SDK (v0.8.0 or later). Schema 3 (source-based mod) packages need `segarecomp mod install` (v0.9.0 or later for Genesis). Master System and Sega CD mods, the audio API, mod sets and catalog browsing in the launcher need **v0.10.0 or later**. Beyond Oasis Enhanced and Shinobi III Enhanced need **v0.11.0 or later**. Comix Zone Scheduler Compatibility runs on **v0.11.0 or later** and is offered by the launcher's catalog from **v0.12.0**.

## Modding documentation and examples

The site has the [modding guides](https://marinocg.github.io/segarecomp-patches/modding/): concepts, a CI-executed tutorial, Luau and C11, data and code edits, hooks, graphics, audio, mod sets, testing, distribution, per-platform pages and references. One [synthetic example mod per platform](https://marinocg.github.io/segarecomp-patches/modding/examples/) (`patches/<platform>/synthetic-fixture/gameplay-example/`, MIT) needs no game; they form the prepared release `v0.4.0` and are checked by `scripts/verify_examples.py` ([runbook](docs/examples-validation.md)).

## Repository layout

```text
maps/<platform>/<game>/      recompilation maps, separate from the patches (docs/genesis-recompilation-maps.md, docs/recompilation-maps.md; checked and indexed by scripts/recomp_maps.py)
patches/<platform>/<game>/<patch>/   one project: README.md and mod.toml + src/ (schema 3), or package.json + source/ (schema 1/2)
publication.json             which patches may be selected for a release (internal by default)
releases/<tag>.json          one collection release: its explicit list of exact package versions and its lifecycle
catalog/index.json           static catalog of the PUBLISHED packages (catalog_format 2, for every released launcher), generated from the records above (also served on the site)
catalog/index-3.json         the same catalog in catalog_format 3: every published package, including those only format 3 can describe
catalog/index-4.json         the same catalog in catalog_format 4: format 3 plus titles, summaries, screenshots and image names from catalog/presentation.json
catalog/schema/              versioned JSON Schemas of the catalog, the release records and the package facts
docs/                        installation, compatibility, authoring, releases, catalog format, artifact hosting, analytics and SEO
site/                        Astro/Starlight documentation and catalog site (GitHub Pages)
scripts/                     repository checks (no commercial data needed)
```

## Links

* Product, SDK documentation and releases: <https://github.com/marinocg/segarecomp>
* Native patch SDK: [docs/product/native-patch-sdk.md](https://github.com/marinocg/segarecomp/blob/main/docs/product/native-patch-sdk.md)
* Security policy: [SECURITY.md](SECURITY.md). Contributing: [CONTRIBUTING.md](CONTRIBUTING.md)

## License and trademarks

Repository tooling and documentation are under the [MPL-2.0](LICENSE) unless a file says otherwise. The Sonic 1 provider is under the repository's [MPL-2.0](LICENSE): its package manifest has no license field, so this repository establishes it without changing the package bytes. The Sonic 2 and Sonic 3 & Knuckles providers keep the [MIT license](LICENSES/MIT.txt) that their package manifests declare. BPS deltas are data-only patches for the exact images they name.

SEGA, Sega Genesis, Mega Drive, Sonic the Hedgehog and Streets of Rage are trademarks of SEGA Corporation. segarecomp and this repository are not affiliated with or endorsed by SEGA.

## Documentation site

Published at https://marinocg.github.io/segarecomp-patches/ (GitHub Pages, deployed from `main` by `.github/workflows/pages.yml`).

`site/` is an Astro + Starlight project (static output, built-in Pagefind search). Build it with `cd site && npm ci && npm run build`; CI also runs the link checker, a search test and every code sample of the [getting-started guide](site/src/content/docs/getting-started.md). Imported product documentation follows the pinned-revision rule in [docs/product-docs.md](docs/product-docs.md). The catalog is also published as JSON at <https://marinocg.github.io/segarecomp-patches/catalog/index.json> with its schemas under `/schema/` ([catalog format](docs/catalog-format.md)). The site loads Google Tag Manager only after explicit consent ([analytics and privacy](docs/analytics-and-privacy.md)); metadata, structured data, sitemap and robots are described in [seo](docs/seo.md). Releases: [lifecycle](docs/releases.md), [artifact hosting](docs/artifact-hosting.md). Repository policy: [trust and licensing](docs/policy.md), [layout and versioning](docs/layout-and-versioning.md), [publication restrictions](docs/publication-restrictions.md), [repository settings](docs/repository-settings.md).
