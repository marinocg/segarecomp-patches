# Synthetic gameplay example (Master System)

A **synthetic** example mod: it targets a program that this project generates from a script, never a game. Nothing here is a ROM, a BIOS, a disc, a soundtrack or data taken from one.

| | |
| --- | --- |
| Package | `synthetic-gameplay-master-system` 1.0.0 (schema 3, native ABI 2) |
| Trust | **trusted native source**: C11 compiled into your program, not sandboxed |
| Licence | MIT. Derived from the product's CC0-1.0 SDK example at the revision in `mod.toml`'s first lines; the only source change writes the authored marker as readable pixel rows |
| Exact image | `f5a52a6d439868bc80a5b49d39b75811d1dbaa03b60c5e6b4e0e748c2c522a4a` |
| What it does | While button 2 is held, holds Right and writes speed 3 into the fixture's speed byte; adds a presentation-only HUD, tint and offset. |
| Package SHA-256 | `3e4144cafbfeb4b5c40aef745d8c6fb7cc753181610149d65cf50667e00e074c` (6041 bytes) |
| Package identity | `1befa2e45188bb4622c9d9a85d2543c76e470e52702d6c036718d836b90df33b` |
| Capabilities | `frame.work_ram`, `host.log`, `input.intercept`, `input.read`, `memory.write.z80.work_ram`, `overlay.rgba`, `present.transform`, `state.mod` |
| Evidence | synthetic only, Linux |

While button 2 is held the mod holds Right and writes speed 3 into the one declared byte; the HUD, tint, picture offset and marker are presentation only. Platform support level: **supported with limitations** ([support matrix](https://marinocg.github.io/segarecomp-patches/product/mod-support-matrix/)). The launcher does not install Master System mods.

## Run it

You need a Linux machine, Python 3, a C11 compiler and a `segarecomp` command-line tool built from the product revision in [`scripts/PRODUCT_REF`](https://github.com/marinocg/segarecomp-patches/blob/main/scripts/PRODUCT_REF) (`scripts/build_product_cli.sh <revision> <work dir>` builds it). Below, `$PRODUCT` is that product checkout and `$EXAMPLE` this directory.

Generate the image with the product's script:

```sh
python3 "$PRODUCT/platforms/master-system/sdk/examples/gameplay/fixture_rom.py" fixture.sms
```

Check, test and pack the source project:

```sh
segarecomp mod check "$EXAMPLE"
segarecomp mod test "$EXAMPLE" --rom fixture.sms --cc cc --sdk-dir "$PRODUCT/platforms"
segarecomp mod pack "$EXAMPLE" --out synthetic-gameplay-master-system.segapatch
sha256sum synthetic-gameplay-master-system.segapatch
```

The digest must equal the one above. Once the package is published you can download it from the [catalog](https://marinocg.github.io/segarecomp-patches/catalog/) instead, and compare the same digest.

## Install and build

`mod install` verifies the package against the exact image. Without `--approve <package identity>` it stores the package **unapproved**; approve only code you trust.

```sh
segarecomp mod install synthetic-gameplay-master-system.segapatch --rom fixture.sms --library ./mods --approve 1befa2e45188bb4622c9d9a85d2543c76e470e52702d6c036718d836b90df33b
segarecomp build --platform master-system --rom fixture.sms --output out --cc cc --runtime-dir "$PRODUCT/platforms/master-system" \
  --native-package ./mods/mods/1befa2e45188bb4622c9d9a85d2543c76e470e52702d6c036718d836b90df33b.segapatch --native-identity 1befa2e45188bb4622c9d9a85d2543c76e470e52702d6c036718d836b90df33b
out/game --frames 60 --cycle-budget 4000000
```

Everything in the build folder comes from the image you supplied. Never run a built program without its explicit budget.

## Check the whole chain

`python3 scripts/verify_examples.py --product "$PRODUCT" --segarecomp <CLI>` runs these steps plus the negative cases (altered artifact, different image, wrong approval identity at build): see [examples validation](https://github.com/marinocg/segarecomp-patches/blob/main/docs/examples-validation.md).
