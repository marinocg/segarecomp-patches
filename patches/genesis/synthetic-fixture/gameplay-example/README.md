# Synthetic gameplay example (Genesis)

A **synthetic** example mod: it targets a program that this project generates from a script, never a game. Nothing here is a ROM, a BIOS, a disc, a soundtrack or data taken from one.

| | |
| --- | --- |
| Package | `synthetic-gameplay-genesis` 1.0.0 (schema 3, native ABI 2) |
| Trust | **trusted native source**: C11 compiled into your program, not sandboxed |
| Licence | MIT. Derived from the product's CC0-1.0 SDK example at the revision in `mod.toml`'s first lines |
| Exact image | `fc7126ee2497cfbc7e1e3337c230a967d21c4c98e44493a4dfd01ae3ff6a5a34` |
| What it does | While button C is held, adds 10 per frame to the fixture's score word and shows a HUD panel. |
| Package SHA-256 | `3f38cd2ebb38145269657be5f18bfadefb0f45fb99b571d1f36a658e855d14d6` (4551 bytes) |
| Package identity | `d5965053d0c0018b5e2c244400210ebd8606a25c86515b019db19cda18f64100` |
| Capabilities | `host.log`, `input.read`, `memory.read.m68k.work_ram`, `memory.write.m68k.work_ram`, `overlay.rgba`, `state.mod` |
| Evidence | synthetic only, Linux |

The fixture keeps a score word and adds 1 per frame while B is held. The mod adds 10 per frame while C is held, through the one declared work-RAM range, and draws a HUD panel. Platform support level: Genesis native extensions and Luau scripting are **supported with limitations** in the product's [support matrix](https://marinocg.github.io/segarecomp-patches/product/mod-support-matrix/). The built program shown below is headless; the played (SDL3) build and the launcher's schema 3 install exist for Genesis.

## Run it

You need a Linux machine, Python 3, a C11 compiler and a `segarecomp` command-line tool built from the product revision in [`scripts/PRODUCT_REF`](https://github.com/marinocg/segarecomp-patches/blob/main/scripts/PRODUCT_REF) (`scripts/build_product_cli.sh <revision> <work dir>` builds it). Below, `$PRODUCT` is that product checkout and `$EXAMPLE` this directory.

Generate the image with the product's script:

```sh
python3 "$PRODUCT/platforms/genesis/sdk/examples/gameplay/fixture_rom.py" fixture.rom
```

Check, test and pack the source project:

```sh
segarecomp mod check "$EXAMPLE"
segarecomp mod test "$EXAMPLE" --rom fixture.rom --cc cc --sdk-dir "$PRODUCT/platforms"
segarecomp mod pack "$EXAMPLE" --out synthetic-gameplay-genesis.segapatch
sha256sum synthetic-gameplay-genesis.segapatch
```

The digest must equal the one above. Once the package is published you can download it from the [catalog](https://marinocg.github.io/segarecomp-patches/catalog/) instead, and compare the same digest.

## Install and build

`mod install` verifies the package against the exact image. Without `--approve <package identity>` it stores the package **unapproved**; approve only code you trust.

```sh
segarecomp mod install synthetic-gameplay-genesis.segapatch --rom fixture.rom --library ./mods --approve d5965053d0c0018b5e2c244400210ebd8606a25c86515b019db19cda18f64100
segarecomp build --rom fixture.rom --output out --cc cc --runtime-dir "$PRODUCT/platforms/genesis" \
  --native-package ./mods/mods/d5965053d0c0018b5e2c244400210ebd8606a25c86515b019db19cda18f64100.segapatch --native-identity d5965053d0c0018b5e2c244400210ebd8606a25c86515b019db19cda18f64100
out/game --instruction-budget 4000000
```

Everything in the build folder comes from the image you supplied. Never run a built program without its explicit budget.

## Check the whole chain

`python3 scripts/verify_examples.py --product "$PRODUCT" --segarecomp <CLI>` runs these steps plus the negative cases (altered artifact, different image, wrong approval identity at build): see [examples validation](https://github.com/marinocg/segarecomp-patches/blob/main/docs/examples-validation.md).
