; Ristar (USA / Europe, September 1994) widescreen: guest-asm (product ADR 0292/0293), one block in the image's unused 0xff padding, called by the edits in edits/widescreen.edits.
free usa 0x000621c8 0x00001e38 0xff
org usa 0x00062200
; An object of the stage's list comes and goes by its distance from the middle of the picture; the list names the distance. 192 .. 320 pixels become 64 more. Smaller and larger ones mean something else.
; In: d4 = its place, d1 = the middle, a4 = its entry. Out: d4 = the distance, d6 = the limit.
reach_come:
  move.w 0x12(a4),d6
  cmpi.w #0x00c0,d6
  blt reach_come_kept
  cmpi.w #0x0140,d6
  bgt reach_come_kept
  addi.w #0x0040,d6
reach_come_kept:
  sub.w d1,d4
  bpl reach_come_done
  neg.w d4
reach_come_done:
  rts
org usa 0x00062240
; The same for the check that puts it away. In: d1 = its place, d4 = the middle. Out: d1 = the distance, d3 = the limit.
reach_go:
  move.w 0x12(a4),d3
  cmpi.w #0x00c0,d3
  blt reach_go_kept
  cmpi.w #0x0140,d3
  bgt reach_go_kept
  addi.w #0x0040,d3
reach_go_kept:
  sub.w d4,d1
  bpl reach_go_done
  neg.w d1
reach_go_done:
  rts
org usa 0x00062280
; Is the object drawn? d5 = the camera - 128. Out: d1 = its place in sprite coordinates, "higher" when it is too far away. The limits are 96 pixels wider on the left and 112 on the right.
drawn:
  move.w 0x20(a0),d1
  sub.w d5,d1
  move.w d1,d7
  addi.w #0x0060,d7
  cmpi.w #0x02c0,d7
  rts
org usa 0x000622a0
; The horizontal place of one sprite. The hardware keeps nine bits, so what is too far left would come back on the right and the other way round: such a sprite is put out of sight. 0 is kept for objects that mean to hide others.
; In: d0 = the sprite's own offset, d3 = the object's place, a0 = the object. Out: d0.
place:
  add.w d3,d0
  bmi place_away
  cmpi.w #0x01ff,d0
  bhi place_away
  tst.w d0
  bne place_done
  move.b 2(a0),d0
  andi.w #0x0020,d0
  beq place_away
  moveq #0,d0
  rts
place_away:
  moveq #1,d0
place_done:
  rts
org usa 0x00062300
; Where a stage begins. The game unpacks a small program with its tables to 0xff9000 and runs it there; a recompiled program has none in work RAM. This is this package's own routine for the same task: it lets the game
; unpack, reads the tables where the game has put them (they stay the game's own data) and sets the camera of both planes, the ends of the course and the place of the player.
; In: a0 = the packed block. Out: a0 = the player.
begin:
  movea.l #0x00ff9000,a1
  jsr @unpack
  move.l #0x00ff9074,d2
  moveq #0,d0
  move.b 0xffe57d,d0
  bsr begin_entry
  movea.l #0x00fff000,a1
  bsr begin_camera
  moveq #0,d0
  move.b 0xffe57d,d0
  addi.l #0x00ff92e4,d0
  movea.l d0,a2
  moveq #0,d0
  move.b (a2),d0
  move.l #0x00ff9318,d2
  bsr begin_entry
  movea.l #0x00fff080,a1
  bsr begin_camera
  move.w #0x0024,0xffc000
  moveq #0,d0
  move.b 0xffe57d,d0
  lsl.l #3,d0
  addi.l #0x00ff93be,d0
  movea.l d0,a2
  move.w (a2),0xffe504
  move.w 2(a2),d1
  move.w d1,0xffe5ae
  addi.w #0x0030,d1
  move.w d1,0xffe502
  move.w 4(a2),0xffe506
  move.w 6(a2),0xffe508
  movea.l #0x00ffc000,a0
  moveq #0,d0
  move.b 0xffe57d,d0
  cmpi.w #4,d0
  beq begin_palace
  move.l #0x00ff958e,d2
  bsr begin_entry
  move.w (a2),0x20(a0)
  move.w 2(a2),0x24(a0)
  rts
; The palace has more places to begin at than the others: they stand in a table of their own, player first.
begin_palace:
  moveq #0,d0
  move.w 0xfffe40,d0
  lsl.w #3,d0
  addi.l #0x00ff9832,d0
  movea.l d0,a2
  move.w (a2),0x20(a0)
  move.w 2(a2),0x24(a0)
  addq.l #4,a2
  movea.l #0x00fff000,a1
; The camera of one plane, now and in the frame before.
begin_camera:
  move.w (a2),d1
  move.w d1,0x20(a1)
  move.w d1,0x30(a1)
  move.w 2(a2),d1
  move.w d1,0x24(a1)
  move.w d1,0x34(a1)
  rts
; a2 = the entry of three places of four bytes that number d0 has in the table d2, at the place where the player begins again.
begin_entry:
  move.l d0,d1
  add.l d0,d0
  add.l d1,d0
  add.l d0,d0
  add.l d0,d0
  add.l d0,d2
  moveq #0,d1
  move.b 0xffe5a2,d1
  add.l d1,d1
  add.l d1,d1
  add.l d1,d2
  movea.l d2,a2
  rts
