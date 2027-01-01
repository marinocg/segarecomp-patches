; Contra: Hard Corps (Genesis, USA) widescreen: guest-asm (product ADR 0292/0293), one block in the image's unused 0xff padding.
; The game runs two kinds of code from work RAM, and a recompiled program has none there:
; 1. a shift that a scene's record puts at 0xffa124 and that turns a block row (d3) into its place in the level map. Its callers (edits/widescreen.edits) call one of the `stride_...` routines instead; each also does the
;    instruction that stood behind the call, because the call of the original is shorter;
; 2. the horizontal-interrupt handler, which the game copies from the cartridge to 0xffe004 in every frame that has one. The interrupt vector points to `raster` instead, which looks which handler stands there. Some of them
;    step through a table of lines by counting up the address inside their own copied instruction; `raster` reads that address where the game keeps it.
; `left` draws the next column of blocks 96 pixels left of the picture, no longer at its edge; `left_train` does the same for the train, which has a column routine of its own.
free usa 0x000aa258 0x00005da8 0xff
org usa 0x000aa300
stride:
  cmpi.w #0xe943,0xffa124
  beq stride_16
  cmpi.w #0xe743,0xffa124
  beq stride_8
  cmpi.w #0xe543,0xffa124
  beq stride_4
  cmpi.w #0xe343,0xffa124
  beq stride_2
  cmpi.w #0xe24b,0xffa124
  beq stride_half
  rts
stride_16:
  asl.w #4,d3
  rts
stride_8:
  asl.w #3,d3
  rts
stride_4:
  asl.w #2,d3
  rts
stride_2:
  asl.w #1,d3
  rts
stride_half:
  lsr.w #1,d3
  rts
org usa 0x000aa380
stride_map:
  bsr stride
  movea.l 0xffa140,a2
  rts
org usa 0x000aa3a0
stride_column:
  bsr stride
  andi.w #0x1e0,d4
  rts
org usa 0x000aa3c0
stride_row:
  bsr stride
  move.l d0,-(sp)
  move.l a2,d0
  ext.l d3
  add.l d3,d0
  movea.l d0,a2
  move.l (sp)+,d0
  rts
org usa 0x000aa3e0
stride_sum:
  bsr stride
  add.w d2,d3
  rts
org usa 0x000aa400
left:
  subi.w #0x20,d2
  move.w d2,0xffa108
  subi.w #0x60,d2
  jmp @draw_column
org usa 0x000aa420
left_train:
  subi.w #0x20,d2
  move.w d2,0xffa108
  subi.w #0x60,d2
  jmp @draw_train
org usa 0x000aa440
raster:
  cmpi.w #0x0c39,0xffe004
  bne raster_other
; a table of scrolls, one a line, down to the line in the handler's first instruction. a1 = the VDP's control port, a0 = the line's entry in the table.
; This runs in most lines of a picture and must be short: with a hundred cycles more the game does not finish its work in a frame.
raster_lines:
  move.l a1,-(sp)
  movea.l #0x00c00004,a1
  move.l d0,-(sp)
  move.b 0xffe007,d0
  cmpi.b #0xdc,d0
  beq raster_steps
  cmp.b 4(a1),d0
  bls raster_end
  move.l a0,-(sp)
  move.w #0x8a00,(a1)
  move.l 0xffe018,(a1)
  movea.w 0xffe022,a0
  move.w (a0)+,-4(a1)
  move.w a0,0xffe022
  movea.l (sp)+,a0
  move.l (sp)+,d0
  movea.l (sp)+,a1
  jmp @no_lines
raster_end:
  move.w #0x8aff,(a1)
raster_back:
  move.l (sp)+,d0
  movea.l (sp)+,a1
raster_done:
  jmp @no_lines
