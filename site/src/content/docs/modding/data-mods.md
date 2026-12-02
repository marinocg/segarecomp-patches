---
title: "Data and code edits"
description: Typed ROM edits with expected values, symbols, injected guest assembly, header repair, BPS export, Master System assets and Sega CD disc edits.
---

A data mod changes the **image** the program is built from. It runs no code on your machine. The full reference, with every refusal class, is [mod projects](/product/mod-projects/). See [availability](/modding/availability/).

## Typed ROM edits

A `rom-edit-set` source is a text file with one edit per line:

```text
# <revision|*> <type> <site> <expected> <value>
rev-a u16 0x00000200 0x1234 0x5678
rev-a u32le @title+0x4 0x00000001 0x00000002
rev-b bytes 0x00000300 aabbcc ddeeff
* u8 0x00000010 0x00 0x01
```

* `expected` is checked against the **original** image before anything is replaced. A mismatch builds nothing (`E_EDIT_EXPECTED_MISMATCH`).
* `u16` and `u32` use the platform's byte order (Genesis big-endian, Master System little-endian) unless the type names one.
* Overlapping edits, edits past the end and edits at unverified symbols are refused.

Declare it in the manifest:

```toml
[[source]]
kind = "rom-edit-set"
path = "edits/main.edits"
```

An edit file's expected values are bytes of the original image. **An edit file made from a commercial game must not be committed to a public repository or shared** without the right to do so. This repository publishes original sources and synthetic examples.

## Symbols

`[[symbol]]` entries name a location per revision, and `@name+0xN` uses it as an edit site. Only entries with `provenance = "verified"` may be a site. `manual` and `imported-hint` entries are recorded and shown by `mod inspect`, nothing more. `segarecomp mod import-hints` imports hints.

## Guest code

A `guest-asm` source (68000 on Genesis; Z80 on Genesis and Master System; 68000 for the Sega CD main CPU) is assembled by a small in-tree assembler into **free ranges you declare**, whose original bytes must equal the stated fill:

```text
free * 0x00001000 0x00000100 0xff
org * 0x00001000
entry:
  moveq #9,d1
  move.w d1,0xff0010
  jsr @helper
  rts
```

The assembled bytes are validated before an image exists. Privileged and system instructions, traps, port I/O, interrupt control and absolute stores outside RAM are refused (`E_GUEST_*`). Making the game **call** your routine, for example by a typed edit of a call operand, is your job. The code is compiled ahead of time with the rest of the program: nothing is patched or decoded at run time. Bank rules for the Master System `sega` mapper are in [mod projects](/product/mod-projects/#master-system-edits-z80-injection-and-assets-adr-0324).

## Checking, applying and exporting

```text
segarecomp mod check <dir>
segarecomp mod apply <dir|package> --rom <original> --out <edited-image>
segarecomp mod bps <dir|package> --rom <original> --out <patch.bps>
segarecomp mod verify-bps <dir|package> --rom <original> --bps <patch.bps>
```

The `[build]` table declares header checksum repair (`genesis-checksum`, `sms-checksum` or `none`). BPS export is deterministic and is proved by applying it back. Edited images are derived from your original: keep them private.

To **build** a data-only package into its own program:

```text
segarecomp build --rom <original> --output <dir> --cc <compiler> --runtime-dir <platforms>/<platform> \
  --data-package <package.segapatch> --data-identity <identity>
```

Add `--platform master-system` for the Master System.

## Assets

There is **no universal asset decoder**. An `asset` source is an opaque payload listed by digest. A mod that replaces art, palettes or text carries its own small adapter that turns assets into typed edits. The product's Master System [asset replacement example](https://github.com/marinocg/segarecomp/tree/main/platforms/master-system/sdk/examples/asset-replace) shows tiles, a palette, a room table and text on a synthetic cartridge. Compressed or unknown formats are not guessed.

## Sega CD disc edits

A Sega CD mod edits **your own disc** into a new image set. Layout, file sizes and tracks never change.

```toml
[[source]]
kind = "disc-extent-edit"
path = "disc/title-text.bin"
target = 0
iso_file = "/DATA.BIN;1"
start = 4096
original_sha256 = "<sha256 of the original bytes of that range>"
```

* Layout metadata cannot be edited, and EDC/ECC bytes are not recomputed.
* Only main-68000 code that the build **proved** to be a copy of bytes on the disc can be patched (`code_cpu = "main"`). Sub-CPU and Z80 code patching is not supported.
* CD-DA tracks are replaced with `disc-track-replace` ([audio modding](/modding/audio/#sega-cd-replace-a-cd-da-track)).

This repository publishes **text** sources only, so a published project here cannot carry binary disc payloads. See [Sega CD disc mods](/product/mod-projects/#sega-cd-disc-mods) and the [source contract](/product/sega-cd-mod-sources/).
