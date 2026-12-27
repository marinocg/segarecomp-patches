; Comix Zone (USA): the comic page beside the picture.
; The game keeps the 41 x 29 cells of its picture in plane B and counts what each cell uses in a cache of 1000 tiles. These routines add up to eight columns on each side without touching that count: the tiles are
; asked for with the game's own request, which keeps them until the panel is left, like the panel's own. A cell whose tile is not there yet stays paper. New columns and rows are drawn when the picture moves on, as the game
; does it for its own; beyond that one column in four frames is looked over, so that what the page changes later is seen beside the picture too.
; Work RAM of these routines (not used by the game): 0xFF0040 the column that is looked over next, 0xFF0042 / 0044 the columns kept at the left and at the right, 0xFF009E how many on average, 0xFF008E the column being drawn, 0xFF0046 how many columns are looked over without a pause,
; 0xFF0048 / 004A the last first column and row, 0xFF004C the columns left of a full round, 0xFF004E the cells without a tile, 0xFF0050 31 words, 0xFF0090 and 0092 counters, 0xFF0094 to 009D the items (below).
; The game's: 0xFF82DB a panel is being changed, 0xFF82DE the page's map, 0xFF82EA its size in cells, 0xFF82F6 / 82F8 the first column and row of the picture, 0xFF8302 the first tile of the cache, 0xFF8304 the word of the paper,
; 0xFF8306 tiles still to unpack, 0xFF830E where each tile is, 0xFFBB52 a bit for each tile to unpack, 0xFFBF1E / BF24 the page and the panel, 0xFFC024 the panel in cells, 0xFFC03E the frame.
free rev-a 0x001fd160 0x000009c0 0xff
org rev-a 0x001fd160
page:
  lea 0xc00000,a5
  lea 4(a5),a4
  jsr @page_columns
  jsr @page_unpacked
  cmpi.l #0x00680078,0xff82ea
  beq.s page_play
  clr.l 0xff0042
  rts
page_play:
  bsr items
  lea 0xc00000,a5
  lea 4(a5),a4
  ; how many columns the cache has room for beside the picture: eight on each side, or sixteen in all at the two ends of the page, but for seven panels that nearly fill it by themselves
  ; (d1: 1 = never more on one side than on the other)
  moveq #8,d7
  moveq #0,d1
  move.w 0xffbf1e,d0
  lsl.w #4,d0
  add.w 0xffbf24,d0
  cmpi.w #0x03,d0
  bne.s page_k1
  moveq #1,d1
page_k1:
  cmpi.w #0x13,d0
  bne.s page_k2
  moveq #2,d7
page_k2:
  cmpi.w #0x14,d0
  bne.s page_k3
  moveq #7,d7
page_k3:
  cmpi.w #0x33,d0
  bne.s page_k4
  moveq #7,d7
page_k4:
  cmpi.w #0x42,d0
  bne.s page_k5
  moveq #0,d7
page_k5:
  cmpi.w #0x5a,d0
  bne.s page_k6
  moveq #6,d7
  moveq #1,d1
page_k6:
  cmpi.w #0x5c,d0
  bne.s page_k7
  moveq #0,d7
page_k7:
  move.w d7,d2
  move.w d7,d3
  tst.w d1
  bne.s page_sides
  move.w 0xff82f6,d0
  bpl.s page_first
  moveq #0,d0
page_first:
  move.w d7,d4
  add.w d4,d4
  cmp.w d7,d0
  bcc.s page_last
  move.w d0,d2
  move.w d4,d3
  sub.w d2,d3
page_last:
  moveq #63,d5
  sub.w d0,d5
  cmp.w d5,d3
  ble.s page_sides
  move.w d5,d3
  bpl.s page_rest
  moveq #0,d3
page_rest:
  move.w d4,d2
  sub.w d3,d2
page_sides:
  move.w d2,0xff0042
  move.w d3,0xff0044
  cmp.w 0xff009e,d7
  beq.s page_room
  move.w d7,0xff009e
  bsr page_all
page_room:
  tst.b 0xff82db
  beq.s page_moved
  bsr page_all
