; Alien Storm (World) widescreen: guest-asm (product ADR 0292/0293), one block in the image's unused 0xff padding.
; 0xfff388 is the camera (0x1000 at the beginning of a street), 0xfff346 the next column of the street to draw, less 320, 0xfff348 where the street ends, 0xfff35e: the scene is a run, 0xfff30b: it is seen through the eyes
; of a player. The view of 2:1 is 128 pixels wider than the picture. It stands in its middle, but never left of the street's beginning or right of its end: the room on its two sides is 128 in all.
free world 0x000217f0 0x00000400 0xff

; d0 = the next column less 320: a street draws it when the view needs it
org world 0x00021820
look_run:
  cmpi.l #0x00034000,d2
  bne look_as_before
  subi.w #0x0030,d0
look_as_before:
  cmp.w 0xfff388,d0
  ble look_draw_run
look_no:
  jmp @columns_done

org world 0x00021840
look_street:
  tst.w 0xfff386
  beq look_no
  move.w d7,-(sp)
  bsr room_left
  add.w d7,d0
  move.w (sp)+,d7
  subi.w #0x0080,d0
  cmp.w 0xfff388,d0
  bgt look_no
  move.w 0xfff346,d0
  subi.w #0x1000,d0
  jmp @draw_column
look_draw_run:
  move.w 0xfff346,d0
  cmpi.l #0x00034000,d2
  bne look_go
  cmp.w 0xfff3b4,d0
  blt look_go
  sub.w 0xfff3b6,d0
look_go:
  jmp @draw_column

; the first column of a scene: whole columns left of the camera, as many as the view can show
org world 0x00021a00
first_column:
  move.w d7,-(sp)
  bsr room_left
  addi.w #0x000f,d7
  andi.w #0xfff0,d7
  move.w 0xfff388,d0
  subi.w #0x1000,d0
  andi.w #0xfff0,d0
  cmp.w d7,d0
  ble first_near
  move.w d7,d0
first_near:
  move.w (sp)+,d7
  move.w d0,d1
  lsr.w #2,d1
  sub.w d1,0xfff392
  neg.w d0
  add.w 0xfff388,d0
  subi.w #0x0140,d0
  move.w d0,0xfff346
  rts

; A run with the great alien at its right edge is looked at from further right: up to 128 pixels are seen behind the players.
org world 0x00021a60
room_behind:
  tst.b 0xfff30b
  bne room_left
  tst.b 0xfff35e
  beq room_left
  move.w #0x0080,d7
  rts

org world 0x000218e0
piece_shown:
  cmpi.w #0x0200,d4
  bcc piece_far
  tst.w d4
  beq piece_out
  add.w d4,d6
  cmpi.w #0x0080,d6
  bhi piece_in
  move.w d7,-(sp)
  bsr room_behind
  neg.w d7
  addi.w #0x0080,d7
  cmp.w d7,d6
  bls piece_out_pop
  move.w (sp)+,d7
piece_in:
  jmp @piece_kept
piece_far:
  cmpi.w #0x0240,d4
  bcc piece_out
  move.w d7,-(sp)
  bsr room_left
  add.w d4,d7
  cmpi.w #0x0240,d7
  bcc piece_out_pop
  move.w (sp)+,d7
  add.w d4,d6
  bra piece_in
piece_out_pop:
  move.w (sp)+,d7
piece_out:
  jmp @piece_left_out

; d7 = the pixels of the 2:1 view that lie left of the picture, 0 to 128
org world 0x00021960
room_left:
  tst.b 0xfff30b
  bne room_middle
  tst.b 0xfff35e
  bne room_middle
  move.w 0xfff348,d7
  cmpi.w #0x1280,d7
  bls room_end
  move.w #0x1280,d7
room_end:
  sub.w 0xfff388,d7
  cmpi.w #0x0040,d7
  bcc room_begin
  neg.w d7
  addi.w #0x0080,d7
  rts
room_begin:
  move.w 0xfff388,d7
  subi.w #0x1000,d7
  cmpi.w #0x0040,d7
  bcs room_done
room_middle:
  moveq #0x40,d7
room_done:
  rts

; d3 = the camera, a1 = the place beside it in the list
org world 0x000219c0
come_in:
  move.w d7,-(sp)
  move.w (a1)+,d0
  bmi come_left
  cmpi.w #0x0800,d0
  bcc come_there
  cmpi.w #0x0140,d0
  bcs come_done
  bsr room_left
  subi.w #0x0088,d7
  sub.w d7,d0
  bra come_done
come_left:
  bsr room_left
  sub.w d7,d0
  bra come_done
come_there:
  subi.w #0x0800,d0
come_done:
  move.w (sp)+,d7
  add.w d0,d3
  move.w d3,0x0010(a6)
  rts
