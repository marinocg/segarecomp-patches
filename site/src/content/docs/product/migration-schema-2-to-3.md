---
title: "Migrating a package from schema 1 or 2 to schema 3"
description: "Imported copy of the product document docs/product/migration-schema-2-to-3.md at revision cd2211ded622."
editUrl: false
---

:::note[Imported product documentation]
This page is an unmodified copy of [`docs/product/migration-schema-2-to-3.md`](https://github.com/marinocg/segarecomp/blob/cd2211ded622dd64c79b9602dd5405faa0c88b80/docs/product/migration-schema-2-to-3.md) at segarecomp revision `cd2211ded622`, with links rewritten. The product repository is authoritative: where they differ, the product document wins. What is supported is recorded only in the [compatibility ledger](/support/).
:::

A legacy package that only changes the ROM is **schema 1**; one that also carries native (ABI 1) code is **schema 2**. Both **keep working**: they stay readable with unchanged meaning ([schema 3 section 1](/product/segapatch-schema-3/#1-scope-and-compatibility), [stability policy](/product/sdk-stability/)). Migrate when you want what only schema 3 has: typed edits, assets, Luau, ABI 2, declared geometry or relations to other mods. A migrated package is a **different package**: it has a new identity, needs its own approval and gets its own build and save namespace. Nothing is moved from the old package.

`tests/mod_migration_guide_test.py` runs these steps on synthetic images (both legacy kinds) on every full CI run, using the manifest blocks below.

## 1. Take the parts out of the old package

A legacy package is a ZIP. `segarecomp patch inspect old.segapatch` prints its `source_sha256` (the exact original image) and `target_sha256` (the patched image). The ROM change is the entry `game.bps`; native source is `provider.c`. A schema 1 package records no author or license: write your own. Copy `game.bps` to `bps/game.bps` in a new, empty project folder. Do not copy the old `manifest.json`.

## 2. Write `mod.toml`

**ROM change only** (a data-only package):

<!-- migrate-template: data -->
```toml
[mod]
id = "<id>"
version = "<new version>"
name = "<name>"
license = "<license>"
author = "<author>"

[target]
platform = "genesis"

[[target.revision]]
label = "original"
sha256 = "<source_sha256>"

[[source]]
kind = "bps-image"
path = "bps/game.bps"
target_sha256 = "<target_sha256>"
```

**ROM change plus a native provider.** The ABI 1 source does **not** carry over: schema 3 builds ABI 2 providers. Port it first with the [ABI 1 to ABI 2 guide](/product/native-abi-migration/), put it at `src/provider.c`, and add the source, the ABI and **only the capabilities your port uses** to the manifest above:

<!-- migrate-template: native -->
```toml
[[source]]
kind = "native-c11"
path = "src/provider.c"

[abi]
native = 2
minor = 3

[capabilities]
required = ["frame.vdp", "frame.work_ram", "memory.read.m68k.work_ram", "overlay.rgba", "scenery.words", "state.mod"]

[state]
schema = 1

# example: the one guest range the sample ABI 2 provider reads
[[memory]]
revision = "original"
space = "m68k.work_ram"
offset = 256
length = 4
access = "read"
```

The last three blocks (`state.mod`, `[state]`, `[[memory]]`) are what the [ABI 2 sample](https://github.com/marinocg/segarecomp/blob/cd2211ded622dd64c79b9602dd5405faa0c88b80/docs/product/sdk-sample/abi2/mod.toml) needs; yours may differ. Declare `[geometry]` and `[[scene]]` only for what you have verified: the host reports coverage against the claim, it does not grant it ([mod projects](/product/mod-projects/)).

## 3. Check, build and compare

```sh
segarecomp mod check .
segarecomp mod build . --out new.segapatch --cc <compiler> --sdk-dir <platforms-dir>     # --cc/--sdk-dir only for a native provider
segarecomp mod install new.segapatch --rom <original image> --library <scratch folder>
```

`install` prints `effective_image`. **It must equal the old package's `target_sha256`**: that is the proof that the ROM change migrated unchanged. It says nothing about the provider: compare the two providers as described in [verifying a port](/product/native-abi-migration/#verifying-a-port).

## 4. Publish

Give the new package a higher version, say in its notes that it replaces the schema 2 package, and keep the old release available: published releases are never rewritten.
