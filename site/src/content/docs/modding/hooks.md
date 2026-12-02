---
title: "Function hooks (Genesis)"
description: Statically resolved hooks on Genesis 68000 functions, with before, after and replace modes, the register view, build-time refusals and current limits.
---

A hook runs your native code when the game calls a particular function. Hooks are resolved **at build time** against the exact image and compiled into the program: there is no run-time patching or opcode decoding. They exist for the **Genesis 68000 only**, for **native C11** packages. Luau hook callbacks are not supported. See [availability](/modding/availability/).

References: [execution phases, section 5](/product/mod-execution-phases/#5-static-function-hooks) and the [`hooks` entry of schema 3](/product/segapatch-schema-3/).

## Declaring a hook

Name the function with a **verified** symbol for each revision, request `hook.function`, and add a `[[hook]]`:

```toml
[[symbol]]
name = "bump"
revision = "fixture"
address = "0x000300"          # your own verified address
provenance = "verified"

[[hook]]
id = "bump-watch"
symbol = "bump"
mode = "before-after"         # before | after | before-after | replace
reads = ["d0", "cycles"]
```

A replacing hook declares what it writes and how many guest cycles it costs, so timing stays deterministic:

```toml
[[hook]]
id = "bump-replace"
symbol = "bump"
mode = "replace"
reads = ["d0"]
writes = ["d3", "ccr"]
cost = 10044
```

Register names are listed in view order without duplicates. In C11 the view is the space `SEGA_GEN_SPACE_M68K_HOOK_REGS`: slots 0-7 are D0-D7, 8-15 A0-A7, 16 the condition codes, 17 a read-only cycle counter and 24-31 stack slots. Implement the provider's `hook` function.

## What can be hooked

Only the entry of a function the build knows is a statically called subroutine in immutable ROM, with returns it can classify. Everything else is refused with a stable class and **no program is produced**: among them `E_HOOK_NOT_FUNCTION_ENTRY`, `E_HOOK_UNCLASSIFIED_RETURN`, `E_HOOK_COMPUTED_TARGET`, `E_HOOK_MUTABLE_CODE`, `E_HOOK_INTERRUPT_CONTEXT`, `E_HOOK_OVERLAP` and `E_HOOK_NOT_COMPILED`. The table with all of them is in the contract.

## Failure behaviour

If a replacing hook faults, its replacement is never committed and the **original** function runs. The mod is then disabled for the session.

## In mod sets

A replaced function has one owner. `before` and `after` hooks from several mods may share a function; they run in set order ([mod sets](/modding/composition/)).
