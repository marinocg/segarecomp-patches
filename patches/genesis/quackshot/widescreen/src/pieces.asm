; QuackShot (World, Rev A) widescreen: guest-asm (product ADR 0292/0293), one block in the image's unused 0xff padding.
; The game leaves out the pieces of a sprite that lie beside its old picture. d0 = where the piece is, 0x80 the picture's left edge. The view of 2:1 stands up to 128 pixels beside the picture on one side: a piece is kept
; from there on. The VDP's word holds nine bits: what lies 384 pixels and more right of the picture's left edge is drawn by the provider, and no word may be 0x200, for a sprite at 0 would hide others of its line.
free world-rev-a 0x0003ff20 0x00000040 0xff

org world-rev-a 0x0003ff20
piece_beside:
  cmpi.w #0x0001,d0
  bcs piece_gone
  cmpi.w #0x0240,d0
  bcc piece_gone
  cmpi.w #0x0200,d0
  bne piece_stays
  addq.w #1,d0
piece_stays:
  moveq #0,d5
  rts
piece_gone:
  jmp @piece_left_out
