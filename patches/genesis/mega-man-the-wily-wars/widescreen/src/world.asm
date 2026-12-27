; Mega Man: The Wily Wars (Europe): the stage beside the 256-pixel picture.
; A stage is a map of rooms of 16 x 15 blocks. Each word of the map names a room (low byte) and says where it is open (0x1000 right, 0x2000 left): rooms that are open to each other are one section, and the camera stays inside it.
; The game keeps 17 columns of blocks in a plane that holds 32. These routines keep up to 30 columns of the section, enough for a view of 2:1 (448 pixels) at any place of it, and let the game's figures live in that view.
;   frame   : once a frame in play (in place of the routine that sets out figures at the picture's edges)
;   load    : when a stage has been read (after the game's routine that draws its first picture)
;   room    : when a room has been entered (in place of the routine that sets out all the figures of the picture)
;   row     : when the picture goes up or down and one more line of blocks is drawn
;   seen    : is a figure in the view? (the horizontal half of the game's own test)
;   far     : is a waiting figure too far away to be kept?
;   spot    : a piece's place on the line: never 0, which would hide the pieces behind it
; The game's: 0xFFA1DA the camera: +4 the map, +1A the row of rooms, +1E the map's width, +46 the place. Theirs: 0xFFF800 / F802 the first column that is drawn and the one after the last, F804 / F806 the view (pixels), F808 / F80A the section,
; F80C / F80E the view one frame ago, F810 the column wanted, or -1: the margins of the room that begins are there already, F818 .. F827 a line of blocks.
free europe 0x0014a350 0x00000800 0xff
org europe 0x0014a350
; the ways in, four bytes each
  bra.w frame
  bra.w room
  bra.w seen
  bra.w far
  bra.w spot_a
  bra.w spot_b
  bra.w load
  bra.w row
; A stage has been read: the game draws its picture, then the columns beside it are drawn at once, while the screen is dark.
load:
  jsr @draw_picture
  bsr limits
  move.w 0xffa220,d0
  asr.w #4,d0
  move.w d0,0xfff800
  addi.w #16,d0
  move.w d0,0xfff802
  move.l d2,-(sp)
  moveq #14,d2
load_column:
  bsr.w frame_hi
  dbra d2,load_column
  move.w #0xffff,0xfff810
  move.l (sp)+,d2
  rts
frame:
  bsr limits
  ; The doors, what starts a boss behind the last one, and the other things a room starts have no place on the line: the game sets them out as soon as an edge of its picture is in their room, and looks again every frame,
  ; also past the end of a section and when nothing moves. So the two rooms its own routine would look at are looked at here, at a place where no stage has a figure.
  move.w 0xffa220,d1
  subi.w #24,d1
  bsr specials
  move.w 0xffa220,d1
  addi.w #264,d1
  bsr specials
  ; figures at the edges of the view, when it has moved
  move.w 0xfff806,d1
  cmp.w 0xfff80e,d1
  ble.s frame_left
  move.w d1,d0
  addi.w #16,d0
  bsr set_out
frame_left:
  move.w 0xfff804,d0
  cmp.w 0xfff80c,d0
  bge.s frame_draw
  move.w d0,d1
  subi.w #16,d1
  bsr set_out
frame_draw:
  move.l 0xfff804,0xfff80c
  ; the columns that are there: those of the picture always, and none outside the view
  move.w 0xffa220,d0
  asr.w #4,d0
  move.w d0,d1
  addi.w #16,d1
  cmp.w 0xfff800,d0
  bge.s frame_lo
  move.w d0,0xfff800
frame_lo:
  cmp.w 0xfff802,d1
  ble.s frame_hi
  move.w d1,0xfff802
frame_hi:
  move.w 0xfff804,d0
  asr.w #4,d0
  cmp.w 0xfff800,d0
  ble.s frame_lo_in
  move.w d0,0xfff800
frame_lo_in:
  move.w 0xfff806,d1
  addi.w #15,d1
  asr.w #4,d1
  cmp.w 0xfff802,d1
  bge.s frame_hi_in
  move.w d1,0xfff802
frame_hi_in:
  ; one more column a frame: at the right, or else at the left
  cmp.w 0xfff802,d1
  ble.s frame_more_left
  move.w 0xfff802,d0
  addq.w #1,0xfff802
  bra.s column
frame_more_left:
  cmp.w 0xfff800,d0
  bge.s frame_end
  subq.w #1,0xfff800
  move.w 0xfff800,d0
  bra.s column
frame_end:
  rts
; Draw column d0 of the row of rooms with the game's own routine.
column:
  move.w d0,0xfff810
  move.w 0xffa1f4,d1
  ext.l d1
  move.l d1,-(sp)
  asr.w #4,d0
  ext.l d0
  move.l d0,-(sp)
  jsr @room_of
  addq.l #8,sp
  tst.l d0
  beq.s frame_end
  move.l d0,-(sp)
  moveq #15,d0
  and.w 0xfff810,d0
  move.l d0,-(sp)
  move.w 0xfff810,d0
  lsl.w #2,d0
  andi.l #0x7c,d0
  move.l d0,-(sp)
  jsr @draw_column
  addq.l #8,sp
  addq.l #4,sp
  rts
room:
  bsr limits
  move.l 0xfff804,0xfff80c
  tst.w 0xfff810
  bmi.s room_there
  move.w 0xffa220,d0
  asr.w #4,d0
  move.w d0,0xfff800
  addi.w #16,d0
  bra.s room_drawn
room_there:
  clr.w 0xfff810
  move.w 0xfff804,d0
  asr.w #4,d0
  move.w d0,0xfff800
  move.w 0xfff806,d0
  addi.w #15,d0
  asr.w #4,d0
room_drawn:
  move.w d0,0xfff802
  move.w 0xfff804,d1
  move.w 0xfff806,d0
  addi.w #16,d0
; Set out the figures from d1 to d0, but none of another section. The list is the caller's argument.
set_out:
  cmp.w 0xfff808,d1
  bge.s set_out_l
  move.w 0xfff808,d1
set_out_l:
  cmp.w 0xfff80a,d0
  ble.s set_out_r
  move.w 0xfff80a,d0
set_out_r:
  cmp.w d1,d0
  ble.s set_out_end
  move.l d2,-(sp)
  move.l d3,-(sp)
  move.w d1,d2
  move.w d0,d3
; room by room: the game's routine looks into a room at every 256th place from the first one, and would miss the last room of a line that starts inside one
set_out_room:
  move.w d2,d1
  ori.w #255,d2
  addq.w #1,d2
  move.w d2,d0
  cmp.w d3,d0
  ble.s set_out_piece
  move.w d3,d0
set_out_piece:
  bsr.s set_out_line
  cmp.w d3,d2
  blt.s set_out_room
  move.l (sp)+,d3
  move.l (sp)+,d2
set_out_end:
  rts
; What a room starts, without its figures: d1 is any place in the room.
specials:
  andi.w #0xff00,d1
  addq.w #1,d1
  move.w d1,d0
  addq.w #1,d0
set_out_line:
  move.l 0xfff814,-(sp)
  ext.l d0
  move.l d0,-(sp)
  ext.l d1
  move.l d1,-(sp)
  jsr @set_out_range
  addq.l #8,sp
  addq.l #4,sp
  rts
; The picture goes up or down into the next row of rooms, and the game draws one more line of blocks (its arguments: the place in the plane, the line, the room): the same line of the rooms beside it is drawn too.
row:
  move.l 12(sp),-(sp)
  move.l 12(sp),-(sp)
  move.l 12(sp),-(sp)
  jsr @draw_row
  addq.l #8,sp
  addq.l #4,sp
  move.l d2,-(sp)
  move.l d3,-(sp)
  move.l d4,-(sp)
  move.w 18(sp),d3
  move.w 22(sp),d4
  move.w 0xffa1f4,d2
  move.l d2,-(sp)
  move.l 0xffa1da,d0
  cmpi.l #0x31b0,d0
  bne.s row_down
  subq.w #1,0xffa1f4
  bra.s row_limits
row_down:
  addq.w #1,0xffa1f4
row_limits:
  bsr limits
  move.w 0xfff804,d2
  asr.w #4,d2
row_next:
  move.w 0xfff806,d0
  addi.w #15,d0
  asr.w #4,d0
  cmp.w d0,d2
  bge.w row_end
  move.w 0xffa220,d0
  asr.w #4,d0
  cmp.w d0,d2
  blt.s row_put
  addi.w #16,d0
  cmp.w d0,d2
  blt.w row_skip
row_put:
  move.w 0xffa1f4,d1
  ext.l d1
  move.l d1,-(sp)
  move.w d2,d0
  asr.w #4,d0
  ext.l d0
  move.l d0,-(sp)
  jsr @room_of
  addq.l #8,sp
  tst.l d0
  beq.s row_skip
  move.l d0,d1
  moveq #0,d0
  move.w d4,d0
  lsl.w #4,d0
  add.l d0,d1
  moveq #15,d0
  and.w d2,d0
  add.l d0,d1
  movea.l d1,a0
  moveq #15,d0
  and.w d2,d0
  addi.l #0xfffff818,d0
  movea.l d0,a1
  move.b (a0),(a1)
row_skip:
  addq.w #1,d2
  bra.w row_next
row_end:
  ; the line in the other half of the plane: the game's routine reads it from the sixteen bytes that were put together
  move.l #0xfffff818,-(sp)
  move.l #0,-(sp)
  moveq #0,d0
  move.w d3,d0
  eori.w #0x40,d0
  move.l d0,-(sp)
  jsr @draw_row
  addq.l #8,sp
  addq.l #4,sp
  move.l (sp)+,d2
  move.w d2,0xffa1f4
  move.w #0xffff,0xfff810
  move.l (sp)+,d4
  move.l (sp)+,d3
  move.l (sp)+,d2
  rts
; The section of the room in the middle of the picture, and the view in it: 96 pixels on each side of the picture, more on one side where the section ends on the other.
limits:
  move.l 8(sp),0xfff814
  move.l d2,-(sp)
  move.w 0xffa220,d0
  addi.w #128,d0
  asr.w #8,d0
  move.w d0,d2
  move.w 0xffa1f4,d1
  bra.s limits_rows
limits_row:
  add.w 0xffa1f8,d0
limits_rows:
  dbra d1,limits_row
  move.l 0xffa1de,d1
  ext.l d0
  add.l d0,d1
  add.l d0,d1
  movea.l d1,a0
  movea.l d1,a1
  move.w d2,d1
limits_left:
  move.w (a0),d0
  andi.w #0x2000,d0
  beq.s limits_right
  subq.l #2,a0
  subq.w #1,d1
  bgt.s limits_left
limits_right:
  addq.w #1,d2
  move.w (a1)+,d0
  andi.w #0x1000,d0
  beq.s limits_have
  cmp.w 0xffa1f8,d2
  blt.s limits_right
limits_have:
  lsl.w #8,d1
  lsl.w #8,d2
  move.w d1,0xfff808
  move.w d2,0xfff80a
  move.w 0xffa220,d0
  subi.w #96,d0
  subi.w #448,d2
  cmp.w d2,d0
  ble.s limits_in
  move.w d2,d0
limits_in:
  cmp.w d1,d0
  bge.s limits_set
  move.w d1,d0
limits_set:
  move.w d0,0xfff804
  addi.w #448,d0
  addi.w #448,d2
  cmp.w d2,d0
  ble.s limits_end
  move.w d2,d0
limits_end:
  move.w d0,0xfff806
  move.l (sp)+,d2
  rts
; a0 the figure, a2 the edges of its shape: d0 becomes 0 or 1 as the game's test has it.
seen:
  move.b 3(a2),d0
  ext.w d0
  add.w 0xc(a0),d0
  move.b 2(a2),d1
  ext.w d1
  add.w 0xc(a0),d1
  move.w 0xffa220,d2
  cmp.w d0,d2
  bgt.s seen_wide
  addi.w #256,d2
  cmp.w d1,d2
  bgt.s seen_yes
seen_wide:
  move.w 0xffa220,d2
  subi.w #192,d2
  cmp.w d0,d2
  bgt.s seen_no
  addi.w #640,d2
  cmp.w d1,d2
  ble.s seen_no
  cmp.w 0xfff804,d0
  blt.s seen_no
  cmp.w 0xfff806,d1
  bge.s seen_no
seen_yes:
  jmp @seen_is
seen_no:
  jmp @seen_is_not
far:
  move.w 0xc(a2),d1
  move.w 0xffa220,d0
  subi.w #64,d0
  cmp.w d0,d1
  blt.s far_left
  addi.w #384,d0
  cmp.w d0,d1
  ble.s far_no
  move.w 0xfff806,d0
  addi.w #64,d0
  cmp.w d0,d1
  ble.s far_no
far_yes:
  jmp @far_is
far_left:
  move.w 0xfff804,d0
  subi.w #64,d0
  cmp.w d0,d1
  blt.s far_yes
far_no:
  jmp @far_is_not
spot_a:
  add.l d2,d0
  bra.s spot
spot_b:
  add.l d3,d0
spot:
  move.w d0,d1
  andi.w #0x1ff,d1
  bne.s spot_put
  addq.w #1,d0
spot_put:
  move.w d0,(a1)
  addq.w #1,(a3)
  rts
