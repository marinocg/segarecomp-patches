---
title: "Concepts"
description: Projects, packages, identity, trust classes, capabilities, declared memory, lifecycle phases, faults and state in segarecomp mods.
---

These words are used the same way on every platform. The normative contracts are imported under *Contracts* in the sidebar. See [availability](/modding/availability/) for what is released.

## Project and package

A **project** is a folder with a `mod.toml` and the source files it names. A **package** is the `.segapatch` file made from it by `segarecomp mod pack` or `mod build`. The two commands produce identical bytes; `build` also compiles native code as a check.

```text
my-mod/
├── mod.toml          the manifest: identity, target, capabilities, sources
├── scripts/          Luau sources
├── src/              C11 sources
├── edits/            typed ROM edits
├── tests.toml        your bounded test scenarios (never packaged)
└── README.md
```

`mod.toml` is a closed subset of TOML. An unknown key is an error, and there is no key for a command, a URL, a compiler flag or an absolute path. A package therefore cannot run a build script. Every table and key is listed in [mod projects](/product/mod-projects/); the archive format is [`.segapatch` schema 3](/product/segapatch-schema-3/).

Schema 1 (BPS only) and schema 2 (BPS plus native C11, ABI 1) are the older [patch packages](/product/patch-packages/). New mods use schema 3.

## Exact image

A mod names the images it supports by **SHA-256** (`[[target.revision]]`; Master System also declares the mapper; Sega CD names a disc identity and the BIOS it needs). A title, region or revision label is never an identity. A different dump is refused. Offsets, symbols and memory ranges are declared per revision.

## Package identity and approval

The **package identity** is a digest of the package's manifest, which lists the digest of every payload. Changing any byte gives a new identity. Approval, build caches and saves are all bound to it.

| Trust class | Contains | What the user is asked |
| --- | --- | --- |
| data | edits, BPS, injected guest code, assets | nothing is executed on the host |
| Luau | scripts | **consent** to that exact identity |
| native | any C11 source | **approval** of that exact identity: it is host code, not sandboxed |
| mixed | native with anything else | the same as native |

A digest proves that bytes are unchanged. It proves nothing about who wrote them or whether they are safe. There are no signatures. See [the security model](/security/) and the [Luau trust policy](/product/luau-trust-policy/).

## Capabilities

A mod can only use what its manifest requests in `[capabilities]`. A **required** capability that the platform or build path cannot serve refuses the build. An **optional** one is simply not granted: Luau code that reaches for it faults, and C11 code checks `sega_mod_is_granted`. The names and per-platform levels are in the [capability reference](/modding/reference/capabilities/).

## Declared memory

A memory capability alone authorizes **no address**. Each range the mod touches is declared:

```toml
[[memory]]
revision = "fixture"       # a declared revision label
space = "m68k.work_ram"    # the platform's named space
offset = 16
length = 2
access = "read-write"      # read | write | read-write
```

Only the platform's work RAM is writable. ROM is never written at run time; to change ROM, use a [data or code edit](/modding/data-mods/).

## Lifecycle phases

Callbacks run **between** generated guest functions, take no guest time and are never inserted inside an instruction.

| Phase (Luau / C11) | When | Typical use | Guest writes |
| --- | --- | --- | --- |
| `reset` | before the first frame, and not after a state restore | initialise your state | no |
| `frame_begin` | start of a frame, before input | read and adjust game variables | yes |
| `input` | after the pad is sampled | read or replace what the game will see | input only |
| `post_input` | before the game runs the frame | react to input | yes |
| `hook-entry` / `hook-exit` | around a hooked function (Genesis C11) | observe or replace it | yes |
| `frame_end` | after the frame's guest code | read results, adjust variables | yes |
| `render` | after the frame, outside guest time | draw overlays and authored graphics | **never** |

The exact rules, and which phases each platform has, are in [execution phases](/product/mod-execution-phases/).

## Staged writes and faults

Writes made in a callback are **staged**. They are committed together when the callback returns without a fault, and discarded otherwise. A fault (an error, a budget overrun, an undeclared range, a call in the wrong phase) disables **only that mod** for the session, prints a diagnostic with a stable class, and the program carries on. A native mod that crashes the process cannot be contained: it is host code.

## State, replay and determinism

With `state.mod` and `[state] schema = N`, your `save`/`load` functions (C11: `save_state`/`load_state`) put your state into save states and rewind. A state restores only into the same package, build and image. Keep everything you need in that state; a Luau VM is rebuilt on restore and `reset` is not run.

Mods get no clock, host randomness, files or network from the SDK. For Luau, `math.random` is deterministic. The determinism guarantee has limits (host-timing faults and memory-quota faults among them): read [section 7 of the phases contract](/product/mod-execution-phases/#7-replay-and-determinism-guarantee) and the [trust policy](/product/luau-trust-policy/).
