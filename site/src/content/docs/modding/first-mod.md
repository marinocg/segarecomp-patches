---
title: "Tutorial: your first gameplay mod"
description: Create, check, test, pack and install a Genesis Luau mod against a generated fixture, with no game image. CI runs every command on this page.
---

This tutorial takes you from an empty folder to an installed mod that changes how a program plays. It uses a **fixture**: a tiny program that a product script generates. No game, ROM or BIOS is involved.

Every command below is run by this repository's CI against a `segarecomp` built from the product revision in `scripts/PRODUCT_REF`. Read [availability](/modding/availability/) first: part of what this site documents is not in a tagged release.

## What you need

* Linux, Python 3, a C11 compiler (`cc`) and, to build the tool, `git`, CMake, a C++ compiler and a build tool such as Make or Ninja. The build script clones the product, so it needs network access. It reuses an existing `<folder>/src`: give it a folder of your own.
* A product checkout at the pinned revision and the command-line tool built from it. From a clone of [`segarecomp-patches`](https://github.com/marinocg/segarecomp-patches):

<!-- sample: non-executable: environment setup that CI performs before running this page -->
```sh
scripts/build_product_cli.sh "$(cat scripts/PRODUCT_REF)" /tmp/pc
export PRODUCT=/tmp/pc/src SEGARECOMP_MAIN=/tmp/pc/build/apps/segarecomp/segarecomp WORK="$(mktemp -d)"
```

`$PRODUCT` is the product checkout, `$SEGARECOMP_MAIN` the tool and `$WORK` an empty scratch folder.

## 1. Generate the program you will mod

The fixture runs 90 one-frame turns. Each turn it reads controller 1. While **B** is held it adds 1 to a *score* word at work RAM `0xFF0010`; while **Right** is held it adds 1 to a *position* word at `0xFF0012`.

<!-- sample: exec-main -->
```sh
python3 "$PRODUCT/platforms/genesis/sdk/examples/gameplay/fixture_rom.py" "$WORK/fixture.rom"
sha256sum "$WORK/fixture.rom"
```

A mod names the **exact** image it applies to by this SHA-256, never by a title or a region.

## 2. Create a project

<!-- sample: exec-main -->
```sh
rm -rf "$WORK/my-mod"
"$SEGARECOMP_MAIN" mod init "$WORK/my-mod" --platform genesis --id my-first-mod --template luau \
  --rom-sha256 "$(sha256sum "$WORK/fixture.rom" | cut -d' ' -f1)"
ls "$WORK/my-mod"
"$SEGARECOMP_MAIN" mod check "$WORK/my-mod"
```

The `luau` template gives you `mod.toml`, a HUD script, `types/segarecomp.d.luau` and editor settings for `luau-lsp`.

## 3. Make it change the game

Replace the manifest. It asks for three more capabilities, declares a state schema, and names the **only** guest memory the mod may touch: the two bytes of the score word.

<!-- sample: exec-main -->
```sh
SHA=$(sha256sum "$WORK/fixture.rom" | cut -d' ' -f1)
cat > "$WORK/my-mod/mod.toml" <<TOML
[mod]
id = "my-first-mod"
version = "0.1.0"
name = "My first mod"

[target]
platform = "genesis"

[[target.revision]]
label = "fixture"
sha256 = "$SHA"

[capabilities]
required = ["host.log", "input.read", "memory.read.m68k.work_ram", "memory.write.m68k.work_ram", "overlay.rgba", "state.mod"]

[state]
schema = 1

[[memory]]
revision = "fixture"
space = "m68k.work_ram"
offset = 16
length = 2
access = "read-write"

[[source]]
kind = "luau-source"
path = "scripts/main.luau"
TOML
cat > "$WORK/my-mod/scripts/main.luau" <<'LUAU'
--!strict
-- While C is held, every frame adds 10 to the score and counts the bonus.
local SCORE = 0x10
local granted = 0

function reset()
  granted = 0
  sega.log("my first mod ready")
end

function post_input(frame: number)
  if bit32.band(sega.input.get(1), 0x20) ~= 0 then
    local score = sega.mem.read("m68k.work_ram", SCORE, 2)
    sega.mem.write("m68k.work_ram", SCORE, 2, (score + 10) % 65536)
    granted += 1
  end
end

function render(frame: number)
  sega.overlay.rect(0, 0, 76, 14, 0x000000c0)
  sega.overlay.text(4, 3, "BONUS " .. tostring(granted), 0xffffffff)
end

function save()
  return { granted = granted }
end

function load(saved)
  granted = saved.granted
end
LUAU
"$SEGARECOMP_MAIN" mod check "$WORK/my-mod"
```

Three things to notice:

* `post_input` runs after the pad is sampled and before the game runs the frame, which is a legal phase for a memory write ([lifecycle and phases](/modding/concepts/#lifecycle-phases)).
* The write is **staged**: it is committed when the callback returns without a fault.
* `save` and `load` put your counter into save states and rewind. A mod that changes the game and does not declare `state.mod` cannot take part in them.

## 4. See what the checker refuses

A capability you use but do not declare is an error before anything is packaged. This block must be refused:

<!-- sample: exec-main -->
```sh
cp -r "$WORK/my-mod" "$WORK/broken"
sed -i 's/"input.read", //' "$WORK/broken/mod.toml"
if "$SEGARECOMP_MAIN" mod check "$WORK/broken"; then echo "unexpectedly accepted"; exit 1; fi
```

## 5. Write a test

`tests.toml` belongs to your project and is never packaged. Each scenario is bounded by a frame count, an instruction budget and a timeout. The pad script is `<frame>:<player>:<mask>`; `0x20` is C.

Derive expectations **from your rules**, not from a run: C is held from frame 10 until frame 14, and each of those four frames adds 10 (`0x000a`) to the score word. The position word never moves.

<!-- sample: exec-main -->
```sh
cat > "$WORK/my-mod/tests.toml" <<'TOML'
[[scenario]]
name = "four-bonuses"
frames = 16
budget = 4000000
timeout = 60
input = "10:1:0x20,14:1:0x00"
ram = ["16:4"]
checkpoint = 12
expect_ram_frames = ["00000000", "00000000", "00000000", "00000000", "00000000", "00000000", "00000000", "00000000", "00000000", "00000000", "000a0000", "00140000", "001e0000", "00280000", "00280000", "00280000"]
TOML
"$SEGARECOMP_MAIN" mod test "$WORK/my-mod" --rom "$WORK/fixture.rom" --cc cc --sdk-dir "$PRODUCT/platforms"
```

`mod test` builds a real generated-native program and runs it. `checkpoint` also saves the state at that frame, restores it, and requires the round trip to lose nothing.

## 6. Ask what changed

`diff-run` runs Vanilla and Modded side by side with the same input and reports the first divergence and the guest bytes that differ.

<!-- sample: exec-main -->
```sh
"$SEGARECOMP_MAIN" mod diff-run "$WORK/my-mod" --rom "$WORK/fixture.rom" --cc cc --sdk-dir "$PRODUCT/platforms" \
  --frames 16 --budget 4000000 --timeout 120 --input "10:1:0x20,14:1:0x00" --ram 16:4
```

## 7. Pack and install

Packing is deterministic: the same project gives the same bytes from any folder.

<!-- sample: exec-main -->
```sh
"$SEGARECOMP_MAIN" mod pack "$WORK/my-mod" --out "$WORK/my-mod.segapatch"
"$SEGARECOMP_MAIN" mod pack "$WORK/my-mod" --out "$WORK/again.segapatch"
cmp "$WORK/my-mod.segapatch" "$WORK/again.segapatch"
"$SEGARECOMP_MAIN" mod inspect --json "$WORK/my-mod.segapatch"
```

A Luau-only package asks the player for **consent**; native code asks for **approval** of the exact package identity. Take the identity from the `inspect` output:

<!-- sample: exec-main -->
```sh
ID=$("$SEGARECOMP_MAIN" mod inspect --json "$WORK/my-mod.segapatch" | python3 -c 'import json,sys; print(json.load(sys.stdin)["package_identity"])')
"$SEGARECOMP_MAIN" mod install "$WORK/my-mod.segapatch" --rom "$WORK/fixture.rom" --library "$WORK/library" --approve "$ID"
```

A different image is refused. This block must fail:

<!-- sample: exec-main -->
```sh
cp "$WORK/fixture.rom" "$WORK/other.rom"; printf '\x60\xfe' >> "$WORK/other.rom"
if "$SEGARECOMP_MAIN" mod install "$WORK/my-mod.segapatch" --rom "$WORK/other.rom" --library "$WORK/library"; then echo "unexpectedly accepted"; exit 1; fi
```

## 8. Build the program

<!-- sample: exec-main -->
```sh
ID=$("$SEGARECOMP_MAIN" mod inspect --json "$WORK/my-mod.segapatch" | python3 -c 'import json,sys; print(json.load(sys.stdin)["package_identity"])')
"$SEGARECOMP_MAIN" build --rom "$WORK/fixture.rom" --output "$WORK/program" --cc cc --runtime-dir "$PRODUCT/platforms/genesis" \
  --luau-package "$WORK/my-mod.segapatch" --luau-identity "$ID"
mkdir -p "$WORK/capture"
status=0
SEGARECOMP_CAPTURE_DIR="$WORK/capture" SEGARECOMP_CAPTURE_FIRST=1 SEGARECOMP_CAPTURE_COUNT=16 SEGARECOMP_CAPTURE_RAM=16:4 SEGARECOMP_PAD_SCRIPT="10:1:0x20,25:1:0x00" \
  timeout 120 "$WORK/program/game" --instruction-budget 4000000 2> "$WORK/run.log" || status=$?
grep -E '^MOD_(LOADED|SUMMARY) ' "$WORK/run.log"
test "$status" -eq 1                          # 1 is the normal exit of a completed capture
grep -q '^MOD_SUMMARY .*"faulted":false' "$WORK/run.log"
```

The program is headless, so you will not see a window. **A headless Genesis program starts its mod only during a frame capture**, which the `SEGARECOMP_CAPTURE_*` variables above request. Run without them it plays the program **without** your mod and shows no `MOD_` summary. `MOD_SUMMARY` reports whether the mod faulted and how many writes it committed. `mod test` and `mod diff-run` set the capture up themselves.

**Always give a headless program an explicit budget**: without one it runs until the guest stops. The fixture ends itself after 90 turns with a `reset`; a run that reaches that point reports it as an `unsupported_cpu_form` stop of the `reset` family, which is expected for this fixture. To play a modded program in a window, add `--sdl3-include` and `--sdl3-lib` with your SDL3 headers and library to the build command ([testing and debugging](/modding/testing/)).

## Where to go next

* [Concepts](/modding/concepts/): packages, identity, capabilities and phases.
* [Native C11 mods](/modding/native/) write the same rule as a provider.
* [The published synthetic examples](/modding/examples/) for the Genesis, Master System and Sega CD.
* [Distributing a mod](/modding/distributing/), and the [SDK stability policy](/product/sdk-stability/) for what stays stable.
