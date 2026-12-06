# split_parts
.if INC_PART == 1
.endif
.if INC_PART == 2
/* Handwritten function */
nonmatching EGSDisplayTMDSetupGTE, 0x2C8

glabel EGSDisplayTMDSetupGTE
    /* B9A20 800C9220 DCFFBD27 */  addiu      $sp, $sp, -0x24
    /* B9A24 800C9224 0000B0AF */  sw         $s0, 0x0($sp)
    /* B9A28 800C9228 0400B1AF */  sw         $s1, 0x4($sp)
    /* B9A2C 800C922C 0800B2AF */  sw         $s2, 0x8($sp)
    /* B9A30 800C9230 0C00B3AF */  sw         $s3, 0xC($sp)
    /* B9A34 800C9234 1000B4AF */  sw         $s4, 0x10($sp)
    /* B9A38 800C9238 1400B5AF */  sw         $s5, 0x14($sp)
    /* B9A3C 800C923C 1800B6AF */  sw         $s6, 0x18($sp)
    /* B9A40 800C9240 1C00B7AF */  sw         $s7, 0x1C($sp)
    /* B9A44 800C9244 2000BEAF */  sw         $fp, 0x20($sp)
    /* B9A48 800C9248 13801E3C */  lui        $fp, %hi(GsLIGHTWSMATRIX)
    /* B9A4C 800C924C 40DDDE27 */  addiu      $fp, $fp, %lo(GsLIGHTWSMATRIX)
    /* B9A50 800C9250 0000C88F */  lw         $t0, 0x0($fp)
    /* B9A54 800C9254 0400C98F */  lw         $t1, 0x4($fp)
    /* B9A58 800C9258 0800CA8F */  lw         $t2, 0x8($fp)
    /* B9A5C 800C925C 0C00CB8F */  lw         $t3, 0xC($fp)
    /* B9A60 800C9260 1000CC8F */  lw         $t4, 0x10($fp)
    /* B9A64 800C9264 0000C848 */  ctc2       $t0, $0 /* handwritten instruction */
    /* B9A68 800C9268 0008C948 */  ctc2       $t1, $1 /* handwritten instruction */
    /* B9A6C 800C926C 0010CA48 */  ctc2       $t2, $2 /* handwritten instruction */
    /* B9A70 800C9270 0018CB48 */  ctc2       $t3, $3 /* handwritten instruction */
    /* B9A74 800C9274 0020CC48 */  ctc2       $t4, $4 /* handwritten instruction */
    /* B9A78 800C9278 00008894 */  lhu        $t0, 0x0($a0)
    /* B9A7C 800C927C 0400898C */  lw         $t1, 0x4($a0)
    /* B9A80 800C9280 0C008A8C */  lw         $t2, 0xC($a0)
    /* B9A84 800C9284 FFFF183C */  lui        $t8, (0xFFFF0000 >> 16)
    /* B9A88 800C9288 24483801 */  and        $t1, $t1, $t8
    /* B9A8C 800C928C 25400901 */  or         $t0, $t0, $t1
    /* B9A90 800C9290 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* B9A94 800C9294 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* B9A98 800C9298 00000000 */  nop
    /* B9A9C 800C929C 00000000 */  nop
    /* B9AA0 800C92A0 1260484A */  mvmva      1, 0, 0, 3, 0
    /* B9AA4 800C92A4 02008894 */  lhu        $t0, 0x2($a0)
    /* B9AA8 800C92A8 0800898C */  lw         $t1, 0x8($a0)
    /* B9AAC 800C92AC 0E008A84 */  lh         $t2, 0xE($a0)
    /* B9AB0 800C92B0 004C0900 */  sll        $t1, $t1, 16
    /* B9AB4 800C92B4 25400901 */  or         $t0, $t0, $t1
    /* B9AB8 800C92B8 00480B48 */  mfc2       $t3, $9 /* handwritten instruction */
    /* B9ABC 800C92BC 00500C48 */  mfc2       $t4, $10 /* handwritten instruction */
    /* B9AC0 800C92C0 00580D48 */  mfc2       $t5, $11 /* handwritten instruction */
    /* B9AC4 800C92C4 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* B9AC8 800C92C8 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* B9ACC 800C92CC 00000000 */  nop
    /* B9AD0 800C92D0 00000000 */  nop
    /* B9AD4 800C92D4 1260484A */  mvmva      1, 0, 0, 3, 0
    /* B9AD8 800C92D8 04008894 */  lhu        $t0, 0x4($a0)
    /* B9ADC 800C92DC 0800898C */  lw         $t1, 0x8($a0)
    /* B9AE0 800C92E0 10008A8C */  lw         $t2, 0x10($a0)
    /* B9AE4 800C92E4 24483801 */  and        $t1, $t1, $t8
    /* B9AE8 800C92E8 25400901 */  or         $t0, $t0, $t1
    /* B9AEC 800C92EC 00480E48 */  mfc2       $t6, $9 /* handwritten instruction */
    /* B9AF0 800C92F0 00500F48 */  mfc2       $t7, $10 /* handwritten instruction */
    /* B9AF4 800C92F4 00581848 */  mfc2       $t8, $11 /* handwritten instruction */
    /* B9AF8 800C92F8 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* B9AFC 800C92FC 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* B9B00 800C9300 00000000 */  nop
    /* B9B04 800C9304 00000000 */  nop
    /* B9B08 800C9308 1260484A */  mvmva      1, 0, 0, 3, 0
    /* B9B0C 800C930C FFFF6B31 */  andi       $t3, $t3, 0xFFFF
    /* B9B10 800C9310 00740E00 */  sll        $t6, $t6, 16
    /* B9B14 800C9314 2580CB01 */  or         $s0, $t6, $t3
    /* B9B18 800C9318 FFFFAD31 */  andi       $t5, $t5, 0xFFFF
    /* B9B1C 800C931C 00C41800 */  sll        $t8, $t8, 16
    /* B9B20 800C9320 2598B801 */  or         $s3, $t5, $t8
    /* B9B24 800C9324 00480848 */  mfc2       $t0, $9 /* handwritten instruction */
    /* B9B28 800C9328 00500948 */  mfc2       $t1, $10 /* handwritten instruction */
    /* B9B2C 800C932C FFFF0831 */  andi       $t0, $t0, 0xFFFF
    /* B9B30 800C9330 00640C00 */  sll        $t4, $t4, 16
    /* B9B34 800C9334 25880C01 */  or         $s1, $t0, $t4
    /* B9B38 800C9338 FFFFEF31 */  andi       $t7, $t7, 0xFFFF
    /* B9B3C 800C933C 004C0900 */  sll        $t1, $t1, 16
    /* B9B40 800C9340 25902F01 */  or         $s2, $t1, $t7
    /* B9B44 800C9344 00581448 */  mfc2       $s4, $11 /* handwritten instruction */
    /* B9B48 800C9348 0040D048 */  ctc2       $s0, $8 /* handwritten instruction */
    /* B9B4C 800C934C 0048D148 */  ctc2       $s1, $9 /* handwritten instruction */
    /* B9B50 800C9350 0050D248 */  ctc2       $s2, $10 /* handwritten instruction */
    /* B9B54 800C9354 0058D348 */  ctc2       $s3, $11 /* handwritten instruction */
    /* B9B58 800C9358 0060D448 */  ctc2       $s4, $12 /* handwritten instruction */
    /* B9B5C 800C935C 13801E3C */  lui        $fp, %hi(GsWSMATRIX)
    /* B9B60 800C9360 D812DE27 */  addiu      $fp, $fp, %lo(GsWSMATRIX)
    /* B9B64 800C9364 0000C88F */  lw         $t0, 0x0($fp)
    /* B9B68 800C9368 0400C98F */  lw         $t1, 0x4($fp)
    /* B9B6C 800C936C 0800CA8F */  lw         $t2, 0x8($fp)
    /* B9B70 800C9370 0C00CB8F */  lw         $t3, 0xC($fp)
    /* B9B74 800C9374 1000CC8F */  lw         $t4, 0x10($fp)
    /* B9B78 800C9378 0000C848 */  ctc2       $t0, $0 /* handwritten instruction */
    /* B9B7C 800C937C 0008C948 */  ctc2       $t1, $1 /* handwritten instruction */
    /* B9B80 800C9380 0010CA48 */  ctc2       $t2, $2 /* handwritten instruction */
    /* B9B84 800C9384 0018CB48 */  ctc2       $t3, $3 /* handwritten instruction */
    /* B9B88 800C9388 0020CC48 */  ctc2       $t4, $4 /* handwritten instruction */
    /* B9B8C 800C938C 140089C8 */  lwc2       $9, 0x14($a0)
    /* B9B90 800C9390 18008AC8 */  lwc2       $10, 0x18($a0)
    /* B9B94 800C9394 1C008BC8 */  lwc2       $11, 0x1C($a0)
    /* B9B98 800C9398 00000000 */  nop
    /* B9B9C 800C939C 00000000 */  nop
    /* B9BA0 800C93A0 12E0494A */  mvmva      1, 0, 3, 3, 0
    /* B9BA4 800C93A4 00C81548 */  mfc2       $s5, $25 /* handwritten instruction */
    /* B9BA8 800C93A8 00D01648 */  mfc2       $s6, $26 /* handwritten instruction */
    /* B9BAC 800C93AC 00D81748 */  mfc2       $s7, $27 /* handwritten instruction */
    /* B9BB0 800C93B0 00008894 */  lhu        $t0, 0x0($a0)
    /* B9BB4 800C93B4 0400898C */  lw         $t1, 0x4($a0)
    /* B9BB8 800C93B8 0C008A8C */  lw         $t2, 0xC($a0)
    /* B9BBC 800C93BC FFFF183C */  lui        $t8, (0xFFFF0000 >> 16)
    /* B9BC0 800C93C0 24483801 */  and        $t1, $t1, $t8
    /* B9BC4 800C93C4 25400901 */  or         $t0, $t0, $t1
    /* B9BC8 800C93C8 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* B9BCC 800C93CC 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* B9BD0 800C93D0 00000000 */  nop
    /* B9BD4 800C93D4 00000000 */  nop
    /* B9BD8 800C93D8 1260484A */  mvmva      1, 0, 0, 3, 0
    /* B9BDC 800C93DC 02008894 */  lhu        $t0, 0x2($a0)
    /* B9BE0 800C93E0 0800898C */  lw         $t1, 0x8($a0)
    /* B9BE4 800C93E4 0E008A84 */  lh         $t2, 0xE($a0)
    /* B9BE8 800C93E8 004C0900 */  sll        $t1, $t1, 16
    /* B9BEC 800C93EC 25400901 */  or         $t0, $t0, $t1
    /* B9BF0 800C93F0 00480B48 */  mfc2       $t3, $9 /* handwritten instruction */
    /* B9BF4 800C93F4 00500C48 */  mfc2       $t4, $10 /* handwritten instruction */
    /* B9BF8 800C93F8 00580D48 */  mfc2       $t5, $11 /* handwritten instruction */
    /* B9BFC 800C93FC 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* B9C00 800C9400 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* B9C04 800C9404 00000000 */  nop
    /* B9C08 800C9408 00000000 */  nop
    /* B9C0C 800C940C 1260484A */  mvmva      1, 0, 0, 3, 0
    /* B9C10 800C9410 04008894 */  lhu        $t0, 0x4($a0)
    /* B9C14 800C9414 0800898C */  lw         $t1, 0x8($a0)
    /* B9C18 800C9418 10008A8C */  lw         $t2, 0x10($a0)
    /* B9C1C 800C941C 24483801 */  and        $t1, $t1, $t8
    /* B9C20 800C9420 25400901 */  or         $t0, $t0, $t1
    /* B9C24 800C9424 00480E48 */  mfc2       $t6, $9 /* handwritten instruction */
    /* B9C28 800C9428 00500F48 */  mfc2       $t7, $10 /* handwritten instruction */
    /* B9C2C 800C942C 00581848 */  mfc2       $t8, $11 /* handwritten instruction */
    /* B9C30 800C9430 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* B9C34 800C9434 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* B9C38 800C9438 00000000 */  nop
    /* B9C3C 800C943C 00000000 */  nop
    /* B9C40 800C9440 1260484A */  mvmva      1, 0, 0, 3, 0
    /* B9C44 800C9444 FFFF6B31 */  andi       $t3, $t3, 0xFFFF
    /* B9C48 800C9448 00740E00 */  sll        $t6, $t6, 16
    /* B9C4C 800C944C 2580CB01 */  or         $s0, $t6, $t3
    /* B9C50 800C9450 FFFFAD31 */  andi       $t5, $t5, 0xFFFF
    /* B9C54 800C9454 00C41800 */  sll        $t8, $t8, 16
    /* B9C58 800C9458 2598B801 */  or         $s3, $t5, $t8
    /* B9C5C 800C945C 00480848 */  mfc2       $t0, $9 /* handwritten instruction */
    /* B9C60 800C9460 00500948 */  mfc2       $t1, $10 /* handwritten instruction */
    /* B9C64 800C9464 FFFF0831 */  andi       $t0, $t0, 0xFFFF
    /* B9C68 800C9468 00640C00 */  sll        $t4, $t4, 16
    /* B9C6C 800C946C 25880C01 */  or         $s1, $t0, $t4
    /* B9C70 800C9470 FFFFEF31 */  andi       $t7, $t7, 0xFFFF
    /* B9C74 800C9474 004C0900 */  sll        $t1, $t1, 16
    /* B9C78 800C9478 25902F01 */  or         $s2, $t1, $t7
    /* B9C7C 800C947C 00581448 */  mfc2       $s4, $11 /* handwritten instruction */
    /* B9C80 800C9480 1400C88F */  lw         $t0, 0x14($fp)
    /* B9C84 800C9484 1800C98F */  lw         $t1, 0x18($fp)
    /* B9C88 800C9488 1C00CA8F */  lw         $t2, 0x1C($fp)
    /* B9C8C 800C948C 20A8A802 */  add        $s5, $s5, $t0 /* handwritten instruction */
    /* B9C90 800C9490 20B0C902 */  add        $s6, $s6, $t1 /* handwritten instruction */
    /* B9C94 800C9494 20B8EA02 */  add        $s7, $s7, $t2 /* handwritten instruction */
    /* B9C98 800C9498 0000D048 */  ctc2       $s0, $0 /* handwritten instruction */
    /* B9C9C 800C949C 0008D148 */  ctc2       $s1, $1 /* handwritten instruction */
    /* B9CA0 800C94A0 0010D248 */  ctc2       $s2, $2 /* handwritten instruction */
    /* B9CA4 800C94A4 0018D348 */  ctc2       $s3, $3 /* handwritten instruction */
    /* B9CA8 800C94A8 0020D448 */  ctc2       $s4, $4 /* handwritten instruction */
    /* B9CAC 800C94AC 0028D548 */  ctc2       $s5, $5 /* handwritten instruction */
    /* B9CB0 800C94B0 0030D648 */  ctc2       $s6, $6 /* handwritten instruction */
    /* B9CB4 800C94B4 0038D748 */  ctc2       $s7, $7 /* handwritten instruction */
    /* B9CB8 800C94B8 2000BE8F */  lw         $fp, 0x20($sp)
    /* B9CBC 800C94BC 1C00B78F */  lw         $s7, 0x1C($sp)
    /* B9CC0 800C94C0 1800B68F */  lw         $s6, 0x18($sp)
    /* B9CC4 800C94C4 1400B58F */  lw         $s5, 0x14($sp)
    /* B9CC8 800C94C8 1000B48F */  lw         $s4, 0x10($sp)
    /* B9CCC 800C94CC 0C00B38F */  lw         $s3, 0xC($sp)
    /* B9CD0 800C94D0 0800B28F */  lw         $s2, 0x8($sp)
    /* B9CD4 800C94D4 0400B18F */  lw         $s1, 0x4($sp)
    /* B9CD8 800C94D8 0000B08F */  lw         $s0, 0x0($sp)
    /* B9CDC 800C94DC 2400BD27 */  addiu      $sp, $sp, 0x24
    /* B9CE0 800C94E0 0800E003 */  jr         $ra
    /* B9CE4 800C94E4 00000000 */   nop
endlabel EGSDisplayTMDSetupGTE
.endif
