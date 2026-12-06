# split_parts
.if INC_PART == 1
.endif
.if INC_PART == 2
/* Handwritten function */
nonmatching SortHMDs, 0xDA0

glabel SortHMDs
    /* BAAC0 800CA2C0 1180033C */  lui        $v1, %hi(gTerrainFog)
    /* BAAC4 800CA2C4 B4FD638C */  lw         $v1, %lo(gTerrainFog)($v1)
    /* BAAC8 800CA2C8 E8FEBD27 */  addiu      $sp, $sp, -0x118
    /* BAACC 800CA2CC 0401B5AF */  sw         $s5, 0x104($sp)
    /* BAAD0 800CA2D0 0001B4AF */  sw         $s4, 0x100($sp)
    /* BAAD4 800CA2D4 FC00B3AF */  sw         $s3, 0xFC($sp)
    /* BAAD8 800CA2D8 FFFF7330 */  andi       $s3, $v1, 0xFFFF
    /* BAADC 800CA2DC D800B3AF */  sw         $s3, 0xD8($sp)
    /* BAAE0 800CA2E0 D800B58F */  lw         $s5, 0xD8($sp)
    /* BAAE4 800CA2E4 1380133C */  lui        $s3, %hi(gPointSourceArray + 0x8)
    /* BAAE8 800CA2E8 C8FB738E */  lw         $s3, %lo(gPointSourceArray + 0x8)($s3)
    /* BAAEC 800CA2EC 21A0A000 */  addu       $s4, $a1, $zero
    /* BAAF0 800CA2F0 1401BFAF */  sw         $ra, 0x114($sp)
    /* BAAF4 800CA2F4 1001BEAF */  sw         $fp, 0x110($sp)
    /* BAAF8 800CA2F8 0C01B7AF */  sw         $s7, 0x10C($sp)
    /* BAAFC 800CA2FC 0801B6AF */  sw         $s6, 0x108($sp)
    /* BAB00 800CA300 F800B2AF */  sw         $s2, 0xF8($sp)
    /* BAB04 800CA304 F400B1AF */  sw         $s1, 0xF4($sp)
    /* BAB08 800CA308 F000B0AF */  sw         $s0, 0xF0($sp)
    /* BAB0C 800CA30C 3800A4AF */  sw         $a0, 0x38($sp)
    /* BAB10 800CA310 4000A6AF */  sw         $a2, 0x40($sp)
    /* BAB14 800CA314 5000A0AF */  sw         $zero, 0x50($sp)
    /* BAB18 800CA318 6000B5AF */  sw         $s5, 0x60($sp)
    /* BAB1C 800CA31C 09009790 */  lbu        $s7, 0x9($a0)
    /* BAB20 800CA320 21800000 */  addu       $s0, $zero, $zero
    /* BAB24 800CA324 4800B3AF */  sw         $s3, 0x48($sp)
    /* BAB28 800CA328 0400E012 */  beqz       $s7, .L800CA33C
    /* BAB2C 800CA32C 5800B7AF */   sw        $s7, 0x58($sp)
    /* BAB30 800CA330 C3101500 */  sra        $v0, $s5, 3
    /* BAB34 800CA334 2110A202 */  addu       $v0, $s5, $v0
    /* BAB38 800CA338 6000A2AF */  sw         $v0, 0x60($sp)
  .L800CA33C:
    /* BAB3C 800CA33C 1080023C */  lui        $v0, %hi(gDLA_none)
    /* BAB40 800CA340 B0794224 */  addiu      $v0, $v0, %lo(gDLA_none)
    /* BAB44 800CA344 6000B58F */  lw         $s5, 0x60($sp)
    /* BAB48 800CA348 3800B78F */  lw         $s7, 0x38($sp)
    /* BAB4C 800CA34C 031C0300 */  sra        $v1, $v1, 16
    /* BAB50 800CA350 700882AF */  sw         $v0, %gp_rel(gHMDDLA)($gp)
    /* BAB54 800CA354 00100224 */  addiu      $v0, $zero, 0x1000
    /* BAB58 800CA358 7800A0AF */  sw         $zero, 0x78($sp)
    /* BAB5C 800CA35C 8000A0A3 */  sb         $zero, 0x80($sp)
    /* BAB60 800CA360 8800A0A3 */  sb         $zero, 0x88($sp)
    /* BAB64 800CA364 23105500 */  subu       $v0, $v0, $s5
    /* BAB68 800CA368 07106200 */  srav       $v0, $v0, $v1
    /* BAB6C 800CA36C 2110A202 */  addu       $v0, $s5, $v0
    /* BAB70 800CA370 6800A2AF */  sw         $v0, 0x68($sp)
    /* BAB74 800CA374 0600E296 */  lhu        $v0, 0x6($s7)
    /* BAB78 800CA378 6800B38F */  lw         $s3, 0x68($sp)
    /* BAB7C 800CA37C 7808838F */  lw         $v1, %gp_rel(gSnifferAnim)($gp)
    /* BAB80 800CA380 23F07502 */  subu       $fp, $s3, $s5
    /* BAB84 800CA384 1180153C */  lui        $s5, %hi(gFogFlag)
    /* BAB88 800CA388 ACFDB58E */  lw         $s5, %lo(gFogFlag)($s5)
    /* BAB8C 800CA38C 21B00000 */  addu       $s6, $zero, $zero
    /* BAB90 800CA390 A00880AF */  sw         $zero, %gp_rel(gHMDSortCount)($gp)
    /* BAB94 800CA394 7000B5AF */  sw         $s5, 0x70($sp)
    /* BAB98 800CA398 1000638C */  lw         $v1, 0x10($v1)
    /* BAB9C 800CA39C 10004230 */  andi       $v0, $v0, 0x10
    /* BABA0 800CA3A0 0A004010 */  beqz       $v0, .L800CA3CC
    /* BABA4 800CA3A4 9000A3AF */   sw        $v1, 0x90($sp)
    /* BABA8 800CA3A8 340E838F */  lw         $v1, %gp_rel(gInfraredColor)($gp)
    /* BABAC 800CA3AC 9408828F */  lw         $v0, %gp_rel(gInfraredColorSniffer)($gp)
    /* BABB0 800CA3B0 00000000 */  nop
    /* BABB4 800CA3B4 03006210 */  beq        $v1, $v0, .L800CA3C4
    /* BABB8 800CA3B8 01001724 */   addiu     $s7, $zero, 0x1
    /* BABBC 800CA3BC F3280308 */  j          .L800CA3CC
    /* BABC0 800CA3C0 8000B7A3 */   sb        $s7, 0x80($sp)
  .L800CA3C4:
    /* BABC4 800CA3C4 01001324 */  addiu      $s3, $zero, 0x1
    /* BABC8 800CA3C8 8800B3A3 */  sb         $s3, 0x88($sp)
  .L800CA3CC:
    /* BABCC 800CA3CC 09008012 */  beqz       $s4, .L800CA3F4
    /* BABD0 800CA3D0 00000000 */   nop
    /* BABD4 800CA3D4 3800B58F */  lw         $s5, 0x38($sp)
    /* BABD8 800CA3D8 00000000 */  nop
    /* BABDC 800CA3DC 0900A292 */  lbu        $v0, 0x9($s5)
    /* BABE0 800CA3E0 00000000 */  nop
    /* BABE4 800CA3E4 03004010 */  beqz       $v0, .L800CA3F4
    /* BABE8 800CA3E8 00000000 */   nop
    /* BABEC 800CA3EC 1380143C */  lui        $s4, %hi(gCameraArray + 0x8C)
    /* BABF0 800CA3F0 CCD8948E */  lw         $s4, %lo(gCameraArray + 0x8C)($s4)
  .L800CA3F4:
    /* BABF4 800CA3F4 A4088293 */  lbu        $v0, %gp_rel(mInfraredReset)($gp)
    /* BABF8 800CA3F8 00000000 */  nop
    /* BABFC 800CA3FC 04004010 */  beqz       $v0, .L800CA410
    /* BAC00 800CA400 00000000 */   nop
    /* BAC04 800CA404 A40880A3 */  sb         $zero, %gp_rel(mInfraredReset)($gp)
    /* BAC08 800CA408 A628030C */  jal        InitImages
    /* BAC0C 800CA40C 00000000 */   nop
  .L800CA410:
    /* BAC10 800CA410 3800B78F */  lw         $s7, 0x38($sp)
    /* BAC14 800CA414 00000000 */  nop
    /* BAC18 800CA418 0600E296 */  lhu        $v0, 0x6($s7)
    /* BAC1C 800CA41C 00000000 */  nop
    /* BAC20 800CA420 10004230 */  andi       $v0, $v0, 0x10
    /* BAC24 800CA424 10004010 */  beqz       $v0, .L800CA468
    /* BAC28 800CA428 00000000 */   nop
    /* BAC2C 800CA42C 8C08828F */  lw         $v0, %gp_rel(gImagePtr)($gp)
    /* BAC30 800CA430 00000000 */  nop
    /* BAC34 800CA434 01004324 */  addiu      $v1, $v0, 0x1
    /* BAC38 800CA438 21204000 */  addu       $a0, $v0, $zero
    /* BAC3C 800CA43C 05000224 */  addiu      $v0, $zero, 0x5
    /* BAC40 800CA440 8C0883AF */  sw         $v1, %gp_rel(gImagePtr)($gp)
    /* BAC44 800CA444 02006214 */  bne        $v1, $v0, .L800CA450
    /* BAC48 800CA448 00110400 */   sll       $v0, $a0, 4
    /* BAC4C 800CA44C 8C0880AF */  sw         $zero, %gp_rel(gImagePtr)($gp)
  .L800CA450:
    /* BAC50 800CA450 21104400 */  addu       $v0, $v0, $a0
    /* BAC54 800CA454 80100200 */  sll        $v0, $v0, 2
    /* BAC58 800CA458 1380033C */  lui        $v1, %hi(gImages)
    /* BAC5C 800CA45C 80E16324 */  addiu      $v1, $v1, %lo(gImages)
    /* BAC60 800CA460 21B04300 */  addu       $s6, $v0, $v1
    /* BAC64 800CA464 4000C0AE */  sw         $zero, 0x40($s6)
  .L800CA468:
    /* BAC68 800CA468 92008012 */  beqz       $s4, .L800CA6B4
    /* BAC6C 800CA46C 1000B327 */   addiu     $s3, $sp, 0x10
    /* BAC70 800CA470 40101000 */  sll        $v0, $s0, 1
    /* BAC74 800CA474 5000B58F */  lw         $s5, 0x50($sp)
    /* BAC78 800CA478 21105300 */  addu       $v0, $v0, $s3
    /* BAC7C 800CA47C D800B3AF */  sw         $s3, 0xD8($sp)
    /* BAC80 800CA480 D000A2AF */  sw         $v0, 0xD0($sp)
    /* BAC84 800CA484 80101500 */  sll        $v0, $s5, 2
    /* BAC88 800CA488 21105300 */  addu       $v0, $v0, $s3
    /* BAC8C 800CA48C E800A2AF */  sw         $v0, 0xE8($sp)
  .L800CA490:
    /* BAC90 800CA490 8800A293 */  lbu        $v0, 0x88($sp)
    /* BAC94 800CA494 0000908E */  lw         $s0, 0x0($s4)
    /* BAC98 800CA498 07004010 */  beqz       $v0, .L800CA4B8
    /* BAC9C 800CA49C 21900000 */   addu      $s2, $zero, $zero
    /* BACA0 800CA4A0 1000028E */  lw         $v0, 0x10($s0)
    /* BACA4 800CA4A4 9000B78F */  lw         $s7, 0x90($sp)
    /* BACA8 800CA4A8 00000000 */  nop
    /* BACAC 800CA4AC 26105700 */  xor        $v0, $v0, $s7
    /* BACB0 800CA4B0 0100422C */  sltiu      $v0, $v0, 0x1
    /* BACB4 800CA4B4 21904000 */  addu       $s2, $v0, $zero
  .L800CA4B8:
    /* BACB8 800CA4B8 1000028E */  lw         $v0, 0x10($s0)
    /* BACBC 800CA4BC 00000000 */  nop
    /* BACC0 800CA4C0 2800438C */  lw         $v1, 0x28($v0)
    /* BACC4 800CA4C4 4000023C */  lui        $v0, (0x400000 >> 16)
    /* BACC8 800CA4C8 24106200 */  and        $v0, $v1, $v0
    /* BACCC 800CA4CC 6F004010 */  beqz       $v0, .L800CA68C
    /* BACD0 800CA4D0 00000000 */   nop
    /* BACD4 800CA4D4 1800028E */  lw         $v0, 0x18($s0)
    /* BACD8 800CA4D8 00000000 */  nop
    /* BACDC 800CA4DC 6B004010 */  beqz       $v0, .L800CA68C
    /* BACE0 800CA4E0 00000000 */   nop
    /* BACE4 800CA4E4 2400028E */  lw         $v0, 0x24($s0)
    /* BACE8 800CA4E8 00000000 */  nop
    /* BACEC 800CA4EC 67004010 */  beqz       $v0, .L800CA68C
    /* BACF0 800CA4F0 00000000 */   nop
    /* BACF4 800CA4F4 08000292 */  lbu        $v0, 0x8($s0)
    /* BACF8 800CA4F8 00000000 */  nop
    /* BACFC 800CA4FC 08004230 */  andi       $v0, $v0, 0x8
    /* BAD00 800CA500 03004010 */  beqz       $v0, .L800CA510
    /* BAD04 800CA504 FF004232 */   andi      $v0, $s2, 0xFF
    /* BAD08 800CA508 60004010 */  beqz       $v0, .L800CA68C
    /* BAD0C 800CA50C 00000000 */   nop
  .L800CA510:
    /* BAD10 800CA510 0002023C */  lui        $v0, (0x2000000 >> 16)
    /* BAD14 800CA514 24106200 */  and        $v0, $v1, $v0
    /* BAD18 800CA518 03004010 */  beqz       $v0, .L800CA528
    /* BAD1C 800CA51C FF004232 */   andi      $v0, $s2, 0xFF
    /* BAD20 800CA520 5A004010 */  beqz       $v0, .L800CA68C
    /* BAD24 800CA524 00000000 */   nop
  .L800CA528:
    /* BAD28 800CA528 0A000292 */  lbu        $v0, 0xA($s0)
    /* BAD2C 800CA52C 00000000 */  nop
    /* BAD30 800CA530 40004230 */  andi       $v0, $v0, 0x40
    /* BAD34 800CA534 02004010 */  beqz       $v0, .L800CA540
    /* BAD38 800CA538 94111124 */   addiu     $s1, $zero, 0x1194
    /* BAD3C 800CA53C 204E1124 */  addiu      $s1, $zero, 0x4E20
  .L800CA540:
    /* BAD40 800CA540 0C00048E */  lw         $a0, 0xC($s0)
    /* BAD44 800CA544 0208030C */  jal        EGSDisplaySetupGTE
    /* BAD48 800CA548 00000000 */   nop
    /* BAD4C 800CA54C 5800B38F */  lw         $s3, 0x58($sp)
    /* BAD50 800CA550 00000000 */  nop
    /* BAD54 800CA554 07006016 */  bnez       $s3, .L800CA574
    /* BAD58 800CA558 21202002 */   addu      $a0, $s1, $zero
    /* BAD5C 800CA55C FF004232 */  andi       $v0, $s2, 0xFF
    /* BAD60 800CA560 04004014 */  bnez       $v0, .L800CA574
    /* BAD64 800CA564 00000000 */   nop
    /* BAD68 800CA568 1E2C030C */  jal        EGSDisplayAnimateHMD
    /* BAD6C 800CA56C 21200002 */   addu      $a0, $s0, $zero
    /* BAD70 800CA570 21202002 */  addu       $a0, $s1, $zero
  .L800CA574:
    /* BAD74 800CA574 DA2E030C */  jal        EGSDisplayOnScreen
    /* BAD78 800CA578 F0000524 */   addiu     $a1, $zero, 0xF0
    /* BAD7C 800CA57C 21204000 */  addu       $a0, $v0, $zero
    /* BAD80 800CA580 00140200 */  sll        $v0, $v0, 16
    /* BAD84 800CA584 03140200 */  sra        $v0, $v0, 16
    /* BAD88 800CA588 E9034228 */  slti       $v0, $v0, 0x3E9
    /* BAD8C 800CA58C 09004014 */  bnez       $v0, .L800CA5B4
    /* BAD90 800CA590 00000000 */   nop
    /* BAD94 800CA594 5800B58F */  lw         $s5, 0x58($sp)
    /* BAD98 800CA598 00000000 */  nop
    /* BAD9C 800CA59C 0500A016 */  bnez       $s5, .L800CA5B4
    /* BADA0 800CA5A0 00000000 */   nop
    /* BADA4 800CA5A4 21202002 */  addu       $a0, $s1, $zero
    /* BADA8 800CA5A8 DA2E030C */  jal        EGSDisplayOnScreen
    /* BADAC 800CA5AC CD000524 */   addiu     $a1, $zero, 0xCD
    /* BADB0 800CA5B0 21204000 */  addu       $a0, $v0, $zero
  .L800CA5B4:
    /* BADB4 800CA5B4 4800B78F */  lw         $s7, 0x48($sp)
    /* BADB8 800CA5B8 00000000 */  nop
    /* BADBC 800CA5BC 13001716 */  bne        $s0, $s7, .L800CA60C
    /* BADC0 800CA5C0 00140400 */   sll       $v0, $a0, 16
    /* BADC4 800CA5C4 5800B38F */  lw         $s3, 0x58($sp)
    /* BADC8 800CA5C8 03140200 */  sra        $v0, $v0, 16
    /* BADCC 800CA5CC 7C0882AF */  sw         $v0, %gp_rel(gGabeZ)($gp)
    /* BADD0 800CA5D0 2E006016 */  bnez       $s3, .L800CA68C
    /* BADD4 800CA5D4 00000000 */   nop
    /* BADD8 800CA5D8 3800B58F */  lw         $s5, 0x38($sp)
    /* BADDC 800CA5DC 00000000 */  nop
    /* BADE0 800CA5E0 0600A296 */  lhu        $v0, 0x6($s5)
    /* BADE4 800CA5E4 00000000 */  nop
    /* BADE8 800CA5E8 10004230 */  andi       $v0, $v0, 0x10
    /* BADEC 800CA5EC 27004014 */  bnez       $v0, .L800CA68C
    /* BADF0 800CA5F0 00000000 */   nop
    /* BADF4 800CA5F4 1380023C */  lui        $v0, %hi(gCameraArray + 0x2E2)
    /* BADF8 800CA5F8 22DB4294 */  lhu        $v0, %lo(gCameraArray + 0x2E2)($v0)
    /* BADFC 800CA5FC 00000000 */  nop
    /* BAE00 800CA600 01004230 */  andi       $v0, $v0, 0x1
    /* BAE04 800CA604 21004014 */  bnez       $v0, .L800CA68C
    /* BAE08 800CA608 00140400 */   sll       $v0, $a0, 16
  .L800CA60C:
    /* BAE0C 800CA60C 1C004010 */  beqz       $v0, .L800CA680
    /* BAE10 800CA610 64000224 */   addiu     $v0, $zero, 0x64
    /* BAE14 800CA614 5000B78F */  lw         $s7, 0x50($sp)
    /* BAE18 800CA618 00000000 */  nop
    /* BAE1C 800CA61C 0600E22A */  slti       $v0, $s7, 0x6
    /* BAE20 800CA620 06004014 */  bnez       $v0, .L800CA63C
    /* BAE24 800CA624 05001524 */   addiu     $s5, $zero, 0x5
    /* BAE28 800CA628 D800B38F */  lw         $s3, 0xD8($sp)
    /* BAE2C 800CA62C 00000000 */  nop
    /* BAE30 800CA630 14007326 */  addiu      $s3, $s3, 0x14
    /* BAE34 800CA634 E800B3AF */  sw         $s3, 0xE8($sp)
    /* BAE38 800CA638 5000B5AF */  sw         $s5, 0x50($sp)
  .L800CA63C:
    /* BAE3C 800CA63C E800B78F */  lw         $s7, 0xE8($sp)
    /* BAE40 800CA640 FF004232 */  andi       $v0, $s2, 0xFF
    /* BAE44 800CA644 0000F0AE */  sw         $s0, 0x0($s7)
    /* BAE48 800CA648 5000B38F */  lw         $s3, 0x50($sp)
    /* BAE4C 800CA64C D000A38F */  lw         $v1, 0xD0($sp)
    /* BAE50 800CA650 0400F726 */  addiu      $s7, $s7, 0x4
    /* BAE54 800CA654 E800B7AF */  sw         $s7, 0xE8($sp)
    /* BAE58 800CA658 01007326 */  addiu      $s3, $s3, 0x1
    /* BAE5C 800CA65C 02007524 */  addiu      $s5, $v1, 0x2
    /* BAE60 800CA660 5000B3AF */  sw         $s3, 0x50($sp)
    /* BAE64 800CA664 03004014 */  bnez       $v0, .L800CA674
    /* BAE68 800CA668 D000B5AF */   sw        $s5, 0xD0($sp)
    /* BAE6C 800CA66C A3290308 */  j          .L800CA68C
    /* BAE70 800CA670 180064A4 */   sh        $a0, 0x18($v1)
  .L800CA674:
    /* BAE74 800CA674 C8000224 */  addiu      $v0, $zero, 0xC8
    /* BAE78 800CA678 A3290308 */  j          .L800CA68C
    /* BAE7C 800CA67C 180062A4 */   sh        $v0, 0x18($v1)
  .L800CA680:
    /* BAE80 800CA680 1C00038E */  lw         $v1, 0x1C($s0)
    /* BAE84 800CA684 00000000 */  nop
    /* BAE88 800CA688 120062A4 */  sh         $v0, 0x12($v1)
  .L800CA68C:
    /* BAE8C 800CA68C 08000292 */  lbu        $v0, 0x8($s0)
    /* BAE90 800CA690 09000392 */  lbu        $v1, 0x9($s0)
    /* BAE94 800CA694 BF004230 */  andi       $v0, $v0, 0xBF
    /* BAE98 800CA698 DF006330 */  andi       $v1, $v1, 0xDF
    /* BAE9C 800CA69C 080002A2 */  sb         $v0, 0x8($s0)
    /* BAEA0 800CA6A0 090003A2 */  sb         $v1, 0x9($s0)
    /* BAEA4 800CA6A4 0800948E */  lw         $s4, 0x8($s4)
    /* BAEA8 800CA6A8 00000000 */  nop
    /* BAEAC 800CA6AC 78FF8016 */  bnez       $s4, .L800CA490
    /* BAEB0 800CA6B0 00000000 */   nop
  .L800CA6B4:
    /* BAEB4 800CA6B4 5000B78F */  lw         $s7, 0x50($sp)
    /* BAEB8 800CA6B8 00000000 */  nop
    /* BAEBC 800CA6BC 3702E01A */  blez       $s7, .L800CAF9C
    /* BAEC0 800CA6C0 D800A0AF */   sw        $zero, 0xD8($sp)
    /* BAEC4 800CA6C4 4000B38F */  lw         $s3, 0x40($sp)
    /* BAEC8 800CA6C8 00000000 */  nop
    /* BAECC 800CA6CC 80101300 */  sll        $v0, $s3, 2
    /* BAED0 800CA6D0 21105300 */  addu       $v0, $v0, $s3
    /* BAED4 800CA6D4 80100200 */  sll        $v0, $v0, 2
    /* BAED8 800CA6D8 B000A2AF */  sw         $v0, 0xB0($sp)
    /* BAEDC 800CA6DC C800A0AF */  sw         $zero, 0xC8($sp)
  .L800CA6E0:
    /* BAEE0 800CA6E0 C800B58F */  lw         $s5, 0xC8($sp)
    /* BAEE4 800CA6E4 5800B78F */  lw         $s7, 0x58($sp)
    /* BAEE8 800CA6E8 2110B503 */  addu       $v0, $sp, $s5
    /* BAEEC 800CA6EC 1000528C */  lw         $s2, 0x10($v0)
    /* BAEF0 800CA6F0 1180023C */  lui        $v0, %hi(gCurrentDrawBuffer)
    /* BAEF4 800CA6F4 BAFD4284 */  lh         $v0, %lo(gCurrentDrawBuffer)($v0)
    /* BAEF8 800CA6F8 1000508E */  lw         $s0, 0x10($s2)
    /* BAEFC 800CA6FC 1C00498E */  lw         $t1, 0x1C($s2)
    /* BAF00 800CA700 0400E012 */  beqz       $s7, .L800CA714
    /* BAF04 800CA704 00000000 */   nop
    /* BAF08 800CA708 02004224 */  addiu      $v0, $v0, 0x2
    /* BAF0C 800CA70C C8290308 */  j          .L800CA720
    /* BAF10 800CA710 21A0A202 */   addu      $s4, $s5, $v0
  .L800CA714:
    /* BAF14 800CA714 C800B38F */  lw         $s3, 0xC8($sp)
    /* BAF18 800CA718 00000000 */  nop
    /* BAF1C 800CA71C 21A06202 */  addu       $s4, $s3, $v0
  .L800CA720:
    /* BAF20 800CA720 9800A0A7 */  sh         $zero, 0x98($sp)
    /* BAF24 800CA724 A000A0A3 */  sb         $zero, 0xA0($sp)
    /* BAF28 800CA728 2000158E */  lw         $s5, 0x20($s0)
    /* BAF2C 800CA72C D800B78F */  lw         $s7, 0xD8($sp)
    /* BAF30 800CA730 8800A393 */  lbu        $v1, 0x88($sp)
    /* BAF34 800CA734 40101700 */  sll        $v0, $s7, 1
    /* BAF38 800CA738 2110A203 */  addu       $v0, $sp, $v0
    /* BAF3C 800CA73C D000B5AF */  sw         $s5, 0xD0($sp)
    /* BAF40 800CA740 28004294 */  lhu        $v0, 0x28($v0)
    /* BAF44 800CA744 06006010 */  beqz       $v1, .L800CA760
    /* BAF48 800CA748 E000A2A7 */   sh        $v0, 0xE0($sp)
    /* BAF4C 800CA74C 9000B38F */  lw         $s3, 0x90($sp)
    /* BAF50 800CA750 00000000 */  nop
    /* BAF54 800CA754 26101302 */  xor        $v0, $s0, $s3
    /* BAF58 800CA758 0100422C */  sltiu      $v0, $v0, 0x1
    /* BAF5C 800CA75C A000A2A3 */  sb         $v0, 0xA0($sp)
  .L800CA760:
    /* BAF60 800CA760 3800B58F */  lw         $s5, 0x38($sp)
    /* BAF64 800CA764 4800B78F */  lw         $s7, 0x48($sp)
    /* BAF68 800CA768 04002485 */  lh         $a0, 0x4($t1)
    /* BAF6C 800CA76C 26105702 */  xor        $v0, $s2, $s7
    /* BAF70 800CA770 0600B196 */  lhu        $s1, 0x6($s5)
    /* BAF74 800CA774 0100422C */  sltiu      $v0, $v0, 0x1
    /* BAF78 800CA778 A800A2A3 */  sb         $v0, 0xA8($sp)
    /* BAF7C 800CA77C 00108228 */  slti       $v0, $a0, 0x1000
    /* BAF80 800CA780 02004014 */  bnez       $v0, .L800CA78C
    /* BAF84 800CA784 00000000 */   nop
    /* BAF88 800CA788 FF0F0424 */  addiu      $a0, $zero, 0xFFF
  .L800CA78C:
    /* BAF8C 800CA78C 06002385 */  lh         $v1, 0x6($t1)
    /* BAF90 800CA790 00000000 */  nop
    /* BAF94 800CA794 00106228 */  slti       $v0, $v1, 0x1000
    /* BAF98 800CA798 02004014 */  bnez       $v0, .L800CA7A4
    /* BAF9C 800CA79C 21388000 */   addu      $a3, $a0, $zero
    /* BAFA0 800CA7A0 FF0F0324 */  addiu      $v1, $zero, 0xFFF
  .L800CA7A4:
    /* BAFA4 800CA7A4 08002485 */  lh         $a0, 0x8($t1)
    /* BAFA8 800CA7A8 00000000 */  nop
    /* BAFAC 800CA7AC 00108228 */  slti       $v0, $a0, 0x1000
    /* BAFB0 800CA7B0 02004014 */  bnez       $v0, .L800CA7BC
    /* BAFB4 800CA7B4 21306000 */   addu      $a2, $v1, $zero
    /* BAFB8 800CA7B8 FF0F0424 */  addiu      $a0, $zero, 0xFFF
  .L800CA7BC:
    /* BAFBC 800CA7BC 0B004392 */  lbu        $v1, 0xB($s2)
    /* BAFC0 800CA7C0 00000000 */  nop
    /* BAFC4 800CA7C4 20006230 */  andi       $v0, $v1, 0x20
    /* BAFC8 800CA7C8 04004010 */  beqz       $v0, .L800CA7DC
    /* BAFCC 800CA7CC 21408000 */   addu      $t0, $a0, $zero
    /* BAFD0 800CA7D0 E8FF1324 */  addiu      $s3, $zero, -0x18
    /* BAFD4 800CA7D4 0E2A0308 */  j          .L800CA838
    /* BAFD8 800CA7D8 9800B3A7 */   sh        $s3, 0x98($sp)
  .L800CA7DC:
    /* BAFDC 800CA7DC A800A293 */  lbu        $v0, 0xA8($sp)
    /* BAFE0 800CA7E0 00000000 */  nop
    /* BAFE4 800CA7E4 0C004010 */  beqz       $v0, .L800CA818
    /* BAFE8 800CA7E8 18000424 */   addiu     $a0, $zero, 0x18
    /* BAFEC 800CA7EC 01006230 */  andi       $v0, $v1, 0x1
    /* BAFF0 800CA7F0 09004014 */  bnez       $v0, .L800CA818
    /* BAFF4 800CA7F4 00000000 */   nop
    /* BAFF8 800CA7F8 4800B58F */  lw         $s5, 0x48($sp)
    /* BAFFC 800CA7FC 00000000 */  nop
    /* BB000 800CA800 0B00A292 */  lbu        $v0, 0xB($s5)
    /* BB004 800CA804 00000000 */  nop
    /* BB008 800CA808 80004230 */  andi       $v0, $v0, 0x80
    /* BB00C 800CA80C 02004010 */  beqz       $v0, .L800CA818
    /* BB010 800CA810 0C000424 */   addiu     $a0, $zero, 0xC
    /* BB014 800CA814 12000424 */  addiu      $a0, $zero, 0x12
  .L800CA818:
    /* BB018 800CA818 16004386 */  lh         $v1, 0x16($s2)
    /* BB01C 800CA81C 01000224 */  addiu      $v0, $zero, 0x1
    /* BB020 800CA820 04006210 */  beq        $v1, $v0, .L800CA834
    /* BB024 800CA824 FFFF0224 */   addiu     $v0, $zero, -0x1
    /* BB028 800CA828 04006214 */  bne        $v1, $v0, .L800CA83C
    /* BB02C 800CA82C 00060224 */   addiu     $v0, $zero, 0x600
    /* BB030 800CA830 23200400 */  negu       $a0, $a0
  .L800CA834:
    /* BB034 800CA834 9800A4A7 */  sh         $a0, 0x98($sp)
  .L800CA838:
    /* BB038 800CA838 00060224 */  addiu      $v0, $zero, 0x600
  .L800CA83C:
    /* BB03C 800CA83C 120020A5 */  sh         $zero, 0x12($t1)
    /* BB040 800CA840 840882AF */  sw         $v0, %gp_rel(gGouraudLightLevel)($gp)
    /* BB044 800CA844 8000A293 */  lbu        $v0, 0x80($sp)
    /* BB048 800CA848 00000000 */  nop
    /* BB04C 800CA84C 08004010 */  beqz       $v0, .L800CA870
    /* BB050 800CA850 21B80000 */   addu      $s7, $zero, $zero
    /* BB054 800CA854 B80B1324 */  addiu      $s3, $zero, 0xBB8
    /* BB058 800CA858 21A80000 */  addu       $s5, $zero, $zero
    /* BB05C 800CA85C 0068D748 */  ctc2       $s7, $13 /* handwritten instruction */
    /* BB060 800CA860 0070D348 */  ctc2       $s3, $14 /* handwritten instruction */
    /* BB064 800CA864 0078D548 */  ctc2       $s5, $15 /* handwritten instruction */
    /* BB068 800CA868 CF2A0308 */  j          .L800CAB3C
    /* BB06C 800CA86C 21200000 */   addu      $a0, $zero, $zero
  .L800CA870:
    /* BB070 800CA870 7000B78F */  lw         $s7, 0x70($sp)
    /* BB074 800CA874 00000000 */  nop
    /* BB078 800CA878 7A00E012 */  beqz       $s7, .L800CAA64
    /* BB07C 800CA87C 00000000 */   nop
    /* BB080 800CA880 E000B397 */  lhu        $s3, 0xE0($sp)
    /* BB084 800CA884 00000000 */  nop
    /* BB088 800CA888 00141300 */  sll        $v0, $s3, 16
    /* BB08C 800CA88C 6800B58F */  lw         $s5, 0x68($sp)
    /* BB090 800CA890 03140200 */  sra        $v0, $v0, 16
    /* BB094 800CA894 2A10A202 */  slt        $v0, $s5, $v0
    /* BB098 800CA898 0C004010 */  beqz       $v0, .L800CA8CC
    /* BB09C 800CA89C 00000000 */   nop
    /* BB0A0 800CA8A0 5800B78F */  lw         $s7, 0x58($sp)
    /* BB0A4 800CA8A4 00000000 */  nop
    /* BB0A8 800CA8A8 0800E016 */  bnez       $s7, .L800CA8CC
    /* BB0AC 800CA8AC 00000000 */   nop
    /* BB0B0 800CA8B0 0A004292 */  lbu        $v0, 0xA($s2)
    /* BB0B4 800CA8B4 00000000 */  nop
    /* BB0B8 800CA8B8 10004230 */  andi       $v0, $v0, 0x10
    /* BB0BC 800CA8BC 03004014 */  bnez       $v0, .L800CA8CC
    /* BB0C0 800CA8C0 64000224 */   addiu     $v0, $zero, 0x64
    /* BB0C4 800CA8C4 DE2B0308 */  j          .L800CAF78
    /* BB0C8 800CA8C8 120022A5 */   sh        $v0, 0x12($t1)
  .L800CA8CC:
    /* BB0CC 800CA8CC 7000B38F */  lw         $s3, 0x70($sp)
    /* BB0D0 800CA8D0 00000000 */  nop
    /* BB0D4 800CA8D4 63006012 */  beqz       $s3, .L800CAA64
    /* BB0D8 800CA8D8 00000000 */   nop
    /* BB0DC 800CA8DC E000B597 */  lhu        $s5, 0xE0($sp)
    /* BB0E0 800CA8E0 00000000 */  nop
    /* BB0E4 800CA8E4 00141500 */  sll        $v0, $s5, 16
    /* BB0E8 800CA8E8 6000B78F */  lw         $s7, 0x60($sp)
    /* BB0EC 800CA8EC 031C0200 */  sra        $v1, $v0, 16
    /* BB0F0 800CA8F0 2A10E302 */  slt        $v0, $s7, $v1
    /* BB0F4 800CA8F4 5B004010 */  beqz       $v0, .L800CAA64
    /* BB0F8 800CA8F8 00000000 */   nop
    /* BB0FC 800CA8FC 6800B38F */  lw         $s3, 0x68($sp)
    /* BB100 800CA900 00000000 */  nop
    /* BB104 800CA904 23286302 */  subu       $a1, $s3, $v1
    /* BB108 800CA908 40200500 */  sll        $a0, $a1, 1
    /* BB10C 800CA90C 21208500 */  addu       $a0, $a0, $a1
    /* BB110 800CA910 C0180400 */  sll        $v1, $a0, 3
    /* BB114 800CA914 21186500 */  addu       $v1, $v1, $a1
    /* BB118 800CA918 80180300 */  sll        $v1, $v1, 2
    /* BB11C 800CA91C 1A007E00 */  div        $zero, $v1, $fp
    /* BB120 800CA920 0200C017 */  bnez       $fp, .L800CA92C
    /* BB124 800CA924 00000000 */   nop
    /* BB128 800CA928 0D000700 */  break      7
  .L800CA92C:
    /* BB12C 800CA92C FFFF0124 */  addiu      $at, $zero, -0x1
    /* BB130 800CA930 0400C117 */  bne        $fp, $at, .L800CA944
    /* BB134 800CA934 0080013C */   lui       $at, (0x80000000 >> 16)
    /* BB138 800CA938 02006114 */  bne        $v1, $at, .L800CA944
    /* BB13C 800CA93C 00000000 */   nop
    /* BB140 800CA940 0D000600 */  break      6
  .L800CA944:
    /* BB144 800CA944 12180000 */  mflo       $v1
    /* BB148 800CA948 40220400 */  sll        $a0, $a0, 9
    /* BB14C 800CA94C 00000000 */  nop
    /* BB150 800CA950 1A009E00 */  div        $zero, $a0, $fp
    /* BB154 800CA954 0200C017 */  bnez       $fp, .L800CA960
    /* BB158 800CA958 00000000 */   nop
    /* BB15C 800CA95C 0D000700 */  break      7
  .L800CA960:
    /* BB160 800CA960 FFFF0124 */  addiu      $at, $zero, -0x1
    /* BB164 800CA964 0400C117 */  bne        $fp, $at, .L800CA978
    /* BB168 800CA968 0080013C */   lui       $at, (0x80000000 >> 16)
    /* BB16C 800CA96C 02008114 */  bne        $a0, $at, .L800CA978
    /* BB170 800CA970 00000000 */   nop
    /* BB174 800CA974 0D000600 */  break      6
  .L800CA978:
    /* BB178 800CA978 12200000 */  mflo       $a0
    /* BB17C 800CA97C 00140700 */  sll        $v0, $a3, 16
    /* BB180 800CA980 03140200 */  sra        $v0, $v0, 16
    /* BB184 800CA984 18004500 */  mult       $v0, $a1
    /* BB188 800CA988 12100000 */  mflo       $v0
    /* BB18C 800CA98C 00000000 */  nop
    /* BB190 800CA990 00000000 */  nop
    /* BB194 800CA994 1A005E00 */  div        $zero, $v0, $fp
    /* BB198 800CA998 0200C017 */  bnez       $fp, .L800CA9A4
    /* BB19C 800CA99C 00000000 */   nop
    /* BB1A0 800CA9A0 0D000700 */  break      7
  .L800CA9A4:
    /* BB1A4 800CA9A4 FFFF0124 */  addiu      $at, $zero, -0x1
    /* BB1A8 800CA9A8 0400C117 */  bne        $fp, $at, .L800CA9BC
    /* BB1AC 800CA9AC 0080013C */   lui       $at, (0x80000000 >> 16)
    /* BB1B0 800CA9B0 02004114 */  bne        $v0, $at, .L800CA9BC
    /* BB1B4 800CA9B4 00000000 */   nop
    /* BB1B8 800CA9B8 0D000600 */  break      6
  .L800CA9BC:
    /* BB1BC 800CA9BC 12380000 */  mflo       $a3
    /* BB1C0 800CA9C0 00140600 */  sll        $v0, $a2, 16
    /* BB1C4 800CA9C4 03140200 */  sra        $v0, $v0, 16
    /* BB1C8 800CA9C8 18004500 */  mult       $v0, $a1
    /* BB1CC 800CA9CC 12100000 */  mflo       $v0
    /* BB1D0 800CA9D0 00000000 */  nop
    /* BB1D4 800CA9D4 00000000 */  nop
    /* BB1D8 800CA9D8 1A005E00 */  div        $zero, $v0, $fp
    /* BB1DC 800CA9DC 0200C017 */  bnez       $fp, .L800CA9E8
    /* BB1E0 800CA9E0 00000000 */   nop
    /* BB1E4 800CA9E4 0D000700 */  break      7
  .L800CA9E8:
    /* BB1E8 800CA9E8 FFFF0124 */  addiu      $at, $zero, -0x1
    /* BB1EC 800CA9EC 0400C117 */  bne        $fp, $at, .L800CAA00
    /* BB1F0 800CA9F0 0080013C */   lui       $at, (0x80000000 >> 16)
    /* BB1F4 800CA9F4 02004114 */  bne        $v0, $at, .L800CAA00
    /* BB1F8 800CA9F8 00000000 */   nop
    /* BB1FC 800CA9FC 0D000600 */  break      6
  .L800CAA00:
    /* BB200 800CAA00 12300000 */  mflo       $a2
    /* BB204 800CAA04 00140800 */  sll        $v0, $t0, 16
    /* BB208 800CAA08 03140200 */  sra        $v0, $v0, 16
    /* BB20C 800CAA0C 18004500 */  mult       $v0, $a1
    /* BB210 800CAA10 64000224 */  addiu      $v0, $zero, 0x64
    /* BB214 800CAA14 12280000 */  mflo       $a1
    /* BB218 800CAA18 23104300 */  subu       $v0, $v0, $v1
    /* BB21C 800CAA1C 120022A5 */  sh         $v0, 0x12($t1)
    /* BB220 800CAA20 840884AF */  sw         $a0, %gp_rel(gGouraudLightLevel)($gp)
    /* BB224 800CAA24 1A00BE00 */  div        $zero, $a1, $fp
    /* BB228 800CAA28 0200C017 */  bnez       $fp, .L800CAA34
    /* BB22C 800CAA2C 00000000 */   nop
    /* BB230 800CAA30 0D000700 */  break      7
  .L800CAA34:
    /* BB234 800CAA34 FFFF0124 */  addiu      $at, $zero, -0x1
    /* BB238 800CAA38 0400C117 */  bne        $fp, $at, .L800CAA4C
    /* BB23C 800CAA3C 0080013C */   lui       $at, (0x80000000 >> 16)
    /* BB240 800CAA40 0200A114 */  bne        $a1, $at, .L800CAA4C
    /* BB244 800CAA44 00000000 */   nop
    /* BB248 800CAA48 0D000600 */  break      6
  .L800CAA4C:
    /* BB24C 800CAA4C 12100000 */  mflo       $v0
    /* BB250 800CAA50 0068C748 */  ctc2       $a3, $13 /* handwritten instruction */
    /* BB254 800CAA54 0070C648 */  ctc2       $a2, $14 /* handwritten instruction */
    /* BB258 800CAA58 0078C248 */  ctc2       $v0, $15 /* handwritten instruction */
    /* BB25C 800CAA5C CF2A0308 */  j          .L800CAB3C
    /* BB260 800CAA60 21200000 */   addu      $a0, $zero, $zero
  .L800CAA64:
    /* BB264 800CAA64 E000B397 */  lhu        $s3, 0xE0($sp)
    /* BB268 800CAA68 00000000 */  nop
    /* BB26C 800CAA6C 00141300 */  sll        $v0, $s3, 16
    /* BB270 800CAA70 031C0200 */  sra        $v1, $v0, 16
    /* BB274 800CAA74 00026228 */  slti       $v0, $v1, 0x200
    /* BB278 800CAA78 2C004014 */  bnez       $v0, .L800CAB2C
    /* BB27C 800CAA7C 00000000 */   nop
    /* BB280 800CAA80 2400028E */  lw         $v0, 0x24($s0)
    /* BB284 800CAA84 00000000 */  nop
    /* BB288 800CAA88 28004010 */  beqz       $v0, .L800CAB2C
    /* BB28C 800CAA8C 00040224 */   addiu     $v0, $zero, 0x400
    /* BB290 800CAA90 23104300 */  subu       $v0, $v0, $v1
    /* BB294 800CAA94 03004104 */  bgez       $v0, .L800CAAA4
    /* BB298 800CAA98 40180200 */   sll       $v1, $v0, 1
    /* BB29C 800CAA9C 21100000 */  addu       $v0, $zero, $zero
    /* BB2A0 800CAAA0 40180200 */  sll        $v1, $v0, 1
  .L800CAAA4:
    /* BB2A4 800CAAA4 21186200 */  addu       $v1, $v1, $v0
    /* BB2A8 800CAAA8 840883AF */  sw         $v1, %gp_rel(gGouraudLightLevel)($gp)
    /* BB2AC 800CAAAC 00060224 */  addiu      $v0, $zero, 0x600
    /* BB2B0 800CAAB0 23184300 */  subu       $v1, $v0, $v1
    /* BB2B4 800CAAB4 18006018 */  blez       $v1, .L800CAB18
    /* BB2B8 800CAAB8 00140700 */   sll       $v0, $a3, 16
    /* BB2BC 800CAABC 03140200 */  sra        $v0, $v0, 16
    /* BB2C0 800CAAC0 21104300 */  addu       $v0, $v0, $v1
    /* BB2C4 800CAAC4 00104228 */  slti       $v0, $v0, 0x1000
    /* BB2C8 800CAAC8 02004014 */  bnez       $v0, .L800CAAD4
    /* BB2CC 800CAACC 2110E300 */   addu      $v0, $a3, $v1
    /* BB2D0 800CAAD0 FF0F0224 */  addiu      $v0, $zero, 0xFFF
  .L800CAAD4:
    /* BB2D4 800CAAD4 21384000 */  addu       $a3, $v0, $zero
    /* BB2D8 800CAAD8 00140600 */  sll        $v0, $a2, 16
    /* BB2DC 800CAADC 03140200 */  sra        $v0, $v0, 16
    /* BB2E0 800CAAE0 21104300 */  addu       $v0, $v0, $v1
    /* BB2E4 800CAAE4 00104228 */  slti       $v0, $v0, 0x1000
    /* BB2E8 800CAAE8 02004014 */  bnez       $v0, .L800CAAF4
    /* BB2EC 800CAAEC 2110C300 */   addu      $v0, $a2, $v1
    /* BB2F0 800CAAF0 FF0F0224 */  addiu      $v0, $zero, 0xFFF
  .L800CAAF4:
    /* BB2F4 800CAAF4 21304000 */  addu       $a2, $v0, $zero
    /* BB2F8 800CAAF8 00140800 */  sll        $v0, $t0, 16
    /* BB2FC 800CAAFC 03140200 */  sra        $v0, $v0, 16
    /* BB300 800CAB00 21104300 */  addu       $v0, $v0, $v1
    /* BB304 800CAB04 00104228 */  slti       $v0, $v0, 0x1000
    /* BB308 800CAB08 02004014 */  bnez       $v0, .L800CAB14
    /* BB30C 800CAB0C 21100301 */   addu      $v0, $t0, $v1
    /* BB310 800CAB10 FF0F0224 */  addiu      $v0, $zero, 0xFFF
  .L800CAB14:
    /* BB314 800CAB14 21404000 */  addu       $t0, $v0, $zero
  .L800CAB18:
    /* BB318 800CAB18 0068C748 */  ctc2       $a3, $13 /* handwritten instruction */
    /* BB31C 800CAB1C 0070C648 */  ctc2       $a2, $14 /* handwritten instruction */
    /* BB320 800CAB20 0078C848 */  ctc2       $t0, $15 /* handwritten instruction */
    /* BB324 800CAB24 CF2A0308 */  j          .L800CAB3C
    /* BB328 800CAB28 21200000 */   addu      $a0, $zero, $zero
  .L800CAB2C:
    /* BB32C 800CAB2C 0068C748 */  ctc2       $a3, $13 /* handwritten instruction */
    /* BB330 800CAB30 0070C648 */  ctc2       $a2, $14 /* handwritten instruction */
    /* BB334 800CAB34 0078C848 */  ctc2       $t0, $15 /* handwritten instruction */
    /* BB338 800CAB38 21200000 */  addu       $a0, $zero, $zero
  .L800CAB3C:
    /* BB33C 800CAB3C 21280000 */  addu       $a1, $zero, $zero
    /* BB340 800CAB40 80301400 */  sll        $a2, $s4, 2
    /* BB344 800CAB44 2130D400 */  addu       $a2, $a2, $s4
    /* BB348 800CAB48 80300600 */  sll        $a2, $a2, 2
    /* BB34C 800CAB4C 1380023C */  lui        $v0, %hi(hmdOtbl)
    /* BB350 800CAB50 00F04224 */  addiu      $v0, $v0, %lo(hmdOtbl)
    /* BB354 800CAB54 258E030C */  jal        GsClearOt
    /* BB358 800CAB58 2130C200 */   addu      $a2, $a2, $v0
    /* BB35C 800CAB5C 2400038E */  lw         $v1, 0x24($s0)
    /* BB360 800CAB60 00000000 */  nop
    /* BB364 800CAB64 0D006010 */  beqz       $v1, .L800CAB9C
    /* BB368 800CAB68 10002232 */   andi      $v0, $s1, 0x10
    /* BB36C 800CAB6C 5800B58F */  lw         $s5, 0x58($sp)
    /* BB370 800CAB70 00000000 */  nop
    /* BB374 800CAB74 0900A016 */  bnez       $s5, .L800CAB9C
    /* BB378 800CAB78 00000000 */   nop
    /* BB37C 800CAB7C E000B797 */  lhu        $s7, 0xE0($sp)
    /* BB380 800CAB80 00000000 */  nop
    /* BB384 800CAB84 00141700 */  sll        $v0, $s7, 16
    /* BB388 800CAB88 03140200 */  sra        $v0, $v0, 16
    /* BB38C 800CAB8C 00044228 */  slti       $v0, $v0, 0x400
    /* BB390 800CAB90 02004014 */  bnez       $v0, .L800CAB9C
    /* BB394 800CAB94 10002232 */   andi      $v0, $s1, 0x10
    /* BB398 800CAB98 D000A3AF */  sw         $v1, 0xD0($sp)
  .L800CAB9C:
    /* BB39C 800CAB9C 3E004010 */  beqz       $v0, .L800CAC98
    /* BB3A0 800CABA0 00000000 */   nop
    /* BB3A4 800CABA4 8000A293 */  lbu        $v0, 0x80($sp)
    /* BB3A8 800CABA8 00000000 */  nop
    /* BB3AC 800CABAC 05004014 */  bnez       $v0, .L800CABC4
    /* BB3B0 800CABB0 00000000 */   nop
    /* BB3B4 800CABB4 A000A293 */  lbu        $v0, 0xA0($sp)
    /* BB3B8 800CABB8 00000000 */  nop
    /* BB3BC 800CABBC 35004010 */  beqz       $v0, .L800CAC94
    /* BB3C0 800CABC0 EFFF2232 */   andi      $v0, $s1, 0xFFEF
  .L800CABC4:
    /* BB3C4 800CABC4 1380133C */  lui        $s3, %hi(GsOUT_PACKET_P)
    /* BB3C8 800CABC8 E8C8738E */  lw         $s3, %lo(GsOUT_PACKET_P)($s3)
    /* BB3CC 800CABCC 00000000 */  nop
    /* BB3D0 800CABD0 7800B3AF */  sw         $s3, 0x78($sp)
    /* BB3D4 800CABD4 0C00C28E */  lw         $v0, 0xC($s6)
    /* BB3D8 800CABD8 4000C38E */  lw         $v1, 0x40($s6)
    /* BB3DC 800CABDC 401F4224 */  addiu      $v0, $v0, 0x1F40
    /* BB3E0 800CABE0 800882AF */  sw         $v0, %gp_rel(gImageEnd)($gp)
    /* BB3E4 800CABE4 08006014 */  bnez       $v1, .L800CAC08
    /* BB3E8 800CABE8 00000000 */   nop
    /* BB3EC 800CABEC 0C00C28E */  lw         $v0, 0xC($s6)
    /* BB3F0 800CABF0 0C00C38E */  lw         $v1, 0xC($s6)
    /* BB3F4 800CABF4 0400C2AE */  sw         $v0, 0x4($s6)
    /* BB3F8 800CABF8 1380013C */  lui        $at, %hi(GsOUT_PACKET_P)
    /* BB3FC 800CABFC E8C823AC */  sw         $v1, %lo(GsOUT_PACKET_P)($at)
    /* BB400 800CAC00 052B0308 */  j          .L800CAC14
    /* BB404 800CAC04 00000000 */   nop
  .L800CAC08:
    /* BB408 800CAC08 0800C28E */  lw         $v0, 0x8($s6)
    /* BB40C 800CAC0C 1380013C */  lui        $at, %hi(GsOUT_PACKET_P)
    /* BB410 800CAC10 E8C822AC */  sw         $v0, %lo(GsOUT_PACKET_P)($at)
  .L800CAC14:
    /* BB414 800CAC14 4000C28E */  lw         $v0, 0x40($s6)
    /* BB418 800CAC18 1380033C */  lui        $v1, %hi(GsOUT_PACKET_P)
    /* BB41C 800CAC1C E8C8638C */  lw         $v1, %lo(GsOUT_PACKET_P)($v1)
    /* BB420 800CAC20 80100200 */  sll        $v0, $v0, 2
    /* BB424 800CAC24 21105600 */  addu       $v0, $v0, $s6
    /* BB428 800CAC28 100043AC */  sw         $v1, 0x10($v0)
    /* BB42C 800CAC2C 4000C38E */  lw         $v1, 0x40($s6)
    /* BB430 800CAC30 00000000 */  nop
    /* BB434 800CAC34 01006224 */  addiu      $v0, $v1, 0x1
    /* BB438 800CAC38 80180300 */  sll        $v1, $v1, 2
    /* BB43C 800CAC3C 4000C2AE */  sw         $v0, 0x40($s6)
    /* BB440 800CAC40 E000B597 */  lhu        $s5, 0xE0($sp)
    /* BB444 800CAC44 21187600 */  addu       $v1, $v1, $s6
    /* BB448 800CAC48 00141500 */  sll        $v0, $s5, 16
    /* BB44C 800CAC4C 83140200 */  sra        $v0, $v0, 18
    /* BB450 800CAC50 280062AC */  sw         $v0, 0x28($v1)
    /* BB454 800CAC54 9000B78F */  lw         $s7, 0x90($sp)
    /* BB458 800CAC58 00000000 */  nop
    /* BB45C 800CAC5C 0E001712 */  beq        $s0, $s7, .L800CAC98
    /* BB460 800CAC60 00000000 */   nop
    /* BB464 800CAC64 7408938F */  lw         $s3, %gp_rel(gInfraredModel)($gp)
    /* BB468 800CAC68 00000000 */  nop
    /* BB46C 800CAC6C 0A006016 */  bnez       $s3, .L800CAC98
    /* BB470 800CAC70 D000B3AF */   sw        $s3, 0xD0($sp)
    /* BB474 800CAC74 01000424 */  addiu      $a0, $zero, 0x1
    /* BB478 800CAC78 21280000 */  addu       $a1, $zero, $zero
    /* BB47C 800CAC7C 0180063C */  lui        $a2, %hi(mEGSHMDSourceFile)
    /* BB480 800CAC80 5037C624 */  addiu      $a2, $a2, %lo(mEGSHMDSourceFile)
    /* BB484 800CAC84 155E030C */  jal        EGSDebugAssert
    /* BB488 800CAC88 80020724 */   addiu     $a3, $zero, 0x280
    /* BB48C 800CAC8C 262B0308 */  j          .L800CAC98
    /* BB490 800CAC90 00000000 */   nop
  .L800CAC94:
    /* BB494 800CAC94 00805134 */  ori        $s1, $v0, 0x8000
  .L800CAC98:
    /* BB498 800CAC98 E000B597 */  lhu        $s5, 0xE0($sp)
    /* BB49C 800CAC9C 00000000 */  nop
    /* BB4A0 800CACA0 00141500 */  sll        $v0, $s5, 16
    /* BB4A4 800CACA4 03140200 */  sra        $v0, $v0, 16
    /* BB4A8 800CACA8 46004228 */  slti       $v0, $v0, 0x46
    /* BB4AC 800CACAC 0E004010 */  beqz       $v0, .L800CACE8
    /* BB4B0 800CACB0 00000000 */   nop
    /* BB4B4 800CACB4 A800A293 */  lbu        $v0, 0xA8($sp)
    /* BB4B8 800CACB8 00000000 */  nop
    /* BB4BC 800CACBC 0B004010 */  beqz       $v0, .L800CACEC
    /* BB4C0 800CACC0 00000000 */   nop
    /* BB4C4 800CACC4 0B004292 */  lbu        $v0, 0xB($s2)
    /* BB4C8 800CACC8 00000000 */  nop
    /* BB4CC 800CACCC 20004230 */  andi       $v0, $v0, 0x20
    /* BB4D0 800CACD0 05004014 */  bnez       $v0, .L800CACE8
    /* BB4D4 800CACD4 00000000 */   nop
    /* BB4D8 800CACD8 09004292 */  lbu        $v0, 0x9($s2)
    /* BB4DC 800CACDC 00803136 */  ori        $s1, $s1, 0x8000
    /* BB4E0 800CACE0 20004234 */  ori        $v0, $v0, 0x20
    /* BB4E4 800CACE4 090042A2 */  sb         $v0, 0x9($s2)
  .L800CACE8:
    /* BB4E8 800CACE8 A800A293 */  lbu        $v0, 0xA8($sp)
  .L800CACEC:
    /* BB4EC 800CACEC 1080053C */  lui        $a1, %hi(gNPCGouraudLight)
    /* BB4F0 800CACF0 A079A524 */  addiu      $a1, $a1, %lo(gNPCGouraudLight)
    /* BB4F4 800CACF4 03004010 */  beqz       $v0, .L800CAD04
    /* BB4F8 800CACF8 00000000 */   nop
    /* BB4FC 800CACFC 1380053C */  lui        $a1, %hi(gPCGouraudLight)
    /* BB500 800CAD00 1068A524 */  addiu      $a1, $a1, %lo(gPCGouraudLight)
  .L800CAD04:
    /* BB504 800CAD04 898C030C */  jal        GsSetFlatLight
    /* BB508 800CAD08 01000424 */   addiu     $a0, $zero, 0x1
    /* BB50C 800CAD0C A000A293 */  lbu        $v0, 0xA0($sp)
    /* BB510 800CAD10 00000000 */  nop
    /* BB514 800CAD14 10004010 */  beqz       $v0, .L800CAD58
    /* BB518 800CAD18 21B80000 */   addu      $s7, $zero, $zero
    /* BB51C 800CAD1C 21980000 */  addu       $s3, $zero, $zero
    /* BB520 800CAD20 000C1524 */  addiu      $s5, $zero, 0xC00
    /* BB524 800CAD24 0068D748 */  ctc2       $s7, $13 /* handwritten instruction */
    /* BB528 800CAD28 0070D348 */  ctc2       $s3, $14 /* handwritten instruction */
    /* BB52C 800CAD2C 0078D548 */  ctc2       $s5, $15 /* handwritten instruction */
    /* BB530 800CAD30 1000053C */  lui        $a1, (0x100000 >> 16)
    /* BB534 800CAD34 B000B78F */  lw         $s7, 0xB0($sp)
    /* BB538 800CAD38 D000A48F */  lw         $a0, 0xD0($sp)
    /* BB53C 800CAD3C 1380013C */  lui        $at, %hi(gOtbl + 0x4)
    /* BB540 800CAD40 21083700 */  addu       $at, $at, $s7
    /* BB544 800CAD44 1477268C */  lw         $a2, %lo(gOtbl + 0x4)($at)
    /* BB548 800CAD48 3F28030C */  jal        DoSortHMD
    /* BB54C 800CAD4C 21384002 */   addu      $a3, $s2, $zero
    /* BB550 800CAD50 922B0308 */  j          .L800CAE48
    /* BB554 800CAD54 00000000 */   nop
  .L800CAD58:
    /* BB558 800CAD58 3800B38F */  lw         $s3, 0x38($sp)
    /* BB55C 800CAD5C 00000000 */  nop
    /* BB560 800CAD60 09006292 */  lbu        $v0, 0x9($s3)
    /* BB564 800CAD64 00000000 */  nop
    /* BB568 800CAD68 07004014 */  bnez       $v0, .L800CAD88
    /* BB56C 800CAD6C 00000000 */   nop
    /* BB570 800CAD70 1380023C */  lui        $v0, %hi(gCameraArray + 0x2E2)
    /* BB574 800CAD74 22DB4294 */  lhu        $v0, %lo(gCameraArray + 0x2E2)($v0)
    /* BB578 800CAD78 00000000 */  nop
    /* BB57C 800CAD7C 01004230 */  andi       $v0, $v0, 0x1
    /* BB580 800CAD80 31004014 */  bnez       $v0, .L800CAE48
    /* BB584 800CAD84 00000000 */   nop
  .L800CAD88:
    /* BB588 800CAD88 D000B58F */  lw         $s5, 0xD0($sp)
    /* BB58C 800CAD8C 00000000 */  nop
    /* BB590 800CAD90 0000A28E */  lw         $v0, 0x0($s5)
    /* BB594 800CAD94 00000000 */  nop
    /* BB598 800CAD98 01004230 */  andi       $v0, $v0, 0x1
    /* BB59C 800CAD9C 11004010 */  beqz       $v0, .L800CADE4
    /* BB5A0 800CADA0 00141100 */   sll       $v0, $s1, 16
    /* BB5A4 800CADA4 E000B797 */  lhu        $s7, 0xE0($sp)
    /* BB5A8 800CADA8 21384002 */  addu       $a3, $s2, $zero
    /* BB5AC 800CADAC 002C1700 */  sll        $a1, $s7, 16
    /* BB5B0 800CADB0 032C0500 */  sra        $a1, $a1, 16
    /* BB5B4 800CADB4 21284500 */  addu       $a1, $v0, $a1
    /* BB5B8 800CADB8 80101400 */  sll        $v0, $s4, 2
    /* BB5BC 800CADBC 21105400 */  addu       $v0, $v0, $s4
    /* BB5C0 800CADC0 80100200 */  sll        $v0, $v0, 2
    /* BB5C4 800CADC4 1380013C */  lui        $at, %hi(hmdOtbl + 0x4)
    /* BB5C8 800CADC8 21082200 */  addu       $at, $at, $v0
    /* BB5CC 800CADCC 04F0268C */  lw         $a2, %lo(hmdOtbl + 0x4)($at)
    /* BB5D0 800CADD0 D000A48F */  lw         $a0, 0xD0($sp)
    /* BB5D4 800CADD4 3F28030C */  jal        DoSortHMD
    /* BB5D8 800CADD8 0002C624 */   addiu     $a2, $a2, 0x200
    /* BB5DC 800CADDC 922B0308 */  j          .L800CAE48
    /* BB5E0 800CADE0 00000000 */   nop
  .L800CADE4:
    /* BB5E4 800CADE4 008C1100 */  sll        $s1, $s1, 16
    /* BB5E8 800CADE8 80101400 */  sll        $v0, $s4, 2
    /* BB5EC 800CADEC 21105400 */  addu       $v0, $v0, $s4
    /* BB5F0 800CADF0 80100200 */  sll        $v0, $v0, 2
    /* BB5F4 800CADF4 E000B397 */  lhu        $s3, 0xE0($sp)
    /* BB5F8 800CADF8 1380013C */  lui        $at, %hi(hmdOtbl + 0x4)
    /* BB5FC 800CADFC 21082200 */  addu       $at, $at, $v0
    /* BB600 800CAE00 04F0308C */  lw         $s0, %lo(hmdOtbl + 0x4)($at)
    /* BB604 800CAE04 D000B58F */  lw         $s5, 0xD0($sp)
    /* BB608 800CAE08 001C1300 */  sll        $v1, $s3, 16
    /* BB60C 800CAE0C 031C0300 */  sra        $v1, $v1, 16
    /* BB610 800CAE10 21882302 */  addu       $s1, $s1, $v1
    /* BB614 800CAE14 00021026 */  addiu      $s0, $s0, 0x200
    /* BB618 800CAE18 801F013C */  lui        $at, (0x1F800000 >> 16)
    /* BB61C 800CAE1C 00003DAC */  sw         $sp, (0x1F800000 & 0xFFFF)($at)
    /* BB620 800CAE20 801F1D3C */  lui        $sp, (0x1F8003E0 >> 16)
    /* BB624 800CAE24 E003BD37 */  ori        $sp, $sp, (0x1F8003E0 & 0xFFFF)
    /* BB628 800CAE28 2120A002 */  addu       $a0, $s5, $zero
    /* BB62C 800CAE2C 21282002 */  addu       $a1, $s1, $zero
    /* BB630 800CAE30 21300002 */  addu       $a2, $s0, $zero
    /* BB634 800CAE34 21384002 */  addu       $a3, $s2, $zero
    /* BB638 800CAE38 3F28030C */  jal        DoSortHMD
    /* BB63C 800CAE3C 00000000 */   nop
    /* BB640 800CAE40 801F1D3C */  lui        $sp, (0x1F800000 >> 16)
    /* BB644 800CAE44 0000BD8F */  lw         $sp, (0x1F800000 & 0xFFFF)($sp)
  .L800CAE48:
    /* BB648 800CAE48 00000000 */  nop
    /* BB64C 800CAE4C 8000A293 */  lbu        $v0, 0x80($sp)
    /* BB650 800CAE50 00000000 */  nop
    /* BB654 800CAE54 05004014 */  bnez       $v0, .L800CAE6C
    /* BB658 800CAE58 00000000 */   nop
    /* BB65C 800CAE5C A000A293 */  lbu        $v0, 0xA0($sp)
    /* BB660 800CAE60 00000000 */  nop
    /* BB664 800CAE64 1D004010 */  beqz       $v0, .L800CAEDC
    /* BB668 800CAE68 00000000 */   nop
  .L800CAE6C:
    /* BB66C 800CAE6C 1380023C */  lui        $v0, %hi(GsOUT_PACKET_P)
    /* BB670 800CAE70 E8C8428C */  lw         $v0, %lo(GsOUT_PACKET_P)($v0)
    /* BB674 800CAE74 0400C38E */  lw         $v1, 0x4($s6)
    /* BB678 800CAE78 0800C2AE */  sw         $v0, 0x8($s6)
    /* BB67C 800CAE7C 23104300 */  subu       $v0, $v0, $v1
    /* BB680 800CAE80 411F4228 */  slti       $v0, $v0, 0x1F41
    /* BB684 800CAE84 0F004014 */  bnez       $v0, .L800CAEC4
    /* BB688 800CAE88 00000000 */   nop
    /* BB68C 800CAE8C 1180053C */  lui        $a1, %hi(mIRErrorString)
    /* BB690 800CAE90 A8FEA524 */  addiu      $a1, $a1, %lo(mIRErrorString)
    /* BB694 800CAE94 1180043C */  lui        $a0, %hi(gErrorString)
    /* BB698 800CAE98 50038424 */  addiu      $a0, $a0, %lo(gErrorString)
    /* BB69C 800CAE9C 0300A288 */  lwl        $v0, 0x3($a1)
    /* BB6A0 800CAEA0 0000A298 */  lwr        $v0, 0x0($a1)
    /* BB6A4 800CAEA4 0400A380 */  lb         $v1, 0x4($a1)
    /* BB6A8 800CAEA8 030082A8 */  swl        $v0, 0x3($a0)
    /* BB6AC 800CAEAC 000082B8 */  swr        $v0, 0x0($a0)
    /* BB6B0 800CAEB0 040083A0 */  sb         $v1, 0x4($a0)
    /* BB6B4 800CAEB4 0500A280 */  lb         $v0, 0x5($a1)
    /* BB6B8 800CAEB8 0600A380 */  lb         $v1, 0x6($a1)
    /* BB6BC 800CAEBC 050082A0 */  sb         $v0, 0x5($a0)
    /* BB6C0 800CAEC0 060083A0 */  sb         $v1, 0x6($a0)
  .L800CAEC4:
    /* BB6C4 800CAEC4 7800B78F */  lw         $s7, 0x78($sp)
    /* BB6C8 800CAEC8 A000A293 */  lbu        $v0, 0xA0($sp)
    /* BB6CC 800CAECC 1380013C */  lui        $at, %hi(GsOUT_PACKET_P)
    /* BB6D0 800CAED0 E8C837AC */  sw         $s7, %lo(GsOUT_PACKET_P)($at)
    /* BB6D4 800CAED4 28004014 */  bnez       $v0, .L800CAF78
    /* BB6D8 800CAED8 00000000 */   nop
  .L800CAEDC:
    /* BB6DC 800CAEDC 5800B38F */  lw         $s3, 0x58($sp)
    /* BB6E0 800CAEE0 00000000 */  nop
    /* BB6E4 800CAEE4 0D006016 */  bnez       $s3, .L800CAF1C
    /* BB6E8 800CAEE8 00000000 */   nop
    /* BB6EC 800CAEEC A800A293 */  lbu        $v0, 0xA8($sp)
    /* BB6F0 800CAEF0 00000000 */  nop
    /* BB6F4 800CAEF4 09004014 */  bnez       $v0, .L800CAF1C
    /* BB6F8 800CAEF8 00000000 */   nop
    /* BB6FC 800CAEFC A008838F */  lw         $v1, %gp_rel(gHMDSortCount)($gp)
    /* BB700 800CAF00 00000000 */  nop
    /* BB704 800CAF04 01006224 */  addiu      $v0, $v1, 0x1
    /* BB708 800CAF08 80180300 */  sll        $v1, $v1, 2
    /* BB70C 800CAF0C A00882AF */  sw         $v0, %gp_rel(gHMDSortCount)($gp)
    /* BB710 800CAF10 1380013C */  lui        $at, %hi(gHMDSortArray)
    /* BB714 800CAF14 21082300 */  addu       $at, $at, $v1
    /* BB718 800CAF18 60FE32AC */  sw         $s2, %lo(gHMDSortArray)($at)
  .L800CAF1C:
    /* BB71C 800CAF1C E000B597 */  lhu        $s5, 0xE0($sp)
    /* BB720 800CAF20 9800B797 */  lhu        $s7, 0x98($sp)
    /* BB724 800CAF24 001C1500 */  sll        $v1, $s5, 16
    /* BB728 800CAF28 831C0300 */  sra        $v1, $v1, 18
    /* BB72C 800CAF2C 00141700 */  sll        $v0, $s7, 16
    /* BB730 800CAF30 03140200 */  sra        $v0, $v0, 16
    /* BB734 800CAF34 21186200 */  addu       $v1, $v1, $v0
    /* BB738 800CAF38 0200601C */  bgtz       $v1, .L800CAF44
    /* BB73C 800CAF3C 80201400 */   sll       $a0, $s4, 2
    /* BB740 800CAF40 01000324 */  addiu      $v1, $zero, 0x1
  .L800CAF44:
    /* BB744 800CAF44 21209400 */  addu       $a0, $a0, $s4
    /* BB748 800CAF48 80200400 */  sll        $a0, $a0, 2
    /* BB74C 800CAF4C 1380023C */  lui        $v0, %hi(hmdOtbl)
    /* BB750 800CAF50 00F04224 */  addiu      $v0, $v0, %lo(hmdOtbl)
    /* BB754 800CAF54 1380013C */  lui        $at, %hi(hmdOtbl + 0xC)
    /* BB758 800CAF58 21082400 */  addu       $at, $at, $a0
    /* BB75C 800CAF5C 0CF023AC */  sw         $v1, %lo(hmdOtbl + 0xC)($at)
    /* BB760 800CAF60 21208200 */  addu       $a0, $a0, $v0
    /* BB764 800CAF64 B000B38F */  lw         $s3, 0xB0($sp)
    /* BB768 800CAF68 1380053C */  lui        $a1, %hi(gOtbl)
    /* BB76C 800CAF6C 1077A524 */  addiu      $a1, $a1, %lo(gOtbl)
    /* BB770 800CAF70 3D8E030C */  jal        GsSortOt
    /* BB774 800CAF74 21286502 */   addu      $a1, $s3, $a1
  .L800CAF78:
    /* BB778 800CAF78 C800B58F */  lw         $s5, 0xC8($sp)
    /* BB77C 800CAF7C D800B78F */  lw         $s7, 0xD8($sp)
    /* BB780 800CAF80 5000B38F */  lw         $s3, 0x50($sp)
    /* BB784 800CAF84 0400B526 */  addiu      $s5, $s5, 0x4
    /* BB788 800CAF88 0100F726 */  addiu      $s7, $s7, 0x1
    /* BB78C 800CAF8C 2A10F302 */  slt        $v0, $s7, $s3
    /* BB790 800CAF90 C800B5AF */  sw         $s5, 0xC8($sp)
    /* BB794 800CAF94 D2FD4014 */  bnez       $v0, .L800CA6E0
    /* BB798 800CAF98 D800B7AF */   sw        $s7, 0xD8($sp)
  .L800CAF9C:
    /* BB79C 800CAF9C 5800B58F */  lw         $s5, 0x58($sp)
    /* BB7A0 800CAFA0 00000000 */  nop
    /* BB7A4 800CAFA4 2100A016 */  bnez       $s5, .L800CB02C
    /* BB7A8 800CAFA8 00000000 */   nop
    /* BB7AC 800CAFAC A008868F */  lw         $a2, %gp_rel(gHMDSortCount)($gp)
    /* BB7B0 800CAFB0 00000000 */  nop
    /* BB7B4 800CAFB4 1D00C018 */  blez       $a2, .L800CB02C
    /* BB7B8 800CAFB8 D800A0AF */   sw        $zero, 0xD8($sp)
    /* BB7BC 800CAFBC 1380053C */  lui        $a1, %hi(gHMDSortArray)
    /* BB7C0 800CAFC0 60FEA524 */  addiu      $a1, $a1, %lo(gHMDSortArray)
  .L800CAFC4:
    /* BB7C4 800CAFC4 1180033C */  lui        $v1, %hi(gPointSourceCount)
    /* BB7C8 800CAFC8 18FE638C */  lw         $v1, %lo(gPointSourceCount)($v1)
    /* BB7CC 800CAFCC 00000000 */  nop
    /* BB7D0 800CAFD0 0A006228 */  slti       $v0, $v1, 0xA
    /* BB7D4 800CAFD4 15004010 */  beqz       $v0, .L800CB02C
    /* BB7D8 800CAFD8 40100300 */   sll       $v0, $v1, 1
    /* BB7DC 800CAFDC 21104300 */  addu       $v0, $v0, $v1
    /* BB7E0 800CAFE0 80100200 */  sll        $v0, $v0, 2
    /* BB7E4 800CAFE4 23104300 */  subu       $v0, $v0, $v1
    /* BB7E8 800CAFE8 80100200 */  sll        $v0, $v0, 2
    /* BB7EC 800CAFEC 1380013C */  lui        $at, %hi(gPointSourceArray + 0x8)
    /* BB7F0 800CAFF0 21082200 */  addu       $at, $at, $v0
    /* BB7F4 800CAFF4 C8FB20AC */  sw         $zero, %lo(gPointSourceArray + 0x8)($at)
    /* BB7F8 800CAFF8 0000A48C */  lw         $a0, 0x0($a1)
    /* BB7FC 800CAFFC D800B78F */  lw         $s7, 0xD8($sp)
    /* BB800 800CB000 01006324 */  addiu      $v1, $v1, 0x1
    /* BB804 800CB004 1180013C */  lui        $at, %hi(gPointSourceCount)
    /* BB808 800CB008 18FE23AC */  sw         $v1, %lo(gPointSourceCount)($at)
    /* BB80C 800CB00C 0100F726 */  addiu      $s7, $s7, 0x1
    /* BB810 800CB010 D800B7AF */  sw         $s7, 0xD8($sp)
    /* BB814 800CB014 1380013C */  lui        $at, %hi(gPointSourceArray + 0x28)
    /* BB818 800CB018 21082200 */  addu       $at, $at, $v0
    /* BB81C 800CB01C E8FB24AC */  sw         $a0, %lo(gPointSourceArray + 0x28)($at)
    /* BB820 800CB020 2A10E602 */  slt        $v0, $s7, $a2
    /* BB824 800CB024 E7FF4014 */  bnez       $v0, .L800CAFC4
    /* BB828 800CB028 0400A524 */   addiu     $a1, $a1, 0x4
  .L800CB02C:
    /* BB82C 800CB02C 1401BF8F */  lw         $ra, 0x114($sp)
    /* BB830 800CB030 1001BE8F */  lw         $fp, 0x110($sp)
    /* BB834 800CB034 0C01B78F */  lw         $s7, 0x10C($sp)
    /* BB838 800CB038 0801B68F */  lw         $s6, 0x108($sp)
    /* BB83C 800CB03C 0401B58F */  lw         $s5, 0x104($sp)
    /* BB840 800CB040 0001B48F */  lw         $s4, 0x100($sp)
    /* BB844 800CB044 FC00B38F */  lw         $s3, 0xFC($sp)
    /* BB848 800CB048 F800B28F */  lw         $s2, 0xF8($sp)
    /* BB84C 800CB04C F400B18F */  lw         $s1, 0xF4($sp)
    /* BB850 800CB050 F000B08F */  lw         $s0, 0xF0($sp)
    /* BB854 800CB054 1801BD27 */  addiu      $sp, $sp, 0x118
    /* BB858 800CB058 0800E003 */  jr         $ra
    /* BB85C 800CB05C 00000000 */   nop
endlabel SortHMDs
.endif