page_moved:
  move.w 0xff82f6,d1
  move.w d1,d0
  sub.w 0xff0048,d0
  beq.s page_rows
  move.w d1,0xff0048
  cmpi.w #2,d0
  bgt.s page_far
  cmpi.w #-2,d0
  blt.s page_far
  move.w d0,0xff0090
  bmi.s page_leftward
page_right:
  ; the columns that came in at the right end: the last one first
  move.w 0xff82f6,d0
  addi.w #41,d0
  add.w 0xff0044,d0
  sub.w 0xff0090,d0
  moveq #1,d7
  bsr column
  subq.w #1,0xff0090
  bne.s page_right
  bra.s page_rows
page_leftward:
  move.w 0xff82f6,d0
  sub.w 0xff0042,d0
  sub.w 0xff0090,d0
  subq.w #1,d0
  moveq #1,d7
  bsr column
  addq.w #1,0xff0090
  bne.s page_leftward
  bra.s page_rows
page_far:
  bsr page_all
page_rows:
  move.w 0xff82f8,d1
  move.w d1,d0
  sub.w 0xff004a,d0
  beq.s page_look
  move.w d1,0xff004a
  cmpi.w #3,d0
  bgt.s page_far_rows
  cmpi.w #-3,d0
  blt.s page_far_rows
  move.w d0,0xff0090
  bmi.s page_upward
page_down:
  move.w 0xff82f8,d1
  addi.w #30,d1
  sub.w 0xff0090,d1
  bsr row
  subq.w #1,0xff0090
  bne.s page_down
  bra.s page_look
page_upward:
  move.w 0xff82f8,d1
  subq.w #2,d1
  sub.w 0xff0090,d1
  bsr row
  addq.w #1,0xff0090
  bne.s page_upward
  bra.s page_look
page_far_rows:
  bsr page_all
page_look:
  tst.w 0xff009e
  beq page_end
  tst.w 0xff004c
  beq.s page_idle
  ; a full round: three columns a frame, all of them asked for; it waits while a panel is being changed and while many tiles are still to unpack
  tst.b 0xff82db
  bne.s page_idle
  move.w #2,0xff0092
page_full:
  cmpi.w #64,0xff8306
  bcc.s page_end
  subq.w #1,0xff004c
  moveq #1,d7
  bsr next
  tst.w 0xff004c
  beq.s page_end
  subq.w #1,0xff0092
  bpl.s page_full
  bra.s page_end
page_idle:
  tst.w 0xff0046
  beq.s page_slow
  subq.w #1,0xff0046
  bra.s page_one
page_slow:
  moveq #3,d0
  and.w 0xffc03e,d0
  bne.s page_end
page_one:
  moveq #0,d7
  bsr next
page_end:
  rts

; Every column is asked for and drawn anew in the next frames.
page_all:
  move.w 0xff009e,d0
  add.w d0,d0
  move.w d0,0xff004c
  clr.w 0xff0040
  rts

; The next column of the round (d7: 1 = ask for its tiles): those at the left from the picture outwards, then those at the right.
next:
  move.w 0xff0040,d2
  move.w d2,d1
  addq.w #1,d1
  move.w 0xff009e,d0
  add.w d0,d0
  cmp.w d0,d1
  bcs.s next_in
  moveq #0,d1
next_in:
  move.w d1,0xff0040
  cmp.w 0xff0042,d2
  bcs.s next_left
  move.w 0xff82f6,d0
  addi.w #41,d0
  add.w d2,d0
  sub.w 0xff0042,d0
  bra.s column
next_left:
  move.w 0xff82f6,d0
  subq.w #1,d0
  sub.w d2,d0

; One column (d0) of 31 cells from the row above the picture on. d7: 1 = ask for its tiles (else only when one of them is missing).
column:
  cmpi.w #0x68,d0
  bcc column_end
  move.w d0,0xff008e
  move.w d7,-(sp)
  beq.s column_draw
  bsr column_ask
column_draw:
  move.w 0xff008e,d0
  bsr top
  move.w d1,0xff0092
  ; where the cell stands in the map: 208 bytes a row, 2 a column
  move.w d1,d3
  lsl.w #4,d3
  move.w d3,d4
  lsl.w #2,d4
  add.w d4,d3
  add.w d4,d4
  add.w d4,d3
  add.w d0,d3
  add.w d0,d3
  ext.l d3
  add.l 0xff82de,d3
  movea.l d3,a0
  move.w #0xfff,d2
  move.w #0xb800,d5
  move.w 0xff8302,d6
  lea 0xff0050,a3
  moveq #30,d7
  clr.w 0xff004e
  tst.w 0xff8306
  bne column_cell_wait
