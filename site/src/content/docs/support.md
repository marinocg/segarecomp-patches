---
title: What is supported
description: This site makes no support claims of its own. The product compatibility ledger and mod support matrix are the records.
---

This documentation site does not decide which games or platforms work. The only record of which platforms exist, which games were tried, how far they got and on what evidence is the product's **compatibility ledger**:

* [`compatibility-ledger.json`](https://github.com/marinocg/segarecomp/blob/cd2211ded622dd64c79b9602dd5405faa0c88b80/docs/product/compatibility-ledger.json) (the data)
* [How to read it](https://github.com/marinocg/segarecomp/blob/cd2211ded622dd64c79b9602dd5405faa0c88b80/docs/product/compatibility-ledger.md)

What **modding** support exists, per platform and capability, and on what test evidence, is the product's [mod support matrix](/product/mod-support-matrix/). It is shown here as imported; its "public docs and patch distribution" rows describe the product repository at the pinned revision and are updated there, not on this site.

Both links above are pinned to the product revision recorded in `docs/product-docs.pin.json`. What is in a tagged release is on the [availability page](/modding/availability/).

Each published package states the exact image SHA-256 it applies to, its scope and its limitations in its own `package.json` and README in the [repository](https://github.com/marinocg/segarecomp-patches/tree/main/patches). A package that is not listed there, or an image whose digest differs, is not supported.

Features that are not implemented yet are not documented here as available.
