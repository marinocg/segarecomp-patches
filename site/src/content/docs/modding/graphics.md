---
title: "Graphics, HUD and widescreen"
description: HUD overlays, virtual sprites, authored widescreen scenery, declared geometry and Master System presentation changes in mods.
---

Mod graphics are **presentation only**: they change what is shown, never the game, its timing or its memory. See [availability](/modding/availability/).

## What each platform offers

| Output | Genesis | Master System | Sega CD |
| --- | --- | --- | --- |
| HUD rectangles and text | Luau and C11 | Luau and C11 | **none** |
| Positioned overlay layers | yes | see [Master System mods](/product/master-system-mods/) | none |
| Virtual sprites | Luau and C11 | authored patterns and sprites through `sega.present.*` | none |
| Authored widescreen scenery | **C11 only** | none | none |
| Palette mapping and picture offset | not through the mod API | `present.transform` | none |

## HUD overlays

On Genesis the fixed HUD overlay is 128 x 256. Up to four **layers** (each at most 128 x 128) are positioned by an anchor against the picture or the whole presented surface, so a HUD can sit at the edge of a wide picture. A layer that does not fit wholly inside its reference is rejected, never moved or clipped. At most 64 draw requests per callback.

```lua
function render(frame: number)
  sega.overlay.layer(1, "top_right", "presentation", -4, 4, 64, 12, 0)
  sega.overlay.target(1)
  sega.overlay.rect(0, 0, 64, 12, 0x000000c0)
  sega.overlay.text(2, 2, "HELLO", 0xffffffff)
end
```

## Virtual sprites (Genesis)

`sega.sprite.*` (C11: `virtual_sprites`) draws up to 64 sprite-shaped blocks per frame over the finished picture. You supply your own patterns and palette lines (**authored** art). "Verified" sprites that use the game's art need a current verified snapshot, which a **Luau mod never has**; a C11 provider granted `frame.work_ram` can. An invalid set is rejected as a whole, with a stable reason, and nothing is drawn. Calls and limits are in [Luau scripting](/product/luau-scripting/) and [ABI 2](/product/native-sdk-abi-2/).

## Widescreen

The viewer has **generic** widescreen for Genesis games without any mod: it shows what the video chip already holds, which beyond the game's own window is often wrapped or stale. It never makes a game create objects. Read [widescreen and patches](/product/widescreen-and-patches/).

A **game-specific** widescreen mod adds knowledge the engine does not have. In ABI 2 (C11):

* `scenery_window` submits a window of name-table words per plane for the cells beside the picture, using patterns already in video memory.
* `scenery_generic_rows` and `scenery_row_origin` (later ABI minors) handle rows where the generic plane is correct or where the world origin differs per line.
* `view_margin` and `view_left` place the native picture asymmetrically inside the wide view.
* Requiring `frame.vdp` gives the exact-frame `render`; `decline` refuses a frame you cannot explain, which is **not** a fault.

Making **objects** exist beside the picture needs a change to the game's own code, which changes gameplay. Disclose it.

### Declare only what you have verified

```toml
[geometry]
aspect_max = "16:9"

[[scene]]
id = "running"
components = ["hud", "scenery"]
```

A declaration is a **claim the viewer checks per frame**, not a grant. Outside the declared aspect range a package is shown only with the native picture and a notice. Being accepted at a wider aspect does not mean the extra columns are correct: verify them.

The product's [`widescreen-native` example](https://github.com/marinocg/segarecomp/tree/main/platforms/genesis/sdk/examples/widescreen-native) combines authored scenery, a virtual sprite, a HUD and a gameplay change on a synthetic program. Its played test needs SDL3 and is **not** run by this repository's CI.

## Master System presentation

`sega.present.color` remaps a palette colour for presentation, `sega.present.scroll` offsets the picture, and `pattern`, `colors` and `sprite` draw your own art. `sega.frame.sms_vdp` reads copies of video memory and registers. None of it writes the video chip. To change the game's real palette or scrolling, edit its data or variables. The picture is 256 pixels wide; **widescreen is not a supported Master System target**.