column_cell:
  move.w (a0),d3
  lea 208(a0),a0
  move.w d3,d4
  and.w d2,d4
  sub.w d4,d3
  add.w d4,d4
  movea.w d4,a2
  move.w -0x7cf2(a2),d4
  bmi.s column_cell_none
  lsr.w #1,d4
  add.w d6,d4
  asr.w #1,d3
  and.w d5,d3
  or.w d3,d4
  move.w d4,(a3)+
  dbra d7,column_cell
  bra column_edge
column_cell_none:
  move.w 0xff8304,(a3)+
  addq.w #1,0xff004e
  dbra d7,column_cell
  bra column_edge
column_cell_wait:
  move.w (a0),d3
  lea 208(a0),a0
  move.w d3,d4
  and.w d2,d4
  sub.w d4,d3
  move.w d4,d0
  lsr.w #3,d0
  movea.w d0,a2
  move.b -0x44ae(a2),d0
  moveq #7,d1
  and.w d4,d1
  lsl.b d1,d0
  bmi.s column_cell_wait_none
  add.w d4,d4
  movea.w d4,a2
  move.w -0x7cf2(a2),d4
  bmi.s column_cell_wait_none
  lsr.w #1,d4
  add.w d6,d4
  asr.w #1,d3
  and.w d5,d3
  or.w d3,d4
  move.w d4,(a3)+
  dbra d7,column_cell_wait
  bra column_edge
column_cell_wait_none:
  move.w 0xff8304,(a3)+
  addq.w #1,0xff004e
  dbra d7,column_cell_wait
  bra column_edge
column_edge:
  ; what lies outside the panel is in front of the figures
  move.w 0xff008e,d0
  move.w 0xff0092,d1
  lea 0xff0050,a3
  moveq #30,d7
  move.w #0x8000,d2
  cmp.w 0xffc024,d0
  blt.s column_all
  cmp.w 0xffc028,d0
  ble.s column_part
column_all:
  add.w d2,(a3)+
  dbra d7,column_all
  bra.s column_put
column_part:
  move.w 0xffc026,d3
  move.w 0xffc02a,d4
column_one:
  cmp.w d3,d1
  blt.s column_out
  cmp.w d4,d1
  ble.s column_in
column_out:
  add.w d2,(a3)
column_in:
  addq.l #2,a3
  addq.w #1,d1
  dbra d7,column_one
column_put:
  ; to the plane, in one or two runs (it has 32 rows)
  lea 0xff0050,a0
  movea.w #0,a1
  move.w 0xff0092,d1
  moveq #31,d2
  and.w d1,d2
  neg.w d2
  addi.w #31,d2
  cmpi.w #30,d2
  bcs.s column_two
  moveq #30,d2
  bsr column_run
  bra.s column_things
column_two:
  move.w d2,-(sp)
  bsr column_run
  move.w (sp)+,d3
  add.w d3,d1
  addq.w #1,d1
  moveq #29,d2
  sub.w d3,d2
  bsr column_run
column_things:
  ; above the page there is paper
  move.w 0xff82f8,d1
  bpl.s column_changes
  andi.w #31,d1
column_paper:
  lea 0xff8304,a0
  move.w d1,-(sp)
  moveq #0,d2
  bsr column_run
  move.w (sp)+,d1
  addq.w #1,d1
  cmpi.w #32,d1
  bcs.s column_paper
column_changes:
  ; what the game has changed on the page (doors, broken walls)
  move.w 0xff008e,d0
  move.w 0xff82f8,d1
  moveq #28,d2
  jsr @page_things
  move.w (sp)+,d7
  tst.w 0xff004e
  beq.s column_end
  ; cells without a tile: they are drawn again soon, and asked for if that was not done now
  move.w 0xff009e,d0
  add.w d0,d0
  move.w d0,0xff0046
  tst.w d7
  bne.s column_end
  move.w 0xff008e,d0
  bra.s column_ask
