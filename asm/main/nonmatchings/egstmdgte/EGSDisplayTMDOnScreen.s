# split_parts
.if INC_PART == 1
.endif
.if INC_PART == 2
/* Handwritten function */
nonmatching EGSDisplayTMDOnScreen, 0x78

glabel EGSDisplayTMDOnScreen
    /* B9CE8 800C94E8 00008048 */  mtc2       $zero, $0 /* handwritten instruction */
    /* B9CEC 800C94EC 00088048 */  mtc2       $zero, $1 /* handwritten instruction */
    /* B9CF0 800C94F0 00000000 */  nop
    /* B9CF4 800C94F4 00000000 */  nop
    /* B9CF8 800C94F8 0100184A */  rtps
    /* B9CFC 800C94FC 00000000 */  nop
    /* B9D00 800C9500 00980948 */  mfc2       $t1, $19 /* handwritten instruction */
    /* B9D04 800C9504 00000000 */  nop
    /* B9D08 800C9508 21582001 */  addu       $t3, $t1, $zero
    /* B9D0C 800C950C 12002019 */  blez       $t1, .L800C9558
    /* B9D10 800C9510 21100000 */   addu      $v0, $zero, $zero
    /* B9D14 800C9514 22482401 */  sub        $t1, $t1, $a0 /* handwritten instruction */
    /* B9D18 800C9518 0F00201D */  bgtz       $t1, .L800C9558
    /* B9D1C 800C951C 21100000 */   addu      $v0, $zero, $zero
    /* B9D20 800C9520 00700948 */  mfc2       $t1, $14 /* handwritten instruction */
    /* B9D24 800C9524 00000000 */  nop
    /* B9D28 800C9528 FFFF2A31 */  andi       $t2, $t1, 0xFFFF
    /* B9D2C 800C952C 00540A00 */  sll        $t2, $t2, 16
    /* B9D30 800C9530 03540A00 */  sra        $t2, $t2, 16
    /* B9D34 800C9534 02004105 */  bgez       $t2, .L800C9540
    /* B9D38 800C9538 00000000 */   nop
    /* B9D3C 800C953C 22500A00 */  neg        $t2, $t2 /* handwritten instruction */
  .L800C9540:
    /* B9D40 800C9540 22504501 */  sub        $t2, $t2, $a1 /* handwritten instruction */
    /* B9D44 800C9544 04004105 */  bgez       $t2, .L800C9558
    /* B9D48 800C9548 21100000 */   addu      $v0, $zero, $zero
    /* B9D4C 800C954C 20106B01 */  add        $v0, $t3, $t3 /* handwritten instruction */
    /* B9D50 800C9550 20104B00 */  add        $v0, $v0, $t3 /* handwritten instruction */
    /* B9D54 800C9554 82100200 */  srl        $v0, $v0, 2
  .L800C9558:
    /* B9D58 800C9558 0800E003 */  jr         $ra
    /* B9D5C 800C955C 00000000 */   nop
endlabel EGSDisplayTMDOnScreen
.endif