; the other table: the line where the next step begins, then the scrolls of plane B there
raster_steps:
  cmp.b 4(a1),d0
  bcs raster_end
  move.b 4(a1),d0
  cmp.b 0xffe01d,d0
  bcs raster_back
  move.l a0,-(sp)
  movea.w 0xffe02a,a0
  move.b (a0),0xffe01d
  addq.w #2,0xffe02a
  move.l #0x40020010,(a1)
  movea.w 0xffe042,a0
  move.w (a0)+,-4(a1)
  move.w a0,0xffe042
  move.l #0x78020002,(a1)
  movea.w 0xffe05a,a0
  move.w (a0)+,-4(a1)
  move.w a0,0xffe05a
  movea.l (sp)+,a0
  bra raster_back
raster_other:
  cmpi.w #0x23fc,0xffe004
  beq raster_one
  cmpi.w #0x48e7,0xffe004
  bne raster_done
  jmp @all_columns
; plane A is scrolled anew once: by the game's own word, to 0x100 or to 0
raster_one:
  cmpi.w #0x33f8,0xffe00e
  beq raster_own
  cmpi.w #0x0100,0xffe010
  beq raster_far
  jmp @scroll_none
raster_own:
  jmp @scroll_own
raster_far:
  jmp @scroll_far
; The game fills parts of the video memory with a word by two DMA fills, one for the bytes at even addresses and one for those at odd ones. A recompiled program does not serve a fill that begins at an odd address: `fill`
; and `fill_list` write the same words themselves. fill: d1 = the two register words with the length, d2 = the address command, d5 = the word, d7 = the VDP mode without DMA, a0 = the control port; it leaves d2, d3 and d5 as
; the original does. fill_list: d6 = the length, d5 = the address, a4 = where the word stands, a5 = the control port.
org usa 0x000aa600
fill:
  move.w d7,(a0)
  move.w d5,d3
  andi.w #3,d2
  move.l d2,(a0)
  move.l d1,-(sp)
  bsr fill_words
  move.l (sp)+,d1
  ror.w #8,d5
  rts
org usa 0x000aa640
fill_list:
  move.l d1,-(sp)
  move.w d5,d3
  andi.w #0x3fff,d3
  ori.w #0x4000,d3
  move.w d3,(a5)
  move.w d5,d4
  rol.w #2,d4
  andi.w #3,d4
  move.w d4,(a5)
  move.l d6,d1
  move.w (a4),d3
  bsr fill_words
  move.l (sp)+,d1
  rts
org usa 0x000aa680
; d1 = the two register words, d3 = the word
fill_words:
  move.l a1,-(sp)
  movea.l #0x00c00000,a1
  move.w d1,d0
  andi.w #0xff,d0
  swap d1
  lsl.w #8,d1
  or.w d0,d1
  addq.w #1,d1
  move.w d3,d0
  swap d0
  move.w d3,d0
fill_eight:
  subq.w #8,d1
  bcs fill_rest
  move.l d0,(a1)
  move.l d0,(a1)
  move.l d0,(a1)
  move.l d0,(a1)
  bra fill_eight
fill_rest:
  addq.w #8,d1
  beq fill_done
fill_word:
  move.w d3,(a1)
  subq.w #1,d1
  bne fill_word
fill_done:
  movea.l (sp)+,a1
  rts

; The game puts who comes in from a side of the picture, not at a place of the level, just beside the picture: right of it from 0x1c8 on, left of it below 0x80 (the picture begins at 0x80). Now 64 pixels further out,
; beside a view of 2:1. Places above or inside the picture stay. d3 = x, d4 = y, d5 = 0 for a place of the picture, d7 = who.
org usa 0x000aa700
at_side:
  move.w d7,d2
  tst.w d5
  beq side_fixed
  jmp @place_level
side_fixed:
  cmpi.w #0x01c8,d3
  bcs side_left
  cmpi.w #0x0200,d3
  bcc side_done
  addi.w #0x0040,d3
  bra side_done
side_left:
  cmpi.w #0x0050,d3
  bcs side_done
  cmpi.w #0x0080,d3
  bcc side_done
  subi.w #0x0040,d3
side_done:
  jmp @place_picture
