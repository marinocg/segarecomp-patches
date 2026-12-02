---
title: "Luau scripting"
description: Writing gameplay and HUD mods in Luau, with the lifecycle callbacks, the sega API, editor setup, limits and the trust model.
---

Luau scripts are the shortest way to change gameplay or draw a HUD. They are **restricted, not sandboxed**: Luau is not a security boundary, and players should install only scripts they trust. See [availability](/modding/availability/).

The authoritative references are [Luau scripting](/product/luau-scripting/), the generated [API reference](/product/luau-api/) and the [trust policy](/product/luau-trust-policy/). Start with the [tutorial](/modding/first-mod/).

## A script's shape

Define the callbacks you need as globals. All are optional.

```lua
--!strict
local count = 0

function reset()                    -- before the first frame; not run after a state restore
  count = 0
  sega.log("ready")
end

function frame_begin(frame: number) end
function input(frame: number) end       -- may replace what the game reads
function post_input(frame: number) end  -- may write declared work RAM
function frame_end(frame: number) end

function render(frame: number)          -- drawing only; no guest writes
  sega.overlay.text(2, 2, "COUNT " .. tostring(count), 0xffffffff)
end

function save() return { count = count } end
function load(saved) count = saved.count end
```

## The API in groups

| Group | Does | Capability |
| --- | --- | --- |
| `sega.log` | one bounded log line | `host.log` |
| `sega.mem.read` / `write` | declared work RAM, 1, 2 or 4 bytes (Master System: 1 or 2) | `memory.read.<space>` / `memory.write.<space>` |
| `sega.input.get` / `set` | read the pad, or replace what the game reads this frame | `input.read` / `input.intercept` |
| `sega.overlay.rect` / `text` | HUD rectangles and text (Genesis, Master System) | `overlay.rgba` |
| `sega.overlay.layer` / `target`, `sega.scene` | positioned layers and scene names (Genesis) | `overlay.rgba` |
| `sega.sprite.*` | Genesis virtual sprites drawn over the picture | `overlay.rgba` |
| `sega.present.*` | Master System palette mapping, offset and authored sprites | `present.transform`, `overlay.rgba` |
| `sega.audio.*` | the game's own sounds through declared mappings | `audio.command.send` / `audio.event.read` |

Signatures and phases are in the [API reference](/product/luau-api/). The space names are `m68k.work_ram` (Genesis), `z80.work_ram` (Master System) and `main.work_ram` (Sega CD), with a few read-only spaces per platform. Sega CD has **no** overlay or graphics output.

## Which program runs your script

On Genesis there are two paths, chosen by what the package requires:

* A package that needs only `host.log` and `overlay.rgba` uses the HUD seam: the played program runs `reset` once and `render` for each presented frame.
* A package that needs more (phases, memory, input, state, audio) links the mod scheduler, headless or played.

`mod session` is a **diagnostic** tool with a synthetic picture, not the Genesis machine. Use [`mod test` and `mod diff-run`](/modding/testing/) to observe real behaviour.

## Language limits

* No `os`, `io`, `debug`, `require`, `load`, coroutines, files, network, clock or process access. `math.random` is deterministic.
* The host chooses compile options: `--!optimize`, `--!native` and `@native` are refused. There is no JIT, and packages carry source only.
* Defaults: 4 MiB of memory per mod, 100000 budget units per callback and 400000 per frame. A manifest may lower these in `[limits]`, never raise them.
* The watchdog is **best effort**: one long library call is not interrupted and can stall the program.
* Keep state in `save()`. Do not rely on weak tables, or on `pairs` order over tables with non-number, non-string keys.
* In a mod with several scripts the scripts share globals; in a hot loop bind a global once (`local read = sega.mem.read`).

## Checking and editor support

`segarecomp mod check` verifies the script against the API table: an unknown name (`E_LUAU_API`), an undeclared capability (`E_LUAU_CAPABILITY`) or a statically wrong argument (`E_LUAU_TYPE`) is reported with file and line. `mod build` also compiles it (`E_LUAU_SYNTAX`).

`mod init --template luau` writes `types/segarecomp.d.luau`, `.luaurc` and VS Code settings for the [Luau Language Server](https://github.com/JohnnyMorganz/luau-lsp). The product has not tested that extension; `mod check` is the gate.

## Function hooks

Luau hook callbacks are **not supported**; a Luau package that declares hooks is refused at build. Hooks need [native code](/modding/hooks/).