column_end:
  rts
; Ask for the tiles of column d0. Not while a panel is being changed or many tiles are still to unpack: then a full round follows.
column_ask:
  tst.b 0xff82db
  bne page_all
  cmpi.w #64,0xff8306
  bcc page_all
  bsr.s top
  moveq #30,d2
  jmp @page_request
; the first of the 31 rows (d1): the one above the picture, but inside the page of 120
top:
  move.w 0xff82f8,d1
  subq.w #1,d1
  bpl.s top_foot
  moveq #0,d1
top_foot:
  cmpi.w #0x59,d1
  ble.s top_end
  moveq #0x59,d1
top_end:
  rts
; d2 + 1 words from a0 to column d0, row d1 of plane B
column_run:
  moveq #2,d6
  bsr.s cell
  jmp @page_write
; the address (d4) of the cell in column d0, row d1 of plane B
cell:
  moveq #31,d4
  and.w d1,d4
  lsl.w #6,d4
  moveq #63,d3
  and.w d0,d3
  add.w d3,d4
  add.w d4,d4
  addi.w #0xe000,d4
  moveq #0,d3
  move.w d4,d3
  move.l d3,d4
  rts

; The cells of row d1 beside the picture.
row:
  cmpi.w #0x78,d1
  bcc row_end
  move.w d1,0xff0092
  move.w 0xff0042,d2
  move.w 0xff82f6,d0
  sub.w d2,d0
  bsr.s row_side
  move.w 0xff0092,d1
  move.w 0xff82f6,d0
  addi.w #41,d0
  move.w 0xff0044,d2
row_side:
  tst.w d2
  beq row_end
  ; the part of these columns that is on the page
  move.w d0,d3
  bpl.s row_from
  add.w d0,d2
  ble row_end
  moveq #0,d0
row_from:
  moveq #0x68,d3
  sub.w d0,d3
  ble row_end
  cmp.w d3,d2
  ble.s row_to
  move.w d3,d2
row_to:
  subq.w #1,d2
  move.w d0,0xff008e
  move.w d2,-(sp)
  tst.b 0xff82db
  bne.s row_draw
  cmpi.w #64,0xff8306
  bcc.s row_draw
  jsr @page_request_row
row_draw:
  move.w (sp)+,d7
  move.w d7,-(sp)
  move.w 0xff008e,d0
  move.w 0xff0092,d1
  ; where the cell stands in the map: 208 bytes a row, 2 a column
  move.w d1,d3
  lsl.w #4,d3
  move.w d3,d4
  lsl.w #2,d4
  add.w d4,d3
  add.w d4,d4
  add.w d4,d3
  add.w d0,d3
  add.w d0,d3
  ext.l d3
  add.l 0xff82de,d3
  movea.l d3,a0
  move.w #0xfff,d2
  move.w #0xb800,d5
  move.w 0xff8302,d6
  lea 0xff0050,a3
  clr.w 0xff004e
  tst.w 0xff8306
  bne row_cell_wait
row_cell:
  move.w (a0),d3
  addq.l #2,a0
  move.w d3,d4
  and.w d2,d4
  sub.w d4,d3
  add.w d4,d4
  movea.w d4,a2
  move.w -0x7cf2(a2),d4
  bmi.s row_cell_none
  lsr.w #1,d4
  add.w d6,d4
  asr.w #1,d3
  and.w d5,d3
  or.w d3,d4
  move.w d4,(a3)+
  dbra d7,row_cell
  bra row_edge
row_cell_none:
  move.w 0xff8304,(a3)+
  addq.w #1,0xff004e
  dbra d7,row_cell
  bra row_edge
row_cell_wait:
  move.w (a0),d3
  addq.l #2,a0
  move.w d3,d4
  and.w d2,d4
  sub.w d4,d3
  move.w d4,d0
  lsr.w #3,d0
  movea.w d0,a2
  move.b -0x44ae(a2),d0
  moveq #7,d1
  and.w d4,d1
  lsl.b d1,d0
  bmi.s row_cell_wait_none
  add.w d4,d4
  movea.w d4,a2
  move.w -0x7cf2(a2),d4
  bmi.s row_cell_wait_none
  lsr.w #1,d4
  add.w d6,d4
  asr.w #1,d3
  and.w d5,d3
  or.w d3,d4
  move.w d4,(a3)+
  dbra d7,row_cell_wait
  bra row_edge
