---
title: "Native C11 mods (ABI 2)"
description: Writing a native provider in strict C11 for Genesis, Master System and Sega CD, with the entry point, host services, feature tables, build rules and trust.
---

A native mod is C11 compiled into the modded program. It can do **anything native code can do**: it is **not sandboxed**. The capability and range checks catch mistakes, not malice. Players must approve the exact package identity. See [availability](/modding/availability/).

The contract is [native SDK ABI 2](/product/native-sdk-abi-2/). An older ABI 1 provider keeps working; see [migrating from ABI 1](/product/native-abi-migration/).

## Headers

| Platform | Include | Feature table |
| --- | --- | --- |
| Genesis | `segarecomp_mod_genesis.h` | `SegaGenesisFeatures` |
| Master System | `segarecomp_mod_sms.h` | `SegaMasterSystemFeatures` |
| Sega CD | `segarecomp_mod_scd.h` | `SegaCdFeatures` |

Each includes the common `segarecomp_mod.h`. A source may include only these, `<stdint.h>`, `<stddef.h>` and the package's own files. A provider built for another platform or major ABI fails to compile with a named error.

## The entry point

A provider exports one function returning a table:

```c
#include <segarecomp_mod_genesis.h>

static int init(void *state, const SegaModHost *host) {
  (void)state;
  return host->platform == SEGA_MOD_PLATFORM ? 0 : 1;
}

static void phase(void *state, const SegaModHost *host) {
  (void)state;
  if (host->phase == SEGA_MOD_PHASE_POST_INPUT) {
    uint32_t pad = 0U;
    if (host->input_get(1U, &pad) == 0 && (pad & 32U) != 0U) { /* C is held */ }
  }
}

static const SegaModProvider provider = {sizeof(SegaModProvider), SEGA_MOD_ABI_MAJOR, 0U, SEGA_MOD_PLATFORM,
                                         "my-provider", 1U, init, phase, NULL, NULL, NULL, {0}};

const SegaModProvider *segarecomp_mod_provider(void **state_out) {
  if (state_out != NULL) *state_out = NULL;
  return &provider;
}
```

This fragment shows the shape; `mod init --template c11-provider` writes a minimal Genesis provider that you can compile, and each [published example](/modding/examples/) is a complete one.

## Host services

`SegaModHost` gives `log`, `read`, `write`, `input_get` and `input_set`, plus the current `phase`, the guest `frame` counter, the granted capability bitset and the platform's feature table. Check `size` fields before reading newer members, and test optional capabilities with `sega_mod_is_granted`. A call that breaks a rule (capability, phase, range, alignment, budget) returns a non-zero status **and** faults the callback.

Writes are staged and committed when the callback returns without a fault. State goes through `save_state` and `load_state` (declare `state.mod` and `[state] schema`).

## ABI minor versions

Newer features are added as minor versions, append-only. Declare the minor you need in the manifest:

```toml
[abi]
native = 2
minor = 4      # only if you use a feature added in that minor
```

The host passes it to the compiler, and a source that needs a newer minor than the headers offer fails with `E_ABI_MINOR_TOO_NEW`. The header comment of `segarecomp_mod.h` lists what each minor added.

## Manifest

```toml
[mod]
id = "my-native-mod"
version = "0.1.0"
name = "My native mod"
author = "you"                 # required with native sources
license = "MIT"

[target]
platform = "genesis"

[[target.revision]]
label = "fixture"
sha256 = "<sha256 of the exact image>"

[abi]
native = 2

[capabilities]
required = ["host.log", "input.read"]

[[source]]
kind = "native-c11"
path = "src/provider.c"
```

This repository's catalog accepts native schema 3 packages under MIT or MPL-2.0.

## Build rules

`segarecomp mod build <dir> --out <pkg> --cc <compiler> --sdk-dir <platforms>` compiles each unit with strict flags that the **host** owns (`-std=c11 -Wall -Wextra -pedantic -Werror`) and links a probe to prove the entry point resolves. At most 64 files, 256 KiB each and 2 MiB in total. A project cannot add compiler flags or libraries.

To build the program:

```text
segarecomp build --rom <original> --output <dir> --cc <compiler> --runtime-dir <platforms>/<platform> \
  --native-package <package> --native-identity <approved identity>
```

A package that is not the approved identity is refused (`NATIVE_IDENTITY_CHANGED`). Sega CD uses [`mod disc-build`](/modding/platform-sega-cd/).

## In a mod set

Every symbol your provider defines at file scope should be `static`: two native members of a [mod set](/modding/composition/) that define the same external symbol cannot be linked (`E_SET_NATIVE_LINK`).
