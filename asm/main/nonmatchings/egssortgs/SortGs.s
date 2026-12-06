# split_parts
.if INC_PART == 1
.endif
.if INC_PART == 2
/* Handwritten function */
nonmatching SortGs, 0xD7C

glabel SortGs
    /* B8CA4 800C84A4 88FEBD27 */  addiu      $sp, $sp, -0x178
    /* B8CA8 800C84A8 5401B1AF */  sw         $s1, 0x154($sp)
    /* B8CAC 800C84AC 2188C000 */  addu       $s1, $a2, $zero
    /* B8CB0 800C84B0 9000A4AF */  sw         $a0, 0x90($sp)
    /* B8CB4 800C84B4 80201100 */  sll        $a0, $s1, 2
    /* B8CB8 800C84B8 21209100 */  addu       $a0, $a0, $s1
    /* B8CBC 800C84BC 1180033C */  lui        $v1, %hi(gTerrainFog)
    /* B8CC0 800C84C0 B4FD638C */  lw         $v1, %lo(gTerrainFog)($v1)
    /* B8CC4 800C84C4 9000AA8F */  lw         $t2, 0x90($sp)
    /* B8CC8 800C84C8 00100224 */  addiu      $v0, $zero, 0x1000
    /* B8CCC 800C84CC 7401BFAF */  sw         $ra, 0x174($sp)
    /* B8CD0 800C84D0 7001BEAF */  sw         $fp, 0x170($sp)
    /* B8CD4 800C84D4 6C01B7AF */  sw         $s7, 0x16C($sp)
    /* B8CD8 800C84D8 6801B6AF */  sw         $s6, 0x168($sp)
    /* B8CDC 800C84DC 6401B5AF */  sw         $s5, 0x164($sp)
    /* B8CE0 800C84E0 6001B4AF */  sw         $s4, 0x160($sp)
    /* B8CE4 800C84E4 5C01B3AF */  sw         $s3, 0x15C($sp)
    /* B8CE8 800C84E8 5801B2AF */  sw         $s2, 0x158($sp)
    /* B8CEC 800C84EC 5001B0AF */  sw         $s0, 0x150($sp)
    /* B8CF0 800C84F0 9800A5AF */  sw         $a1, 0x98($sp)
    /* B8CF4 800C84F4 F800A0A3 */  sb         $zero, 0xF8($sp)
    /* B8CF8 800C84F8 FFFF6930 */  andi       $t1, $v1, 0xFFFF
    /* B8CFC 800C84FC 031C0300 */  sra        $v1, $v1, 16
    /* B8D00 800C8500 23104900 */  subu       $v0, $v0, $t1
    /* B8D04 800C8504 07106200 */  srav       $v0, $v0, $v1
    /* B8D08 800C8508 21102201 */  addu       $v0, $t1, $v0
    /* B8D0C 800C850C 23584900 */  subu       $t3, $v0, $t1
    /* B8D10 800C8510 C000A9AF */  sw         $t1, 0xC0($sp)
    /* B8D14 800C8514 C800A2AF */  sw         $v0, 0xC8($sp)
    /* B8D18 800C8518 06004A95 */  lhu        $t2, 0x6($t2)
    /* B8D1C 800C851C 9000A98F */  lw         $t1, 0x90($sp)
    /* B8D20 800C8520 80200400 */  sll        $a0, $a0, 2
    /* B8D24 800C8524 D000ABAF */  sw         $t3, 0xD0($sp)
    /* B8D28 800C8528 13800B3C */  lui        $t3, %hi(gPointSourceArray + 0x8)
    /* B8D2C 800C852C C8FB6B8D */  lw         $t3, %lo(gPointSourceArray + 0x8)($t3)
    /* B8D30 800C8530 10004531 */  andi       $a1, $t2, 0x10
    /* B8D34 800C8534 F000AAAF */  sw         $t2, 0xF0($sp)
    /* B8D38 800C8538 1380013C */  lui        $at, %hi(gOtbl + 0x4)
    /* B8D3C 800C853C 21082400 */  addu       $at, $at, $a0
    /* B8D40 800C8540 1477248C */  lw         $a0, %lo(gOtbl + 0x4)($at)
    /* B8D44 800C8544 11800A3C */  lui        $t2, %hi(gFogFlag)
    /* B8D48 800C8548 ACFD4A8D */  lw         $t2, %lo(gFogFlag)($t2)
    /* B8D4C 800C854C B000A4AF */  sw         $a0, 0xB0($sp)
    /* B8D50 800C8550 09002991 */  lbu        $t1, 0x9($t1)
    /* B8D54 800C8554 00000000 */  nop
    /* B8D58 800C8558 B800A9AF */  sw         $t1, 0xB8($sp)
    /* B8D5C 800C855C 1180093C */  lui        $t1, %hi(gRunFlag)
    /* B8D60 800C8560 B8032991 */  lbu        $t1, %lo(gRunFlag)($t1)
    /* B8D64 800C8564 D800AAAF */  sw         $t2, 0xD8($sp)
    /* B8D68 800C8568 E000ABAF */  sw         $t3, 0xE0($sp)
    /* B8D6C 800C856C 0900A010 */  beqz       $a1, .L800C8594
    /* B8D70 800C8570 E800A9A3 */   sb        $t1, 0xE8($sp)
    /* B8D74 800C8574 1180023C */  lui        $v0, %hi(gInfraredColor)
    /* B8D78 800C8578 3404428C */  lw         $v0, %lo(gInfraredColor)($v0)
    /* B8D7C 800C857C 1180033C */  lui        $v1, %hi(gInfraredColorSniffer)
    /* B8D80 800C8580 94FE638C */  lw         $v1, %lo(gInfraredColorSniffer)($v1)
    /* B8D84 800C8584 00000000 */  nop
    /* B8D88 800C8588 26104300 */  xor        $v0, $v0, $v1
    /* B8D8C 800C858C 0100422C */  sltiu      $v0, $v0, 0x1
    /* B8D90 800C8590 F800A2A3 */  sb         $v0, 0xF8($sp)
  .L800C8594:
    /* B8D94 800C8594 B800AA8F */  lw         $t2, 0xB8($sp)
    /* B8D98 800C8598 00000000 */  nop
    /* B8D9C 800C859C 08004015 */  bnez       $t2, .L800C85C0
    /* B8DA0 800C85A0 0001A0A3 */   sb        $zero, 0x100($sp)
    /* B8DA4 800C85A4 0600A014 */  bnez       $a1, .L800C85C0
    /* B8DA8 800C85A8 00000000 */   nop
    /* B8DAC 800C85AC 1380023C */  lui        $v0, %hi(gCameraArray + 0x2E2)
    /* B8DB0 800C85B0 22DB4290 */  lbu        $v0, %lo(gCameraArray + 0x2E2)($v0)
    /* B8DB4 800C85B4 00000000 */  nop
    /* B8DB8 800C85B8 01004230 */  andi       $v0, $v0, 0x1
    /* B8DBC 800C85BC 0001A2A3 */  sb         $v0, 0x100($sp)
  .L800C85C0:
    /* B8DC0 800C85C0 1180023C */  lui        $v0, %hi(gGameTick)
    /* B8DC4 800C85C4 A4FD428C */  lw         $v0, %lo(gGameTick)($v0)
    /* B8DC8 800C85C8 00000000 */  nop
    /* B8DCC 800C85CC 0900422C */  sltiu      $v0, $v0, 0x9
    /* B8DD0 800C85D0 06034014 */  bnez       $v0, .L800C91EC
    /* B8DD4 800C85D4 00000000 */   nop
    /* B8DD8 800C85D8 9000AB8F */  lw         $t3, 0x90($sp)
    /* B8DDC 800C85DC B000A98F */  lw         $t1, 0xB0($sp)
    /* B8DE0 800C85E0 8C00628D */  lw         $v0, 0x8C($t3)
    /* B8DE4 800C85E4 6C0889AF */  sw         $t1, %gp_rel(gOTStart)($gp)
    /* B8DE8 800C85E8 47004010 */  beqz       $v0, .L800C8708
    /* B8DEC 800C85EC 6000A427 */   addiu     $a0, $sp, 0x60
    /* B8DF0 800C85F0 1380033C */  lui        $v1, %hi(gCameraArray)
    /* B8DF4 800C85F4 40D8638C */  lw         $v1, %lo(gCameraArray)($v1)
    /* B8DF8 800C85F8 00000000 */  nop
    /* B8DFC 800C85FC 00006894 */  lhu        $t0, 0x0($v1)
    /* B8E00 800C8600 00000000 */  nop
    /* B8E04 800C8604 4000A8A7 */  sh         $t0, 0x40($sp)
    /* B8E08 800C8608 02006294 */  lhu        $v0, 0x2($v1)
    /* B8E0C 800C860C 00000000 */  nop
    /* B8E10 800C8610 23100200 */  negu       $v0, $v0
    /* B8E14 800C8614 4200A2A7 */  sh         $v0, 0x42($sp)
    /* B8E18 800C8618 04006294 */  lhu        $v0, 0x4($v1)
    /* B8E1C 800C861C 00000000 */  nop
    /* B8E20 800C8620 4400A2A7 */  sh         $v0, 0x44($sp)
    /* B8E24 800C8624 06006694 */  lhu        $a2, 0x6($v1)
    /* B8E28 800C8628 00000000 */  nop
    /* B8E2C 800C862C 23300600 */  negu       $a2, $a2
    /* B8E30 800C8630 4600A6A7 */  sh         $a2, 0x46($sp)
    /* B8E34 800C8634 08006294 */  lhu        $v0, 0x8($v1)
    /* B8E38 800C8638 00000000 */  nop
    /* B8E3C 800C863C 4800A2A7 */  sh         $v0, 0x48($sp)
    /* B8E40 800C8640 0A006294 */  lhu        $v0, 0xA($v1)
    /* B8E44 800C8644 21288000 */  addu       $a1, $a0, $zero
    /* B8E48 800C8648 23100200 */  negu       $v0, $v0
    /* B8E4C 800C864C 4A00A2A7 */  sh         $v0, 0x4A($sp)
    /* B8E50 800C8650 0C006794 */  lhu        $a3, 0xC($v1)
    /* B8E54 800C8654 00440800 */  sll        $t0, $t0, 16
    /* B8E58 800C8658 4C00A7A7 */  sh         $a3, 0x4C($sp)
    /* B8E5C 800C865C 0E006294 */  lhu        $v0, 0xE($v1)
    /* B8E60 800C8660 03440800 */  sra        $t0, $t0, 16
    /* B8E64 800C8664 23100200 */  negu       $v0, $v0
    /* B8E68 800C8668 4E00A2A7 */  sh         $v0, 0x4E($sp)
    /* B8E6C 800C866C 10006294 */  lhu        $v0, 0x10($v1)
    /* B8E70 800C8670 00340600 */  sll        $a2, $a2, 16
    /* B8E74 800C8674 5000A2A7 */  sh         $v0, 0x50($sp)
    /* B8E78 800C8678 1400628C */  lw         $v0, 0x14($v1)
    /* B8E7C 800C867C 03340600 */  sra        $a2, $a2, 16
    /* B8E80 800C8680 5400A2AF */  sw         $v0, 0x54($sp)
    /* B8E84 800C8684 1800628C */  lw         $v0, 0x18($v1)
    /* B8E88 800C8688 003C0700 */  sll        $a3, $a3, 16
    /* B8E8C 800C868C 23100200 */  negu       $v0, $v0
    /* B8E90 800C8690 5800A2AF */  sw         $v0, 0x58($sp)
    /* B8E94 800C8694 1C00628C */  lw         $v0, 0x1C($v1)
    /* B8E98 800C8698 033C0700 */  sra        $a3, $a3, 16
    /* B8E9C 800C869C 6000A8AF */  sw         $t0, 0x60($sp)
    /* B8EA0 800C86A0 23400800 */  negu       $t0, $t0
    /* B8EA4 800C86A4 6400A6AF */  sw         $a2, 0x64($sp)
    /* B8EA8 800C86A8 23300600 */  negu       $a2, $a2
    /* B8EAC 800C86AC 6800A7AF */  sw         $a3, 0x68($sp)
    /* B8EB0 800C86B0 23380700 */  negu       $a3, $a3
    /* B8EB4 800C86B4 6000A8AF */  sw         $t0, 0x60($sp)
    /* B8EB8 800C86B8 6400A6AF */  sw         $a2, 0x64($sp)
    /* B8EBC 800C86BC 6800A7AF */  sw         $a3, 0x68($sp)
    /* B8EC0 800C86C0 6400A0AF */  sw         $zero, 0x64($sp)
    /* B8EC4 800C86C4 B408030C */  jal        GTEMath_VectorNormal
    /* B8EC8 800C86C8 5C00A2AF */   sw        $v0, 0x5C($sp)
    /* B8ECC 800C86CC 7000A427 */  addiu      $a0, $sp, 0x70
    /* B8ED0 800C86D0 8000B027 */  addiu      $s0, $sp, 0x80
    /* B8ED4 800C86D4 21280002 */  addu       $a1, $s0, $zero
    /* B8ED8 800C86D8 00100224 */  addiu      $v0, $zero, 0x1000
    /* B8EDC 800C86DC 7400A2AF */  sw         $v0, 0x74($sp)
    /* B8EE0 800C86E0 6800A28F */  lw         $v0, 0x68($sp)
    /* B8EE4 800C86E4 6000A38F */  lw         $v1, 0x60($sp)
    /* B8EE8 800C86E8 23100200 */  negu       $v0, $v0
    /* B8EEC 800C86EC 7000A2AF */  sw         $v0, 0x70($sp)
    /* B8EF0 800C86F0 B408030C */  jal        GTEMath_VectorNormal
    /* B8EF4 800C86F4 7800A3AF */   sw        $v1, 0x78($sp)
    /* B8EF8 800C86F8 21200002 */  addu       $a0, $s0, $zero
    /* B8EFC 800C86FC 21280000 */  addu       $a1, $zero, $zero
    /* B8F00 800C8700 456B030C */  jal        EGSGeometry_UnitVectorToRotationMatrix
    /* B8F04 800C8704 2000A627 */   addiu     $a2, $sp, 0x20
  .L800C8708:
    /* B8F08 800C8708 9800AA8F */  lw         $t2, 0x98($sp)
    /* B8F0C 800C870C 00000000 */  nop
    /* B8F10 800C8710 B6024011 */  beqz       $t2, .L800C91EC
    /* B8F14 800C8714 80101100 */   sll       $v0, $s1, 2
    /* B8F18 800C8718 21105100 */  addu       $v0, $v0, $s1
    /* B8F1C 800C871C 80100200 */  sll        $v0, $v0, 2
    /* B8F20 800C8720 4001A2AF */  sw         $v0, 0x140($sp)
  .L800C8724:
    /* B8F24 800C8724 9800AB8F */  lw         $t3, 0x98($sp)
    /* B8F28 800C8728 00000000 */  nop
    /* B8F2C 800C872C 0000718D */  lw         $s1, 0x0($t3)
    /* B8F30 800C8730 00000000 */  nop
    /* B8F34 800C8734 1000298E */  lw         $t1, 0x10($s1)
    /* B8F38 800C8738 00000000 */  nop
    /* B8F3C 800C873C A000A9AF */  sw         $t1, 0xA0($sp)
    /* B8F40 800C8740 28002A8D */  lw         $t2, 0x28($t1)
    /* B8F44 800C8744 0006023C */  lui        $v0, (0x6000000 >> 16)
    /* B8F48 800C8748 24104201 */  and        $v0, $t2, $v0
    /* B8F4C 800C874C 9E024010 */  beqz       $v0, .L800C91C8
    /* B8F50 800C8750 A800AAAF */   sw        $t2, 0xA8($sp)
    /* B8F54 800C8754 08002292 */  lbu        $v0, 0x8($s1)
    /* B8F58 800C8758 00000000 */  nop
    /* B8F5C 800C875C 08004230 */  andi       $v0, $v0, 0x8
    /* B8F60 800C8760 99024014 */  bnez       $v0, .L800C91C8
    /* B8F64 800C8764 21A80000 */   addu      $s5, $zero, $zero
    /* B8F68 800C8768 21B80000 */  addu       $s7, $zero, $zero
    /* B8F6C 800C876C C800AB8F */  lw         $t3, 0xC8($sp)
    /* B8F70 800C8770 D000A98F */  lw         $t1, 0xD0($sp)
    /* B8F74 800C8774 21B00000 */  addu       $s6, $zero, $zero
    /* B8F78 800C8778 0801A0A7 */  sh         $zero, 0x108($sp)
    /* B8F7C 800C877C 1001ABAF */  sw         $t3, 0x110($sp)
    /* B8F80 800C8780 1801A9AF */  sw         $t1, 0x118($sp)
    /* B8F84 800C8784 09002A92 */  lbu        $t2, 0x9($s1)
    /* B8F88 800C8788 A800AB8F */  lw         $t3, 0xA8($sp)
    /* B8F8C 800C878C 4000023C */  lui        $v0, (0x400000 >> 16)
    /* B8F90 800C8790 3001A0AF */  sw         $zero, 0x130($sp)
    /* B8F94 800C8794 24106201 */  and        $v0, $t3, $v0
    /* B8F98 800C8798 06004010 */  beqz       $v0, .L800C87B4
    /* B8F9C 800C879C 2001AAA3 */   sb        $t2, 0x120($sp)
    /* B8FA0 800C87A0 0A002292 */  lbu        $v0, 0xA($s1)
    /* B8FA4 800C87A4 00000000 */  nop
    /* B8FA8 800C87A8 40004230 */  andi       $v0, $v0, 0x40
    /* B8FAC 800C87AC 41004014 */  bnez       $v0, .L800C88B4
    /* B8FB0 800C87B0 204E0924 */   addiu     $t1, $zero, 0x4E20
  .L800C87B4:
    /* B8FB4 800C87B4 A800AA8F */  lw         $t2, 0xA8($sp)
    /* B8FB8 800C87B8 0100023C */  lui        $v0, (0x10000 >> 16)
    /* B8FBC 800C87BC 24104201 */  and        $v0, $t2, $v0
    /* B8FC0 800C87C0 3B004010 */  beqz       $v0, .L800C88B0
    /* B8FC4 800C87C4 D0070924 */   addiu     $t1, $zero, 0x7D0
    /* B8FC8 800C87C8 18002B8E */  lw         $t3, 0x18($s1)
    /* B8FCC 800C87CC 2801A9AF */  sw         $t1, 0x128($sp)
    /* B8FD0 800C87D0 04006011 */  beqz       $t3, .L800C87E4
    /* B8FD4 800C87D4 3001ABAF */   sw        $t3, 0x130($sp)
    /* B8FD8 800C87D8 94110A24 */  addiu      $t2, $zero, 0x1194
    /* B8FDC 800C87DC 2E220308 */  j          .L800C88B8
    /* B8FE0 800C87E0 2801AAAF */   sw        $t2, 0x128($sp)
  .L800C87E4:
    /* B8FE4 800C87E4 A000AB8F */  lw         $t3, 0xA0($sp)
    /* B8FE8 800C87E8 00000000 */  nop
    /* B8FEC 800C87EC 2400628D */  lw         $v0, 0x24($t3)
    /* B8FF0 800C87F0 00000000 */  nop
    /* B8FF4 800C87F4 30004010 */  beqz       $v0, .L800C88B8
    /* B8FF8 800C87F8 00000000 */   nop
    /* B8FFC 800C87FC 0C00248E */  lw         $a0, 0xC($s1)
    /* B9000 800C8800 00000000 */  nop
    /* B9004 800C8804 2000828C */  lw         $v0, 0x20($a0)
    /* B9008 800C8808 00000000 */  nop
    /* B900C 800C880C 24004014 */  bnez       $v0, .L800C88A0
    /* B9010 800C8810 21280000 */   addu      $a1, $zero, $zero
    /* B9014 800C8814 2000A297 */  lhu        $v0, 0x20($sp)
    /* B9018 800C8818 00000000 */  nop
    /* B901C 800C881C 000082A4 */  sh         $v0, 0x0($a0)
    /* B9020 800C8820 2200A297 */  lhu        $v0, 0x22($sp)
    /* B9024 800C8824 0C00238E */  lw         $v1, 0xC($s1)
    /* B9028 800C8828 23100200 */  negu       $v0, $v0
    /* B902C 800C882C 020062A4 */  sh         $v0, 0x2($v1)
    /* B9030 800C8830 0C00238E */  lw         $v1, 0xC($s1)
    /* B9034 800C8834 2400A297 */  lhu        $v0, 0x24($sp)
    /* B9038 800C8838 00000000 */  nop
    /* B903C 800C883C 040062A4 */  sh         $v0, 0x4($v1)
    /* B9040 800C8840 2600A297 */  lhu        $v0, 0x26($sp)
    /* B9044 800C8844 0C00238E */  lw         $v1, 0xC($s1)
    /* B9048 800C8848 23100200 */  negu       $v0, $v0
    /* B904C 800C884C 060062A4 */  sh         $v0, 0x6($v1)
    /* B9050 800C8850 0C00238E */  lw         $v1, 0xC($s1)
    /* B9054 800C8854 2800A297 */  lhu        $v0, 0x28($sp)
    /* B9058 800C8858 00000000 */  nop
    /* B905C 800C885C 080062A4 */  sh         $v0, 0x8($v1)
    /* B9060 800C8860 2A00A297 */  lhu        $v0, 0x2A($sp)
    /* B9064 800C8864 0C00238E */  lw         $v1, 0xC($s1)
    /* B9068 800C8868 23100200 */  negu       $v0, $v0
    /* B906C 800C886C 0A0062A4 */  sh         $v0, 0xA($v1)
    /* B9070 800C8870 0C00238E */  lw         $v1, 0xC($s1)
    /* B9074 800C8874 2C00A297 */  lhu        $v0, 0x2C($sp)
    /* B9078 800C8878 00000000 */  nop
    /* B907C 800C887C 0C0062A4 */  sh         $v0, 0xC($v1)
    /* B9080 800C8880 2E00A297 */  lhu        $v0, 0x2E($sp)
    /* B9084 800C8884 0C00238E */  lw         $v1, 0xC($s1)
    /* B9088 800C8888 23100200 */  negu       $v0, $v0
    /* B908C 800C888C 0E0062A4 */  sh         $v0, 0xE($v1)
    /* B9090 800C8890 0C00238E */  lw         $v1, 0xC($s1)
    /* B9094 800C8894 3000A297 */  lhu        $v0, 0x30($sp)
    /* B9098 800C8898 2E220308 */  j          .L800C88B8
    /* B909C 800C889C 100062A4 */   sh        $v0, 0x10($v1)
  .L800C88A0:
    /* B90A0 800C88A0 3657030C */  jal        EGSFrameSetRotationMatrix
    /* B90A4 800C88A4 2000A627 */   addiu     $a2, $sp, 0x20
    /* B90A8 800C88A8 2E220308 */  j          .L800C88B8
    /* B90AC 800C88AC 00000000 */   nop
  .L800C88B0:
    /* B90B0 800C88B0 94110924 */  addiu      $t1, $zero, 0x1194
  .L800C88B4:
    /* B90B4 800C88B4 2801A9AF */  sw         $t1, 0x128($sp)
  .L800C88B8:
    /* B90B8 800C88B8 1180023C */  lui        $v0, %hi(gFLCount)
    /* B90BC 800C88BC 8403428C */  lw         $v0, %lo(gFLCount)($v0)
    /* B90C0 800C88C0 00000000 */  nop
    /* B90C4 800C88C4 50004018 */  blez       $v0, .L800C8A08
    /* B90C8 800C88C8 21980000 */   addu      $s3, $zero, $zero
    /* B90CC 800C88CC 00191300 */  sll        $v1, $s3, 4
  .L800C88D0:
    /* B90D0 800C88D0 1380023C */  lui        $v0, %hi(gFLArray)
    /* B90D4 800C88D4 C0FE4224 */  addiu      $v0, $v0, %lo(gFLArray)
    /* B90D8 800C88D8 21806200 */  addu       $s0, $v1, $v0
    /* B90DC 800C88DC 0C00068E */  lw         $a2, 0xC($s0)
    /* B90E0 800C88E0 0C00228E */  lw         $v0, 0xC($s1)
    /* B90E4 800C88E4 0C001E86 */  lh         $fp, 0xC($s0)
    /* B90E8 800C88E8 1400428C */  lw         $v0, 0x14($v0)
    /* B90EC 800C88EC 00000000 */  nop
    /* B90F0 800C88F0 1000A2AF */  sw         $v0, 0x10($sp)
    /* B90F4 800C88F4 0C00228E */  lw         $v0, 0xC($s1)
    /* B90F8 800C88F8 1000A427 */  addiu      $a0, $sp, 0x10
    /* B90FC 800C88FC 1800428C */  lw         $v0, 0x18($v0)
    /* B9100 800C8900 21280002 */  addu       $a1, $s0, $zero
    /* B9104 800C8904 1400A2AF */  sw         $v0, 0x14($sp)
    /* B9108 800C8908 0C00238E */  lw         $v1, 0xC($s1)
    /* B910C 800C890C C2A70600 */  srl        $s4, $a2, 31
    /* B9110 800C8910 1C00638C */  lw         $v1, 0x1C($v1)
    /* B9114 800C8914 23100200 */  negu       $v0, $v0
    /* B9118 800C8918 1400A2AF */  sw         $v0, 0x14($sp)
    /* B911C 800C891C 0821030C */  jal        FuzzyXZDistancePoint2Point
    /* B9120 800C8920 1800A3AF */   sw        $v1, 0x18($sp)
    /* B9124 800C8924 21904000 */  addu       $s2, $v0, $zero
    /* B9128 800C8928 FF008232 */  andi       $v0, $s4, 0xFF
    /* B912C 800C892C 02004014 */  bnez       $v0, .L800C8938
    /* B9130 800C8930 0105422A */   slti      $v0, $s2, 0x501
    /* B9134 800C8934 2108422A */  slti       $v0, $s2, 0x821
  .L800C8938:
    /* B9138 800C8938 2D004010 */  beqz       $v0, .L800C89F0
    /* B913C 800C893C 00000000 */   nop
    /* B9140 800C8940 1000A58F */  lw         $a1, 0x10($sp)
    /* B9144 800C8944 0000028E */  lw         $v0, 0x0($s0)
    /* B9148 800C8948 00000000 */  nop
    /* B914C 800C894C 2328A200 */  subu       $a1, $a1, $v0
    /* B9150 800C8950 1400A28F */  lw         $v0, 0x14($sp)
    /* B9154 800C8954 1000A5AF */  sw         $a1, 0x10($sp)
    /* B9158 800C8958 0400038E */  lw         $v1, 0x4($s0)
    /* B915C 800C895C 1800A48F */  lw         $a0, 0x18($sp)
    /* B9160 800C8960 23104300 */  subu       $v0, $v0, $v1
    /* B9164 800C8964 1400A2AF */  sw         $v0, 0x14($sp)
    /* B9168 800C8968 0800028E */  lw         $v0, 0x8($s0)
    /* B916C 800C896C 00000000 */  nop
    /* B9170 800C8970 23208200 */  subu       $a0, $a0, $v0
    /* B9174 800C8974 5D97030C */  jal        ratan2
    /* B9178 800C8978 1800A4AF */   sw        $a0, 0x18($sp)
    /* B917C 800C897C 23185E00 */  subu       $v1, $v0, $fp
    /* B9180 800C8980 03006104 */  bgez       $v1, .L800C8990
    /* B9184 800C8984 01086228 */   slti      $v0, $v1, 0x801
    /* B9188 800C8988 00106324 */  addiu      $v1, $v1, 0x1000
    /* B918C 800C898C 01086228 */  slti       $v0, $v1, 0x801
  .L800C8990:
    /* B9190 800C8990 04004014 */  bnez       $v0, .L800C89A4
    /* B9194 800C8994 58026228 */   slti      $v0, $v1, 0x258
    /* B9198 800C8998 00100224 */  addiu      $v0, $zero, 0x1000
    /* B919C 800C899C 23184300 */  subu       $v1, $v0, $v1
    /* B91A0 800C89A0 58026228 */  slti       $v0, $v1, 0x258
  .L800C89A4:
    /* B91A4 800C89A4 12004010 */  beqz       $v0, .L800C89F0
    /* B91A8 800C89A8 43221200 */   sra       $a0, $s2, 9
    /* B91AC 800C89AC 58020224 */  addiu      $v0, $zero, 0x258
    /* B91B0 800C89B0 23184300 */  subu       $v1, $v0, $v1
    /* B91B4 800C89B4 02008228 */  slti       $v0, $a0, 0x2
    /* B91B8 800C89B8 02004010 */  beqz       $v0, .L800C89C4
    /* B91BC 800C89BC 00000000 */   nop
    /* B91C0 800C89C0 02000424 */  addiu      $a0, $zero, 0x2
  .L800C89C4:
    /* B91C4 800C89C4 07188300 */  srav       $v1, $v1, $a0
    /* B91C8 800C89C8 FF008232 */  andi       $v0, $s4, 0xFF
    /* B91CC 800C89CC 04004014 */  bnez       $v0, .L800C89E0
    /* B91D0 800C89D0 21A8A302 */   addu      $s5, $s5, $v1
    /* B91D4 800C89D4 21B8E302 */  addu       $s7, $s7, $v1
    /* B91D8 800C89D8 7C220308 */  j          .L800C89F0
    /* B91DC 800C89DC 21B0C302 */   addu      $s6, $s6, $v1
  .L800C89E0:
    /* B91E0 800C89E0 83A80300 */  sra        $s5, $v1, 2
    /* B91E4 800C89E4 03110300 */  sra        $v0, $v1, 4
    /* B91E8 800C89E8 21B8E202 */  addu       $s7, $s7, $v0
    /* B91EC 800C89EC 21B0C202 */  addu       $s6, $s6, $v0
  .L800C89F0:
    /* B91F0 800C89F0 1180023C */  lui        $v0, %hi(gFLCount)
    /* B91F4 800C89F4 8403428C */  lw         $v0, %lo(gFLCount)($v0)
    /* B91F8 800C89F8 01007326 */  addiu      $s3, $s3, 0x1
    /* B91FC 800C89FC 2A106202 */  slt        $v0, $s3, $v0
    /* B9200 800C8A00 B3FF4014 */  bnez       $v0, .L800C88D0
    /* B9204 800C8A04 00191300 */   sll       $v1, $s3, 4
  .L800C8A08:
    /* B9208 800C8A08 09002292 */  lbu        $v0, 0x9($s1)
    /* B920C 800C8A0C 00000000 */  nop
    /* B9210 800C8A10 80004230 */  andi       $v0, $v0, 0x80
    /* B9214 800C8A14 09004010 */  beqz       $v0, .L800C8A3C
    /* B9218 800C8A18 00000000 */   nop
    /* B921C 800C8A1C 1001AA8F */  lw         $t2, 0x110($sp)
    /* B9220 800C8A20 00000000 */  nop
    /* B9224 800C8A24 43100A00 */  sra        $v0, $t2, 1
    /* B9228 800C8A28 C000AB8F */  lw         $t3, 0xC0($sp)
    /* B922C 800C8A2C 21504201 */  addu       $t2, $t2, $v0
    /* B9230 800C8A30 1001AAAF */  sw         $t2, 0x110($sp)
    /* B9234 800C8A34 23584B01 */  subu       $t3, $t2, $t3
    /* B9238 800C8A38 1801ABAF */  sw         $t3, 0x118($sp)
  .L800C8A3C:
    /* B923C 800C8A3C 0C00248E */  lw         $a0, 0xC($s1)
    /* B9240 800C8A40 8824030C */  jal        EGSDisplayTMDSetupGTE
    /* B9244 800C8A44 00000000 */   nop
    /* B9248 800C8A48 0A002292 */  lbu        $v0, 0xA($s1)
    /* B924C 800C8A4C 00000000 */  nop
    /* B9250 800C8A50 20004230 */  andi       $v0, $v0, 0x20
    /* B9254 800C8A54 04004010 */  beqz       $v0, .L800C8A68
    /* B9258 800C8A58 00000000 */   nop
    /* B925C 800C8A5C 2801A48F */  lw         $a0, 0x128($sp)
    /* B9260 800C8A60 A0220308 */  j          .L800C8A80
    /* B9264 800C8A64 00040524 */   addiu     $a1, $zero, 0x400
  .L800C8A68:
    /* B9268 800C8A68 B800A98F */  lw         $t1, 0xB8($sp)
    /* B926C 800C8A6C 00000000 */  nop
    /* B9270 800C8A70 02002011 */  beqz       $t1, .L800C8A7C
    /* B9274 800C8A74 90010524 */   addiu     $a1, $zero, 0x190
    /* B9278 800C8A78 8C000524 */  addiu      $a1, $zero, 0x8C
  .L800C8A7C:
    /* B927C 800C8A7C 2801A48F */  lw         $a0, 0x128($sp)
  .L800C8A80:
    /* B9280 800C8A80 3A25030C */  jal        EGSDisplayTMDOnScreen
    /* B9284 800C8A84 00000000 */   nop
    /* B9288 800C8A88 21804000 */  addu       $s0, $v0, $zero
    /* B928C 800C8A8C 0A002292 */  lbu        $v0, 0xA($s1)
    /* B9290 800C8A90 00000000 */  nop
    /* B9294 800C8A94 40004230 */  andi       $v0, $v0, 0x40
    /* B9298 800C8A98 0C004014 */  bnez       $v0, .L800C8ACC
    /* B929C 800C8A9C 00000000 */   nop
    /* B92A0 800C8AA0 C9010012 */  beqz       $s0, .L800C91C8
    /* B92A4 800C8AA4 00000000 */   nop
    /* B92A8 800C8AA8 D800AA8F */  lw         $t2, 0xD8($sp)
    /* B92AC 800C8AAC 00000000 */  nop
    /* B92B0 800C8AB0 06004011 */  beqz       $t2, .L800C8ACC
    /* B92B4 800C8AB4 00000000 */   nop
    /* B92B8 800C8AB8 1001AB8F */  lw         $t3, 0x110($sp)
    /* B92BC 800C8ABC 00000000 */  nop
    /* B92C0 800C8AC0 2A107001 */  slt        $v0, $t3, $s0
    /* B92C4 800C8AC4 C0014014 */  bnez       $v0, .L800C91C8
    /* B92C8 800C8AC8 00000000 */   nop
  .L800C8ACC:
    /* B92CC 800C8ACC 09002392 */  lbu        $v1, 0x9($s1)
    /* B92D0 800C8AD0 00000000 */  nop
    /* B92D4 800C8AD4 10006230 */  andi       $v0, $v1, 0x10
    /* B92D8 800C8AD8 03004010 */  beqz       $v0, .L800C8AE8
    /* B92DC 800C8ADC 0F006230 */   andi      $v0, $v1, 0xF
    /* B92E0 800C8AE0 BB220308 */  j          .L800C8AEC
    /* B92E4 800C8AE4 002A0200 */   sll       $a1, $v0, 8
  .L800C8AE8:
    /* B92E8 800C8AE8 000C0524 */  addiu      $a1, $zero, 0xC00
  .L800C8AEC:
    /* B92EC 800C8AEC 00111500 */  sll        $v0, $s5, 4
    /* B92F0 800C8AF0 2118A200 */  addu       $v1, $a1, $v0
    /* B92F4 800C8AF4 00106228 */  slti       $v0, $v1, 0x1000
    /* B92F8 800C8AF8 02004010 */  beqz       $v0, .L800C8B04
    /* B92FC 800C8AFC FF0F0424 */   addiu     $a0, $zero, 0xFFF
    /* B9300 800C8B00 21206000 */  addu       $a0, $v1, $zero
  .L800C8B04:
    /* B9304 800C8B04 F000AA8F */  lw         $t2, 0xF0($sp)
    /* B9308 800C8B08 00000000 */  nop
    /* B930C 800C8B0C 10004231 */  andi       $v0, $t2, 0x10
    /* B9310 800C8B10 05004010 */  beqz       $v0, .L800C8B28
    /* B9314 800C8B14 21288000 */   addu      $a1, $a0, $zero
    /* B9318 800C8B18 21300000 */  addu       $a2, $zero, $zero
    /* B931C 800C8B1C 21280000 */  addu       $a1, $zero, $zero
    /* B9320 800C8B20 23230308 */  j          .L800C8C8C
    /* B9324 800C8B24 FF030724 */   addiu     $a3, $zero, 0x3FF
  .L800C8B28:
    /* B9328 800C8B28 09002292 */  lbu        $v0, 0x9($s1)
    /* B932C 800C8B2C 00000000 */  nop
    /* B9330 800C8B30 40004230 */  andi       $v0, $v0, 0x40
    /* B9334 800C8B34 3B004010 */  beqz       $v0, .L800C8C24
    /* B9338 800C8B38 00000000 */   nop
    /* B933C 800C8B3C 1800238E */  lw         $v1, 0x18($s1)
    /* B9340 800C8B40 00000000 */  nop
    /* B9344 800C8B44 18006014 */  bnez       $v1, .L800C8BA8
    /* B9348 800C8B48 03240300 */   sra       $a0, $v1, 16
    /* B934C 800C8B4C 21282002 */  addu       $a1, $s1, $zero
    /* B9350 800C8B50 1380043C */  lui        $a0, %hi(gCameraArray + 0x8C)
    /* B9354 800C8B54 CCD8848C */  lw         $a0, %lo(gCameraArray + 0x8C)($a0)
    /* B9358 800C8B58 8526030C */  jal        EGSDisplayCalculateHMDTerrainLighting
    /* B935C 800C8B5C 8000A627 */   addiu     $a2, $sp, 0x80
    /* B9360 800C8B60 8000A297 */  lhu        $v0, 0x80($sp)
    /* B9364 800C8B64 8200A397 */  lhu        $v1, 0x82($sp)
    /* B9368 800C8B68 8400A497 */  lhu        $a0, 0x84($sp)
    /* B936C 800C8B6C 00140200 */  sll        $v0, $v0, 16
    /* B9370 800C8B70 03150200 */  sra        $v0, $v0, 20
    /* B9374 800C8B74 00140200 */  sll        $v0, $v0, 16
    /* B9378 800C8B78 001C0300 */  sll        $v1, $v1, 16
    /* B937C 800C8B7C 031D0300 */  sra        $v1, $v1, 20
    /* B9380 800C8B80 001A0300 */  sll        $v1, $v1, 8
    /* B9384 800C8B84 21104300 */  addu       $v0, $v0, $v1
    /* B9388 800C8B88 00240400 */  sll        $a0, $a0, 16
    /* B938C 800C8B8C 03250400 */  sra        $a0, $a0, 20
    /* B9390 800C8B90 21184400 */  addu       $v1, $v0, $a0
    /* B9394 800C8B94 03006014 */  bnez       $v1, .L800C8BA4
    /* B9398 800C8B98 180023AE */   sw        $v1, 0x18($s1)
    /* B939C 800C8B9C 01000224 */  addiu      $v0, $zero, 0x1
    /* B93A0 800C8BA0 180022AE */  sw         $v0, 0x18($s1)
  .L800C8BA4:
    /* B93A4 800C8BA4 03240300 */  sra        $a0, $v1, 16
  .L800C8BA8:
    /* B93A8 800C8BA8 21288000 */  addu       $a1, $a0, $zero
    /* B93AC 800C8BAC 03120300 */  sra        $v0, $v1, 8
    /* B93B0 800C8BB0 FF004730 */  andi       $a3, $v0, 0xFF
    /* B93B4 800C8BB4 1700A012 */  beqz       $s5, .L800C8C14
    /* B93B8 800C8BB8 FF006630 */   andi      $a2, $v1, 0xFF
    /* B93BC 800C8BBC 21109500 */  addu       $v0, $a0, $s5
    /* B93C0 800C8BC0 00014228 */  slti       $v0, $v0, 0x100
    /* B93C4 800C8BC4 02004014 */  bnez       $v0, .L800C8BD0
    /* B93C8 800C8BC8 21109500 */   addu      $v0, $a0, $s5
    /* B93CC 800C8BCC FF000224 */  addiu      $v0, $zero, 0xFF
  .L800C8BD0:
    /* B93D0 800C8BD0 21284000 */  addu       $a1, $v0, $zero
    /* B93D4 800C8BD4 00140700 */  sll        $v0, $a3, 16
    /* B93D8 800C8BD8 03140200 */  sra        $v0, $v0, 16
    /* B93DC 800C8BDC 21105700 */  addu       $v0, $v0, $s7
    /* B93E0 800C8BE0 00014228 */  slti       $v0, $v0, 0x100
    /* B93E4 800C8BE4 02004014 */  bnez       $v0, .L800C8BF0
    /* B93E8 800C8BE8 2110F700 */   addu      $v0, $a3, $s7
    /* B93EC 800C8BEC FF000224 */  addiu      $v0, $zero, 0xFF
  .L800C8BF0:
    /* B93F0 800C8BF0 21384000 */  addu       $a3, $v0, $zero
    /* B93F4 800C8BF4 00140600 */  sll        $v0, $a2, 16
    /* B93F8 800C8BF8 03140200 */  sra        $v0, $v0, 16
    /* B93FC 800C8BFC 21105600 */  addu       $v0, $v0, $s6
    /* B9400 800C8C00 00014228 */  slti       $v0, $v0, 0x100
    /* B9404 800C8C04 02004014 */  bnez       $v0, .L800C8C10
    /* B9408 800C8C08 2110D600 */   addu      $v0, $a2, $s6
    /* B940C 800C8C0C FF000224 */  addiu      $v0, $zero, 0xFF
  .L800C8C10:
    /* B9410 800C8C10 21304000 */  addu       $a2, $v0, $zero
  .L800C8C14:
    /* B9414 800C8C14 00290500 */  sll        $a1, $a1, 4
    /* B9418 800C8C18 00390700 */  sll        $a3, $a3, 4
    /* B941C 800C8C1C 23230308 */  j          .L800C8C8C
    /* B9420 800C8C20 00310600 */   sll       $a2, $a2, 4
  .L800C8C24:
    /* B9424 800C8C24 1F00A22A */  slti       $v0, $s5, 0x1F
    /* B9428 800C8C28 17004014 */  bnez       $v0, .L800C8C88
    /* B942C 800C8C2C 2130A000 */   addu      $a2, $a1, $zero
    /* B9430 800C8C30 2A10D502 */  slt        $v0, $s6, $s5
    /* B9434 800C8C34 14004010 */  beqz       $v0, .L800C8C88
    /* B9438 800C8C38 0001A22A */   slti      $v0, $s5, 0x100
    /* B943C 800C8C3C 06004010 */  beqz       $v0, .L800C8C58
    /* B9440 800C8C40 83190500 */   sra       $v1, $a1, 6
    /* B9444 800C8C44 2A107500 */  slt        $v0, $v1, $s5
    /* B9448 800C8C48 06004014 */  bnez       $v0, .L800C8C64
    /* B944C 800C8C4C 0001A22A */   slti      $v0, $s5, 0x100
    /* B9450 800C8C50 1E230308 */  j          .L800C8C78
    /* B9454 800C8C54 83110500 */   sra       $v0, $a1, 6
  .L800C8C58:
    /* B9458 800C8C58 FF006228 */  slti       $v0, $v1, 0xFF
    /* B945C 800C8C5C 05004010 */  beqz       $v0, .L800C8C74
    /* B9460 800C8C60 0001A22A */   slti      $v0, $s5, 0x100
  .L800C8C64:
    /* B9464 800C8C64 05004014 */  bnez       $v0, .L800C8C7C
    /* B9468 800C8C68 00291500 */   sll       $a1, $s5, 4
    /* B946C 800C8C6C 1F230308 */  j          .L800C8C7C
    /* B9470 800C8C70 F00F0524 */   addiu     $a1, $zero, 0xFF0
  .L800C8C74:
    /* B9474 800C8C74 83110500 */  sra        $v0, $a1, 6
  .L800C8C78:
    /* B9478 800C8C78 00290200 */  sll        $a1, $v0, 4
  .L800C8C7C:
    /* B947C 800C8C7C 21300000 */  addu       $a2, $zero, $zero
    /* B9480 800C8C80 23230308 */  j          .L800C8C8C
    /* B9484 800C8C84 21380000 */   addu      $a3, $zero, $zero
  .L800C8C88:
    /* B9488 800C8C88 2138C000 */  addu       $a3, $a2, $zero
  .L800C8C8C:
    /* B948C 800C8C8C D800AB8F */  lw         $t3, 0xD8($sp)
    /* B9490 800C8C90 00000000 */  nop
    /* B9494 800C8C94 3F006011 */  beqz       $t3, .L800C8D94
    /* B9498 800C8C98 00000000 */   nop
    /* B949C 800C8C9C C000A98F */  lw         $t1, 0xC0($sp)
    /* B94A0 800C8CA0 00000000 */  nop
    /* B94A4 800C8CA4 2A103001 */  slt        $v0, $t1, $s0
    /* B94A8 800C8CA8 3A004010 */  beqz       $v0, .L800C8D94
    /* B94AC 800C8CAC 00140500 */   sll       $v0, $a1, 16
    /* B94B0 800C8CB0 1001AA8F */  lw         $t2, 0x110($sp)
    /* B94B4 800C8CB4 03140200 */  sra        $v0, $v0, 16
    /* B94B8 800C8CB8 23185001 */  subu       $v1, $t2, $s0
    /* B94BC 800C8CBC 18004300 */  mult       $v0, $v1
    /* B94C0 800C8CC0 12100000 */  mflo       $v0
    /* B94C4 800C8CC4 1801A98F */  lw         $t1, 0x118($sp)
    /* B94C8 800C8CC8 00000000 */  nop
    /* B94CC 800C8CCC 1A004900 */  div        $zero, $v0, $t1
    /* B94D0 800C8CD0 02002015 */  bnez       $t1, .L800C8CDC
    /* B94D4 800C8CD4 00000000 */   nop
    /* B94D8 800C8CD8 0D000700 */  break      7
  .L800C8CDC:
    /* B94DC 800C8CDC FFFF0124 */  addiu      $at, $zero, -0x1
    /* B94E0 800C8CE0 04002115 */  bne        $t1, $at, .L800C8CF4
    /* B94E4 800C8CE4 0080013C */   lui       $at, (0x80000000 >> 16)
    /* B94E8 800C8CE8 02004114 */  bne        $v0, $at, .L800C8CF4
    /* B94EC 800C8CEC 00000000 */   nop
    /* B94F0 800C8CF0 0D000600 */  break      6
  .L800C8CF4:
    /* B94F4 800C8CF4 12280000 */  mflo       $a1
    /* B94F8 800C8CF8 00140700 */  sll        $v0, $a3, 16
    /* B94FC 800C8CFC 03140200 */  sra        $v0, $v0, 16
    /* B9500 800C8D00 18004300 */  mult       $v0, $v1
    /* B9504 800C8D04 12100000 */  mflo       $v0
    /* B9508 800C8D08 00000000 */  nop
    /* B950C 800C8D0C 00000000 */  nop
    /* B9510 800C8D10 1A004900 */  div        $zero, $v0, $t1
    /* B9514 800C8D14 02002015 */  bnez       $t1, .L800C8D20
    /* B9518 800C8D18 00000000 */   nop
    /* B951C 800C8D1C 0D000700 */  break      7
  .L800C8D20:
    /* B9520 800C8D20 FFFF0124 */  addiu      $at, $zero, -0x1
    /* B9524 800C8D24 04002115 */  bne        $t1, $at, .L800C8D38
    /* B9528 800C8D28 0080013C */   lui       $at, (0x80000000 >> 16)
    /* B952C 800C8D2C 02004114 */  bne        $v0, $at, .L800C8D38
    /* B9530 800C8D30 00000000 */   nop
    /* B9534 800C8D34 0D000600 */  break      6
  .L800C8D38:
    /* B9538 800C8D38 12200000 */  mflo       $a0
    /* B953C 800C8D3C 00140600 */  sll        $v0, $a2, 16
    /* B9540 800C8D40 03140200 */  sra        $v0, $v0, 16
    /* B9544 800C8D44 18004300 */  mult       $v0, $v1
    /* B9548 800C8D48 12100000 */  mflo       $v0
    /* B954C 800C8D4C 00000000 */  nop
    /* B9550 800C8D50 00000000 */  nop
    /* B9554 800C8D54 1A004900 */  div        $zero, $v0, $t1
    /* B9558 800C8D58 02002015 */  bnez       $t1, .L800C8D64
    /* B955C 800C8D5C 00000000 */   nop
    /* B9560 800C8D60 0D000700 */  break      7
  .L800C8D64:
    /* B9564 800C8D64 FFFF0124 */  addiu      $at, $zero, -0x1
    /* B9568 800C8D68 04002115 */  bne        $t1, $at, .L800C8D7C
    /* B956C 800C8D6C 0080013C */   lui       $at, (0x80000000 >> 16)
    /* B9570 800C8D70 02004114 */  bne        $v0, $at, .L800C8D7C
    /* B9574 800C8D74 00000000 */   nop
    /* B9578 800C8D78 0D000600 */  break      6
  .L800C8D7C:
    /* B957C 800C8D7C 12100000 */  mflo       $v0
    /* B9580 800C8D80 0068C548 */  ctc2       $a1, $13 /* handwritten instruction */
    /* B9584 800C8D84 0070C448 */  ctc2       $a0, $14 /* handwritten instruction */
    /* B9588 800C8D88 0078C248 */  ctc2       $v0, $15 /* handwritten instruction */
    /* B958C 800C8D8C 68230308 */  j          .L800C8DA0
    /* B9590 800C8D90 00000000 */   nop
  .L800C8D94:
    /* B9594 800C8D94 0068C548 */  ctc2       $a1, $13 /* handwritten instruction */
    /* B9598 800C8D98 0070C748 */  ctc2       $a3, $14 /* handwritten instruction */
    /* B959C 800C8D9C 0078C648 */  ctc2       $a2, $15 /* handwritten instruction */
  .L800C8DA0:
    /* B95A0 800C8DA0 0A002292 */  lbu        $v0, 0xA($s1)
    /* B95A4 800C8DA4 00000000 */  nop
    /* B95A8 800C8DA8 7F004230 */  andi       $v0, $v0, 0x7F
    /* B95AC 800C8DAC 0A0022A2 */  sb         $v0, 0xA($s1)
    /* B95B0 800C8DB0 3001A98F */  lw         $t1, 0x130($sp)
    /* B95B4 800C8DB4 00000000 */  nop
    /* B95B8 800C8DB8 5D002011 */  beqz       $t1, .L800C8F30
    /* B95BC 800C8DBC 00000000 */   nop
    /* B95C0 800C8DC0 3001A58F */  lw         $a1, 0x130($sp)
    /* B95C4 800C8DC4 E800AA93 */  lbu        $t2, 0xE8($sp)
    /* B95C8 800C8DC8 1C00248D */  lw         $a0, 0x1C($t1)
    /* B95CC 800C8DCC 05004011 */  beqz       $t2, .L800C8DE4
    /* B95D0 800C8DD0 00000000 */   nop
    /* B95D4 800C8DD4 0000228D */  lw         $v0, 0x0($t1)
    /* B95D8 800C8DD8 00000000 */  nop
    /* B95DC 800C8DDC 06004014 */  bnez       $v0, .L800C8DF8
    /* B95E0 800C8DE0 00000000 */   nop
  .L800C8DE4:
    /* B95E4 800C8DE4 9800AB8F */  lw         $t3, 0x98($sp)
    /* B95E8 800C8DE8 00000000 */  nop
    /* B95EC 800C8DEC 08006B8D */  lw         $t3, 0x8($t3)
    /* B95F0 800C8DF0 77240308 */  j          .L800C91DC
    /* B95F4 800C8DF4 9800ABAF */   sw        $t3, 0x98($sp)
  .L800C8DF8:
    /* B95F8 800C8DF8 F000A98F */  lw         $t1, 0xF0($sp)
    /* B95FC 800C8DFC 00000000 */  nop
    /* B9600 800C8E00 10002231 */  andi       $v0, $t1, 0x10
    /* B9604 800C8E04 07004014 */  bnez       $v0, .L800C8E24
    /* B9608 800C8E08 00000000 */   nop
    /* B960C 800C8E0C 1380023C */  lui        $v0, %hi(gCameraArray + 0x2E2)
    /* B9610 800C8E10 22DB4294 */  lhu        $v0, %lo(gCameraArray + 0x2E2)($v0)
    /* B9614 800C8E14 00000000 */  nop
    /* B9618 800C8E18 01004230 */  andi       $v0, $v0, 0x1
    /* B961C 800C8E1C 06004010 */  beqz       $v0, .L800C8E38
    /* B9620 800C8E20 00000000 */   nop
  .L800C8E24:
    /* B9624 800C8E24 3001AA8F */  lw         $t2, 0x130($sp)
    /* B9628 800C8E28 E000AB8F */  lw         $t3, 0xE0($sp)
    /* B962C 800C8E2C 00000000 */  nop
    /* B9630 800C8E30 E5004B11 */  beq        $t2, $t3, .L800C91C8
    /* B9634 800C8E34 00000000 */   nop
  .L800C8E38:
    /* B9638 800C8E38 3001AA8F */  lw         $t2, 0x130($sp)
    /* B963C 800C8E3C 0A002292 */  lbu        $v0, 0xA($s1)
    /* B9640 800C8E40 0A004391 */  lbu        $v1, 0xA($t2)
    /* B9644 800C8E44 0F004230 */  andi       $v0, $v0, 0xF
    /* B9648 800C8E48 F0006330 */  andi       $v1, $v1, 0xF0
    /* B964C 800C8E4C 25104300 */  or         $v0, $v0, $v1
    /* B9650 800C8E50 80004234 */  ori        $v0, $v0, 0x80
    /* B9654 800C8E54 0A0022A2 */  sb         $v0, 0xA($s1)
    /* B9658 800C8E58 09004291 */  lbu        $v0, 0x9($t2)
    /* B965C 800C8E5C 00000000 */  nop
    /* B9660 800C8E60 20004230 */  andi       $v0, $v0, 0x20
    /* B9664 800C8E64 05004010 */  beqz       $v0, .L800C8E7C
    /* B9668 800C8E68 00000000 */   nop
    /* B966C 800C8E6C 2001AB93 */  lbu        $t3, 0x120($sp)
    /* B9670 800C8E70 00000000 */  nop
    /* B9674 800C8E74 20006B35 */  ori        $t3, $t3, 0x20
    /* B9678 800C8E78 2001ABA3 */  sb         $t3, 0x120($sp)
  .L800C8E7C:
    /* B967C 800C8E7C F000A98F */  lw         $t1, 0xF0($sp)
    /* B9680 800C8E80 00000000 */  nop
    /* B9684 800C8E84 10002231 */  andi       $v0, $t1, 0x10
    /* B9688 800C8E88 07004014 */  bnez       $v0, .L800C8EA8
    /* B968C 800C8E8C 00000000 */   nop
    /* B9690 800C8E90 04008A94 */  lhu        $t2, 0x4($a0)
    /* B9694 800C8E94 06008B94 */  lhu        $t3, 0x6($a0)
    /* B9698 800C8E98 08008994 */  lhu        $t1, 0x8($a0)
    /* B969C 800C8E9C 0068CA48 */  ctc2       $t2, $13 /* handwritten instruction */
    /* B96A0 800C8EA0 0070CB48 */  ctc2       $t3, $14 /* handwritten instruction */
    /* B96A4 800C8EA4 0078C948 */  ctc2       $t1, $15 /* handwritten instruction */
  .L800C8EA8:
    /* B96A8 800C8EA8 0B00A390 */  lbu        $v1, 0xB($a1)
    /* B96AC 800C8EAC 00000000 */  nop
    /* B96B0 800C8EB0 10006230 */  andi       $v0, $v1, 0x10
    /* B96B4 800C8EB4 2B004014 */  bnez       $v0, .L800C8F64
    /* B96B8 800C8EB8 B8FF0A24 */   addiu     $t2, $zero, -0x48
    /* B96BC 800C8EBC 20006230 */  andi       $v0, $v1, 0x20
    /* B96C0 800C8EC0 03004010 */  beqz       $v0, .L800C8ED0
    /* B96C4 800C8EC4 E8FF0B24 */   addiu     $t3, $zero, -0x18
    /* B96C8 800C8EC8 DA230308 */  j          .L800C8F68
    /* B96CC 800C8ECC 0801ABA7 */   sh        $t3, 0x108($sp)
  .L800C8ED0:
    /* B96D0 800C8ED0 3001A98F */  lw         $t1, 0x130($sp)
    /* B96D4 800C8ED4 E000AA8F */  lw         $t2, 0xE0($sp)
    /* B96D8 800C8ED8 00000000 */  nop
    /* B96DC 800C8EDC 02002A15 */  bne        $t1, $t2, .L800C8EE8
    /* B96E0 800C8EE0 18000324 */   addiu     $v1, $zero, 0x18
    /* B96E4 800C8EE4 0C000324 */  addiu      $v1, $zero, 0xC
  .L800C8EE8:
    /* B96E8 800C8EE8 1600A484 */  lh         $a0, 0x16($a1)
    /* B96EC 800C8EEC 01000224 */  addiu      $v0, $zero, 0x1
    /* B96F0 800C8EF0 04008210 */  beq        $a0, $v0, .L800C8F04
    /* B96F4 800C8EF4 FFFF0224 */   addiu     $v0, $zero, -0x1
    /* B96F8 800C8EF8 04008214 */  bne        $a0, $v0, .L800C8F0C
    /* B96FC 800C8EFC 3C00022A */   slti      $v0, $s0, 0x3C
    /* B9700 800C8F00 23180300 */  negu       $v1, $v1
  .L800C8F04:
    /* B9704 800C8F04 0801A3A7 */  sh         $v1, 0x108($sp)
    /* B9708 800C8F08 3C00022A */  slti       $v0, $s0, 0x3C
  .L800C8F0C:
    /* B970C 800C8F0C 16004010 */  beqz       $v0, .L800C8F68
    /* B9710 800C8F10 00000000 */   nop
    /* B9714 800C8F14 0801AB97 */  lhu        $t3, 0x108($sp)
    /* B9718 800C8F18 00000000 */  nop
    /* B971C 800C8F1C 00140B00 */  sll        $v0, $t3, 16
    /* B9720 800C8F20 12004104 */  bgez       $v0, .L800C8F6C
    /* B9724 800C8F24 00000000 */   nop
    /* B9728 800C8F28 DA230308 */  j          .L800C8F68
    /* B972C 800C8F2C 0801A0A7 */   sh        $zero, 0x108($sp)
  .L800C8F30:
    /* B9730 800C8F30 16002386 */  lh         $v1, 0x16($s1)
    /* B9734 800C8F34 01000224 */  addiu      $v0, $zero, 0x1
    /* B9738 800C8F38 0A006214 */  bne        $v1, $v0, .L800C8F64
    /* B973C 800C8F3C F6FF0A24 */   addiu     $t2, $zero, -0xA
    /* B9740 800C8F40 E000A98F */  lw         $t1, 0xE0($sp)
    /* B9744 800C8F44 00000000 */  nop
    /* B9748 800C8F48 16002385 */  lh         $v1, 0x16($t1)
    /* B974C 800C8F4C 00000000 */  nop
    /* B9750 800C8F50 40100300 */  sll        $v0, $v1, 1
    /* B9754 800C8F54 21104300 */  addu       $v0, $v0, $v1
    /* B9758 800C8F58 80100200 */  sll        $v0, $v0, 2
    /* B975C 800C8F5C DA230308 */  j          .L800C8F68
    /* B9760 800C8F60 0801A2A7 */   sh        $v0, 0x108($sp)
  .L800C8F64:
    /* B9764 800C8F64 0801AAA7 */  sh         $t2, 0x108($sp)
  .L800C8F68:
    /* B9768 800C8F68 0801AB97 */  lhu        $t3, 0x108($sp)
  .L800C8F6C:
    /* B976C 800C8F6C B000A98F */  lw         $t1, 0xB0($sp)
    /* B9770 800C8F70 4001AA8F */  lw         $t2, 0x140($sp)
    /* B9774 800C8F74 00140B00 */  sll        $v0, $t3, 16
    /* B9778 800C8F78 83130200 */  sra        $v0, $v0, 14
    /* B977C 800C8F7C 21102201 */  addu       $v0, $t1, $v0
    /* B9780 800C8F80 1380013C */  lui        $at, %hi(gOtbl + 0x4)
    /* B9784 800C8F84 21082A00 */  addu       $at, $at, $t2
    /* B9788 800C8F88 147722AC */  sw         $v0, %lo(gOtbl + 0x4)($at)
    /* B978C 800C8F8C A800AB8F */  lw         $t3, 0xA8($sp)
    /* B9790 800C8F90 0010023C */  lui        $v0, (0x10000000 >> 16)
    /* B9794 800C8F94 24106201 */  and        $v0, $t3, $v0
    /* B9798 800C8F98 05004010 */  beqz       $v0, .L800C8FB0
    /* B979C 800C8F9C 0100023C */   lui       $v0, (0x10000 >> 16)
    /* B97A0 800C8FA0 C820030C */  jal        BillboardAnimate
    /* B97A4 800C8FA4 21202002 */   addu      $a0, $s1, $zero
    /* B97A8 800C8FA8 FB230308 */  j          .L800C8FEC
    /* B97AC 800C8FAC 00000000 */   nop
  .L800C8FB0:
    /* B97B0 800C8FB0 A800A98F */  lw         $t1, 0xA8($sp)
    /* B97B4 800C8FB4 00000000 */  nop
    /* B97B8 800C8FB8 24102201 */  and        $v0, $t1, $v0
    /* B97BC 800C8FBC 03004014 */  bnez       $v0, .L800C8FCC
    /* B97C0 800C8FC0 00000000 */   nop
    /* B97C4 800C8FC4 FB230308 */  j          .L800C8FEC
    /* B97C8 800C8FC8 160020A6 */   sh        $zero, 0x16($s1)
  .L800C8FCC:
    /* B97CC 800C8FCC 08002292 */  lbu        $v0, 0x8($s1)
    /* B97D0 800C8FD0 00000000 */  nop
    /* B97D4 800C8FD4 20004230 */  andi       $v0, $v0, 0x20
    /* B97D8 800C8FD8 04004010 */  beqz       $v0, .L800C8FEC
    /* B97DC 800C8FDC 00000000 */   nop
    /* B97E0 800C8FE0 0C00248E */  lw         $a0, 0xC($s1)
    /* B97E4 800C8FE4 100A030C */  jal        EGSFrameUpdateHierarchy
    /* B97E8 800C8FE8 00000000 */   nop
  .L800C8FEC:
    /* B97EC 800C8FEC A800AA8F */  lw         $t2, 0xA8($sp)
    /* B97F0 800C8FF0 4000023C */  lui        $v0, (0x400000 >> 16)
    /* B97F4 800C8FF4 24104201 */  and        $v0, $t2, $v0
    /* B97F8 800C8FF8 10004010 */  beqz       $v0, .L800C903C
    /* B97FC 800C8FFC 00000000 */   nop
    /* B9800 800C9000 1E2C030C */  jal        EGSDisplayAnimateHMD
    /* B9804 800C9004 21202002 */   addu      $a0, $s1, $zero
    /* B9808 800C9008 21382002 */  addu       $a3, $s1, $zero
    /* B980C 800C900C A000AB8F */  lw         $t3, 0xA0($sp)
    /* B9810 800C9010 9000A98F */  lw         $t1, 0x90($sp)
    /* B9814 800C9014 4001AA8F */  lw         $t2, 0x140($sp)
    /* B9818 800C9018 2000648D */  lw         $a0, 0x20($t3)
    /* B981C 800C901C 06002595 */  lhu        $a1, 0x6($t1)
    /* B9820 800C9020 1380013C */  lui        $at, %hi(gOtbl + 0x4)
    /* B9824 800C9024 21082A00 */  addu       $at, $at, $t2
    /* B9828 800C9028 1477268C */  lw         $a2, %lo(gOtbl + 0x4)($at)
    /* B982C 800C902C 3F28030C */  jal        DoSortHMD
    /* B9830 800C9030 002C0500 */   sll       $a1, $a1, 16
    /* B9834 800C9034 68240308 */  j          .L800C91A0
    /* B9838 800C9038 00000000 */   nop
  .L800C903C:
    /* B983C 800C903C 0A002292 */  lbu        $v0, 0xA($s1)
    /* B9840 800C9040 00000000 */  nop
    /* B9844 800C9044 04004230 */  andi       $v0, $v0, 0x4
    /* B9848 800C9048 06004010 */  beqz       $v0, .L800C9064
    /* B984C 800C904C 00000000 */   nop
    /* B9850 800C9050 A000AB8F */  lw         $t3, 0xA0($sp)
    /* B9854 800C9054 00000000 */  nop
    /* B9858 800C9058 2400648D */  lw         $a0, 0x24($t3)
    /* B985C 800C905C 1C240308 */  j          .L800C9070
    /* B9860 800C9060 00000000 */   nop
  .L800C9064:
    /* B9864 800C9064 A000A98F */  lw         $t1, 0xA0($sp)
    /* B9868 800C9068 00000000 */  nop
    /* B986C 800C906C 2000248D */  lw         $a0, 0x20($t1)
  .L800C9070:
    /* B9870 800C9070 A800AA8F */  lw         $t2, 0xA8($sp)
    /* B9874 800C9074 0100023C */  lui        $v0, (0x10000 >> 16)
    /* B9878 800C9078 24104201 */  and        $v0, $t2, $v0
    /* B987C 800C907C 2D004010 */  beqz       $v0, .L800C9134
    /* B9880 800C9080 00000000 */   nop
    /* B9884 800C9084 3001AB8F */  lw         $t3, 0x130($sp)
    /* B9888 800C9088 00000000 */  nop
    /* B988C 800C908C 29006015 */  bnez       $t3, .L800C9134
    /* B9890 800C9090 00000000 */   nop
    /* B9894 800C9094 A000A98F */  lw         $t1, 0xA0($sp)
    /* B9898 800C9098 00000000 */  nop
    /* B989C 800C909C 2400228D */  lw         $v0, 0x24($t1)
    /* B98A0 800C90A0 00000000 */  nop
    /* B98A4 800C90A4 23004010 */  beqz       $v0, .L800C9134
    /* B98A8 800C90A8 00000000 */   nop
    /* B98AC 800C90AC 1180023C */  lui        $v0, %hi(dTicks)
    /* B98B0 800C90B0 E0FD428C */  lw         $v0, %lo(dTicks)($v0)
    /* B98B4 800C90B4 00000000 */  nop
    /* B98B8 800C90B8 0F004330 */  andi       $v1, $v0, 0xF
    /* B98BC 800C90BC 08006228 */  slti       $v0, $v1, 0x8
    /* B98C0 800C90C0 0B004014 */  bnez       $v0, .L800C90F0
    /* B98C4 800C90C4 40110300 */   sll       $v0, $v1, 5
    /* B98C8 800C90C8 0F000224 */  addiu      $v0, $zero, 0xF
    /* B98CC 800C90CC 23104300 */  subu       $v0, $v0, $v1
    /* B98D0 800C90D0 40190200 */  sll        $v1, $v0, 5
    /* B98D4 800C90D4 23186200 */  subu       $v1, $v1, $v0
    /* B98D8 800C90D8 80180300 */  sll        $v1, $v1, 2
    /* B98DC 800C90DC 21186200 */  addu       $v1, $v1, $v0
    /* B98E0 800C90E0 40180300 */  sll        $v1, $v1, 1
    /* B98E4 800C90E4 FF0F0224 */  addiu      $v0, $zero, 0xFFF
    /* B98E8 800C90E8 42240308 */  j          .L800C9108
    /* B98EC 800C90EC 23184300 */   subu      $v1, $v0, $v1
  .L800C90F0:
    /* B98F0 800C90F0 23104300 */  subu       $v0, $v0, $v1
    /* B98F4 800C90F4 80100200 */  sll        $v0, $v0, 2
    /* B98F8 800C90F8 21104300 */  addu       $v0, $v0, $v1
    /* B98FC 800C90FC 40100200 */  sll        $v0, $v0, 1
    /* B9900 800C9100 FF0F0324 */  addiu      $v1, $zero, 0xFFF
    /* B9904 800C9104 23186200 */  subu       $v1, $v1, $v0
  .L800C9108:
    /* B9908 800C9108 F000AA8F */  lw         $t2, 0xF0($sp)
    /* B990C 800C910C 00000000 */  nop
    /* B9910 800C9110 10004231 */  andi       $v0, $t2, 0x10
    /* B9914 800C9114 04004014 */  bnez       $v0, .L800C9128
    /* B9918 800C9118 00000000 */   nop
    /* B991C 800C911C 0068C348 */  ctc2       $v1, $13 /* handwritten instruction */
    /* B9920 800C9120 0070C348 */  ctc2       $v1, $14 /* handwritten instruction */
    /* B9924 800C9124 0078C348 */  ctc2       $v1, $15 /* handwritten instruction */
  .L800C9128:
    /* B9928 800C9128 A000AB8F */  lw         $t3, 0xA0($sp)
    /* B992C 800C912C 00000000 */  nop
    /* B9930 800C9130 2400648D */  lw         $a0, 0x24($t3)
  .L800C9134:
    /* B9934 800C9134 0001A293 */  lbu        $v0, 0x100($sp)
    /* B9938 800C9138 00000000 */  nop
    /* B993C 800C913C 07004010 */  beqz       $v0, .L800C915C
    /* B9940 800C9140 00000000 */   nop
    /* B9944 800C9144 2C010924 */  addiu      $t1, $zero, 0x12C
    /* B9948 800C9148 2C010A24 */  addiu      $t2, $zero, 0x12C
    /* B994C 800C914C 2C010B24 */  addiu      $t3, $zero, 0x12C
    /* B9950 800C9150 0068C948 */  ctc2       $t1, $13 /* handwritten instruction */
    /* B9954 800C9154 0070CA48 */  ctc2       $t2, $14 /* handwritten instruction */
    /* B9958 800C9158 0078CB48 */  ctc2       $t3, $15 /* handwritten instruction */
  .L800C915C:
    /* B995C 800C915C F800A293 */  lbu        $v0, 0xF8($sp)
    /* B9960 800C9160 00000000 */  nop
    /* B9964 800C9164 05004010 */  beqz       $v0, .L800C917C
    /* B9968 800C9168 00000000 */   nop
    /* B996C 800C916C 2001A993 */  lbu        $t1, 0x120($sp)
    /* B9970 800C9170 00000000 */  nop
    /* B9974 800C9174 20002935 */  ori        $t1, $t1, 0x20
    /* B9978 800C9178 2001A9A3 */  sb         $t1, 0x120($sp)
  .L800C917C:
    /* B997C 800C917C 0A002592 */  lbu        $a1, 0xA($s1)
    /* B9980 800C9180 2001AB93 */  lbu        $t3, 0x120($sp)
    /* B9984 800C9184 4001AA8F */  lw         $t2, 0x140($sp)
    /* B9988 800C9188 003E0B00 */  sll        $a3, $t3, 24
    /* B998C 800C918C 1380013C */  lui        $at, %hi(gOtbl + 0x4)
    /* B9990 800C9190 21082A00 */  addu       $at, $at, $t2
    /* B9994 800C9194 1477268C */  lw         $a2, %lo(gOtbl + 0x4)($at)
    /* B9998 800C9198 5825030C */  jal        EGSDisplaySortGMD
    /* B999C 800C919C 033E0700 */   sra       $a3, $a3, 24
  .L800C91A0:
    /* B99A0 800C91A0 0801A997 */  lhu        $t1, 0x108($sp)
    /* B99A4 800C91A4 00000000 */  nop
    /* B99A8 800C91A8 00140900 */  sll        $v0, $t1, 16
    /* B99AC 800C91AC 06004010 */  beqz       $v0, .L800C91C8
    /* B99B0 800C91B0 00000000 */   nop
    /* B99B4 800C91B4 B000AB8F */  lw         $t3, 0xB0($sp)
    /* B99B8 800C91B8 4001AA8F */  lw         $t2, 0x140($sp)
    /* B99BC 800C91BC 1380013C */  lui        $at, %hi(gOtbl + 0x4)
    /* B99C0 800C91C0 21082A00 */  addu       $at, $at, $t2
    /* B99C4 800C91C4 14772BAC */  sw         $t3, %lo(gOtbl + 0x4)($at)
  .L800C91C8:
    /* B99C8 800C91C8 9800A98F */  lw         $t1, 0x98($sp)
    /* B99CC 800C91CC 00000000 */  nop
    /* B99D0 800C91D0 0800298D */  lw         $t1, 0x8($t1)
    /* B99D4 800C91D4 00000000 */  nop
    /* B99D8 800C91D8 9800A9AF */  sw         $t1, 0x98($sp)
  .L800C91DC:
    /* B99DC 800C91DC 9800AA8F */  lw         $t2, 0x98($sp)
    /* B99E0 800C91E0 00000000 */  nop
    /* B99E4 800C91E4 4FFD4015 */  bnez       $t2, .L800C8724
    /* B99E8 800C91E8 00000000 */   nop
  .L800C91EC:
    /* B99EC 800C91EC 7401BF8F */  lw         $ra, 0x174($sp)
    /* B99F0 800C91F0 7001BE8F */  lw         $fp, 0x170($sp)
    /* B99F4 800C91F4 6C01B78F */  lw         $s7, 0x16C($sp)
    /* B99F8 800C91F8 6801B68F */  lw         $s6, 0x168($sp)
    /* B99FC 800C91FC 6401B58F */  lw         $s5, 0x164($sp)
    /* B9A00 800C9200 6001B48F */  lw         $s4, 0x160($sp)
    /* B9A04 800C9204 5C01B38F */  lw         $s3, 0x15C($sp)
    /* B9A08 800C9208 5801B28F */  lw         $s2, 0x158($sp)
    /* B9A0C 800C920C 5401B18F */  lw         $s1, 0x154($sp)
    /* B9A10 800C9210 5001B08F */  lw         $s0, 0x150($sp)
    /* B9A14 800C9214 7801BD27 */  addiu      $sp, $sp, 0x178
    /* B9A18 800C9218 0800E003 */  jr         $ra
    /* B9A1C 800C921C 00000000 */   nop
endlabel SortGs
.endif