row_cell_wait_none:
  move.w 0xff8304,(a3)+
  addq.w #1,0xff004e
  dbra d7,row_cell_wait
  bra row_edge
row_edge:
  move.w 0xff008e,d0
  move.w 0xff0092,d1
  lea 0xff0050,a3
  move.w (sp),d7
row_one:
  cmp.w 0xffc026,d1
  blt.s row_out
  cmp.w 0xffc02a,d1
  bgt.s row_out
  cmp.w 0xffc024,d0
  blt.s row_out
  cmp.w 0xffc028,d0
  ble.s row_in
row_out:
  addi.w #0x8000,(a3)
row_in:
  addq.l #2,a3
  addq.w #1,d0
  dbra d7,row_one
  ; to the plane, in one or two runs (it has 64 columns)
  lea 0xff0050,a0
  move.w 0xff008e,d0
  move.w (sp)+,d7
  moveq #63,d2
  and.w d0,d2
  neg.w d2
  addi.w #63,d2
  cmp.w d2,d7
  bhi.s row_two
  move.w d7,d2
  bra.s row_run
row_two:
  sub.w d2,d7
  subq.w #1,d7
  move.w d7,-(sp)
  move.w d2,-(sp)
  bsr.s row_run
  move.w (sp)+,d2
  add.w d2,d0
  addq.w #1,d0
  move.w (sp)+,d2
row_run:
  moveq #2,d6
  bsr cell
  jsr @page_write_row
  move.w 0xff009e,d3
  add.w d3,d3
  move.w d3,0xff0046
row_end:
  rts

; ENDLESS ITEMS (0xFF0094 is not 0) and REFILL (0xFF0095: items still to give). A box that was emptied gets an item of the same kind again, made as the game makes them when it carries the inventory to the next page.
; 0xFF0096 a pause between two items, 0xFF0098 the kind in each of the three boxes. Never the rat: it comes back by itself.
items:
  move.w 0xff0094,d0
  beq items_end
  tst.w 0xffbfd6
  bne items_end
  tst.w 0xff0096
  beq.s items_look
  subq.w #1,0xff0096
  rts
items_look:
  movea.w #-0x4106,a2
  lea 0xff0098,a3
  moveq #2,d7
items_box:
  moveq #-1,d2
  move.w (a2)+,d2
  beq.s items_empty
  ; the kind of an item is told by the script it runs; these are the starts of the five scripts, as the game counts them
  movea.l d2,a0
  movea.l 0x16(a0),a0
  move.l 0xc(a0),d2
  moveq #0,d5
  cmpi.l #0x001d2e0e,d2
  blt.s items_kind
  cmpi.l #0x001d3700,d2
  bge.s items_kind
  move.w #0x85c5,d5
  cmpi.l #0x001d2ff8,d2
  blt.s items_kind
  move.w #0x86ba,d5
  cmpi.l #0x001d3178,d2
  blt.s items_kind
  move.w #0x877a,d5
  cmpi.l #0x001d3328,d2
  blt.s items_kind
  move.w #0x8852,d5
  cmpi.l #0x001d3546,d2
  blt.s items_kind
  move.w #0x8961,d5
items_kind:
  move.w d5,(a3)+
  bra.s items_next
items_empty:
  move.w (a3)+,d5
  tst.b 0xff0094
  beq.s items_gift
  tst.w d5
  bne.s items_make
items_gift:
  tst.b 0xff0095
  beq.s items_next
  subq.b #1,0xff0095
  move.w #0x85c5,d5
  cmpi.w #1,d7
  bgt.s items_make
  move.w #0x8852,d5
  tst.w d7
  bne.s items_make
  move.w #0x8961,d5
items_make:
  clr.w -2(a3)
  move.w #40,0xff0096
  moveq #0,d0
  moveq #0,d1
  moveq #0,d2
  moveq #0,d4
  movea.l 0xffbf52,a0
  jsr @thing_new
  rts
items_next:
  dbra d7,items_box
  clr.b 0xff0095
