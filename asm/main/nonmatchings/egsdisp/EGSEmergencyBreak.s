# split_parts
.if INC_PART == 1
.endif
.if INC_PART == 2
nonmatching EGSEmergencyBreak, 0x18

glabel EGSEmergencyBreak
    /* B30A0 800C28A0 0D000000 */  break      0
    /* B30A4 800C28A4 2108E003 */  addu       $at, $ra, $zero
    /* B30A8 800C28A8 0C801F3C */  lui        $ra, %hi(gEmergencyRA)
    /* B30AC 800C28AC 9C28FF8F */  lw         $ra, %lo(gEmergencyRA)($ra)
    /* B30B0 800C28B0 08002000 */  jr         $at
    /* B30B4 800C28B4 00000000 */   nop
endlabel EGSEmergencyBreak
.endif
