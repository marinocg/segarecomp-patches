---
title: "Hosted validation of the synthetic examples"
description: Aggregate results of installing and running the published synthetic example mods from the hosted catalog (2026-12-01), what each check covered, and what it did not.
---

Results for release `v0.4.0` on **2026-12-01**. Aggregate outcomes only; every input is a project-authored synthetic fixture. See [availability](/modding/availability/) for what a tagged product release contains.

## Command line: the three platforms

[`hosted-examples` run 46665338110](https://github.com/marinocg/segarecomp-patches/actions/runs/46665338110): this repository at `3c353d3`, the product tool built at `3daa429`, hosted Linux, packages downloaded through the **published** catalog.

| Check | Genesis | Master System | Sega CD (experimental) |
| --- | --- | --- | --- |
| download, size and SHA-256 | passed | passed | passed |
| altered package refused at the digest check | passed | passed | passed |
| `mod test` (2 scenarios) | passed | passed | passed |
| install, build from the installed package, bounded run with the mod unfaulted | passed | passed | passed |

The same script also refuses a wrong image and, on Genesis and Master System, a wrong build approval identity ([runbook](https://github.com/marinocg/segarecomp-patches/blob/main/docs/examples-validation.md)).

## Download from the site in a browser

A scripted **headless Chromium** (158) on the live site: front page, **Catalog**, the package page, **Download**. For all three packages the page's SHA-256 equalled the catalog's, and the downloaded file had that SHA-256 and the catalog's size. No person clicked through a visible browser.

## Genesis in the launcher window

A launcher from the product's **release-candidate** Linux archive, built by product CI from product commit `814b948` (an unmerged pull-request head at the time; **not a published release**), driven by the launcher's automation script with a **dummy display**, against the real hosted catalog.

| Step | Result |
| --- | --- |
| catalog off by default; turned on; refresh | passed |
| download of `synthetic-gameplay-genesis` and verification | passed |
| approval sheet (read from a screenshot: unsandboxed-code warning, exact package identity and native source digest, Cancel focused); approve; installed bytes have the published SHA-256 | passed |
| build with the archive's bundled compiler | passed |
| play with a scripted pad: the mod loaded, did not fault and committed its 10 writes | passed |
| closing the game | **defect**: the program exits with status 1 and the launcher reports that the game stopped unexpectedly |

**The defect is in the product, not in this package.** The generated program fails to write its end-of-run report when the window is closed on an image whose build records an unsupported instruction; this fixture ends with one (`reset`). It reproduces without any mod and on an older product revision. It is recorded as a product follow-up and is **not fixed** here.

## The launcher catalog smoke test

The product's `launcher_catalog_smoke`, built at `814b948`, downloaded and verified all **11** published packages (catalog SHA-256 `b67bb37d9e0043365ed25dd14684a264440c207495391b7ddd2dc79609be1202`). It reports the Master System and Sega CD examples as `unsupported_platform`: **the launcher installs Genesis mods only.**

## Not covered

A person using a visible window, a real display, audio device or controller; Windows and macOS; any commercial image or console BIOS; Master System or Sega CD in the launcher (not supported).