items_end:
  rts

; A figure is drawn while a part of it is between 128 pixels left of the picture and 64 right of it (the original: inside the picture).
; d3 its flags (0x800: mirrored), d4 / d1 where it stands, a1 / a2 its frame: the left and the right edge are the bytes 2 and 3.
org rev-a 0x001fda00
figure:
  move.w d3,d0
  andi.w #0x800,d0
  bne.s figure_mirrored
  move.b 3(a1),d0
  ext.w d0
  add.w d4,d0
  cmpi.w #-128,d0
  ble.s figure_out
  move.b 2(a1),d0
  ext.w d0
  add.w d4,d0
  cmpi.w #384,d0
  bge.s figure_out
  jmp @figure_draw
figure_mirrored:
  move.b 2(a1),d0
  ext.w d0
  sub.w d4,d0
  cmpi.w #128,d0
  bge.s figure_out
  move.b 3(a1),d0
  ext.w d0
  sub.w d4,d0
  cmpi.w #-384,d0
  blt.s figure_out
  jmp @figure_draw
figure_out:
  jmp @figure_skip
org rev-a 0x001fda80
seen:
  move.w d3,d0
  andi.w #0x800,d0
  bne.s seen_mirrored
  move.b 3(a2),d0
  ext.w d0
  add.w d1,d0
  cmpi.w #-128,d0
  ble.s seen_out
  move.b 2(a2),d0
  ext.w d0
  add.w d1,d0
  cmpi.w #384,d0
  bge.s seen_out
  jmp @seen_yes
seen_mirrored:
  move.b 2(a2),d0
  ext.w d0
  sub.w d1,d0
  cmpi.w #128,d0
  bge.s seen_out
  move.b 3(a2),d0
  ext.w d0
  sub.w d1,d0
  cmpi.w #-384,d0
  blt.s seen_out
  jmp @seen_yes
seen_out:
  jmp @seen_no
; The x of one sprite of a figure (d0 + d4, 128 = the picture's left edge). The sprite table has nine bits for it: a sprite past them would come back on the other side, so it is put above the picture instead.
org rev-a 0x001fdb00
piece:
  add.w d4,d0
  ble.s piece_out
  cmpi.w #0x200,d0
  bge.s piece_out
  rts
piece_out:
  moveq #1,d0
  clr.w -6(a6)
  rts

; The task resume (the same routine as in the package comix-zone-scheduler-compat): it drops the stacked return address, calls the task through its entry pointer and leaves through the game's own task exit.
free rev-a 0x001fff00 0x00000020 0xff
org rev-a 0x001fff00
start:
  addq.l #4,a7
  moveq #0,d0
  movea.l 12(a0),a1
  jsr (a1)
finish:
  jmp @task_exit

; The interrupt of the picture's lines. The game's vector leads to 32 words of work RAM into which it copies one of three short routines, and a build cannot follow it there: the interrupt was never served, so the hero meter of the score
; stayed empty and a page did not roll. The vector now leads here: the first word in work RAM says which routine the game has copied, and the two places the game itself writes over in the copy (0xFF000A, 0xFF0010) are read from there.
free rev-a 0x001fdb40 0x000000a0 0xff
org rev-a 0x001fdb40
line:
  cmpi.w #0x007c,0xff0000
  beq.s line_split
  cmpi.w #0x46fc,0xff0000
  beq.s line_scroll
  cmpi.w #0x50f8,0xff0000
  bne.s line_none
  move.b #0xff,0xff801a
line_none:
  jmp @line_end
; something that is to happen at one line of the picture: the colours of the meter, the band of paper that waves
line_split:
  move.l a1,-(sp)
  move.l a0,-(sp)
  move.l d0,-(sp)
  movea.l 0xff000a,a0
  jmp @line_split_rest
; the height of every line, from a list: a page rolls
line_scroll:
  move.l a0,-(sp)
  move.l a1,-(sp)
  lea 0xc00000,a1
  movea.l 0xff0010,a0
  move.l #0x40020010,4(a1)
  move.w (a0)+,(a1)
  move.l a0,0xff0010
  movea.l (sp)+,a1
  movea.l (sp)+,a0
  jmp @line_end
