/* gEmergencyRA: a word in .text between egsgte.s and egsdisp.c (EGSEmergencyBreak's
 * saved return address). */
.include "macro.inc"

.set noat
.set noreorder

.section .text, "ax"

dlabel gEmergencyRA
    .word 0x00000000
enddlabel gEmergencyRA
