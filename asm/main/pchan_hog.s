/* gPCHan: a 0x27700-byte hog kept in .text (between shadow.c and snddrv.c).  Game
 * data, not committed: tools/extract.py copies it out of orig/scus_942.40. */
.include "macro.inc"

.section .text, "ax"

dlabel gPCHan
.incbin "build/assets/main/pchan_hog.bin"
enddlabel gPCHan
