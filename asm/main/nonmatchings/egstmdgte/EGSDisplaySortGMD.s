# split_parts
.if INC_PART == 1
.endif
.if INC_PART == 2
/* Handwritten function */
nonmatching EGSDisplaySortGMD, 0x4B4

glabel EGSDisplaySortGMD
    /* B9D60 800C9560 94FFBD27 */  addiu      $sp, $sp, -0x6C
    /* B9D64 800C9564 1800B1AF */  sw         $s1, 0x18($sp)
    /* B9D68 800C9568 1C00B2AF */  sw         $s2, 0x1C($sp)
    /* B9D6C 800C956C 2000B3AF */  sw         $s3, 0x20($sp)
    /* B9D70 800C9570 2400B4AF */  sw         $s4, 0x24($sp)
    /* B9D74 800C9574 2800B5AF */  sw         $s5, 0x28($sp)
    /* B9D78 800C9578 2C00B6AF */  sw         $s6, 0x2C($sp)
    /* B9D7C 800C957C 3000B7AF */  sw         $s7, 0x30($sp)
    /* B9D80 800C9580 3400B0AF */  sw         $s0, 0x34($sp)
    /* B9D84 800C9584 3800BFAF */  sw         $ra, 0x38($sp)
    /* B9D88 800C9588 3C00BEAF */  sw         $fp, 0x3C($sp)
    /* B9D8C 800C958C 1180083C */  lui        $t0, %hi(gPacketAreaEnd)
    /* B9D90 800C9590 F8FD088D */  lw         $t0, %lo(gPacketAreaEnd)($t0)
    /* B9D94 800C9594 1180093C */  lui        $t1, %hi(gOTStart)
    /* B9D98 800C9598 6CFE298D */  lw         $t1, %lo(gOTStart)($t1)
    /* B9D9C 800C959C E2FF0821 */  addi       $t0, $t0, -0x1E /* handwritten instruction */
    /* B9DA0 800C95A0 801F013C */  lui        $at, (0x1F800010 >> 16)
    /* B9DA4 800C95A4 100028AC */  sw         $t0, (0x1F800010 & 0xFFFF)($at)
    /* B9DA8 800C95A8 801F013C */  lui        $at, (0x1F800014 >> 16)
    /* B9DAC 800C95AC 140029AC */  sw         $t1, (0x1F800014 & 0xFFFF)($at)
    /* B9DB0 800C95B0 21C0A000 */  addu       $t8, $a1, $zero
    /* B9DB4 800C95B4 6000A6AF */  sw         $a2, 0x60($sp)
    /* B9DB8 800C95B8 1380133C */  lui        $s3, %hi(GsOUT_PACKET_P)
    /* B9DBC 800C95BC E8C8738E */  lw         $s3, %lo(GsOUT_PACKET_P)($s3)
    /* B9DC0 800C95C0 04009794 */  lhu        $s7, 0x4($a0)
    /* B9DC4 800C95C4 06009294 */  lhu        $s2, 0x6($a0)
    /* B9DC8 800C95C8 08009494 */  lhu        $s4, 0x8($a0)
    /* B9DCC 800C95CC 20904402 */  add        $s2, $s2, $a0 /* handwritten instruction */
    /* B9DD0 800C95D0 20A08402 */  add        $s4, $s4, $a0 /* handwritten instruction */
    /* B9DD4 800C95D4 18009124 */  addiu      $s1, $a0, 0x18
    /* B9DD8 800C95D8 2178E000 */  addu       $t7, $a3, $zero
    /* B9DDC 800C95DC 21C8E001 */  addu       $t9, $t7, $zero
    /* B9DE0 800C95E0 0800288E */  lw         $t0, 0x8($s1)
    /* B9DE4 800C95E4 09001024 */  addiu      $s0, $zero, 0x9
    /* B9DE8 800C95E8 02000105 */  bgez       $t0, .L800C95F4
    /* B9DEC 800C95EC 03000724 */   addiu     $a3, $zero, 0x3
    /* B9DF0 800C95F0 02000724 */  addiu      $a3, $zero, 0x2
  .L800C95F4:
    /* B9DF4 800C95F4 FF000431 */  andi       $a0, $t0, 0xFF
    /* B9DF8 800C95F8 022A0800 */  srl        $a1, $t0, 8
    /* B9DFC 800C95FC FF00A530 */  andi       $a1, $a1, 0xFF
    /* B9E00 800C9600 02340800 */  srl        $a2, $t0, 16
    /* B9E04 800C9604 FF00C630 */  andi       $a2, $a2, 0xFF
    /* B9E08 800C9608 0420E400 */  sllv       $a0, $a0, $a3
    /* B9E0C 800C960C 0428E500 */  sllv       $a1, $a1, $a3
    /* B9E10 800C9610 0430E600 */  sllv       $a2, $a2, $a3
    /* B9E14 800C9614 21604402 */  addu       $t4, $s2, $a0
    /* B9E18 800C9618 21684502 */  addu       $t5, $s2, $a1
    /* B9E1C 800C961C 21704602 */  addu       $t6, $s2, $a2
    /* B9E20 800C9620 03000124 */  addiu      $at, $zero, 0x3
    /* B9E24 800C9624 0400E110 */  beq        $a3, $at, .L800C9638
    /* B9E28 800C9628 00000000 */   nop
    /* B9E2C 800C962C 00008C8D */  lw         $t4, 0x0($t4)
    /* B9E30 800C9630 0000AD8D */  lw         $t5, 0x0($t5)
    /* B9E34 800C9634 0000CE8D */  lw         $t6, 0x0($t6)
  .L800C9638:
    /* B9E38 800C9638 03000124 */  addiu      $at, $zero, 0x3
    /* B9E3C 800C963C E800E110 */  beq        $a3, $at, .L800C99E0
    /* B9E40 800C9640 FFFF063C */   lui       $a2, (0xFFFF0000 >> 16)
    /* B9E44 800C9644 80250C00 */  sll        $a0, $t4, 22
    /* B9E48 800C9648 83250400 */  sra        $a0, $a0, 22
    /* B9E4C 800C964C FFFF8430 */  andi       $a0, $a0, 0xFFFF
    /* B9E50 800C9650 002B0C00 */  sll        $a1, $t4, 12
    /* B9E54 800C9654 83290500 */  sra        $a1, $a1, 6
    /* B9E58 800C9658 2428A600 */  and        $a1, $a1, $a2
    /* B9E5C 800C965C 2528A400 */  or         $a1, $a1, $a0
    /* B9E60 800C9660 00008548 */  mtc2       $a1, $0 /* handwritten instruction */
    /* B9E64 800C9664 03650C00 */  sra        $t4, $t4, 20
    /* B9E68 800C9668 00088C48 */  mtc2       $t4, $1 /* handwritten instruction */
    /* B9E6C 800C966C 80250D00 */  sll        $a0, $t5, 22
    /* B9E70 800C9670 83250400 */  sra        $a0, $a0, 22
    /* B9E74 800C9674 FFFF8430 */  andi       $a0, $a0, 0xFFFF
    /* B9E78 800C9678 002B0D00 */  sll        $a1, $t5, 12
    /* B9E7C 800C967C 83290500 */  sra        $a1, $a1, 6
    /* B9E80 800C9680 2428A600 */  and        $a1, $a1, $a2
    /* B9E84 800C9684 2528A400 */  or         $a1, $a1, $a0
    /* B9E88 800C9688 00108548 */  mtc2       $a1, $2 /* handwritten instruction */
    /* B9E8C 800C968C 036D0D00 */  sra        $t5, $t5, 20
    /* B9E90 800C9690 00188D48 */  mtc2       $t5, $3 /* handwritten instruction */
    /* B9E94 800C9694 80250E00 */  sll        $a0, $t6, 22
    /* B9E98 800C9698 83250400 */  sra        $a0, $a0, 22
    /* B9E9C 800C969C FFFF8430 */  andi       $a0, $a0, 0xFFFF
    /* B9EA0 800C96A0 002B0E00 */  sll        $a1, $t6, 12
    /* B9EA4 800C96A4 83290500 */  sra        $a1, $a1, 6
    /* B9EA8 800C96A8 2428A600 */  and        $a1, $a1, $a2
    /* B9EAC 800C96AC 2528A400 */  or         $a1, $a1, $a0
    /* B9EB0 800C96B0 00208548 */  mtc2       $a1, $4 /* handwritten instruction */
    /* B9EB4 800C96B4 03750E00 */  sra        $t6, $t6, 20
    /* B9EB8 800C96B8 00288E48 */  mtc2       $t6, $5 /* handwritten instruction */
  .L800C96BC:
    /* B9EBC 800C96BC 00000000 */  nop
    /* B9EC0 800C96C0 00000000 */  nop
    /* B9EC4 800C96C4 3000284A */  rtpt
    /* B9EC8 800C96C8 21C8E001 */  addu       $t9, $t7, $zero
    /* B9ECC 800C96CC 10002926 */  addiu      $t1, $s1, 0x10
    /* B9ED0 800C96D0 0800288D */  lw         $t0, 0x8($t1)
    /* B9ED4 800C96D4 00684448 */  cfc2       $a0, $13 /* handwritten instruction */
    /* B9ED8 800C96D8 FF341E3C */  lui        $fp, (0x34FFFFFF >> 16)
    /* B9EDC 800C96DC FFFFDE37 */  ori        $fp, $fp, (0x34FFFFFF & 0xFFFF)
    /* B9EE0 800C96E0 03008014 */  bnez       $a0, .L800C96F0
    /* B9EE4 800C96E4 00000000 */   nop
    /* B9EE8 800C96E8 00341E3C */  lui        $fp, (0x3400FF00 >> 16)
    /* B9EEC 800C96EC 00FFDE37 */  ori        $fp, $fp, (0x3400FF00 & 0xFFFF)
  .L800C96F0:
    /* B9EF0 800C96F0 FF000431 */  andi       $a0, $t0, 0xFF
    /* B9EF4 800C96F4 022A0800 */  srl        $a1, $t0, 8
    /* B9EF8 800C96F8 FF00A530 */  andi       $a1, $a1, 0xFF
    /* B9EFC 800C96FC 02340800 */  srl        $a2, $t0, 16
    /* B9F00 800C9700 FF00C630 */  andi       $a2, $a2, 0xFF
    /* B9F04 800C9704 0420E400 */  sllv       $a0, $a0, $a3
    /* B9F08 800C9708 0428E500 */  sllv       $a1, $a1, $a3
    /* B9F0C 800C970C 0430E600 */  sllv       $a2, $a2, $a3
    /* B9F10 800C9710 21604402 */  addu       $t4, $s2, $a0
    /* B9F14 800C9714 21684502 */  addu       $t5, $s2, $a1
    /* B9F18 800C9718 21704602 */  addu       $t6, $s2, $a2
    /* B9F1C 800C971C 03000124 */  addiu      $at, $zero, 0x3
    /* B9F20 800C9720 0400E110 */  beq        $a3, $at, .L800C9734
    /* B9F24 800C9724 00000000 */   nop
    /* B9F28 800C9728 00008C8D */  lw         $t4, 0x0($t4)
    /* B9F2C 800C972C 0000AD8D */  lw         $t5, 0x0($t5)
    /* B9F30 800C9730 0000CE8D */  lw         $t6, 0x0($t6)
  .L800C9734:
    /* B9F34 800C9734 0800288E */  lw         $t0, 0x8($s1)
    /* B9F38 800C9738 00801648 */  mfc2       $s6, $16 /* handwritten instruction */
    /* B9F3C 800C973C 00880948 */  mfc2       $t1, $17 /* handwritten instruction */
    /* B9F40 800C9740 00000000 */  nop
    /* B9F44 800C9744 20B0C902 */  add        $s6, $s6, $t1 /* handwritten instruction */
    /* B9F48 800C9748 00900948 */  mfc2       $t1, $18 /* handwritten instruction */
    /* B9F4C 800C974C 00000000 */  nop
    /* B9F50 800C9750 20B0C902 */  add        $s6, $s6, $t1 /* handwritten instruction */
    /* B9F54 800C9754 82B01600 */  srl        $s6, $s6, 2
    /* B9F58 800C9758 0600404B */  nclip
    /* B9F5C 800C975C 02560800 */  srl        $t2, $t0, 24
    /* B9F60 800C9760 7F004A31 */  andi       $t2, $t2, 0x7F
    /* B9F64 800C9764 01000124 */  addiu      $at, $zero, 0x1
    /* B9F68 800C9768 04004115 */  bne        $t2, $at, .L800C977C
    /* B9F6C 800C976C 00000000 */   nop
    /* B9F70 800C9770 80000A33 */  andi       $t2, $t8, 0x80
    /* B9F74 800C9774 88004015 */  bnez       $t2, .L800C9998
    /* B9F78 800C9778 02560800 */   srl       $t2, $t0, 24
  .L800C977C:
    /* B9F7C 800C977C 7F004A31 */  andi       $t2, $t2, 0x7F
    /* B9F80 800C9780 04004015 */  bnez       $t2, .L800C9794
    /* B9F84 800C9784 10000A33 */   andi      $t2, $t8, 0x10
    /* B9F88 800C9788 83004011 */  beqz       $t2, .L800C9998
    /* B9F8C 800C978C 00000000 */   nop
    /* B9F90 800C9790 0080193C */  lui        $t9, (0x80000000 >> 16)
  .L800C9794:
    /* B9F94 800C9794 00C00848 */  mfc2       $t0, $24 /* handwritten instruction */
    /* B9F98 800C9798 00000000 */  nop
    /* B9F9C 800C979C 7E000005 */  bltz       $t0, .L800C9998
    /* B9FA0 800C97A0 00000000 */   nop
    /* B9FA4 800C97A4 14006DEA */  swc2       $13, 0x14($s3)
    /* B9FA8 800C97A8 20006EEA */  swc2       $14, 0x20($s3)
    /* B9FAC 800C97AC 08006CEA */  swc2       $12, 0x8($s3)
    /* B9FB0 800C97B0 2000E131 */  andi       $at, $t7, 0x20
    /* B9FB4 800C97B4 03002014 */  bnez       $at, .L800C97C4
    /* B9FB8 800C97B8 0000238E */   lw        $v1, 0x0($s1)
    /* B9FBC 800C97BC 00000000 */  nop
    /* B9FC0 800C97C0 02006104 */  bgez       $v1, .L800C97CC
  .L800C97C4:
    /* B9FC4 800C97C4 0002093C */   lui       $t1, (0x2000000 >> 16)
    /* B9FC8 800C97C8 25F0C903 */  or         $fp, $fp, $t1
  .L800C97CC:
    /* B9FCC 800C97CC 06002107 */  bgez       $t9, .L800C97E8
    /* B9FD0 800C97D0 00000000 */   nop
    /* B9FD4 800C97D4 00A09E48 */  mtc2       $fp, $20 /* handwritten instruction */
    /* B9FD8 800C97D8 00A89E48 */  mtc2       $fp, $21 /* handwritten instruction */
    /* B9FDC 800C97DC 00B09E48 */  mtc2       $fp, $22 /* handwritten instruction */
    /* B9FE0 800C97E0 36260308 */  j          .L800C98D8
    /* B9FE4 800C97E4 00000000 */   nop
  .L800C97E8:
    /* B9FE8 800C97E8 0C002B8E */  lw         $t3, 0xC($s1)
    /* B9FEC 800C97EC 00000000 */  nop
    /* B9FF0 800C97F0 FF006431 */  andi       $a0, $t3, 0xFF
    /* B9FF4 800C97F4 022A0B00 */  srl        $a1, $t3, 8
    /* B9FF8 800C97F8 FF00A530 */  andi       $a1, $a1, 0xFF
    /* B9FFC 800C97FC 02340B00 */  srl        $a2, $t3, 16
    /* BA000 800C9800 FF00C630 */  andi       $a2, $a2, 0xFF
    /* BA004 800C9804 0420E400 */  sllv       $a0, $a0, $a3
    /* BA008 800C9808 0428E500 */  sllv       $a1, $a1, $a3
    /* BA00C 800C980C 0430E600 */  sllv       $a2, $a2, $a3
    /* BA010 800C9810 21408402 */  addu       $t0, $s4, $a0
    /* BA014 800C9814 0000088D */  lw         $t0, 0x0($t0)
    /* BA018 800C9818 00000000 */  nop
    /* BA01C 800C981C FF000931 */  andi       $t1, $t0, 0xFF
    /* BA020 800C9820 004E0900 */  sll        $t1, $t1, 24
    /* BA024 800C9824 834C0900 */  sra        $t1, $t1, 18
    /* BA028 800C9828 FFFF2931 */  andi       $t1, $t1, 0xFFFF
    /* BA02C 800C982C 00FF0A31 */  andi       $t2, $t0, 0xFF00
    /* BA030 800C9830 00540A00 */  sll        $t2, $t2, 16
    /* BA034 800C9834 83500A00 */  sra        $t2, $t2, 2
    /* BA038 800C9838 25504901 */  or         $t2, $t2, $t1
    /* BA03C 800C983C 00008A48 */  mtc2       $t2, $0 /* handwritten instruction */
    /* BA040 800C9840 00420800 */  sll        $t0, $t0, 8
    /* BA044 800C9844 83440800 */  sra        $t0, $t0, 18
    /* BA048 800C9848 00088848 */  mtc2       $t0, $1 /* handwritten instruction */
    /* BA04C 800C984C 21408502 */  addu       $t0, $s4, $a1
    /* BA050 800C9850 0000088D */  lw         $t0, 0x0($t0)
    /* BA054 800C9854 00000000 */  nop
    /* BA058 800C9858 FF000931 */  andi       $t1, $t0, 0xFF
    /* BA05C 800C985C 004E0900 */  sll        $t1, $t1, 24
    /* BA060 800C9860 834C0900 */  sra        $t1, $t1, 18
    /* BA064 800C9864 FFFF2931 */  andi       $t1, $t1, 0xFFFF
    /* BA068 800C9868 00FF0A31 */  andi       $t2, $t0, 0xFF00
    /* BA06C 800C986C 00540A00 */  sll        $t2, $t2, 16
    /* BA070 800C9870 83500A00 */  sra        $t2, $t2, 2
    /* BA074 800C9874 25504901 */  or         $t2, $t2, $t1
    /* BA078 800C9878 00108A48 */  mtc2       $t2, $2 /* handwritten instruction */
    /* BA07C 800C987C 00420800 */  sll        $t0, $t0, 8
    /* BA080 800C9880 83440800 */  sra        $t0, $t0, 18
    /* BA084 800C9884 00188848 */  mtc2       $t0, $3 /* handwritten instruction */
    /* BA088 800C9888 21408602 */  addu       $t0, $s4, $a2
    /* BA08C 800C988C 0000088D */  lw         $t0, 0x0($t0)
    /* BA090 800C9890 00000000 */  nop
    /* BA094 800C9894 FF000931 */  andi       $t1, $t0, 0xFF
    /* BA098 800C9898 004E0900 */  sll        $t1, $t1, 24
    /* BA09C 800C989C 834C0900 */  sra        $t1, $t1, 18
    /* BA0A0 800C98A0 FFFF2931 */  andi       $t1, $t1, 0xFFFF
    /* BA0A4 800C98A4 00FF0A31 */  andi       $t2, $t0, 0xFF00
    /* BA0A8 800C98A8 00540A00 */  sll        $t2, $t2, 16
    /* BA0AC 800C98AC 83500A00 */  sra        $t2, $t2, 2
    /* BA0B0 800C98B0 25504901 */  or         $t2, $t2, $t1
    /* BA0B4 800C98B4 00208A48 */  mtc2       $t2, $4 /* handwritten instruction */
    /* BA0B8 800C98B8 00420800 */  sll        $t0, $t0, 8
    /* BA0BC 800C98BC 83440800 */  sra        $t0, $t0, 18
    /* BA0C0 800C98C0 00288848 */  mtc2       $t0, $5 /* handwritten instruction */
    /* BA0C4 800C98C4 00309E48 */  mtc2       $fp, $6 /* handwritten instruction */
    /* BA0C8 800C98C8 00408048 */  mtc2       $zero, $8 /* handwritten instruction */
    /* BA0CC 800C98CC 00000000 */  nop
    /* BA0D0 800C98D0 00000000 */  nop
    /* BA0D4 800C98D4 1604F84A */  ncdt
  .L800C98D8:
    /* BA0D8 800C98D8 21406000 */  addu       $t0, $v1, $zero
    /* BA0DC 800C98DC FF00063C */  lui        $a2, (0xFF0000 >> 16)
    /* BA0E0 800C98E0 2430C800 */  and        $a2, $a2, $t0
    /* BA0E4 800C98E4 024E0800 */  srl        $t1, $t0, 24
    /* BA0E8 800C98E8 7F002931 */  andi       $t1, $t1, 0x7F
    /* BA0EC 800C98EC E0012921 */  addi       $t1, $t1, 0x1E0 /* handwritten instruction */
    /* BA0F0 800C98F0 FFFF0831 */  andi       $t0, $t0, 0xFFFF
    /* BA0F4 800C98F4 3000053C */  lui        $a1, (0x300000 >> 16)
    /* BA0F8 800C98F8 804D0900 */  sll        $t1, $t1, 22
    /* BA0FC 800C98FC 25482501 */  or         $t1, $t1, $a1
    /* BA100 800C9900 25400901 */  or         $t0, $t0, $t1
    /* BA104 800C9904 0400298E */  lw         $t1, 0x4($s1)
    /* BA108 800C9908 0C0068AE */  sw         $t0, 0xC($s3)
    /* BA10C 800C990C FFFF2831 */  andi       $t0, $t1, 0xFFFF
    /* BA110 800C9910 25400601 */  or         $t0, $t0, $a2
    /* BA114 800C9914 020C0800 */  srl        $at, $t0, 16
    /* BA118 800C9918 0F002130 */  andi       $at, $at, 0xF
    /* BA11C 800C991C FAFF2120 */  addi       $at, $at, -0x6 /* handwritten instruction */
    /* BA120 800C9920 02002104 */  bgez       $at, .L800C992C
    /* BA124 800C9924 0600013C */   lui       $at, (0x60000 >> 16)
    /* BA128 800C9928 20400101 */  add        $t0, $t0, $at /* handwritten instruction */
  .L800C992C:
    /* BA12C 800C992C 180068AE */  sw         $t0, 0x18($s3)
    /* BA130 800C9930 02440900 */  srl        $t0, $t1, 16
    /* BA134 800C9934 240068AE */  sw         $t0, 0x24($s3)
    /* BA138 800C9938 FCFFC832 */  andi       $t0, $s6, 0xFFFC
    /* BA13C 800C993C 6000A98F */  lw         $t1, 0x60($sp)
    /* BA140 800C9940 801F0A3C */  lui        $t2, (0x1F800014 >> 16)
    /* BA144 800C9944 14004A8D */  lw         $t2, (0x1F800014 & 0xFFFF)($t2)
    /* BA148 800C9948 21400901 */  addu       $t0, $t0, $t1
    /* BA14C 800C994C 2A080A01 */  slt        $at, $t0, $t2
    /* BA150 800C9950 02002010 */  beqz       $at, .L800C995C
    /* BA154 800C9954 00000000 */   nop
    /* BA158 800C9958 21404001 */  addu       $t0, $t2, $zero
  .L800C995C:
    /* BA15C 800C995C 0000098D */  lw         $t1, 0x0($t0)
    /* BA160 800C9960 00000000 */  nop
    /* BA164 800C9964 000069AE */  sw         $t1, 0x0($s3)
    /* BA168 800C9968 030070A2 */  sb         $s0, 0x3($s3)
    /* BA16C 800C996C 000013AD */  sw         $s3, 0x0($t0)
    /* BA170 800C9970 030000A1 */  sb         $zero, 0x3($t0)
    /* BA174 800C9974 040074EA */  swc2       $20, 0x4($s3)
    /* BA178 800C9978 100075EA */  swc2       $21, 0x10($s3)
    /* BA17C 800C997C 1C0076EA */  swc2       $22, 0x1C($s3)
    /* BA180 800C9980 28007326 */  addiu      $s3, $s3, 0x28
    /* BA184 800C9984 801F093C */  lui        $t1, (0x1F800010 >> 16)
    /* BA188 800C9988 1000298D */  lw         $t1, (0x1F800010 & 0xFFFF)($t1)
    /* BA18C 800C998C 00000000 */  nop
    /* BA190 800C9990 2A083301 */  slt        $at, $t1, $s3
    /* BA194 800C9994 1A002014 */  bnez       $at, .L800C9A00
  .L800C9998:
    /* BA198 800C9998 FFFFF726 */   addiu     $s7, $s7, -0x1
    /* BA19C 800C999C 26FFE01E */  bgtz       $s7, .L800C9638
    /* BA1A0 800C99A0 10003126 */   addiu     $s1, $s1, 0x10
  .L800C99A4:
    /* BA1A4 800C99A4 1380013C */  lui        $at, %hi(GsOUT_PACKET_P)
    /* BA1A8 800C99A8 E8C833AC */  sw         $s3, %lo(GsOUT_PACKET_P)($at)
    /* BA1AC 800C99AC 3C00BE8F */  lw         $fp, 0x3C($sp)
    /* BA1B0 800C99B0 3800BF8F */  lw         $ra, 0x38($sp)
    /* BA1B4 800C99B4 3400B08F */  lw         $s0, 0x34($sp)
    /* BA1B8 800C99B8 3000B78F */  lw         $s7, 0x30($sp)
    /* BA1BC 800C99BC 2C00B68F */  lw         $s6, 0x2C($sp)
    /* BA1C0 800C99C0 2800B58F */  lw         $s5, 0x28($sp)
    /* BA1C4 800C99C4 2400B48F */  lw         $s4, 0x24($sp)
    /* BA1C8 800C99C8 2000B38F */  lw         $s3, 0x20($sp)
    /* BA1CC 800C99CC 1C00B28F */  lw         $s2, 0x1C($sp)
    /* BA1D0 800C99D0 1800B18F */  lw         $s1, 0x18($sp)
    /* BA1D4 800C99D4 6C00BD27 */  addiu      $sp, $sp, 0x6C
    /* BA1D8 800C99D8 0800E003 */  jr         $ra
    /* BA1DC 800C99DC 21100000 */   addu      $v0, $zero, $zero
  .L800C99E0:
    /* BA1E0 800C99E0 000080C9 */  lwc2       $0, 0x0($t4)
    /* BA1E4 800C99E4 040081C9 */  lwc2       $1, 0x4($t4)
    /* BA1E8 800C99E8 0000A2C9 */  lwc2       $2, 0x0($t5)
    /* BA1EC 800C99EC 0400A3C9 */  lwc2       $3, 0x4($t5)
    /* BA1F0 800C99F0 0000C4C9 */  lwc2       $4, 0x0($t6)
    /* BA1F4 800C99F4 0400C5C9 */  lwc2       $5, 0x4($t6)
    /* BA1F8 800C99F8 AF250308 */  j          .L800C96BC
    /* BA1FC 800C99FC 00000000 */   nop
  .L800C9A00:
    /* BA200 800C9A00 01000824 */  addiu      $t0, $zero, 0x1
    /* BA204 800C9A04 1180013C */  lui        $at, %hi(gPacketAreaFull)
    /* BA208 800C9A08 F4FD28AC */  sw         $t0, %lo(gPacketAreaFull)($at)
    /* BA20C 800C9A0C 69260308 */  j          .L800C99A4
    /* BA210 800C9A10 00000000 */   nop
endlabel EGSDisplaySortGMD
.endif
