free rev-a 0x001fff00 0x00000020 0xff
org rev-a 0x001fff00
start:
  addq.l #4,a7
  moveq #0,d0
  movea.l 12(a0),a1
  jsr (a1)
finish:
  jmp @task_exit
