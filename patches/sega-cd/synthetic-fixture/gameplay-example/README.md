# Synthetic gameplay example (Sega CD, experimental)

A **synthetic** example mod: it targets a program that this project generates from a script, never a game. Nothing here is a ROM, a BIOS, a disc, a soundtrack or data taken from one.

| | |
| --- | --- |
| Package | `synthetic-gameplay-sega-cd` 1.0.0 (schema 3, native ABI 2) |
| Trust | **trusted native source**: C11 compiled into your program, not sandboxed |
| Licence | MIT. Derived from the product's CC0-1.0 SDK example at the revision in `mod.toml`'s first lines |
| Exact image | `ec3e0826db0524bd91a033c6945eb3af77dea3f17fe55ef41522421760a701e2` |
| What it does | While C is held, shows the fixture game Right instead of C and writes speed 3 into its speed byte. |
| Package SHA-256 | `546f35babbd655a6d45c97bf7d82af63cc292e902a473547c58423c0bc7f5c04` (4818 bytes) |
| Package identity | `46cbd45ffc466b44d245a202743d94ea6a782775a0d84f17db55f0794d70f673` |
| Capabilities | `frame.work_ram`, `host.log`, `input.intercept`, `input.read`, `memory.write.main.work_ram`, `state.mod` |
| Evidence | synthetic only, Linux |

While C is held, the fixture game sees Right instead of C and the mod writes speed 3. This published form is **runtime-only**: the product's own example also carries a binary disc extent edit, which this text-only repository does not publish. Platform support level: **experimental** ([support matrix](https://marinocg.github.io/segarecomp-patches/product/mod-support-matrix/)). The BIOS is a requirement and is never packaged; the one used here is the project-authored **test** BIOS, not a console BIOS, and no console BIOS was validated. The launcher does not install Sega CD mods.

## Run it

**Compiler:** validated with GCC 13. With GCC 15, Sega CD `mod test` fails to link (`undefined reference to std::__glibcxx_assert_fail`); this is a product limitation at the pinned revision.

You need a Linux machine, Python 3, a C11 compiler and a `segarecomp` command-line tool built from the product revision in [`scripts/PRODUCT_REF`](https://github.com/marinocg/segarecomp-patches/blob/main/scripts/PRODUCT_REF) (`scripts/build_product_cli.sh <revision> <work dir>` builds it). Below, `$PRODUCT` is that product checkout and `$EXAMPLE` this directory.

Generate the image with the product's script:

```sh
python3 "$PRODUCT/tools/sega_cd_bios_loader_fixture.py" build --case mod_game --out fx    # synthetic disc and project-authored test BIOS
```

Check, test and pack the source project:

```sh
segarecomp mod check "$EXAMPLE"
segarecomp mod test "$EXAMPLE" --cue fx/disc/disc.cue --bios fx/bios.bin --cc cc --sdk-dir "$PRODUCT/platforms"
segarecomp mod pack "$EXAMPLE" --out synthetic-gameplay-sega-cd.segapatch
sha256sum synthetic-gameplay-sega-cd.segapatch
```

The digest must equal the one above. Once the package is published you can download it from the [catalog](https://marinocg.github.io/segarecomp-patches/catalog/) instead, and compare the same digest.

## Install and build

`mod install` verifies the package against the exact image. Without `--approve <package identity>` it stores the package **unapproved**; approve only code you trust.

```sh
segarecomp mod install synthetic-gameplay-sega-cd.segapatch --cue fx/disc/disc.cue --library ./mods --approve 46cbd45ffc466b44d245a202743d94ea6a782775a0d84f17db55f0794d70f673
segarecomp mod disc-build ./mods/mods/46cbd45ffc466b44d245a202743d94ea6a782775a0d84f17db55f0794d70f673.segapatch --cue fx/disc/disc.cue --bios fx/bios.bin --out out --runtime-dir "$PRODUCT" --cc cc --budget 3000000
out/modded/program --disc-dir fx/disc --disc-overlay out/disc-overlay.bin --bios fx/bios.bin --instruction-budget 20000000 --report report.json --mod-frames 45 --mod-pad 30:1:0x20,35:1:0x10
```

The program ends at its instruction budget (`"result":"deadline"`, exit status 11), which is the expected end of this bounded run.

Everything in the build folder comes from the image you supplied. Never run a built program without its explicit budget.

## Check the whole chain

`python3 scripts/verify_examples.py --product "$PRODUCT" --segarecomp <CLI>` runs these steps plus the negative cases (altered artifact, different image; `mod disc-build` takes no approval identity, so Sega CD has no wrong-identity build check): see [examples validation](https://github.com/marinocg/segarecomp-patches/blob/main/docs/examples-validation.md).
