; Rocket Knight Adventures (Genesis, USA) widescreen: guest-asm (product ADR 0292/0293), one block in the image's unused 0xff padding.
; The game runs two kinds of code from work RAM, and a recompiled program has none there:
; 1. a shift that a section's record puts at 0xffb1f2 and that turns a block row into its place in the level map. Without it the first section already stops. Its five callers (edits/widescreen.edits) call `stride` instead;
; 2. the horizontal-interrupt handler, which the game copies from the cartridge to 0xffe010 in every frame that has one: colours under water, lava, the bending ground. The interrupt vector points to `raster` instead, which
;    looks which handler stands there. Some of them step through a table of lines by counting up the address inside their own copied instruction; `raster` reads that address where the game keeps it.
free usa 0x000fa100 0x00005f00 0xff
org usa 0x000fa110
stride:
  cmpi.w #0xe981,0xffb1f2
  beq stride_16
  cmpi.w #0xe581,0xffb1f2
  beq stride_4
  cmpi.w #0xe781,0xffb1f2
  beq stride_8
  cmpi.w #0xe381,0xffb1f2
  beq stride_2
  rts
stride_16:
  asl.l #4,d1
  rts
stride_8:
  asl.l #3,d1
  rts
stride_4:
  asl.l #2,d1
  rts
stride_2:
  asl.l #1,d1
  rts
raster:
  cmpi.w #0x4a78,0xffe010
  beq raster_colours
  cmpi.w #0x0c39,0xffe010
  beq raster_lines
  cmpi.w #0x5378,0xffe010
  beq raster_count
raster_done:
  jmp @no_lines
raster_colours:
  cmpi.w #0xf700,0xffe028
  beq raster_all_colours
  jmp @most_colours
raster_all_colours:
  jmp @all_colours
; every other handler talks to the VDP itself: a1 = its control port, a0 = the line's entry in the table
raster_count:
  move.l d0,-(sp)
  move.l a0,-(sp)
  move.l a1,-(sp)
  movea.l #0x00c00004,a1
  subq.w #1,0xffe004
  bpl raster_count_line
  move.w #0x8004,(a1)
  move.l #0x40020010,(a1)
  bra raster_back
raster_count_line:
  move.w #0x8a00,(a1)
  move.l #0x40020010,(a1)
  movea.w 0xffe03e,a0
  move.w (a0),-4(a1)
  addq.w #2,0xffe03e
  bra raster_back
; a table of scrolls, one a line, down to line 0xdc or 0xc0; the lava has a surface too, below which the colours change
raster_lines:
  move.l d0,-(sp)
  move.l a0,-(sp)
  move.l a1,-(sp)
  movea.l #0x00c00004,a1
  move.b 0xffe013,d0
  cmp.b 4(a1),d0
  bhi raster_scroll
  cmpi.w #0x6500,0xffe018
  bne raster_end
  cmpi.w #0x33fc,0xffe024
  beq raster_end
  movea.l (sp)+,a1
  movea.l (sp)+,a0
  move.l (sp)+,d0
  jmp @lava_colours
raster_end:
  move.w #0x8aff,(a1)
  bra raster_back
raster_scroll:
  cmpi.w #0x6500,0xffe018
  beq raster_lava
  move.l 0xffe026,(a1)
  movea.w 0xffe030,a0
  move.w (a0),-4(a1)
  addq.w #2,0xffe030
  bra raster_back
raster_lava:
  move.l #0x40000010,(a1)
  movea.w 0xffe088,a0
  move.w (a0),-4(a1)
  addq.w #2,0xffe088
raster_back:
  movea.l (sp)+,a1
  movea.l (sp)+,a0
  move.l (sp)+,d0
  bra raster_done
