---
title: "Distributing a mod"
description: Packaging, versioning, identity and approval, licensing, what must never be published, how users install, and how to publish through this repository's catalog.
---

See [availability](/modding/availability/): say clearly which segarecomp build your users need.

## Package

```text
segarecomp mod build <dir> --out my-mod.segapatch --cc <cc> --sdk-dir <platforms>
sha256sum my-mod.segapatch
segarecomp mod inspect --json my-mod.segapatch
```

Publish the package with its **SHA-256**, **package identity**, the exact image SHA-256 (or disc identity and BIOS requirement) of every supported revision, the capabilities, the license, the source, and honest limitations. State whether gameplay changes.

Packages are deterministic: publish your sources so others can rebuild the same bytes with the same tool revision.

## Versioning

Use `MAJOR.MINOR.PATCH`. Never replace a published version with different bytes: publish a new one. Every version is a separate identity with its own approval and **its own saves**; nothing migrates saves between versions.

## What you must never distribute

* ROMs, firmware, BIOS or disc images, or patched images.
* Extracted or reconstructable assets: graphics, level data, sound banks, music, disassembly, traces or memory dumps.
* **Built programs.** A build is derived from the user's image and must stay private.
* Audio or art you do not have the right to distribute.

An edit file carries bytes of the original image as its expected values: check that you may publish them. A checksum or digest is not copyright clearance, and no tool here gives any.

## Trust, stated to your users

* A data-only package runs no host code, but it is still untrusted input.
* Luau is restricted and **not a security boundary**.
* **Native code is not sandboxed.** It can do anything the user's account can.
* A digest proves integrity, **not** who published the package. There are no signatures.

## How users install

```text
sha256sum my-mod.segapatch                      # compare with the published digest
segarecomp mod inspect --json my-mod.segapatch  # read what it is
segarecomp mod install my-mod.segapatch --rom <their image> --library <dir> --approve <identity>
```

Sega CD takes `--cue` in place of `--rom`. Without `--approve` the package is stored **unapproved**, and a package with native code cannot be turned into a variant until its exact identity is approved. The Genesis launcher installs packages from the game's page and shows the approval sheet; it does not install Master System or Sega CD mods. A build then needs the identity the user approved.

The optional official **catalog browser** in the launcher (on `main`, off by default) reads only this site's catalog and only downloads release assets of this repository. It verifies size and digest before the normal approval flow, installs nothing by itself, and refuses a catalog with any field it does not know.

## Publishing in this catalog

This repository publishes reviewed schema 1, 2 and native schema 3 packages. A schema 3 entry here is always **trusted native source** under MIT or MPL-2.0; Luau-only and data-only schema 3 packages are **not** catalogued today. Sources must be text.

1. Add `patches/<platform>/<game>/<patch>/` with `README.md`, `mod.toml` and its sources.
2. Record the version with `scripts/prepare_release.py pin`.
3. A maintainer reviews it and marks it eligible, with a per-file review record.
4. A release selects exact `id@version` entries; a maintainer publishes it.
5. The catalog lists it after the publication is recorded.

Details: [creating a patch](https://github.com/marinocg/segarecomp-patches/blob/main/docs/creating-patches.md), [releases](https://github.com/marinocg/segarecomp-patches/blob/main/docs/releases.md), [publication restrictions](https://github.com/marinocg/segarecomp-patches/blob/main/docs/publication-restrictions.md). You can also distribute your package anywhere else yourself.
