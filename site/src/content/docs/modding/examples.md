---
title: "Synthetic example mods"
description: One downloadable synthetic example mod for each of Genesis, Master System and Sega CD, how to create, test and install it, and how it is validated.
---

One small native example per platform. Each targets a **fixture**: a program that a script of the product repository generates. **No ROM, BIOS, disc or soundtrack is hosted or needed.**

| Platform | Package | Support level | Page |
| --- | --- | --- | --- |
| Genesis | `synthetic-gameplay-genesis` 1.0.0 | supported with limitations | [Genesis example](/modding/examples-genesis/) |
| Master System | `synthetic-gameplay-master-system` 1.0.0 | supported with limitations | [Master System example](/modding/examples-master-system/) |
| Sega CD | `synthetic-gameplay-sega-cd` 1.0.0 | **experimental** | [Sega CD example](/modding/examples-sega-cd/) |

The packages belong to collection release `v0.4.0`. **They are published and listed in the [catalog](/catalog/).** Packing them from source gives the same bytes.

Each is **trusted native source** (MIT): read it before you run it. The levels are those of the platform's native extensions in the [support matrix](/product/mod-support-matrix/). The scripts-only forms of the same rules are product examples, linked from each page.

## How they are validated

This repository's CI builds the product tool at the pinned revision and, for each example:

1. generates the fixture with the product's script;
2. checks the package's size and SHA-256;
3. refuses an altered package at the digest check (and, separately, in the package reader) and refuses a different image;
4. installs without and with approval;
5. runs the project's `mod test` scenarios;
6. builds the program from the **installed** package and runs it with explicit bounds, requiring the mod to run without a fault.

On Genesis and Master System the build must also refuse a wrong approval identity. Sega CD builds with an explicit `mod disc-build`, which takes no approval identity.

Recorded results of the published packages, with what they do not cover: [hosted validation](/modding/hosted-validation/).

The same script can validate downloaded release files or the **published** catalog ([runbook](https://github.com/marinocg/segarecomp-patches/blob/main/docs/examples-validation.md)). Validation is on **Linux only**; no other host is claimed. See [availability](/modding/availability/).
