; Ecco the Dolphin (Genesis, USA/Europe) widescreen: guest-asm (product ADR 0292/0293), one block in the image's unused 0xff padding.
; The game keeps the 64 columns of each plane current from 96 pixels left of the picture to 96 pixels right of it. That is enough beside a picture in the middle of a wide view, but at an end of a level the picture stands
; at an end of the view, with up to 128 pixels of the level on one side. hook_window keeps that window inside the level: its first column is never before the level's first one, nor its last behind the level's last one.
; The backdrop's window moves by the same distance.
; hook_left_*, hook_right and hook_small widen what the game calls visible by 64 pixels on each side, and further at the right end of a level, as long as the sprites' own part of video memory has room.
; hook_park runs over the finished sprite list: a sprite outside VDP x 1..511 (never visible in a view up to 2:1) is parked above the picture, so that it neither comes around to the other side nor masks a line.
; hook_go lets the chooser's level start from the cave of the title in the place of the password screen.
free world 0x00006928 0x000016d8 0xff
; d1 = the plane's x, a6 = the plane's record (0xffdb64 the level, 0xffdc88 the backdrop)
org world 0x00006930
hook_window:
  move.w 58(sp),d2
  move.w d1,d3
  move.l a6,d4
  cmpi.w #0xdb64,d4
  beq of_the_level
  move.w 0xffb6d2,d3
of_the_level:
  movea.l 0xffdb78,a4
  move.w (a4),d4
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
  add.w d5,d1
  move.w d2,d0
  rts
; d0 = how far left of the picture something is still shown: 64 pixels; at the right end of a level as far as the view goes
reach:
  move.w 0xffa44e,d0
  cmpi.w #0x0500,d0
  bcc no_room
  move.w 0xffb876,d0
  lsl.w #7,d0
  subi.w #384,d0
  sub.w 0xffb6d2,d0
  bmi near_the_end
  moveq #0,d0
near_the_end:
  subi.w #64,d0
  rts
no_room:
  moveq #0,d0
  rts
; a radius and an x from the picture's left edge, in the three pairs of registers that the game uses
org world 0x000069b0
hook_left_d4_d5:
  bsr reach
  sub.w d4,d0
  cmp.w d0,d5
  rts
org world 0x000069c0
hook_left_d6_d3:
  bsr reach
  sub.w d6,d0
  cmp.w d0,d3
  rts
org world 0x000069d0
hook_left_d5_d3:
  bsr reach
  sub.w d5,d0
  cmp.w d0,d3
  rts
org world 0x000069e0
hook_right:
  addi.l #320,d0
  cmpi.w #0x0500,0xffa44e
  bcc right_done
  addi.l #64,d0
right_done:
  rts
; small things: d0 = the limit on the other axis, "less or equal" = out of the view
org world 0x00006a00
hook_small_16_d4:
  cmpi.l #-80,d4
  ble small_16_out
  bra small_16_in
org world 0x00006a10
hook_small_16_d5:
  cmpi.l #-80,d5
  ble small_16_out
small_16_in:
  moveq #-16,d0
  cmpi.l #-17,d0
  rts
small_16_out:
  moveq #-16,d0
  cmp.l d0,d0
  rts
org world 0x00006a30
hook_small_32_d4:
  cmpi.l #-96,d4
  ble small_32_out
  moveq #-32,d0
  cmpi.l #-33,d0
  rts
small_32_out:
  moveq #-32,d0
  cmp.l d0,d0
  rts
org world 0x00006a50
hook_park:
  lea 0xffa100,a0
  moveq #0,d0
  move.b 0xffa44a,d0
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
  ori.b #1,0xffa427
  rts
; a level chosen by the package waits as 0x40 and its number where a level's place to begin at stands; everything else is the game's own way
org world 0x00006aa0
hook_go:
  move.b 0xffa61e,d0
  cmpi.b #0x40,d0
  bne password
  move.b 0xffa61f,d0
  move.w #0xffff,0xffa61e
  rts
password:
  jmp @password
