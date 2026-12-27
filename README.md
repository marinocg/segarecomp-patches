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
| [**NiGHTS into Dreams...**](maps/saturn/nights-into-dreams/README.md) (Saturn) | USA and Brazil, MK-81020 | experimental, needs a segarecomp newer than v0.13.0 |
| [**Panzer Dragoon**](maps/saturn/panzer-dragoon/README.md) (Saturn) | Japan, GS-9015 | experimental, needs a segarecomp newer than v0.13.0 |
| [**Sonic 3D Blast**](maps/saturn/sonic-3d-blast/README.md) (Saturn) | USA, MK-81062 | experimental, needs a segarecomp newer than v0.13.0 |

## Generic widescreen versus game-specific patches

segarecomp can widen any supported Genesis game by itself (the pause menu's *Widescreen Mode*, *Widescreen Width* and *Side Presentation* options). That generic presentation can only show what the game already draws; for scenery it repeats or wraps what is on screen. A **game-specific patch** adds knowledge the engine does not have:

* **Native providers** (Sonic 1, Sonic 2, Sonic 3 & Knuckles) rebuild scenery beyond the picture from the game's own level data and redraw the original HUD at the edge of the wide picture. The engine contains no game-specific code; it lives in the package.
* **Actor-coverage changes** (Sonic 1, Sonic 2, Sonic 3 & Knuckles, Streets of Rage 2) make the game submit actors beside the original picture. Each page says whether gameplay can differ.

Patches are distributed separately so the core stays free of game-specific code and patch authors can release independently of the engine.

## Included patches (v0.1.0)

| Game | Screenshot | Capabilities | Compatibility scope | Package |
|---|---|---|---|---|
| [**Sonic the Hedgehog**](patches/genesis/sonic-1/native-widescreen/README.md) | <img src="https://raw.githubusercontent.com/marinocg/segarecomp/main/docs/assets/showcase/sonic-1-green-hill-patched-16x9.png" width="260" alt="Sonic the Hedgehog, Green Hill Zone 1, in 16:9 with reconstructed scenery on both sides and the HUD moved to the left edge"> | Native scenery, relocated HUD, extended actor initialisation (objects do not pop in at the picture edge). Gameplay changes slightly | Exact REV00 image | sonic1-native-widescreen |
| [**Sonic the Hedgehog 2**](patches/genesis/sonic-2/native-widescreen/README.md) | <img src="https://raw.githubusercontent.com/marinocg/segarecomp/main/docs/assets/showcase/sonic-2-emerald-hill-patched-16x9.png" width="260" alt="Sonic the Hedgehog 2, Emerald Hill Zone 1, in 16:9 with extended scenery, relocated HUD and an enemy in the right margin"> | Native scenery, relocated HUD, widened actors. Gameplay changes slightly | Exact World REV00 and JUE REV01 images | REV00, REV01 |
| [**Sonic 3 & Knuckles**](patches/genesis/sonic-3-and-knuckles/native-widescreen/README.md) | <img src="https://raw.githubusercontent.com/marinocg/segarecomp/main/docs/assets/showcase/sonic-3-knuckles-angel-island-patched-16x9.png" width="260" alt="Sonic 3 and Knuckles, Angel Island Zone 1, in 16:9 with extended jungle scenery and the relocated HUD"> | Native foreground (background where derivable, wrapped VDP plane elsewhere), relocated HUD, widened actors. Gameplay changes slightly | Playable widescreen (maintainer-tested); exact 4 MiB lock-on composite | sonic3k-native-widescreen |
| [**Streets of Rage 2**](patches/genesis/streets-of-rage-2/widescreen/README.md) | <img src="https://raw.githubusercontent.com/marinocg/segarecomp/main/docs/assets/showcase/streets-of-rage-2-stage-1-patched-16x9.png" width="260" alt="Streets of Rage 2, stage 1, in 16:9 with extra enemies drawn beside the native picture"> | BPS only: extra enemies in the margins. No native scenery, no HUD relocation | Exact USA image | sor2-widescreen |

Screenshots are real captures of generated-native gameplay, linked from [segarecomp's showcase](https://github.com/marinocg/segarecomp/tree/main/docs/assets/showcase) rather than copied here; the smaller pictures the catalog and the launcher show are in `catalog/screenshots/`. Packages are attached to the [v0.1.0 release](https://github.com/marinocg/segarecomp-patches/releases); later releases are listed in the [catalog](https://marinocg.github.io/segarecomp-patches/catalog/); each game page lists the exact file names and SHA-256 digests. The supported target is **16:9** (Widescreen Width 100) and the suggested starting presentation is **Enhanced Widescreen · 16:9 · Raw Extension**; it is a starting point, not a forced setting, and your own choice is kept per installed variant. Other widths and aspect ratios are not validated by these packages. Nothing here promises universal widescreen support, complete coverage of every game, or unchanged gameplay.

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
