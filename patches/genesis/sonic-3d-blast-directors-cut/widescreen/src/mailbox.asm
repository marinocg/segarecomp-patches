; Sonic 3D Blast Director's Cut (Genesis) widescreen: guest-asm (product ADR 0292/0293), one block in the image's unused zero padding.
; The game keeps no scenery beside its picture: every cell of the foreground has a tile of its own in video memory, and there is no room for more of them. The provider draws the margins itself, from the level's own blocks and
; tiles in the cartridge. It cannot read that much of the cartridge, so it asks for it: the long at 0xfff184 is an address (with a key at 0xfff180), and serve copies the 1600 bytes there to 0xfff1a0, writes the address at 0xfff188
; and clears the key. 0xfff180-0xfff7f3 is work RAM that the game does not use while it has a level (what it unpacks and clears before one ends at 0xfff17b).
free directors-cut 0x000f7600 0x00000a00 0x00
org directors-cut 0x000f7600
serve:
  cmpi.l #0x4d41494c,0xfff180
  bne serve_none
  move.l d7,-(sp)
  move.l a0,-(sp)
  move.l a1,-(sp)
  move.l 0xfff184,a0
  lea 0xfff1a0,a1
  move.w #49,d7
serve_more:
  move.l (a0)+,(a1)+
  move.l (a0)+,(a1)+
  move.l (a0)+,(a1)+
  move.l (a0)+,(a1)+
  move.l (a0)+,(a1)+
  move.l (a0)+,(a1)+
  move.l (a0)+,(a1)+
  move.l (a0)+,(a1)+
  dbf d7,serve_more
  move.l 0xfff184,0xfff188
  clr.l 0xfff180
  move.l (sp)+,a1
  move.l (sp)+,a0
  move.l (sp)+,d7
serve_none:
  rts
; the vertical interrupt while the game loads and fades
org directors-cut 0x000f7660
hook_wait:
  bsr serve
  move.w #1,0xff06fc
  jmp @interrupt_end
; ... and while it plays, after its own work
org directors-cut 0x000f7680
hook_play:
  bsr serve
  move.w #1,0xff06fc
  jmp @play_interrupt_next
; the first stage of a new game: the choice on the title is asked for with 0xa550 + the stage's number - 1 at 0xfff7f0
org directors-cut 0x000f76a0
hook_stage:
  move.w 0xfff7f0,d0
  clr.w 0xfff7f0
  subi.w #0xa550,d0
  cmpi.w #22,d0
  bcc stage_own
  addq.w #1,d0
  move.w d0,0xff06b8
stage_own:
  move.w 0xff06b8,d0
  rts
; An object is seen (its art is loaded, its sprites are made) 64 pixels further on both sides. d0 = its place less the camera d5, (a6)+ = the width of the places in the picture.
org directors-cut 0x000f76d0
hook_object:
  sub.w d5,d0
  move.w (a6)+,d1
  addi.w #128,d1
  addi.w #64,d0
  cmp.w d1,d0
  bhi object_out
  subi.w #64,d0
  jmp @object_seen
object_out:
  jmp @object_unseen
; the same for what is drawn without an object
org directors-cut 0x000f7700
hook_effect:
  sub.w 0xff0896,d0
  add.w 4(a6),d0
  move.w (a6)+,d4
  addi.w #128,d4
  addi.w #64,d0
  cmp.w d4,d0
  bhi effect_out
  subi.w #64,d0
  jmp @effect_seen
effect_out:
  jmp @effect_unseen
; for the sparks of a collected ring and the like
org directors-cut 0x000f7730
hook_spark:
  sub.w d3,d1
  addi.w #64,d1
  cmpi.w #0x1c8,d1
  bhi spark_out
  subi.w #64,d1
  jmp @spark_seen
spark_out:
  jmp @spark_unseen
; and for lost rings, birds and shots, whose places are measured from 64 pixels further left (see the edits)
org directors-cut 0x000f7750
hook_loose:
  subi.w #64,d1
  move.w d1,18(a3)
  add.w a4,d1
  jmp @loose_seen
; The horizontal interrupt's vector points to work RAM, where the game puts one of two short handlers of the cartridge, or a bare return. A recompiled program has no code there, so the film and the logos would lose their lines: the
; vector (see the edits) points here instead, and raster runs the cartridge's own copy of the handler that is there.
org directors-cut 0x000f7770
raster:
  cmpi.w #0x2a87,0xff0522
  beq raster_words
  cmpi.w #0x33da,0xff0522
  beq raster_colour
  jmp @raster_none
raster_words:
  jmp @raster_words_own
raster_colour:
  jmp @raster_colour_own
