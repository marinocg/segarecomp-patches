; Gunstar Heroes (Genesis, USA) widescreen: guest-asm (product ADR 0292/0293), one block in the image's unused 0xff padding.
; The game copies one of six short horizontal-interrupt handlers from the cartridge to 0xffee00 and lets the interrupt vector point there. A recompiled program has no code for work RAM, so those interrupts would be lost: the
; story after the logos would stay black and the split screens would not split. The vector (edits/widescreen.edits) points here instead: raster looks which handler the game has put there and runs the cartridge's own copy.
free usa 0x0007fb0c 0x000004f4 0xff
org usa 0x0007fb10
raster:
  cmpi.w #0x23fc,0xffee00
  beq raster_colour
  cmpi.w #0x46fc,0xffee00
  bne raster_none
  cmpi.w #0x4000,0xffee06
  beq raster_plane_a
  cmpi.w #0x4002,0xffee06
  beq raster_plane_b
  cmpi.w #0x7000,0xffee06
  beq raster_both
  cmpi.w #0x48e7,0xffee04
  beq raster_split
  cmpi.w #0x3f00,0xffee04
  beq raster_story
; the game has put a bare return there
raster_none:
  jmp @lines_none
raster_colour:
  jmp @lines_colour
raster_plane_a:
  jmp @lines_plane_a
raster_plane_b:
  jmp @lines_plane_b
raster_both:
  jmp @lines_both
raster_split:
  jmp @lines_split
raster_story:
  jmp @lines_story
