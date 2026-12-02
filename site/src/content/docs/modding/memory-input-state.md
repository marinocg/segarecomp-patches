---
title: "Gameplay: memory, input and state"
description: How a mod finds and uses declared work RAM, reads and replaces controller input, keeps its own state and stays deterministic, per platform.
---

Most gameplay mods combine three things: bounded work-RAM access, controller input and saved state. See [concepts](/modding/concepts/) and [availability](/modding/availability/).

## Finding your sites

The product ships **no game's memory map**. You establish each address yourself, on your own image, and declare it per revision. An address that holds one thing in one level or revision may hold another elsewhere, so check the value is plausible before you write it. The product's native widescreen example restores its power value only while it already holds an in-range value.

## Work RAM by platform

| Platform | Writable space | Offset 0 is | Widths and byte order | Read-only spaces |
| --- | --- | --- | --- | --- |
| Genesis | `m68k.work_ram` | `0xFF0000` | 1, 2, 4; big-endian | see the [capability reference](/modding/reference/capabilities/) |
| Master System | `z80.work_ram` (8 KiB) | `0xC000` | 1, 2; little-endian | `z80.cart_ram` (`sega` mapper) |
| Sega CD | `main.work_ram` | `0xFF0000` on the main CPU | 1, 2, 4; big-endian | `main.word_ram` (while the main CPU owns it), `sub.prg_ram` (through the open window), `gate.comm` |

On Genesis and Sega CD, 16- and 32-bit accesses must be even-aligned. Each callback may write at most 1024 times and 16384 bytes in total.

## Input

`input.read` reads a pad; `input.intercept` replaces what the game will read for this frame, in the `input` phase only. Recordings keep the **physical** input.

| Button | Genesis mask | Master System mask |
| --- | --- | --- |
| Up, Down, Left, Right | `0x01`, `0x02`, `0x04`, `0x08` | the same |
| B / button 1 | `0x10` | `0x10` |
| C / button 2 | `0x20` | `0x20` |
| A | `0x40` | not present |
| Start | `0x80` | not present; Pause cannot be read or changed |

Ports are 1 and 2. Sega CD pads have the same eight buttons.

## State

Declare `state.mod` and `[state] schema = 1`, then implement `save`/`load` (Luau: one value made of numbers, strings, booleans and nested tables of those, at most 8 deep and 64 KiB) or `save_state`/`load_state` (C11). Raise the schema number when the meaning of your saved data changes.

* Without `state.mod`, a mod that changes the game makes save states unavailable.
* A state restores only into the same package, build and image; anything else is refused and the machine is unchanged.
* `reset` is **not** run after a restore: your `load` must rebuild everything.
* On the Master System, initialise your state in `reset`, because a machine reset runs it again without recreating the script's globals.

## Gameplay changes are yours to disclose

A mod that moves objects earlier, changes values or alters input **changes gameplay**. Say so in your description. Verify behaviour with [`mod diff-run` and `mod test`](/modding/testing/); neither proves a whole game still plays correctly.
