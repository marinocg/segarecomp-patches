; Streets of Rage 2 widened streaming: guest routines called from 6-byte JSRs patched over original instructions (edits/stream.edits). Each routine performs the replaced
; instructions' work and returns to the next original instruction.
;
; row_origin_a / row_origin_b replace MOVE.W <plane scroll>,0xFC46 (plane A: 0xFC1A, plane B: 0xFC22) in front of the row streamer: the same value is stored, moved 88 pixels
; left (the argument is the negated camera, so 88 is added), so the row streamer writes its 512-pixel row from 88 pixels left of the camera, the band the widened column
; streamer keeps. The start never goes left of world x 0 (a row left of the area's first column would index the layout before its first chunk); a camera already left of 0
; keeps the original value. Nothing after the replaced MOVE reads the flags (the caller loads d5 and branches to the streamer, which saves SR and sets every flag it reads).
;
; chunk_d1 / chunk_d2 / chunk_d3 replace ANDI.W #$3F,dN / LSL.W #2,dN after the streamers read a layout byte: the same, with the chunk number bounded to 20 (the blank chunk,
; the last entry of the 21-entry chunk pointer table). The widened streamers read up to 0x50 pixels further right than the original; there a layout byte can lie past the
; area's grid, and a number above 20 would take a pointer from past the table. The instruction after each site sets the flags it uses (MOVE.B or LEA/MOVEA).
free usa 0x0003ab30 0x00000090 0xff
org usa 0x0003ab30
row_origin_a:
  move.w 0xfffc1a,0xfffc46
  tst.w 0xfffc46
  bgt.s ra_done
  addi.w #88,0xfffc46
  ble.s ra_done
  clr.w 0xfffc46
ra_done:
  rts
org usa 0x0003ab60
row_origin_b:
  move.w 0xfffc22,0xfffc46
  tst.w 0xfffc46
  bgt.s rb_done
  addi.w #88,0xfffc46
  ble.s rb_done
  clr.w 0xfffc46
rb_done:
  rts
org usa 0x0003ab90
chunk_d1:
  andi.w #0x3f,d1
  cmpi.w #20,d1
  bls.s c1_ok
  moveq #20,d1
c1_ok:
  lsl.w #2,d1
  rts
org usa 0x0003aba0
chunk_d2:
  andi.w #0x3f,d2
  cmpi.w #20,d2
  bls.s c2_ok
  moveq #20,d2
c2_ok:
  lsl.w #2,d2
  rts
org usa 0x0003abb0
chunk_d3:
  andi.w #0x3f,d3
  cmpi.w #20,d3
  bls.s c3_ok
  moveq #20,d3
c3_ok:
  lsl.w #2,d3
  rts
