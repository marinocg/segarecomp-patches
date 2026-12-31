; Altered Beast (Genesis, USA, Europe) widescreen: guest-asm (product ADR 0292/0293), one block in the image's unused 0xff padding.
; The game's front plane is 512 pixels wide. 0xffb214 is the distance from the left edge of the picture to the end of the round, 0xffb218 the place of the picture in the game's block buffer, 0xffb21c the plane's scroll.
free usa 0x0000ca78 0x00000588 0xff
; The whole plane is drawn when a round begins and after a change into a beast: 512 pixels from 96 left of the picture on. A wide view at the beginning of a round needs 128 pixels right of the picture, so they begin 32 pixels
; further right; towards the end of the round they begin up to 80 further left, for then the view stands left of the picture.
org usa 0x0000ca80
first_drawing:
  move.w 0xffb214,d1
  subi.w #0x0190,d1
  andi.w #0xfff0,d1
  cmpi.w #0x0020,d1
  ble first_near
  moveq #0x20,d1
first_near:
  jmp first_go
org usa 0x0000cac0
; a column of blocks, 80 pixels right of the picture
next_column:
  cmpi.w #0x0190,0xffb214
  bcs next_none
  move.w 0xffb21c,d1
  subi.w #0x0010,d1
  jmp @draw_column
next_none:
  rts
org usa 0x0000cae0
first_go:
  movea.l 0xffb164,a5
  move.w 0xffb21c,d3
  add.w d1,d3
  neg.w d3
  asr.w #4,d3
  andi.w #0x001f,d3
  moveq #0x1f,d6
  sub.w d3,d6
  move.w 0xffb218,d0
  add.w d0,d1
  asr.w #4,d1
  add.w d1,d3
  jmp @draw_plane
; The sound of the game. The music driver and the six voices are Z80 programs that take each other's place in the Z80's memory. upload: a5 = the program, d0 = its blocks of 16 bytes less one, d2 = 1 for the driver, d7 = the
; part of a voice that is played. The Z80 is first parked in an endless loop, then the program is written around that loop, and last the four bytes that tell the programs apart.
org usa 0x0000cb80
boot_sound:
  jsr @sound_reset
  moveq #1,d7
  lea 0x0001376c,a5
  bsr voice_whole
  lea 0x000153ac,a5
  bsr voice_whole
  lea 0x00017234,a5
  bsr voice_whole
  jmp @sound_driver
org usa 0x0000cbc0
driver_in:
  lea 0x0001919e,a5
  move.w #0x01cb,d0
  moveq #1,d2
  jmp upload
org usa 0x0000cbe0
voice_in:
  moveq #0,d2
  jmp upload
voice_whole:
  move.w #0x01c4,d0
  bra voice_in
upload:
  move.l d1,-(sp)
  move.l a3,-(sp)
  move.l a4,-(sp)
  movea.l #0x00a11100,a3
  movea.l a5,a4
  bsr hold
  bsr park
  bsr pulse
  bsr hold
upload_block:
  moveq #15,d1
upload_byte:
  move.b (a5)+,(a6)+
  dbra d1,upload_byte
  dbra d0,upload_block
  movea.l #0x00a00000,a6
  tst.w d2
  beq upload_part
  move.b 0xfffe20,0x1d03(a6)
  move.b 0xfffe20,0x1d04(a6)
  bra upload_last
upload_part:
  move.b d7,0x017f(a6)
upload_last:
  bsr park
  move.w #0,(a3)
  bsr hold
  move.b (a4),(a6)
  move.b 1(a4),1(a6)
  move.b 2(a4),2(a6)
  move.b 0x1a(a4),0x1a(a6)
  bsr pulse
  movea.l (sp)+,a4
  movea.l (sp)+,a3
  move.l (sp)+,d1
  rts
; the Z80 lets go of its bus
hold:
  move.w #0x0100,(a3)
hold_wait:
  move.w (a3),d1
  andi.w #0x0100,d1
  bne hold_wait
  rts
; di, and a jump to itself
park:
  movea.l #0x00a00000,a6
  move.b #0xf3,(a6)
  move.b #0x18,1(a6)
  move.b #0xfe,2(a6)
  rts
; the Z80 begins anew
pulse:
  move.w #0,0x0100(a3)
  move.w #0,(a3)
  moveq #9,d1
pulse_wait:
  nop
  dbra d1,pulse_wait
  move.w #0x0100,0x0100(a3)
  rts
; Where things come from. The list of a round places what comes from a side 16 to 48 pixels beside the picture, which a wide view shows. So it stands 84 pixels further out, beside a view of 2:1. What falls from above or
; rises from the ground inside the picture stays where it is. d0 = the place in the list, a6 = the new thing.
org usa 0x0000cd00
come_in:
  add.l 0xffb214,d0
  swap d0
  cmpi.w #0x01b8,d0
  bcs come_left
  cmpi.w #0x023c,d0
  bhi come_there
  addi.w #0x0054,d0
  cmpi.w #0x0224,d0
  bcc come_far
  move.w #0x0224,d0
come_far:
  cmpi.w #0x023c,d0
  bls come_there
  move.w #0x023c,d0
  bra come_there
come_left:
  cmpi.w #0x0080,d0
  bhi come_there
  cmpi.w #0x0040,d0
  bcs come_there
  subi.w #0x0054,d0
  bcs come_first
  cmpi.w #0x0008,d0
  bcs come_first
  cmpi.w #0x001c,d0
  bls come_there
  move.w #0x001c,d0
  bra come_there
come_first:
  move.w #0x0008,d0
come_there:
  swap d0
  move.l d0,0x18(a6)
  jmp @come_in_done
