; Ecco: The Tides of Time (Genesis, USA) widescreen: guest-asm (product ADR 0292/0293), one block in the image's unused 0xff padding.
; The game keeps the 64 columns of each plane current from 96 pixels left of the picture to 96 pixels right of it. That is enough beside a picture in the middle of a wide view, but at an end of a level the picture stands
; at an end of the view, with up to 128 pixels of the level on one side. hook_window keeps that window inside the level: its first column is never before the level's first one, nor its last behind the level's last one.
; The backdrop's window moves by the same distance. A distance of more than 96 pixels comes from the width of the level before, while a level is loaded: then nothing moves.
; hook_left_* and hook_right widen what the game calls visible by 64 pixels on each side, and further at the right end of a level, as long as the sprites' own part of video memory has room.
; hook_park runs over the finished sprite list: a sprite outside VDP x 1..511 (never visible in a view up to 2:1) is parked above the picture, so that it neither comes around to the other side nor masks a line.
; hook_go lets the chooser's level start from the cave of the title in the place of the password screen.
; hook_line is the horizontal interrupt. The game copies its routine into work memory and rewrites the first word there to say what the next line does; hook_line reads that word and runs the original in the cartridge.
free usa 0x000272d0 0x00000d30 0xff
; d1 = the plane's x behind its own width, a6 = the plane's record (0xffdcc6 the level, 0xffdcf0 the backdrop); 54(sp) = the plane's x, 58(sp) = its y
org usa 0x000272d0
hook_window:
  move.w 54(sp),d3
  move.l a6,d4
  cmpi.w #0xdcc6,d4
  beq of_the_level
  move.w 0xffad9c,d3
of_the_level:
  move.w 0xffdce0,d4
  lsl.w #7,d4
  subi.w #512,d4
  bpl wide_enough
  moveq #0,d4
wide_enough:
  move.w d3,d5
  subi.w #96,d5
  bpl from_the_start
  moveq #0,d5
from_the_start:
  cmp.w d4,d5
  ble to_the_end
  move.w d4,d5
to_the_end:
  addi.w #96,d5
  sub.w d3,d5
  cmpi.w #96,d5
  bgt no_window
  cmpi.w #-96,d5
  blt no_window
  add.w d5,d1
no_window:
  move.w 58(sp),d2
  add.w 32(a6),d2
  rts
; d0 = how far left of the picture something is still shown: 64 pixels; at the right end of a level as far as the view goes
reach:
  move.w 0xffa556,d0
  cmpi.w #0x0520,d0
  bcc no_room
  move.w 0xffdce0,d0
  lsl.w #7,d0
  subi.w #384,d0
  sub.w 0xffad9c,d0
  bmi near_the_end
  moveq #0,d0
near_the_end:
  subi.w #64,d0
  rts
no_room:
  moveq #0,d0
  rts
; a radius and an x from the picture's left edge, in the three pairs of registers that the game uses
org usa 0x00027370
hook_left_d3_d4:
  bsr reach
  sub.w d3,d0
  cmp.w d0,d4
  rts
org usa 0x00027380
hook_left_d4_d3:
  bsr reach
  sub.w d4,d0
  cmp.w d0,d3
  rts
org usa 0x00027390
hook_left_d5_d3:
  bsr reach
  sub.w d5,d0
  cmp.w d0,d3
  rts
org usa 0x000273a0
hook_right:
  addi.l #320,d0
  cmpi.w #0x0520,0xffa556
  bcc right_done
  addi.l #64,d0
right_done:
  rts
org usa 0x000273c0
hook_park:
  lea 0xffa200,a0
  moveq #0,d0
  move.b 0xffa552,d0
  cmpi.w #80,d0
  bls park_next
  moveq #80,d0
  bra park_next
park_one:
  move.w 6(a0),d1
  subq.w #1,d1
  cmpi.w #511,d1
  bcs park_keep
  clr.w (a0)
  move.w #1,6(a0)
park_keep:
  addq.l #8,a0
park_next:
  dbra d0,park_one
  ori.b #1,0xffa529
  rts
; a level chosen by the package waits as 0x40 and its number in a word that no code of the game uses; everything else is the game's own way
org usa 0x00027410
hook_go:
  move.w 0xffa7ee,d0
  andi.w #0xff00,d0
  cmpi.w #0x4000,d0
  bne password
  moveq #0,d0
  move.b 0xffa7ef,d0
  clr.w 0xffa7ee
  rts
password:
  jmp @password
; Two routines take turns in work memory: one behind the pages with a moving picture (its words 0x60xx lead to c7xxx), one behind the stages seen from the back (d8xxx).
org usa 0x00027440
hook_line:
  cmpi.w #0x33d8,0xffff10
  beq line_start
  cmpi.w #0x602c,0xffff10
  beq stage_2c
  cmpi.w #0x602e,0xffff10
  beq stage_2e
  cmpi.w #0x6030,0xffff10
  beq stage_30
  cmpi.w #0x6032,0xffff10
  beq stage_32
  cmpi.w #0x6048,0xffff10
  beq page_48
  cmpi.w #0x604a,0xffff10
  beq page_4a
  cmpi.w #0x604c,0xffff10
  beq page_4c
  cmpi.w #0x604e,0xffff10
  beq page_4e
  cmpi.w #0x601a,0xffff10
  beq page_1a
  jmp @line_end
line_start:
  tst.b 0xffff15
  beq page_go_on
  jmp @stage_colours
page_go_on:
  jmp @page_colours
stage_2c:
  jmp @stage_2c_body
stage_2e:
  jmp @stage_2e_body
stage_30:
  jmp @stage_30_body
stage_32:
  jmp @stage_32_body
page_48:
  jmp @page_48_body
page_4a:
  jmp @page_4a_body
page_4c:
  jmp @page_4c_body
page_4e:
  jmp @page_4e_body
page_1a:
  jmp @page_1a_body
