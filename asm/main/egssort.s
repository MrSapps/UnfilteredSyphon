/* egssort: the hand-written sort/display module (its own error strings name it
 * egsemda.s), with the data it keeps in .text and its .sdata. */
.include "macro.inc"

.set noat
.set noreorder

.section .text, "ax"

glabel func_800CCE80
    /* BD680 800CCE80 00000000 */  nop
endlabel func_800CCE80
    /* BD684 800CCE84 00000000 */  nop
    /* BD688 800CCE88 00000000 */  nop
    /* BD68C 800CCE8C 00000000 */  nop
    /* BD690 800CCE90 00000000 */  nop
    /* BD694 800CCE94 00000000 */  nop
    /* BD698 800CCE98 00000000 */  nop

/* Handwritten function */

glabel EGSDisplayFindHMDBoneNormalFacing
    /* BD69C 800CCE9C B0FFBD27 */  addiu      $sp, $sp, -0x50
    /* BD6A0 800CCEA0 1800B1AF */  sw         $s1, 0x18($sp)
    /* BD6A4 800CCEA4 1C00B2AF */  sw         $s2, 0x1C($sp)
    /* BD6A8 800CCEA8 2000B3AF */  sw         $s3, 0x20($sp)
    /* BD6AC 800CCEAC 2400B4AF */  sw         $s4, 0x24($sp)
    /* BD6B0 800CCEB0 2800B5AF */  sw         $s5, 0x28($sp)
    /* BD6B4 800CCEB4 2C00B6AF */  sw         $s6, 0x2C($sp)
    /* BD6B8 800CCEB8 3000B7AF */  sw         $s7, 0x30($sp)
    /* BD6BC 800CCEBC 3400B0AF */  sw         $s0, 0x34($sp)
    /* BD6C0 800CCEC0 3800BFAF */  sw         $ra, 0x38($sp)
    /* BD6C4 800CCEC4 3C00BEAF */  sw         $fp, 0x3C($sp)
    /* BD6C8 800CCEC8 0F00A128 */  slti       $at, $a1, 0xF
    /* BD6CC 800CCECC 59002010 */  beqz       $at, .L800CD034
    /* BD6D0 800CCED0 21100000 */   addu      $v0, $zero, $zero
    /* BD6D4 800CCED4 5700A004 */  bltz       $a1, .L800CD034
    /* BD6D8 800CCED8 FF000924 */   addiu     $t1, $zero, 0xFF
    /* BD6DC 800CCEDC 0C00C9AC */  sw         $t1, 0xC($a2)
    /* BD6E0 800CCEE0 21808000 */  addu       $s0, $a0, $zero
    /* BD6E4 800CCEE4 2188A000 */  addu       $s1, $a1, $zero
    /* BD6E8 800CCEE8 2190C000 */  addu       $s2, $a2, $zero
    /* BD6EC 800CCEEC 2198E000 */  addu       $s3, $a3, $zero
    /* BD6F0 800CCEF0 2128C000 */  addu       $a1, $a2, $zero
    /* BD6F4 800CCEF4 898C030C */  jal        GsSetFlatLight
    /* BD6F8 800CCEF8 02000424 */   addiu     $a0, $zero, 0x2
    /* BD6FC 800CCEFC 21200002 */  addu       $a0, $s0, $zero
    /* BD700 800CCF00 21282002 */  addu       $a1, $s1, $zero
    /* BD704 800CCF04 21304002 */  addu       $a2, $s2, $zero
    /* BD708 800CCF08 21386002 */  addu       $a3, $s3, $zero
    /* BD70C 800CCF0C 00884848 */  cfc2       $t0, $17 /* handwritten instruction */
    /* BD710 800CCF10 00000000 */  nop
    /* BD714 800CCF14 FFFF0831 */  andi       $t0, $t0, 0xFFFF
    /* BD718 800CCF18 0068C048 */  ctc2       $zero, $13 /* handwritten instruction */
    /* BD71C 800CCF1C 0070C048 */  ctc2       $zero, $14 /* handwritten instruction */
    /* BD720 800CCF20 0078C048 */  ctc2       $zero, $15 /* handwritten instruction */
    /* BD724 800CCF24 0080C048 */  ctc2       $zero, $16 /* handwritten instruction */
    /* BD728 800CCF28 0088C848 */  ctc2       $t0, $17 /* handwritten instruction */
    /* BD72C 800CCF2C 0090C048 */  ctc2       $zero, $18 /* handwritten instruction */
    /* BD730 800CCF30 0098C048 */  ctc2       $zero, $19 /* handwritten instruction */
    /* BD734 800CCF34 00A0C048 */  ctc2       $zero, $20 /* handwritten instruction */
    /* BD738 800CCF38 24009124 */  addiu      $s1, $a0, 0x24
    /* BD73C 800CCF3C 0800898C */  lw         $t1, 0x8($a0)
    /* BD740 800CCF40 24009224 */  addiu      $s2, $a0, 0x24
    /* BD744 800CCF44 80500900 */  sll        $t2, $t1, 2
    /* BD748 800CCF48 20904A02 */  add        $s2, $s2, $t2 /* handwritten instruction */
    /* BD74C 800CCF4C 1800E98C */  lw         $t1, 0x18($a3)
    /* BD750 800CCF50 0400938C */  lw         $s3, 0x4($a0)
  .L800CCF54:
    /* BD754 800CCF54 0600A010 */  beqz       $a1, .L800CCF70
    /* BD758 800CCF58 FFFF7326 */   addiu     $s3, $s3, -0x1
    /* BD75C 800CCF5C 0000488E */  lw         $t0, 0x0($s2)
    /* BD760 800CCF60 04002925 */  addiu      $t1, $t1, 0x4
    /* BD764 800CCF64 FFFFA520 */  addi       $a1, $a1, -0x1 /* handwritten instruction */
    /* BD768 800CCF68 D5330308 */  j          .L800CCF54
    /* BD76C 800CCF6C 21904802 */   addu      $s2, $s2, $t0
  .L800CCF70:
    /* BD770 800CCF70 0000248D */  lw         $a0, 0x0($t1)
    /* BD774 800CCF74 0208030C */  jal        EGSDisplaySetupGTE
    /* BD778 800CCF78 00000000 */   nop
    /* BD77C 800CCF7C 3400578E */  lw         $s7, 0x34($s2)
    /* BD780 800CCF80 44005E26 */  addiu      $fp, $s2, 0x44
    /* BD784 800CCF84 2000E012 */  beqz       $s7, .L800CD008
    /* BD788 800CCF88 21100000 */   addu      $v0, $zero, $zero
    /* BD78C 800CCF8C 0800578E */  lw         $s7, 0x8($s2)
    /* BD790 800CCF90 2178C003 */  addu       $t7, $fp, $zero
  .L800CCF94:
    /* BD794 800CCF94 FFFFF726 */  addiu      $s7, $s7, -0x1
    /* BD798 800CCF98 FEFFE016 */  bnez       $s7, .L800CCF94
    /* BD79C 800CCF9C 1800DE27 */   addiu     $fp, $fp, 0x18
    /* BD7A0 800CCFA0 21C0C003 */  addu       $t8, $fp, $zero
    /* BD7A4 800CCFA4 34005786 */  lh         $s7, 0x34($s2)
    /* BD7A8 800CCFA8 FF34083C */  lui        $t0, (0x34FFFFFF >> 16)
    /* BD7AC 800CCFAC FFFF0835 */  ori        $t0, $t0, (0x34FFFFFF & 0xFFFF)
    /* BD7B0 800CCFB0 00308848 */  mtc2       $t0, $6 /* handwritten instruction */
    /* BD7B4 800CCFB4 00408048 */  mtc2       $zero, $8 /* handwritten instruction */
    /* BD7B8 800CCFB8 21580000 */  addu       $t3, $zero, $zero
    /* BD7BC 800CCFBC 21600000 */  addu       $t4, $zero, $zero
  .L800CCFC0:
    /* BD7C0 800CCFC0 0000C0CB */  lwc2       $0, 0x0($fp)
    /* BD7C4 800CCFC4 0400C1CB */  lwc2       $1, 0x4($fp)
    /* BD7C8 800CCFC8 00000000 */  nop
    /* BD7CC 800CCFCC 00000000 */  nop
    /* BD7D0 800CCFD0 1304E84A */  ncds
    /* BD7D4 800CCFD4 00B00848 */  mfc2       $t0, $22 /* handwritten instruction */
    /* BD7D8 800CCFD8 00A80948 */  mfc2       $t1, $21 /* handwritten instruction */
    /* BD7DC 800CCFDC 00A00A48 */  mfc2       $t2, $20 /* handwritten instruction */
    /* BD7E0 800CCFE0 FF000831 */  andi       $t0, $t0, 0xFF
    /* BD7E4 800CCFE4 2A086801 */  slt        $at, $t3, $t0
    /* BD7E8 800CCFE8 03002010 */  beqz       $at, .L800CCFF8
    /* BD7EC 800CCFEC FFFFF722 */   addi      $s7, $s7, -0x1 /* handwritten instruction */
    /* BD7F0 800CCFF0 2160C003 */  addu       $t4, $fp, $zero
    /* BD7F4 800CCFF4 21580001 */  addu       $t3, $t0, $zero
  .L800CCFF8:
    /* BD7F8 800CCFF8 0800DE27 */  addiu      $fp, $fp, 0x8
    /* BD7FC 800CCFFC F0FFE016 */  bnez       $s7, .L800CCFC0
    /* BD800 800CD000 00000000 */   nop
    /* BD804 800CD004 21108001 */  addu       $v0, $t4, $zero
  .L800CD008:
    /* BD808 800CD008 0A004010 */  beqz       $v0, .L800CD034
    /* BD80C 800CD00C 00000000 */   nop
    /* BD810 800CD010 22405800 */  sub        $t0, $v0, $t8 /* handwritten instruction */
    /* BD814 800CD014 20400F01 */  add        $t0, $t0, $t7 /* handwritten instruction */
    /* BD818 800CD018 00000985 */  lh         $t1, 0x0($t0)
    /* BD81C 800CD01C 02000A85 */  lh         $t2, 0x2($t0)
    /* BD820 800CD020 04000B85 */  lh         $t3, 0x4($t0)
    /* BD824 800CD024 0000C9AC */  sw         $t1, 0x0($a2)
    /* BD828 800CD028 0400CAAC */  sw         $t2, 0x4($a2)
    /* BD82C 800CD02C 0800CBAC */  sw         $t3, 0x8($a2)
    /* BD830 800CD030 0C00C2AC */  sw         $v0, 0xC($a2)
  .L800CD034:
    /* BD834 800CD034 21804000 */  addu       $s0, $v0, $zero
    /* BD838 800CD038 0D80053C */  lui        $a1, %hi(func_800CCE80)
    /* BD83C 800CD03C 80CEA524 */  addiu      $a1, $a1, %lo(func_800CCE80)
    /* BD840 800CD040 898C030C */  jal        GsSetFlatLight
    /* BD844 800CD044 02000424 */   addiu     $a0, $zero, 0x2
    /* BD848 800CD048 21100002 */  addu       $v0, $s0, $zero
    /* BD84C 800CD04C 3C00BE8F */  lw         $fp, 0x3C($sp)
    /* BD850 800CD050 3800BF8F */  lw         $ra, 0x38($sp)
    /* BD854 800CD054 3400B08F */  lw         $s0, 0x34($sp)
    /* BD858 800CD058 3000B78F */  lw         $s7, 0x30($sp)
    /* BD85C 800CD05C 2C00B68F */  lw         $s6, 0x2C($sp)
    /* BD860 800CD060 2800B58F */  lw         $s5, 0x28($sp)
    /* BD864 800CD064 2400B48F */  lw         $s4, 0x24($sp)
    /* BD868 800CD068 2000B38F */  lw         $s3, 0x20($sp)
    /* BD86C 800CD06C 1C00B28F */  lw         $s2, 0x1C($sp)
    /* BD870 800CD070 1800B18F */  lw         $s1, 0x18($sp)
    /* BD874 800CD074 5000BD27 */  addiu      $sp, $sp, 0x50
    /* BD878 800CD078 0800E003 */  jr         $ra
    /* BD87C 800CD07C 00000000 */   nop
endlabel EGSDisplayFindHMDBoneNormalFacing

/* Handwritten function */

glabel EGSDisplayFindAnimBoneVertexNearAndFacing
    /* BD880 800CD080 B0FFBD27 */  addiu      $sp, $sp, -0x50
    /* BD884 800CD084 1800B1AF */  sw         $s1, 0x18($sp)
    /* BD888 800CD088 1C00B2AF */  sw         $s2, 0x1C($sp)
    /* BD88C 800CD08C 2000B3AF */  sw         $s3, 0x20($sp)
    /* BD890 800CD090 2400B4AF */  sw         $s4, 0x24($sp)
    /* BD894 800CD094 2800B5AF */  sw         $s5, 0x28($sp)
    /* BD898 800CD098 2C00B6AF */  sw         $s6, 0x2C($sp)
    /* BD89C 800CD09C 3000B7AF */  sw         $s7, 0x30($sp)
    /* BD8A0 800CD0A0 3400B0AF */  sw         $s0, 0x34($sp)
    /* BD8A4 800CD0A4 3800BFAF */  sw         $ra, 0x38($sp)
    /* BD8A8 800CD0A8 3C00BEAF */  sw         $fp, 0x3C($sp)
    /* BD8AC 800CD0AC 0F00A128 */  slti       $at, $a1, 0xF
    /* BD8B0 800CD0B0 7E002010 */  beqz       $at, .L800CD2AC
    /* BD8B4 800CD0B4 21100000 */   addu      $v0, $zero, $zero
    /* BD8B8 800CD0B8 7C00A004 */  bltz       $a1, .L800CD2AC
    /* BD8BC 800CD0BC FF000924 */   addiu     $t1, $zero, 0xFF
    /* BD8C0 800CD0C0 0C00C9AC */  sw         $t1, 0xC($a2)
    /* BD8C4 800CD0C4 21808000 */  addu       $s0, $a0, $zero
    /* BD8C8 800CD0C8 2188A000 */  addu       $s1, $a1, $zero
    /* BD8CC 800CD0CC 2190C000 */  addu       $s2, $a2, $zero
    /* BD8D0 800CD0D0 2198E000 */  addu       $s3, $a3, $zero
    /* BD8D4 800CD0D4 2128C000 */  addu       $a1, $a2, $zero
    /* BD8D8 800CD0D8 898C030C */  jal        GsSetFlatLight
    /* BD8DC 800CD0DC 02000424 */   addiu     $a0, $zero, 0x2
    /* BD8E0 800CD0E0 1080043C */  lui        $a0, %hi(gEGSIdentityMatrix)
    /* BD8E4 800CD0E4 847B8424 */  addiu      $a0, $a0, %lo(gEGSIdentityMatrix)
    /* BD8E8 800CD0E8 0208030C */  jal        EGSDisplaySetupGTE
    /* BD8EC 800CD0EC 00000000 */   nop
    /* BD8F0 800CD0F0 21200002 */  addu       $a0, $s0, $zero
    /* BD8F4 800CD0F4 21282002 */  addu       $a1, $s1, $zero
    /* BD8F8 800CD0F8 21304002 */  addu       $a2, $s2, $zero
    /* BD8FC 800CD0FC 21386002 */  addu       $a3, $s3, $zero
    /* BD900 800CD100 1000888C */  lw         $t0, 0x10($a0)
    /* BD904 800CD104 2118E000 */  addu       $v1, $a3, $zero
    /* BD908 800CD108 2000088D */  lw         $t0, 0x20($t0)
    /* BD90C 800CD10C 21388000 */  addu       $a3, $a0, $zero
    /* BD910 800CD110 21200001 */  addu       $a0, $t0, $zero
    /* BD914 800CD114 0000688C */  lw         $t0, 0x0($v1)
    /* BD918 800CD118 0400698C */  lw         $t1, 0x4($v1)
    /* BD91C 800CD11C 080061C8 */  lwc2       $1, 0x8($v1)
    /* BD920 800CD120 22480900 */  neg        $t1, $t1 /* handwritten instruction */
    /* BD924 800CD124 004C0900 */  sll        $t1, $t1, 16
    /* BD928 800CD128 FFFF0831 */  andi       $t0, $t0, 0xFFFF
    /* BD92C 800CD12C 25400901 */  or         $t0, $t0, $t1
    /* BD930 800CD130 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* BD934 800CD134 00000000 */  nop
    /* BD938 800CD138 00000000 */  nop
    /* BD93C 800CD13C 0100184A */  rtps
    /* BD940 800CD140 00700348 */  mfc2       $v1, $14 /* handwritten instruction */
    /* BD944 800CD144 00884848 */  cfc2       $t0, $17 /* handwritten instruction */
    /* BD948 800CD148 00000000 */  nop
    /* BD94C 800CD14C FFFF0831 */  andi       $t0, $t0, 0xFFFF
    /* BD950 800CD150 0068C048 */  ctc2       $zero, $13 /* handwritten instruction */
    /* BD954 800CD154 0070C048 */  ctc2       $zero, $14 /* handwritten instruction */
    /* BD958 800CD158 0078C048 */  ctc2       $zero, $15 /* handwritten instruction */
    /* BD95C 800CD15C 0080C048 */  ctc2       $zero, $16 /* handwritten instruction */
    /* BD960 800CD160 0088C848 */  ctc2       $t0, $17 /* handwritten instruction */
    /* BD964 800CD164 0090C048 */  ctc2       $zero, $18 /* handwritten instruction */
    /* BD968 800CD168 0098C048 */  ctc2       $zero, $19 /* handwritten instruction */
    /* BD96C 800CD16C 00A0C048 */  ctc2       $zero, $20 /* handwritten instruction */
    /* BD970 800CD170 24009124 */  addiu      $s1, $a0, 0x24
    /* BD974 800CD174 0800898C */  lw         $t1, 0x8($a0)
    /* BD978 800CD178 24009224 */  addiu      $s2, $a0, 0x24
    /* BD97C 800CD17C 80500900 */  sll        $t2, $t1, 2
    /* BD980 800CD180 20904A02 */  add        $s2, $s2, $t2 /* handwritten instruction */
    /* BD984 800CD184 1800E98C */  lw         $t1, 0x18($a3)
    /* BD988 800CD188 0400938C */  lw         $s3, 0x4($a0)
  .L800CD18C:
    /* BD98C 800CD18C 0600A010 */  beqz       $a1, .L800CD1A8
    /* BD990 800CD190 FFFF7326 */   addiu     $s3, $s3, -0x1
    /* BD994 800CD194 0000488E */  lw         $t0, 0x0($s2)
    /* BD998 800CD198 04002925 */  addiu      $t1, $t1, 0x4
    /* BD99C 800CD19C FFFFA520 */  addi       $a1, $a1, -0x1 /* handwritten instruction */
    /* BD9A0 800CD1A0 63340308 */  j          .L800CD18C
    /* BD9A4 800CD1A4 21904802 */   addu      $s2, $s2, $t0
  .L800CD1A8:
    /* BD9A8 800CD1A8 0000248D */  lw         $a0, 0x0($t1)
    /* BD9AC 800CD1AC 0208030C */  jal        EGSDisplaySetupGTE
    /* BD9B0 800CD1B0 00000000 */   nop
    /* BD9B4 800CD1B4 006C0300 */  sll        $t5, $v1, 16
    /* BD9B8 800CD1B8 036C0D00 */  sra        $t5, $t5, 16
    /* BD9BC 800CD1BC 03740300 */  sra        $t6, $v1, 16
    /* BD9C0 800CD1C0 3400578E */  lw         $s7, 0x34($s2)
    /* BD9C4 800CD1C4 44005E26 */  addiu      $fp, $s2, 0x44
    /* BD9C8 800CD1C8 3800E012 */  beqz       $s7, .L800CD2AC
    /* BD9CC 800CD1CC 21100000 */   addu      $v0, $zero, $zero
    /* BD9D0 800CD1D0 0800578E */  lw         $s7, 0x8($s2)
    /* BD9D4 800CD1D4 2178C003 */  addu       $t7, $fp, $zero
  .L800CD1D8:
    /* BD9D8 800CD1D8 FFFFF726 */  addiu      $s7, $s7, -0x1
    /* BD9DC 800CD1DC FEFFE016 */  bnez       $s7, .L800CD1D8
    /* BD9E0 800CD1E0 1800DE27 */   addiu     $fp, $fp, 0x18
    /* BD9E4 800CD1E4 21C0C003 */  addu       $t8, $fp, $zero
    /* BD9E8 800CD1E8 34005786 */  lh         $s7, 0x34($s2)
    /* BD9EC 800CD1EC FF34083C */  lui        $t0, (0x34FFFFFF >> 16)
    /* BD9F0 800CD1F0 FFFF0835 */  ori        $t0, $t0, (0x34FFFFFF & 0xFFFF)
    /* BD9F4 800CD1F4 00308848 */  mtc2       $t0, $6 /* handwritten instruction */
    /* BD9F8 800CD1F8 00408048 */  mtc2       $zero, $8 /* handwritten instruction */
    /* BD9FC 800CD1FC FF7F0B24 */  addiu      $t3, $zero, 0x7FFF
    /* BDA00 800CD200 21600000 */  addu       $t4, $zero, $zero
  .L800CD204:
    /* BDA04 800CD204 0000C0CB */  lwc2       $0, 0x0($fp)
    /* BDA08 800CD208 0400C1CB */  lwc2       $1, 0x4($fp)
    /* BDA0C 800CD20C 00000000 */  nop
    /* BDA10 800CD210 00000000 */  nop
    /* BDA14 800CD214 1304E84A */  ncds
    /* BDA18 800CD218 00B00848 */  mfc2       $t0, $22 /* handwritten instruction */
    /* BDA1C 800CD21C 00000000 */  nop
    /* BDA20 800CD220 FF000831 */  andi       $t0, $t0, 0xFF
    /* BDA24 800CD224 1D000011 */  beqz       $t0, .L800CD29C
    /* BDA28 800CD228 FFFFF722 */   addi      $s7, $s7, -0x1 /* handwritten instruction */
    /* BDA2C 800CD22C 2240D803 */  sub        $t0, $fp, $t8 /* handwritten instruction */
    /* BDA30 800CD230 20400F01 */  add        $t0, $t0, $t7 /* handwritten instruction */
    /* BDA34 800CD234 000000C9 */  lwc2       $0, 0x0($t0)
    /* BDA38 800CD238 040001C9 */  lwc2       $1, 0x4($t0)
    /* BDA3C 800CD23C 00000000 */  nop
    /* BDA40 800CD240 00000000 */  nop
    /* BDA44 800CD244 0100184A */  rtps
    /* BDA48 800CD248 00700848 */  mfc2       $t0, $14 /* handwritten instruction */
    /* BDA4C 800CD24C 00000000 */  nop
    /* BDA50 800CD250 034C0800 */  sra        $t1, $t0, 16
    /* BDA54 800CD254 00440800 */  sll        $t0, $t0, 16
    /* BDA58 800CD258 03440800 */  sra        $t0, $t0, 16
    /* BDA5C 800CD25C 21500000 */  addu       $t2, $zero, $zero
    /* BDA60 800CD260 22400D01 */  sub        $t0, $t0, $t5 /* handwritten instruction */
    /* BDA64 800CD264 02000105 */  bgez       $t0, .L800CD270
    /* BDA68 800CD268 21400001 */   addu      $t0, $t0, $zero
    /* BDA6C 800CD26C 22400800 */  neg        $t0, $t0 /* handwritten instruction */
  .L800CD270:
    /* BDA70 800CD270 21500001 */  addu       $t2, $t0, $zero
    /* BDA74 800CD274 22482E01 */  sub        $t1, $t1, $t6 /* handwritten instruction */
    /* BDA78 800CD278 02002105 */  bgez       $t1, .L800CD284
    /* BDA7C 800CD27C 21482001 */   addu      $t1, $t1, $zero
    /* BDA80 800CD280 22480900 */  neg        $t1, $t1 /* handwritten instruction */
  .L800CD284:
    /* BDA84 800CD284 20504901 */  add        $t2, $t2, $t1 /* handwritten instruction */
    /* BDA88 800CD288 2A086A01 */  slt        $at, $t3, $t2
    /* BDA8C 800CD28C 03002014 */  bnez       $at, .L800CD29C
    /* BDA90 800CD290 00000000 */   nop
    /* BDA94 800CD294 2160C003 */  addu       $t4, $fp, $zero
    /* BDA98 800CD298 21584001 */  addu       $t3, $t2, $zero
  .L800CD29C:
    /* BDA9C 800CD29C 0800DE27 */  addiu      $fp, $fp, 0x8
    /* BDAA0 800CD2A0 D8FFE016 */  bnez       $s7, .L800CD204
    /* BDAA4 800CD2A4 00000000 */   nop
    /* BDAA8 800CD2A8 21108001 */  addu       $v0, $t4, $zero
  .L800CD2AC:
    /* BDAAC 800CD2AC 21804000 */  addu       $s0, $v0, $zero
    /* BDAB0 800CD2B0 0D80053C */  lui        $a1, %hi(func_800CCE80)
    /* BDAB4 800CD2B4 80CEA524 */  addiu      $a1, $a1, %lo(func_800CCE80)
    /* BDAB8 800CD2B8 898C030C */  jal        GsSetFlatLight
    /* BDABC 800CD2BC 02000424 */   addiu     $a0, $zero, 0x2
    /* BDAC0 800CD2C0 21100002 */  addu       $v0, $s0, $zero
    /* BDAC4 800CD2C4 3C00BE8F */  lw         $fp, 0x3C($sp)
    /* BDAC8 800CD2C8 3800BF8F */  lw         $ra, 0x38($sp)
    /* BDACC 800CD2CC 3400B08F */  lw         $s0, 0x34($sp)
    /* BDAD0 800CD2D0 3000B78F */  lw         $s7, 0x30($sp)
    /* BDAD4 800CD2D4 2C00B68F */  lw         $s6, 0x2C($sp)
    /* BDAD8 800CD2D8 2800B58F */  lw         $s5, 0x28($sp)
    /* BDADC 800CD2DC 2400B48F */  lw         $s4, 0x24($sp)
    /* BDAE0 800CD2E0 2000B38F */  lw         $s3, 0x20($sp)
    /* BDAE4 800CD2E4 1C00B28F */  lw         $s2, 0x1C($sp)
    /* BDAE8 800CD2E8 1800B18F */  lw         $s1, 0x18($sp)
    /* BDAEC 800CD2EC 5000BD27 */  addiu      $sp, $sp, 0x50
    /* BDAF0 800CD2F0 0800E003 */  jr         $ra
    /* BDAF4 800CD2F4 00000000 */   nop
endlabel EGSDisplayFindAnimBoneVertexNearAndFacing

dlabel gSortInfo
    .word 0x00000000
enddlabel gSortInfo

glabel SortDamage
    /* BDAFC 800CD2FC E0FFBD27 */  addiu      $sp, $sp, -0x20
    /* BDB00 800CD300 1400B1AF */  sw         $s1, 0x14($sp)
    /* BDB04 800CD304 21880000 */  addu       $s1, $zero, $zero
    /* BDB08 800CD308 80100400 */  sll        $v0, $a0, 2
    /* BDB0C 800CD30C 21104400 */  addu       $v0, $v0, $a0
    /* BDB10 800CD310 1800B2AF */  sw         $s2, 0x18($sp)
    /* BDB14 800CD314 80900200 */  sll        $s2, $v0, 2
    /* BDB18 800CD318 1000B0AF */  sw         $s0, 0x10($sp)
    /* BDB1C 800CD31C 21800000 */  addu       $s0, $zero, $zero
    /* BDB20 800CD320 1C00BFAF */  sw         $ra, 0x1C($sp)
  .L800CD324:
    /* BDB24 800CD324 1380023C */  lui        $v0, %hi(gDamagePolys)
    /* BDB28 800CD328 D8E24224 */  addiu      $v0, $v0, %lo(gDamagePolys)
    /* BDB2C 800CD32C 21200202 */  addu       $a0, $s0, $v0
    /* BDB30 800CD330 2000828C */  lw         $v0, 0x20($a0)
    /* BDB34 800CD334 00000000 */  nop
    /* BDB38 800CD338 11004010 */  beqz       $v0, .L800CD380
    /* BDB3C 800CD33C 28008724 */   addiu     $a3, $a0, 0x28
    /* BDB40 800CD340 1180023C */  lui        $v0, %hi(gCurrentCamera)
    /* BDB44 800CD344 AAFD4294 */  lhu        $v0, %lo(gCurrentCamera)($v0)
    /* BDB48 800CD348 00000000 */  nop
    /* BDB4C 800CD34C 00190200 */  sll        $v1, $v0, 4
    /* BDB50 800CD350 23186200 */  subu       $v1, $v1, $v0
    /* BDB54 800CD354 80180300 */  sll        $v1, $v1, 2
    /* BDB58 800CD358 21186200 */  addu       $v1, $v1, $v0
    /* BDB5C 800CD35C 80180300 */  sll        $v1, $v1, 2
    /* BDB60 800CD360 1380013C */  lui        $at, %hi(gCameraArray + 0x6)
    /* BDB64 800CD364 21082300 */  addu       $at, $at, $v1
    /* BDB68 800CD368 46D82594 */  lhu        $a1, %lo(gCameraArray + 0x6)($at)
    /* BDB6C 800CD36C 1380013C */  lui        $at, %hi(gOtbl + 0x4)
    /* BDB70 800CD370 21083200 */  addu       $at, $at, $s2
    /* BDB74 800CD374 1477268C */  lw         $a2, %lo(gOtbl + 0x4)($at)
    /* BDB78 800CD378 CF41030C */  jal        EGSDisplaySortDamage
    /* BDB7C 800CD37C 1000A530 */   andi      $a1, $a1, 0x10
  .L800CD380:
    /* BDB80 800CD380 01003126 */  addiu      $s1, $s1, 0x1
    /* BDB84 800CD384 3C00222A */  slti       $v0, $s1, 0x3C
    /* BDB88 800CD388 E6FF4014 */  bnez       $v0, .L800CD324
    /* BDB8C 800CD38C 38001026 */   addiu     $s0, $s0, 0x38
    /* BDB90 800CD390 1C00BF8F */  lw         $ra, 0x1C($sp)
    /* BDB94 800CD394 1800B28F */  lw         $s2, 0x18($sp)
    /* BDB98 800CD398 1400B18F */  lw         $s1, 0x14($sp)
    /* BDB9C 800CD39C 1000B08F */  lw         $s0, 0x10($sp)
    /* BDBA0 800CD3A0 2000BD27 */  addiu      $sp, $sp, 0x20
    /* BDBA4 800CD3A4 0800E003 */  jr         $ra
    /* BDBA8 800CD3A8 00000000 */   nop
endlabel SortDamage


glabel EGSDisplaySubdividePolys
    /* BDBAC 800CD3AC 680C828F */  lw         $v0, %gp_rel(gSubdivideCount)($gp)
    /* BDBB0 800CD3B0 D0FFBD27 */  addiu      $sp, $sp, -0x30
    /* BDBB4 800CD3B4 2000B0AF */  sw         $s0, 0x20($sp)
    /* BDBB8 800CD3B8 21800000 */  addu       $s0, $zero, $zero
    /* BDBBC 800CD3BC 2800BFAF */  sw         $ra, 0x28($sp)
    /* BDBC0 800CD3C0 2B004010 */  beqz       $v0, .L800CD470
    /* BDBC4 800CD3C4 2400B1AF */   sw        $s1, 0x24($sp)
    /* BDBC8 800CD3C8 80100400 */  sll        $v0, $a0, 2
    /* BDBCC 800CD3CC 21104400 */  addu       $v0, $v0, $a0
    /* BDBD0 800CD3D0 80880200 */  sll        $s1, $v0, 2
    /* BDBD4 800CD3D4 34000724 */  addiu      $a3, $zero, 0x34
  .L800CD3D8:
    /* BDBD8 800CD3D8 21300000 */  addu       $a2, $zero, $zero
    /* BDBDC 800CD3DC 00191000 */  sll        $v1, $s0, 4
    /* BDBE0 800CD3E0 1280023C */  lui        $v0, %hi(gSubdividePolys)
    /* BDBE4 800CD3E4 987F4224 */  addiu      $v0, $v0, %lo(gSubdividePolys)
    /* BDBE8 800CD3E8 21206200 */  addu       $a0, $v1, $v0
    /* BDBEC 800CD3EC 04008384 */  lh         $v1, 0x4($a0)
    /* BDBF0 800CD3F0 1380083C */  lui        $t0, %hi(GsOUT_PACKET_P)
    /* BDBF4 800CD3F4 E8C8088D */  lw         $t0, %lo(GsOUT_PACKET_P)($t0)
    /* BDBF8 800CD3F8 06006018 */  blez       $v1, .L800CD414
    /* BDBFC 800CD3FC 21280000 */   addu      $a1, $zero, $zero
  .L800CD400:
    /* BDC00 800CD400 80380700 */  sll        $a3, $a3, 2
    /* BDC04 800CD404 0100C624 */  addiu      $a2, $a2, 0x1
    /* BDC08 800CD408 2A10C300 */  slt        $v0, $a2, $v1
    /* BDC0C 800CD40C FCFF4014 */  bnez       $v0, .L800CD400
    /* BDC10 800CD410 2128A700 */   addu      $a1, $a1, $a3
  .L800CD414:
    /* BDC14 800CD414 1180033C */  lui        $v1, %hi(gPacketAreaEnd)
    /* BDC18 800CD418 F8FD638C */  lw         $v1, %lo(gPacketAreaEnd)($v1)
    /* BDC1C 800CD41C 21100501 */  addu       $v0, $t0, $a1
    /* BDC20 800CD420 2A104300 */  slt        $v0, $v0, $v1
    /* BDC24 800CD424 05004014 */  bnez       $v0, .L800CD43C
    /* BDC28 800CD428 01000224 */   addiu     $v0, $zero, 0x1
    /* BDC2C 800CD42C 1180013C */  lui        $at, %hi(gPacketAreaFull)
    /* BDC30 800CD430 F4FD22AC */  sw         $v0, %lo(gPacketAreaFull)($at)
    /* BDC34 800CD434 1C350308 */  j          .L800CD470
    /* BDC38 800CD438 00000000 */   nop
  .L800CD43C:
    /* BDC3C 800CD43C 1380013C */  lui        $at, %hi(gOtbl + 0x4)
    /* BDC40 800CD440 21083100 */  addu       $at, $at, $s1
    /* BDC44 800CD444 1477258C */  lw         $a1, %lo(gOtbl + 0x4)($at)
    /* BDC48 800CD448 E03D030C */  jal        EGSDisplaySubdivideEMDPoly
    /* BDC4C 800CD44C 00000000 */   nop
    /* BDC50 800CD450 FF004230 */  andi       $v0, $v0, 0xFF
    /* BDC54 800CD454 06004010 */  beqz       $v0, .L800CD470
    /* BDC58 800CD458 01001026 */   addiu     $s0, $s0, 0x1
    /* BDC5C 800CD45C 680C828F */  lw         $v0, %gp_rel(gSubdivideCount)($gp)
    /* BDC60 800CD460 00000000 */  nop
    /* BDC64 800CD464 2B100202 */  sltu       $v0, $s0, $v0
    /* BDC68 800CD468 DBFF4014 */  bnez       $v0, .L800CD3D8
    /* BDC6C 800CD46C 34000724 */   addiu     $a3, $zero, 0x34
  .L800CD470:
    /* BDC70 800CD470 2800BF8F */  lw         $ra, 0x28($sp)
    /* BDC74 800CD474 2400B18F */  lw         $s1, 0x24($sp)
    /* BDC78 800CD478 2000B08F */  lw         $s0, 0x20($sp)
    /* BDC7C 800CD47C 3000BD27 */  addiu      $sp, $sp, 0x30
    /* BDC80 800CD480 0800E003 */  jr         $ra
    /* BDC84 800CD484 00000000 */   nop
endlabel EGSDisplaySubdividePolys


glabel SortEMDs
    /* BDC88 800CD488 1180033C */  lui        $v1, %hi(gTerrainFog)
    /* BDC8C 800CD48C B4FD638C */  lw         $v1, %lo(gTerrainFog)($v1)
    /* BDC90 800CD490 28FFBD27 */  addiu      $sp, $sp, -0xD8
    /* BDC94 800CD494 BC00B3AF */  sw         $s3, 0xBC($sp)
    /* BDC98 800CD498 21988000 */  addu       $s3, $a0, $zero
    /* BDC9C 800CD49C C400B5AF */  sw         $s5, 0xC4($sp)
    /* BDCA0 800CD4A0 21A8A000 */  addu       $s5, $a1, $zero
    /* BDCA4 800CD4A4 D000BEAF */  sw         $fp, 0xD0($sp)
    /* BDCA8 800CD4A8 01001E24 */  addiu      $fp, $zero, 0x1
    /* BDCAC 800CD4AC D400BFAF */  sw         $ra, 0xD4($sp)
    /* BDCB0 800CD4B0 CC00B7AF */  sw         $s7, 0xCC($sp)
    /* BDCB4 800CD4B4 C800B6AF */  sw         $s6, 0xC8($sp)
    /* BDCB8 800CD4B8 C000B4AF */  sw         $s4, 0xC0($sp)
    /* BDCBC 800CD4BC B800B2AF */  sw         $s2, 0xB8($sp)
    /* BDCC0 800CD4C0 B400B1AF */  sw         $s1, 0xB4($sp)
    /* BDCC4 800CD4C4 B000B0AF */  sw         $s0, 0xB0($sp)
    /* BDCC8 800CD4C8 7000A6AF */  sw         $a2, 0x70($sp)
    /* BDCCC 800CD4CC 09006292 */  lbu        $v0, 0x9($s3)
    /* BDCD0 800CD4D0 FFFF7030 */  andi       $s0, $v1, 0xFFFF
    /* BDCD4 800CD4D4 03004010 */  beqz       $v0, .L800CD4E4
    /* BDCD8 800CD4D8 21880002 */   addu      $s1, $s0, $zero
    /* BDCDC 800CD4DC C3101000 */  sra        $v0, $s0, 3
    /* BDCE0 800CD4E0 21880202 */  addu       $s1, $s0, $v0
  .L800CD4E4:
    /* BDCE4 800CD4E4 03940300 */  sra        $s2, $v1, 16
    /* BDCE8 800CD4E8 00100224 */  addiu      $v0, $zero, 0x1000
    /* BDCEC 800CD4EC 23105100 */  subu       $v0, $v0, $s1
    /* BDCF0 800CD4F0 07104202 */  srav       $v0, $v0, $s2
    /* BDCF4 800CD4F4 21102202 */  addu       $v0, $s1, $v0
    /* BDCF8 800CD4F8 21B00000 */  addu       $s6, $zero, $zero
    /* BDCFC 800CD4FC 7000B48F */  lw         $s4, 0x70($sp)
    /* BDD00 800CD500 0200103C */  lui        $s0, (0x20000 >> 16)
    /* BDD04 800CD504 7800A2AF */  sw         $v0, 0x78($sp)
    /* BDD08 800CD508 1180023C */  lui        $v0, %hi(gGabeSectorAnim)
    /* BDD0C 800CD50C D8F9428C */  lw         $v0, %lo(gGabeSectorAnim)($v0)
    /* BDD10 800CD510 0000638E */  lw         $v1, 0x0($s3)
    /* BDD14 800CD514 80201400 */  sll        $a0, $s4, 2
    /* BDD18 800CD518 1000428C */  lw         $v0, 0x10($v0)
    /* BDD1C 800CD51C 21209400 */  addu       $a0, $a0, $s4
    /* BDD20 800CD520 2800428C */  lw         $v0, 0x28($v0)
    /* BDD24 800CD524 80200400 */  sll        $a0, $a0, 2
    /* BDD28 800CD528 24105000 */  and        $v0, $v0, $s0
    /* BDD2C 800CD52C 8800A2AF */  sw         $v0, 0x88($sp)
    /* BDD30 800CD530 1C00628C */  lw         $v0, 0x1C($v1)
    /* BDD34 800CD534 1400638C */  lw         $v1, 0x14($v1)
    /* BDD38 800CD538 1380013C */  lui        $at, %hi(gOtbl + 0x4)
    /* BDD3C 800CD53C 21082400 */  addu       $at, $at, $a0
    /* BDD40 800CD540 1477248C */  lw         $a0, %lo(gOtbl + 0x4)($at)
    /* BDD44 800CD544 00140200 */  sll        $v0, $v0, 16
    /* BDD48 800CD548 21106200 */  addu       $v0, $v1, $v0
    /* BDD4C 800CD54C 8000A4AF */  sw         $a0, 0x80($sp)
    /* BDD50 800CD550 801F013C */  lui        $at, (0x1F8003FC >> 16)
    /* BDD54 800CD554 FC0322AC */  sw         $v0, (0x1F8003FC & 0xFFFF)($at)
    /* BDD58 800CD558 6000A3AF */  sw         $v1, 0x60($sp)
    /* BDD5C 800CD55C 0000628E */  lw         $v0, 0x0($s3)
    /* BDD60 800CD560 00000000 */  nop
    /* BDD64 800CD564 1800428C */  lw         $v0, 0x18($v0)
    /* BDD68 800CD568 00000000 */  nop
    /* BDD6C 800CD56C 6400A2AF */  sw         $v0, 0x64($sp)
    /* BDD70 800CD570 0000638E */  lw         $v1, 0x0($s3)
    /* BDD74 800CD574 6000A427 */  addiu      $a0, $sp, 0x60
    /* BDD78 800CD578 1C00638C */  lw         $v1, 0x1C($v1)
    /* BDD7C 800CD57C 23100200 */  negu       $v0, $v0
    /* BDD80 800CD580 6400A2AF */  sw         $v0, 0x64($sp)
    /* BDD84 800CD584 111D030C */  jal        EGSDisplayGetPointSector
    /* BDD88 800CD588 6800A3AF */   sw        $v1, 0x68($sp)
    /* BDD8C 800CD58C 08004010 */  beqz       $v0, .L800CD5B0
    /* BDD90 800CD590 9A021724 */   addiu     $s7, $zero, 0x29A
    /* BDD94 800CD594 1000428C */  lw         $v0, 0x10($v0)
    /* BDD98 800CD598 00000000 */  nop
    /* BDD9C 800CD59C 2800428C */  lw         $v0, 0x28($v0)
    /* BDDA0 800CD5A0 00000000 */  nop
    /* BDDA4 800CD5A4 24105000 */  and        $v0, $v0, $s0
    /* BDDA8 800CD5A8 6D350308 */  j          .L800CD5B4
    /* BDDAC 800CD5AC A000A2AF */   sw        $v0, 0xA0($sp)
  .L800CD5B0:
    /* BDDB0 800CD5B0 A000B7AF */  sw         $s7, 0xA0($sp)
  .L800CD5B4:
    /* BDDB4 800CD5B4 680C80AF */  sw         $zero, %gp_rel(gSubdivideCount)($gp)
    /* BDDB8 800CD5B8 09006292 */  lbu        $v0, 0x9($s3)
    /* BDDBC 800CD5BC 00000000 */  nop
    /* BDDC0 800CD5C0 14004014 */  bnez       $v0, .L800CD614
    /* BDDC4 800CD5C4 00000000 */   nop
    /* BDDC8 800CD5C8 9C00628E */  lw         $v0, 0x9C($s3)
    /* BDDCC 800CD5CC 00000000 */  nop
    /* BDDD0 800CD5D0 05004010 */  beqz       $v0, .L800CD5E8
    /* BDDD4 800CD5D4 00000000 */   nop
    /* BDDD8 800CD5D8 0000428C */  lw         $v0, 0x0($v0)
    /* BDDDC 800CD5DC 00000000 */  nop
    /* BDDE0 800CD5E0 0C004010 */  beqz       $v0, .L800CD614
    /* BDDE4 800CD5E4 00000000 */   nop
  .L800CD5E8:
    /* BDDE8 800CD5E8 06006296 */  lhu        $v0, 0x6($s3)
    /* BDDEC 800CD5EC 00000000 */  nop
    /* BDDF0 800CD5F0 10004230 */  andi       $v0, $v0, 0x10
    /* BDDF4 800CD5F4 07004014 */  bnez       $v0, .L800CD614
    /* BDDF8 800CD5F8 00000000 */   nop
    /* BDDFC 800CD5FC 1380023C */  lui        $v0, %hi(gCameraArray + 0x2E2)
    /* BDE00 800CD600 22DB4294 */  lhu        $v0, %lo(gCameraArray + 0x2E2)($v0)
    /* BDE04 800CD604 00000000 */  nop
    /* BDE08 800CD608 01004230 */  andi       $v0, $v0, 0x1
    /* BDE0C 800CD60C 04004010 */  beqz       $v0, .L800CD620
    /* BDE10 800CD610 01000224 */   addiu     $v0, $zero, 0x1
  .L800CD614:
    /* BDE14 800CD614 400D80A3 */  sb         $zero, %gp_rel(gGabeInCamera)($gp)
    /* BDE18 800CD618 89350308 */  j          .L800CD624
    /* BDE1C 800CD61C 00000000 */   nop
  .L800CD620:
    /* BDE20 800CD620 400D82A3 */  sb         $v0, %gp_rel(gGabeInCamera)($gp)
  .L800CD624:
    /* BDE24 800CD624 1180023C */  lui        $v0, %hi(gFogFlag)
    /* BDE28 800CD628 ACFD428C */  lw         $v0, %lo(gFogFlag)($v0)
    /* BDE2C 800CD62C 00000000 */  nop
    /* BDE30 800CD630 04004010 */  beqz       $v0, .L800CD644
    /* BDE34 800CD634 00100224 */   addiu     $v0, $zero, 0x1000
    /* BDE38 800CD638 23105100 */  subu       $v0, $v0, $s1
    /* BDE3C 800CD63C 07104202 */  srav       $v0, $v0, $s2
    /* BDE40 800CD640 21102202 */  addu       $v0, $s1, $v0
  .L800CD644:
    /* BDE44 800CD644 7800B48F */  lw         $s4, 0x78($sp)
    /* BDE48 800CD648 1180013C */  lui        $at, %hi(gFogEnd)
    /* BDE4C 800CD64C B0FD22AC */  sw         $v0, %lo(gFogEnd)($at)
    /* BDE50 800CD650 09006392 */  lbu        $v1, 0x9($s3)
    /* BDE54 800CD654 43101400 */  sra        $v0, $s4, 1
    /* BDE58 800CD658 21A08202 */  addu       $s4, $s4, $v0
    /* BDE5C 800CD65C 0E006014 */  bnez       $v1, .L800CD698
    /* BDE60 800CD660 7800B4AF */   sw        $s4, 0x78($sp)
    /* BDE64 800CD664 B408828F */  lw         $v0, %gp_rel(mSortOddFrame)($gp)
    /* BDE68 800CD668 1180033C */  lui        $v1, %hi(gFlashEffect)
    /* BDE6C 800CD66C CCFD638C */  lw         $v1, %lo(gFlashEffect)($v1)
    /* BDE70 800CD670 1180013C */  lui        $at, %hi(gTerrainPolys)
    /* BDE74 800CD674 F80320AC */  sw         $zero, %lo(gTerrainPolys)($at)
    /* BDE78 800CD678 1180013C */  lui        $at, %hi(gCollisionPolys)
    /* BDE7C 800CD67C 800220AC */  sw         $zero, %lo(gCollisionPolys)($at)
    /* BDE80 800CD680 01004224 */  addiu      $v0, $v0, 0x1
    /* BDE84 800CD684 B40882AF */  sw         $v0, %gp_rel(mSortOddFrame)($gp)
    /* BDE88 800CD688 03006018 */  blez       $v1, .L800CD698
    /* BDE8C 800CD68C FFFF6224 */   addiu     $v0, $v1, -0x1
    /* BDE90 800CD690 1180013C */  lui        $at, %hi(gFlashEffect)
    /* BDE94 800CD694 CCFD22AC */  sw         $v0, %lo(gFlashEffect)($at)
  .L800CD698:
    /* BDE98 800CD698 D800A012 */  beqz       $s5, .L800CD9FC
    /* BDE9C 800CD69C FF00C233 */   andi      $v0, $fp, 0xFF
    /* BDEA0 800CD6A0 7000B78F */  lw         $s7, 0x70($sp)
    /* BDEA4 800CD6A4 00000000 */  nop
    /* BDEA8 800CD6A8 80101700 */  sll        $v0, $s7, 2
    /* BDEAC 800CD6AC 21105700 */  addu       $v0, $v0, $s7
    /* BDEB0 800CD6B0 80100200 */  sll        $v0, $v0, 2
    /* BDEB4 800CD6B4 9000A2AF */  sw         $v0, 0x90($sp)
  .L800CD6B8:
    /* BDEB8 800CD6B8 0000B18E */  lw         $s1, 0x0($s5)
    /* BDEBC 800CD6BC 00000000 */  nop
    /* BDEC0 800CD6C0 1000328E */  lw         $s2, 0x10($s1)
    /* BDEC4 800CD6C4 00000000 */  nop
    /* BDEC8 800CD6C8 2800428E */  lw         $v0, 0x28($s2)
    /* BDECC 800CD6CC 0001033C */  lui        $v1, (0x1000000 >> 16)
    /* BDED0 800CD6D0 24104300 */  and        $v0, $v0, $v1
    /* BDED4 800CD6D4 C5004010 */  beqz       $v0, .L800CD9EC
    /* BDED8 800CD6D8 00000000 */   nop
    /* BDEDC 800CD6DC 08002292 */  lbu        $v0, 0x8($s1)
    /* BDEE0 800CD6E0 00000000 */  nop
    /* BDEE4 800CD6E4 08004230 */  andi       $v0, $v0, 0x8
    /* BDEE8 800CD6E8 C0004014 */  bnez       $v0, .L800CD9EC
    /* BDEEC 800CD6EC 00000000 */   nop
    /* BDEF0 800CD6F0 A2006296 */  lhu        $v0, 0xA2($s3)
    /* BDEF4 800CD6F4 0C00238E */  lw         $v1, 0xC($s1)
    /* BDEF8 800CD6F8 01004224 */  addiu      $v0, $v0, 0x1
    /* BDEFC 800CD6FC A20062A6 */  sh         $v0, 0xA2($s3)
    /* BDF00 800CD700 1080023C */  lui        $v0, %hi(gEGSIdentityMatrix)
    /* BDF04 800CD704 847B4224 */  addiu      $v0, $v0, %lo(gEGSIdentityMatrix)
    /* BDF08 800CD708 26186200 */  xor        $v1, $v1, $v0
    /* BDF0C 800CD70C 0100632C */  sltiu      $v1, $v1, 0x1
    /* BDF10 800CD710 A800A3A3 */  sb         $v1, 0xA8($sp)
    /* BDF14 800CD714 A800A293 */  lbu        $v0, 0xA8($sp)
    /* BDF18 800CD718 B10880A3 */  sb         $zero, %gp_rel(gSectorOffset)($gp)
    /* BDF1C 800CD71C 0D004010 */  beqz       $v0, .L800CD754
    /* BDF20 800CD720 2C011024 */   addiu     $s0, $zero, 0x12C
    /* BDF24 800CD724 1180023C */  lui        $v0, %hi(gFlashlightList)
    /* BDF28 800CD728 C0FD428C */  lw         $v0, %lo(gFlashlightList)($v0)
    /* BDF2C 800CD72C 00000000 */  nop
    /* BDF30 800CD730 09004014 */  bnez       $v0, .L800CD758
    /* BDF34 800CD734 FF00C233 */   andi      $v0, $fp, 0xFF
    /* BDF38 800CD738 09004014 */  bnez       $v0, .L800CD760
    /* BDF3C 800CD73C 00000000 */   nop
    /* BDF40 800CD740 1180023C */  lui        $v0, %hi(gFlashEffect)
    /* BDF44 800CD744 CCFD428C */  lw         $v0, %lo(gFlashEffect)($v0)
    /* BDF48 800CD748 00000000 */  nop
    /* BDF4C 800CD74C 1E004018 */  blez       $v0, .L800CD7C8
    /* BDF50 800CD750 00000000 */   nop
  .L800CD754:
    /* BDF54 800CD754 FF00C233 */  andi       $v0, $fp, 0xFF
  .L800CD758:
    /* BDF58 800CD758 08004010 */  beqz       $v0, .L800CD77C
    /* BDF5C 800CD75C 00000000 */   nop
  .L800CD760:
    /* BDF60 800CD760 1080043C */  lui        $a0, %hi(gEGSIdentityMatrix)
    /* BDF64 800CD764 847B8424 */  addiu      $a0, $a0, %lo(gEGSIdentityMatrix)
    /* BDF68 800CD768 0208030C */  jal        EGSDisplaySetupGTE
    /* BDF6C 800CD76C 21F00000 */   addu      $fp, $zero, $zero
    /* BDF70 800CD770 7000A48F */  lw         $a0, 0x70($sp)
    /* BDF74 800CD774 BF34030C */  jal        SortDamage
    /* BDF78 800CD778 00000000 */   nop
  .L800CD77C:
    /* BDF7C 800CD77C 0C00248E */  lw         $a0, 0xC($s1)
    /* BDF80 800CD780 C036030C */  jal        EGSDisplaySetupGTENoLight
    /* BDF84 800CD784 00000000 */   nop
    /* BDF88 800CD788 1180023C */  lui        $v0, %hi(gFlashlightList)
    /* BDF8C 800CD78C C0FD428C */  lw         $v0, %lo(gFlashlightList)($v0)
    /* BDF90 800CD790 00000000 */  nop
    /* BDF94 800CD794 06004010 */  beqz       $v0, .L800CD7B0
    /* BDF98 800CD798 00000000 */   nop
    /* BDF9C 800CD79C A800A293 */  lbu        $v0, 0xA8($sp)
    /* BDFA0 800CD7A0 00000000 */  nop
    /* BDFA4 800CD7A4 02004010 */  beqz       $v0, .L800CD7B0
    /* BDFA8 800CD7A8 0080023C */   lui       $v0, (0x80000000 >> 16)
    /* BDFAC 800CD7AC 25800202 */  or         $s0, $s0, $v0
  .L800CD7B0:
    /* BDFB0 800CD7B0 1180023C */  lui        $v0, %hi(gFlashEffect)
    /* BDFB4 800CD7B4 CCFD428C */  lw         $v0, %lo(gFlashEffect)($v0)
    /* BDFB8 800CD7B8 00000000 */  nop
    /* BDFBC 800CD7BC 02004018 */  blez       $v0, .L800CD7C8
    /* BDFC0 800CD7C0 0040023C */   lui       $v0, (0x40000000 >> 16)
    /* BDFC4 800CD7C4 25800202 */  or         $s0, $s0, $v0
  .L800CD7C8:
    /* BDFC8 800CD7C8 06006296 */  lhu        $v0, 0x6($s3)
    /* BDFCC 800CD7CC 00000000 */  nop
    /* BDFD0 800CD7D0 10004230 */  andi       $v0, $v0, 0x10
    /* BDFD4 800CD7D4 03004010 */  beqz       $v0, .L800CD7E4
    /* BDFD8 800CD7D8 00000000 */   nop
    /* BDFDC 800CD7DC 0020103C */  lui        $s0, (0x200000C8 >> 16)
    /* BDFE0 800CD7E0 C8001036 */  ori        $s0, $s0, (0x200000C8 & 0xFFFF)
  .L800CD7E4:
    /* BDFE4 800CD7E4 2800428E */  lw         $v0, 0x28($s2)
    /* BDFE8 800CD7E8 2000033C */  lui        $v1, (0x200000 >> 16)
    /* BDFEC 800CD7EC 24104300 */  and        $v0, $v0, $v1
    /* BDFF0 800CD7F0 06004010 */  beqz       $v0, .L800CD80C
    /* BDFF4 800CD7F4 FF3F0224 */   addiu     $v0, $zero, 0x3FFF
    /* BDFF8 800CD7F8 1180013C */  lui        $at, %hi(gFogFlag)
    /* BDFFC 800CD7FC ACFD22AC */  sw         $v0, %lo(gFogFlag)($at)
    /* BE000 800CD800 00200224 */  addiu      $v0, $zero, 0x2000
    /* BE004 800CD804 1180013C */  lui        $at, %hi(gFogEnd)
    /* BE008 800CD808 B0FD22AC */  sw         $v0, %lo(gFogEnd)($at)
  .L800CD80C:
    /* BE00C 800CD80C 09006292 */  lbu        $v0, 0x9($s3)
    /* BE010 800CD810 00000000 */  nop
    /* BE014 800CD814 0F004014 */  bnez       $v0, .L800CD854
    /* BE018 800CD818 00000000 */   nop
    /* BE01C 800CD81C 1380023C */  lui        $v0, %hi(gCameraArray + 0x2E2)
    /* BE020 800CD820 22DB4294 */  lhu        $v0, %lo(gCameraArray + 0x2E2)($v0)
    /* BE024 800CD824 00000000 */  nop
    /* BE028 800CD828 01004230 */  andi       $v0, $v0, 0x1
    /* BE02C 800CD82C 09004010 */  beqz       $v0, .L800CD854
    /* BE030 800CD830 0200023C */   lui       $v0, (0x20100 >> 16)
    /* BE034 800CD834 00014234 */  ori        $v0, $v0, (0x20100 & 0xFFFF)
    /* BE038 800CD838 0010033C */  lui        $v1, (0x10000000 >> 16)
    /* BE03C 800CD83C 25800302 */  or         $s0, $s0, $v1
    /* BE040 800CD840 1180013C */  lui        $at, %hi(gFogFlag)
    /* BE044 800CD844 ACFD22AC */  sw         $v0, %lo(gFogFlag)($at)
    /* BE048 800CD848 84030224 */  addiu      $v0, $zero, 0x384
    /* BE04C 800CD84C 1180013C */  lui        $at, %hi(gFogEnd)
    /* BE050 800CD850 B0FD22AC */  sw         $v0, %lo(gFogEnd)($at)
  .L800CD854:
    /* BE054 800CD854 0C00248E */  lw         $a0, 0xC($s1)
    /* BE058 800CD858 C036030C */  jal        EGSDisplaySetupGTENoLight
    /* BE05C 800CD85C 00000000 */   nop
    /* BE060 800CD860 A800A293 */  lbu        $v0, 0xA8($sp)
    /* BE064 800CD864 00000000 */  nop
    /* BE068 800CD868 0D004014 */  bnez       $v0, .L800CD8A0
    /* BE06C 800CD86C 00000000 */   nop
    /* BE070 800CD870 0A002292 */  lbu        $v0, 0xA($s1)
    /* BE074 800CD874 00000000 */  nop
    /* BE078 800CD878 20004230 */  andi       $v0, $v0, 0x20
    /* BE07C 800CD87C 04004014 */  bnez       $v0, .L800CD890
    /* BE080 800CD880 01000224 */   addiu     $v0, $zero, 0x1
    /* BE084 800CD884 401F0424 */  addiu      $a0, $zero, 0x1F40
    /* BE088 800CD888 DA2E030C */  jal        EGSDisplayOnScreen
    /* BE08C 800CD88C C8000524 */   addiu     $a1, $zero, 0xC8
  .L800CD890:
    /* BE090 800CD890 1A004014 */  bnez       $v0, .L800CD8FC
    /* BE094 800CD894 1300C22A */   slti      $v0, $s6, 0x13
    /* BE098 800CD898 7B360308 */  j          .L800CD9EC
    /* BE09C 800CD89C 00000000 */   nop
  .L800CD8A0:
    /* BE0A0 800CD8A0 A000B48F */  lw         $s4, 0xA0($sp)
    /* BE0A4 800CD8A4 8800B78F */  lw         $s7, 0x88($sp)
    /* BE0A8 800CD8A8 00000000 */  nop
    /* BE0AC 800CD8AC 13009716 */  bne        $s4, $s7, .L800CD8FC
    /* BE0B0 800CD8B0 1300C22A */   slti      $v0, $s6, 0x13
    /* BE0B4 800CD8B4 9A020224 */  addiu      $v0, $zero, 0x29A
    /* BE0B8 800CD8B8 0F008212 */  beq        $s4, $v0, .L800CD8F8
    /* BE0BC 800CD8BC 0200033C */   lui       $v1, (0x20000 >> 16)
    /* BE0C0 800CD8C0 2800428E */  lw         $v0, 0x28($s2)
    /* BE0C4 800CD8C4 00000000 */  nop
    /* BE0C8 800CD8C8 24104300 */  and        $v0, $v0, $v1
    /* BE0CC 800CD8CC 0B008212 */  beq        $s4, $v0, .L800CD8FC
    /* BE0D0 800CD8D0 1300C22A */   slti      $v0, $s6, 0x13
    /* BE0D4 800CD8D4 8000B48F */  lw         $s4, 0x80($sp)
    /* BE0D8 800CD8D8 00000000 */  nop
    /* BE0DC 800CD8DC 48008226 */  addiu      $v0, $s4, 0x48
    /* BE0E0 800CD8E0 9000B78F */  lw         $s7, 0x90($sp)
    /* BE0E4 800CD8E4 12001424 */  addiu      $s4, $zero, 0x12
    /* BE0E8 800CD8E8 1380013C */  lui        $at, %hi(gOtbl + 0x4)
    /* BE0EC 800CD8EC 21083700 */  addu       $at, $at, $s7
    /* BE0F0 800CD8F0 147722AC */  sw         $v0, %lo(gOtbl + 0x4)($at)
    /* BE0F4 800CD8F4 B10894A3 */  sb         $s4, %gp_rel(gSectorOffset)($gp)
  .L800CD8F8:
    /* BE0F8 800CD8F8 1300C22A */  slti       $v0, $s6, 0x13
  .L800CD8FC:
    /* BE0FC 800CD8FC 06004010 */  beqz       $v0, .L800CD918
    /* BE100 800CD900 80101600 */   sll       $v0, $s6, 2
    /* BE104 800CD904 0100D626 */  addiu      $s6, $s6, 0x1
    /* BE108 800CD908 1000A327 */  addiu      $v1, $sp, 0x10
    /* BE10C 800CD90C 2000448E */  lw         $a0, 0x20($s2)
    /* BE110 800CD910 21104300 */  addu       $v0, $v0, $v1
    /* BE114 800CD914 000044AC */  sw         $a0, 0x0($v0)
  .L800CD918:
    /* BE118 800CD918 1180023C */  lui        $v0, %hi(gGameTick)
    /* BE11C 800CD91C A4FD428C */  lw         $v0, %lo(gGameTick)($v0)
    /* BE120 800CD920 00000000 */  nop
    /* BE124 800CD924 0900422C */  sltiu      $v0, $v0, 0x9
    /* BE128 800CD928 05004014 */  bnez       $v0, .L800CD940
    /* BE12C 800CD92C 21180000 */   addu      $v1, $zero, $zero
    /* BE130 800CD930 1A42030C */  jal        EGSDisplaySectorOnScreen
    /* BE134 800CD934 21204002 */   addu      $a0, $s2, $zero
    /* BE138 800CD938 2B100200 */  sltu       $v0, $zero, $v0
    /* BE13C 800CD93C 21184000 */  addu       $v1, $v0, $zero
  .L800CD940:
    /* BE140 800CD940 0A002292 */  lbu        $v0, 0xA($s1)
    /* BE144 800CD944 00000000 */  nop
    /* BE148 800CD948 04004230 */  andi       $v0, $v0, 0x4
    /* BE14C 800CD94C 04004010 */  beqz       $v0, .L800CD960
    /* BE150 800CD950 FF006230 */   andi      $v0, $v1, 0xFF
    /* BE154 800CD954 2400448E */  lw         $a0, 0x24($s2)
    /* BE158 800CD958 59360308 */  j          .L800CD964
    /* BE15C 800CD95C 00000000 */   nop
  .L800CD960:
    /* BE160 800CD960 2000448E */  lw         $a0, 0x20($s2)
  .L800CD964:
    /* BE164 800CD964 05004010 */  beqz       $v0, .L800CD97C
    /* BE168 800CD968 21300000 */   addu      $a2, $zero, $zero
    /* BE16C 800CD96C 9000B78F */  lw         $s7, 0x90($sp)
    /* BE170 800CD970 1380013C */  lui        $at, %hi(gOtbl + 0x4)
    /* BE174 800CD974 21083700 */  addu       $at, $at, $s7
    /* BE178 800CD978 1477268C */  lw         $a2, %lo(gOtbl + 0x4)($at)
  .L800CD97C:
    /* BE17C 800CD97C 21280002 */  addu       $a1, $s0, $zero
    /* BE180 800CD980 4E38030C */  jal        EGSDisplaySortSector
    /* BE184 800CD984 21382002 */   addu      $a3, $s1, $zero
    /* BE188 800CD988 8000B78F */  lw         $s7, 0x80($sp)
    /* BE18C 800CD98C 9000B48F */  lw         $s4, 0x90($sp)
    /* BE190 800CD990 1380013C */  lui        $at, %hi(gOtbl + 0x4)
    /* BE194 800CD994 21083400 */  addu       $at, $at, $s4
    /* BE198 800CD998 147737AC */  sw         $s7, %lo(gOtbl + 0x4)($at)
    /* BE19C 800CD99C 2800428E */  lw         $v0, 0x28($s2)
    /* BE1A0 800CD9A0 2000033C */  lui        $v1, (0x200000 >> 16)
    /* BE1A4 800CD9A4 24104300 */  and        $v0, $v0, $v1
    /* BE1A8 800CD9A8 08004010 */  beqz       $v0, .L800CD9CC
    /* BE1AC 800CD9AC 00000000 */   nop
    /* BE1B0 800CD9B0 7800B48F */  lw         $s4, 0x78($sp)
    /* BE1B4 800CD9B4 1180023C */  lui        $v0, %hi(gTerrainFog)
    /* BE1B8 800CD9B8 B4FD428C */  lw         $v0, %lo(gTerrainFog)($v0)
    /* BE1BC 800CD9BC 1180013C */  lui        $at, %hi(gFogEnd)
    /* BE1C0 800CD9C0 B0FD34AC */  sw         $s4, %lo(gFogEnd)($at)
    /* BE1C4 800CD9C4 1180013C */  lui        $at, %hi(gFogFlag)
    /* BE1C8 800CD9C8 ACFD22AC */  sw         $v0, %lo(gFogFlag)($at)
  .L800CD9CC:
    /* BE1CC 800CD9CC A800A293 */  lbu        $v0, 0xA8($sp)
    /* BE1D0 800CD9D0 00000000 */  nop
    /* BE1D4 800CD9D4 05004014 */  bnez       $v0, .L800CD9EC
    /* BE1D8 800CD9D8 00000000 */   nop
    /* BE1DC 800CD9DC 1080043C */  lui        $a0, %hi(gEGSIdentityMatrix)
    /* BE1E0 800CD9E0 847B8424 */  addiu      $a0, $a0, %lo(gEGSIdentityMatrix)
    /* BE1E4 800CD9E4 C036030C */  jal        EGSDisplaySetupGTENoLight
    /* BE1E8 800CD9E8 00000000 */   nop
  .L800CD9EC:
    /* BE1EC 800CD9EC 0800B58E */  lw         $s5, 0x8($s5)
    /* BE1F0 800CD9F0 00000000 */  nop
    /* BE1F4 800CD9F4 30FFA016 */  bnez       $s5, .L800CD6B8
    /* BE1F8 800CD9F8 FF00C233 */   andi      $v0, $fp, 0xFF
  .L800CD9FC:
    /* BE1FC 800CD9FC 0B004014 */  bnez       $v0, .L800CDA2C
    /* BE200 800CDA00 00000000 */   nop
    /* BE204 800CDA04 7000B78F */  lw         $s7, 0x70($sp)
    /* BE208 800CDA08 801F013C */  lui        $at, (0x1F800000 >> 16)
    /* BE20C 800CDA0C 00003DAC */  sw         $sp, (0x1F800000 & 0xFFFF)($at)
    /* BE210 800CDA10 801F1D3C */  lui        $sp, (0x1F8003E0 >> 16)
    /* BE214 800CDA14 E003BD37 */  ori        $sp, $sp, (0x1F8003E0 & 0xFFFF)
    /* BE218 800CDA18 2120E002 */  addu       $a0, $s7, $zero
    /* BE21C 800CDA1C EB34030C */  jal        EGSDisplaySubdividePolys
    /* BE220 800CDA20 00000000 */   nop
    /* BE224 800CDA24 801F1D3C */  lui        $sp, (0x1F800000 >> 16)
    /* BE228 800CDA28 0000BD8F */  lw         $sp, (0x1F800000 & 0xFFFF)($sp)
  .L800CDA2C:
    /* BE22C 800CDA2C 09006292 */  lbu        $v0, 0x9($s3)
    /* BE230 800CDA30 00000000 */  nop
    /* BE234 800CDA34 10004014 */  bnez       $v0, .L800CDA78
    /* BE238 800CDA38 00000000 */   nop
    /* BE23C 800CDA3C B408828F */  lw         $v0, %gp_rel(mSortOddFrame)($gp)
    /* BE240 800CDA40 00000000 */  nop
    /* BE244 800CDA44 01004230 */  andi       $v0, $v0, 0x1
    /* BE248 800CDA48 0B004010 */  beqz       $v0, .L800CDA78
    /* BE24C 800CDA4C 00000000 */   nop
    /* BE250 800CDA50 0900C01A */  blez       $s6, .L800CDA78
    /* BE254 800CDA54 21800000 */   addu      $s0, $zero, $zero
    /* BE258 800CDA58 1000B127 */  addiu      $s1, $sp, 0x10
  .L800CDA5C:
    /* BE25C 800CDA5C 0000248E */  lw         $a0, 0x0($s1)
    /* BE260 800CDA60 04003126 */  addiu      $s1, $s1, 0x4
    /* BE264 800CDA64 7805030C */  jal        EGSDisplayRunAnimatedLights
    /* BE268 800CDA68 01001026 */   addiu     $s0, $s0, 0x1
    /* BE26C 800CDA6C 2A101602 */  slt        $v0, $s0, $s6
    /* BE270 800CDA70 FAFF4014 */  bnez       $v0, .L800CDA5C
    /* BE274 800CDA74 00000000 */   nop
  .L800CDA78:
    /* BE278 800CDA78 D400BF8F */  lw         $ra, 0xD4($sp)
    /* BE27C 800CDA7C D000BE8F */  lw         $fp, 0xD0($sp)
    /* BE280 800CDA80 CC00B78F */  lw         $s7, 0xCC($sp)
    /* BE284 800CDA84 C800B68F */  lw         $s6, 0xC8($sp)
    /* BE288 800CDA88 C400B58F */  lw         $s5, 0xC4($sp)
    /* BE28C 800CDA8C C000B48F */  lw         $s4, 0xC0($sp)
    /* BE290 800CDA90 BC00B38F */  lw         $s3, 0xBC($sp)
    /* BE294 800CDA94 B800B28F */  lw         $s2, 0xB8($sp)
    /* BE298 800CDA98 B400B18F */  lw         $s1, 0xB4($sp)
    /* BE29C 800CDA9C B000B08F */  lw         $s0, 0xB0($sp)
    /* BE2A0 800CDAA0 D800BD27 */  addiu      $sp, $sp, 0xD8
    /* BE2A4 800CDAA4 0800E003 */  jr         $ra
    /* BE2A8 800CDAA8 00000000 */   nop
endlabel SortEMDs

dlabel lowColor
    .word 0x00000000
enddlabel lowColor
    .asciz "Face cache full!"
    .asciz "Old terrain! Rebuild level! Now!"
    .asciz "egsemda.s"

dlabel gFlashlightShift
    .word 0x0006000E
enddlabel gFlashlightShift

dlabel gFlashlightIntensity
    .word 0x00000050
enddlabel gFlashlightIntensity

dlabel gFlashIntensity
    .word 0x0000006E
enddlabel gFlashIntensity

dlabel gAmbientLight
    .word 0x000F0F0F
enddlabel gAmbientLight

dlabel gCollidePolys
    .word 0x00000000
enddlabel gCollidePolys

/* Handwritten function */

glabel EGSDisplaySetupGTENoLight
    /* BE300 800CDB00 DCFFBD27 */  addiu      $sp, $sp, -0x24
    /* BE304 800CDB04 0000B0AF */  sw         $s0, 0x0($sp)
    /* BE308 800CDB08 0400B1AF */  sw         $s1, 0x4($sp)
    /* BE30C 800CDB0C 0800B2AF */  sw         $s2, 0x8($sp)
    /* BE310 800CDB10 0C00B3AF */  sw         $s3, 0xC($sp)
    /* BE314 800CDB14 1000B4AF */  sw         $s4, 0x10($sp)
    /* BE318 800CDB18 1400B5AF */  sw         $s5, 0x14($sp)
    /* BE31C 800CDB1C 1800B6AF */  sw         $s6, 0x18($sp)
    /* BE320 800CDB20 1C00B7AF */  sw         $s7, 0x1C($sp)
    /* BE324 800CDB24 2000BEAF */  sw         $fp, 0x20($sp)
    /* BE328 800CDB28 13801E3C */  lui        $fp, %hi(GsWSMATRIX)
    /* BE32C 800CDB2C D812DE27 */  addiu      $fp, $fp, %lo(GsWSMATRIX)
    /* BE330 800CDB30 0000C88F */  lw         $t0, 0x0($fp)
    /* BE334 800CDB34 0400C98F */  lw         $t1, 0x4($fp)
    /* BE338 800CDB38 0800CA8F */  lw         $t2, 0x8($fp)
    /* BE33C 800CDB3C 0C00CB8F */  lw         $t3, 0xC($fp)
    /* BE340 800CDB40 1000CC8F */  lw         $t4, 0x10($fp)
    /* BE344 800CDB44 0000C848 */  ctc2       $t0, $0 /* handwritten instruction */
    /* BE348 800CDB48 0008C948 */  ctc2       $t1, $1 /* handwritten instruction */
    /* BE34C 800CDB4C 0010CA48 */  ctc2       $t2, $2 /* handwritten instruction */
    /* BE350 800CDB50 0018CB48 */  ctc2       $t3, $3 /* handwritten instruction */
    /* BE354 800CDB54 0020CC48 */  ctc2       $t4, $4 /* handwritten instruction */
    /* BE358 800CDB58 140089C8 */  lwc2       $9, 0x14($a0)
    /* BE35C 800CDB5C 18008AC8 */  lwc2       $10, 0x18($a0)
    /* BE360 800CDB60 1C008BC8 */  lwc2       $11, 0x1C($a0)
    /* BE364 800CDB64 00000000 */  nop
    /* BE368 800CDB68 00000000 */  nop
    /* BE36C 800CDB6C 12E0494A */  mvmva      1, 0, 3, 3, 0
    /* BE370 800CDB70 00C81548 */  mfc2       $s5, $25 /* handwritten instruction */
    /* BE374 800CDB74 00D01648 */  mfc2       $s6, $26 /* handwritten instruction */
    /* BE378 800CDB78 00D81748 */  mfc2       $s7, $27 /* handwritten instruction */
    /* BE37C 800CDB7C 00008894 */  lhu        $t0, 0x0($a0)
    /* BE380 800CDB80 0400898C */  lw         $t1, 0x4($a0)
    /* BE384 800CDB84 0C008A8C */  lw         $t2, 0xC($a0)
    /* BE388 800CDB88 FFFF183C */  lui        $t8, (0xFFFF0000 >> 16)
    /* BE38C 800CDB8C 24483801 */  and        $t1, $t1, $t8
    /* BE390 800CDB90 25400901 */  or         $t0, $t0, $t1
    /* BE394 800CDB94 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* BE398 800CDB98 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* BE39C 800CDB9C 00000000 */  nop
    /* BE3A0 800CDBA0 00000000 */  nop
    /* BE3A4 800CDBA4 1260484A */  mvmva      1, 0, 0, 3, 0
    /* BE3A8 800CDBA8 02008894 */  lhu        $t0, 0x2($a0)
    /* BE3AC 800CDBAC 0800898C */  lw         $t1, 0x8($a0)
    /* BE3B0 800CDBB0 0E008A84 */  lh         $t2, 0xE($a0)
    /* BE3B4 800CDBB4 004C0900 */  sll        $t1, $t1, 16
    /* BE3B8 800CDBB8 25400901 */  or         $t0, $t0, $t1
    /* BE3BC 800CDBBC 00480B48 */  mfc2       $t3, $9 /* handwritten instruction */
    /* BE3C0 800CDBC0 00500C48 */  mfc2       $t4, $10 /* handwritten instruction */
    /* BE3C4 800CDBC4 00580D48 */  mfc2       $t5, $11 /* handwritten instruction */
    /* BE3C8 800CDBC8 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* BE3CC 800CDBCC 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* BE3D0 800CDBD0 00000000 */  nop
    /* BE3D4 800CDBD4 00000000 */  nop
    /* BE3D8 800CDBD8 1260484A */  mvmva      1, 0, 0, 3, 0
    /* BE3DC 800CDBDC 04008894 */  lhu        $t0, 0x4($a0)
    /* BE3E0 800CDBE0 0800898C */  lw         $t1, 0x8($a0)
    /* BE3E4 800CDBE4 10008A8C */  lw         $t2, 0x10($a0)
    /* BE3E8 800CDBE8 24483801 */  and        $t1, $t1, $t8
    /* BE3EC 800CDBEC 25400901 */  or         $t0, $t0, $t1
    /* BE3F0 800CDBF0 00480E48 */  mfc2       $t6, $9 /* handwritten instruction */
    /* BE3F4 800CDBF4 00500F48 */  mfc2       $t7, $10 /* handwritten instruction */
    /* BE3F8 800CDBF8 00581848 */  mfc2       $t8, $11 /* handwritten instruction */
    /* BE3FC 800CDBFC 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* BE400 800CDC00 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* BE404 800CDC04 00000000 */  nop
    /* BE408 800CDC08 00000000 */  nop
    /* BE40C 800CDC0C 1260484A */  mvmva      1, 0, 0, 3, 0
    /* BE410 800CDC10 FFFF6B31 */  andi       $t3, $t3, 0xFFFF
    /* BE414 800CDC14 00740E00 */  sll        $t6, $t6, 16
    /* BE418 800CDC18 2580CB01 */  or         $s0, $t6, $t3
    /* BE41C 800CDC1C FFFFAD31 */  andi       $t5, $t5, 0xFFFF
    /* BE420 800CDC20 00C41800 */  sll        $t8, $t8, 16
    /* BE424 800CDC24 2598B801 */  or         $s3, $t5, $t8
    /* BE428 800CDC28 00480848 */  mfc2       $t0, $9 /* handwritten instruction */
    /* BE42C 800CDC2C 00500948 */  mfc2       $t1, $10 /* handwritten instruction */
    /* BE430 800CDC30 FFFF0831 */  andi       $t0, $t0, 0xFFFF
    /* BE434 800CDC34 00640C00 */  sll        $t4, $t4, 16
    /* BE438 800CDC38 25880C01 */  or         $s1, $t0, $t4
    /* BE43C 800CDC3C FFFFEF31 */  andi       $t7, $t7, 0xFFFF
    /* BE440 800CDC40 004C0900 */  sll        $t1, $t1, 16
    /* BE444 800CDC44 25902F01 */  or         $s2, $t1, $t7
    /* BE448 800CDC48 00581448 */  mfc2       $s4, $11 /* handwritten instruction */
    /* BE44C 800CDC4C 1400C88F */  lw         $t0, 0x14($fp)
    /* BE450 800CDC50 1800C98F */  lw         $t1, 0x18($fp)
    /* BE454 800CDC54 1C00CA8F */  lw         $t2, 0x1C($fp)
    /* BE458 800CDC58 20A8A802 */  add        $s5, $s5, $t0 /* handwritten instruction */
    /* BE45C 800CDC5C 20B0C902 */  add        $s6, $s6, $t1 /* handwritten instruction */
    /* BE460 800CDC60 20B8EA02 */  add        $s7, $s7, $t2 /* handwritten instruction */
    /* BE464 800CDC64 0000D048 */  ctc2       $s0, $0 /* handwritten instruction */
    /* BE468 800CDC68 0008D148 */  ctc2       $s1, $1 /* handwritten instruction */
    /* BE46C 800CDC6C 0010D248 */  ctc2       $s2, $2 /* handwritten instruction */
    /* BE470 800CDC70 0018D348 */  ctc2       $s3, $3 /* handwritten instruction */
    /* BE474 800CDC74 0020D448 */  ctc2       $s4, $4 /* handwritten instruction */
    /* BE478 800CDC78 0028D548 */  ctc2       $s5, $5 /* handwritten instruction */
    /* BE47C 800CDC7C 0030D648 */  ctc2       $s6, $6 /* handwritten instruction */
    /* BE480 800CDC80 0038D748 */  ctc2       $s7, $7 /* handwritten instruction */
    /* BE484 800CDC84 2000BE8F */  lw         $fp, 0x20($sp)
    /* BE488 800CDC88 1C00B78F */  lw         $s7, 0x1C($sp)
    /* BE48C 800CDC8C 1800B68F */  lw         $s6, 0x18($sp)
    /* BE490 800CDC90 1400B58F */  lw         $s5, 0x14($sp)
    /* BE494 800CDC94 1000B48F */  lw         $s4, 0x10($sp)
    /* BE498 800CDC98 0C00B38F */  lw         $s3, 0xC($sp)
    /* BE49C 800CDC9C 0800B28F */  lw         $s2, 0x8($sp)
    /* BE4A0 800CDCA0 0400B18F */  lw         $s1, 0x4($sp)
    /* BE4A4 800CDCA4 0000B08F */  lw         $s0, 0x0($sp)
    /* BE4A8 800CDCA8 2400BD27 */  addiu      $sp, $sp, 0x24
    /* BE4AC 800CDCAC 0800E003 */  jr         $ra
    /* BE4B0 800CDCB0 00000000 */   nop
endlabel EGSDisplaySetupGTENoLight

/* Handwritten function */

glabel func_800CDCB4
    /* BE4B4 800CDCB4 2000A005 */  bltz       $t5, .L800CDD38
    /* BE4B8 800CDCB8 00000000 */   nop
    /* BE4BC 800CDCBC 18004010 */  beqz       $v0, .L800CDD20
    /* BE4C0 800CDCC0 07784C00 */   srav      $t7, $t4, $v0
    /* BE4C4 800CDCC4 0200E01D */  bgtz       $t7, .L800CDCD0
    /* BE4C8 800CDCC8 00000000 */   nop
    /* BE4CC 800CDCCC 22780F00 */  neg        $t7, $t7 /* handwritten instruction */
  .L800CDCD0:
    /* BE4D0 800CDCD0 00640C00 */  sll        $t4, $t4, 16
    /* BE4D4 800CDCD4 07604C00 */  srav       $t4, $t4, $v0
    /* BE4D8 800CDCD8 43600C00 */  sra        $t4, $t4, 1
    /* BE4DC 800CDCDC 0200801D */  bgtz       $t4, .L800CDCE8
    /* BE4E0 800CDCE0 00000000 */   nop
    /* BE4E4 800CDCE4 22600C00 */  neg        $t4, $t4 /* handwritten instruction */
  .L800CDCE8:
    /* BE4E8 800CDCE8 22606C01 */  sub        $t4, $t3, $t4 /* handwritten instruction */
    /* BE4EC 800CDCEC 020C0200 */  srl        $at, $v0, 16
    /* BE4F0 800CDCF0 06C83900 */  srlv       $t9, $t9, $at
    /* BE4F4 800CDCF4 22609901 */  sub        $t4, $t4, $t9 /* handwritten instruction */
    /* BE4F8 800CDCF8 22608F01 */  sub        $t4, $t4, $t7 /* handwritten instruction */
    /* BE4FC 800CDCFC 0E008005 */  bltz       $t4, .L800CDD38
    /* BE500 800CDD00 00000000 */   nop
    /* BE504 800CDD04 2A089801 */  slt        $at, $t4, $t8
    /* BE508 800CDD08 0B002014 */  bnez       $at, .L800CDD38
    /* BE50C 800CDD0C 40600C00 */   sll       $t4, $t4, 1
    /* BE510 800CDD10 FF008129 */  slti       $at, $t4, 0xFF
    /* BE514 800CDD14 02002014 */  bnez       $at, .L800CDD20
    /* BE518 800CDD18 00000000 */   nop
    /* BE51C 800CDD1C FF000C24 */  addiu      $t4, $zero, 0xFF
  .L800CDD20:
    /* BE520 800CDD20 007A0C00 */  sll        $t7, $t4, 8
    /* BE524 800CDD24 25608F01 */  or         $t4, $t4, $t7
    /* BE528 800CDD28 007A0C00 */  sll        $t7, $t4, 8
    /* BE52C 800CDD2C 25608F01 */  or         $t4, $t4, $t7
    /* BE530 800CDD30 62370308 */  j          func_800CDD88
    /* BE534 800CDD34 24608E01 */   and       $t4, $t4, $t6
  .L800CDD38:
    /* BE538 800CDD38 0800E003 */  jr         $ra
    /* BE53C 800CDD3C 00000000 */   nop
endlabel func_800CDCB4

/* Handwritten function */

glabel func_800CDD40
    /* BE540 800CDD40 0000A88D */  lw         $t0, 0x0($t5)
    /* BE544 800CDD44 0400A98D */  lw         $t1, 0x4($t5)
    /* BE548 800CDD48 0800AA8D */  lw         $t2, 0x8($t5)
    /* BE54C 800CDD4C 0C00AB8D */  lw         $t3, 0xC($t5)
    /* BE550 800CDD50 0000C848 */  ctc2       $t0, $0 /* handwritten instruction */
    /* BE554 800CDD54 0008C948 */  ctc2       $t1, $1 /* handwritten instruction */
    /* BE558 800CDD58 0010CA48 */  ctc2       $t2, $2 /* handwritten instruction */
    /* BE55C 800CDD5C 0018CB48 */  ctc2       $t3, $3 /* handwritten instruction */
    /* BE560 800CDD60 1000A88D */  lw         $t0, 0x10($t5)
    /* BE564 800CDD64 1400A98D */  lw         $t1, 0x14($t5)
    /* BE568 800CDD68 1800AA8D */  lw         $t2, 0x18($t5)
    /* BE56C 800CDD6C 1C00AB8D */  lw         $t3, 0x1C($t5)
    /* BE570 800CDD70 0020C848 */  ctc2       $t0, $4 /* handwritten instruction */
    /* BE574 800CDD74 0028C948 */  ctc2       $t1, $5 /* handwritten instruction */
    /* BE578 800CDD78 0030CA48 */  ctc2       $t2, $6 /* handwritten instruction */
    /* BE57C 800CDD7C 0038CB48 */  ctc2       $t3, $7 /* handwritten instruction */
    /* BE580 800CDD80 0800E003 */  jr         $ra
    /* BE584 800CDD84 00000000 */   nop
endlabel func_800CDD40

/* Handwritten function */

glabel func_800CDD88
    /* BE588 800CDD88 01010F3C */  lui        $t7, (0x1010100 >> 16)
    /* BE58C 800CDD8C 0001EF35 */  ori        $t7, $t7, (0x1010100 & 0xFFFF)
    /* BE590 800CDD90 020E0D00 */  srl        $at, $t5, 24
    /* BE594 800CDD94 000E0100 */  sll        $at, $at, 24
    /* BE598 800CDD98 00C88148 */  mtc2       $at, $25 /* handwritten instruction */
    /* BE59C 800CDD9C 10080000 */  mfhi       $at
    /* BE5A0 800CDDA0 2468A101 */  and        $t5, $t5, $at
    /* BE5A4 800CDDA4 24608101 */  and        $t4, $t4, $at
    /* BE5A8 800CDDA8 2068AC01 */  add        $t5, $t5, $t4 /* handwritten instruction */
    /* BE5AC 800CDDAC 2408AF01 */  and        $at, $t5, $t7
    /* BE5B0 800CDDB0 17002010 */  beqz       $at, .L800CDE10
    /* BE5B4 800CDDB4 00000000 */   nop
    /* BE5B8 800CDDB8 00012F30 */  andi       $t7, $at, 0x100
    /* BE5BC 800CDDBC 0400E011 */  beqz       $t7, .L800CDDD0
    /* BE5C0 800CDDC0 FF00EF35 */   ori       $t7, $t7, 0xFF
    /* BE5C4 800CDDC4 2778E001 */  not        $t7, $t7
    /* BE5C8 800CDDC8 2468AF01 */  and        $t5, $t5, $t7
    /* BE5CC 800CDDCC FF00AD35 */  ori        $t5, $t5, 0xFF
  .L800CDDD0:
    /* BE5D0 800CDDD0 01000F3C */  lui        $t7, (0x10000 >> 16)
    /* BE5D4 800CDDD4 2478E101 */  and        $t7, $t7, $at
    /* BE5D8 800CDDD8 0400E011 */  beqz       $t7, .L800CDDEC
    /* BE5DC 800CDDDC 00FFEF35 */   ori       $t7, $t7, 0xFF00
    /* BE5E0 800CDDE0 2778E001 */  not        $t7, $t7
    /* BE5E4 800CDDE4 2468AF01 */  and        $t5, $t5, $t7
    /* BE5E8 800CDDE8 00FFAD35 */  ori        $t5, $t5, 0xFF00
  .L800CDDEC:
    /* BE5EC 800CDDEC 00010F3C */  lui        $t7, (0x1000000 >> 16)
    /* BE5F0 800CDDF0 2478E101 */  and        $t7, $t7, $at
    /* BE5F4 800CDDF4 0600E011 */  beqz       $t7, .L800CDE10
    /* BE5F8 800CDDF8 FF00013C */   lui       $at, (0xFF0000 >> 16)
    /* BE5FC 800CDDFC 2578E101 */  or         $t7, $t7, $at
    /* BE600 800CDE00 2778E001 */  not        $t7, $t7
    /* BE604 800CDE04 2468AF01 */  and        $t5, $t5, $t7
    /* BE608 800CDE08 FF000F3C */  lui        $t7, (0xFF0000 >> 16)
    /* BE60C 800CDE0C 2568AF01 */  or         $t5, $t5, $t7
  .L800CDE10:
    /* BE610 800CDE10 00C80148 */  mfc2       $at, $25 /* handwritten instruction */
    /* BE614 800CDE14 0800E003 */  jr         $ra
    /* BE618 800CDE18 2568A101 */   or        $t5, $t5, $at
endlabel func_800CDD88

/* Handwritten function */

glabel func_800CDE1C
    /* BE61C 800CDE1C 0000678D */  lw         $a3, 0x0($t3)
    /* BE620 800CDE20 00400C3C */  lui        $t4, (0x40000000 >> 16)
    /* BE624 800CDE24 06602C03 */  srlv       $t4, $t4, $t9
    /* BE628 800CDE28 2538EC00 */  or         $a3, $a3, $t4
    /* BE62C 800CDE2C 000067AD */  sw         $a3, 0x0($t3)
    /* BE630 800CDE30 00004C8C */  lw         $t4, 0x0($v0)
    /* BE634 800CDE34 00000000 */  nop
    /* BE638 800CDE38 2800878D */  lw         $a3, 0x28($t4)
    /* BE63C 800CDE3C 00000000 */  nop
    /* BE640 800CDE40 1600E010 */  beqz       $a3, .L800CDE9C
    /* BE644 800CDE44 1800878D */   lw        $a3, 0x18($t4)
    /* BE648 800CDE48 FCFFBD27 */  addiu      $sp, $sp, -0x4
    /* BE64C 800CDE4C 0000A2AF */  sw         $v0, 0x0($sp)
    /* BE650 800CDE50 0100E720 */  addi       $a3, $a3, 0x1 /* handwritten instruction */
    /* BE654 800CDE54 180087AD */  sw         $a3, 0x18($t4)
    /* BE658 800CDE58 0400628D */  lw         $v0, 0x4($t3)
    /* BE65C 800CDE5C 1C00878D */  lw         $a3, 0x1C($t4)
    /* BE660 800CDE60 FF004130 */  andi       $at, $v0, 0xFF
    /* BE664 800CDE64 2038E100 */  add        $a3, $a3, $at /* handwritten instruction */
    /* BE668 800CDE68 1C0087AD */  sw         $a3, 0x1C($t4)
    /* BE66C 800CDE6C 02120200 */  srl        $v0, $v0, 8
    /* BE670 800CDE70 2000878D */  lw         $a3, 0x20($t4)
    /* BE674 800CDE74 FF004130 */  andi       $at, $v0, 0xFF
    /* BE678 800CDE78 2038E100 */  add        $a3, $a3, $at /* handwritten instruction */
    /* BE67C 800CDE7C 200087AD */  sw         $a3, 0x20($t4)
    /* BE680 800CDE80 2400878D */  lw         $a3, 0x24($t4)
    /* BE684 800CDE84 02120200 */  srl        $v0, $v0, 8
    /* BE688 800CDE88 FF004130 */  andi       $at, $v0, 0xFF
    /* BE68C 800CDE8C 2038E100 */  add        $a3, $a3, $at /* handwritten instruction */
    /* BE690 800CDE90 240087AD */  sw         $a3, 0x24($t4)
    /* BE694 800CDE94 0000A28F */  lw         $v0, 0x0($sp)
    /* BE698 800CDE98 0400BD27 */  addiu      $sp, $sp, 0x4
  .L800CDE9C:
    /* BE69C 800CDE9C 0C008C8D */  lw         $t4, 0xC($t4)
    /* BE6A0 800CDEA0 00000000 */  nop
    /* BE6A4 800CDEA4 36008011 */  beqz       $t4, .L800CDF80
    /* BE6A8 800CDEA8 00000000 */   nop
    /* BE6AC 800CDEAC F4FFBD27 */  addiu      $sp, $sp, -0xC
    /* BE6B0 800CDEB0 0000A2AF */  sw         $v0, 0x0($sp)
    /* BE6B4 800CDEB4 0400ABAF */  sw         $t3, 0x4($sp)
    /* BE6B8 800CDEB8 0800BFAF */  sw         $ra, 0x8($sp)
    /* BE6BC 800CDEBC 21108001 */  addu       $v0, $t4, $zero
    /* BE6C0 800CDEC0 FF000E24 */  addiu      $t6, $zero, 0xFF
    /* BE6C4 800CDEC4 6237030C */  jal        func_800CDD88
    /* BE6C8 800CDEC8 04006D8D */   lw        $t5, 0x4($t3)
    /* BE6CC 800CDECC 0400AB8F */  lw         $t3, 0x4($sp)
    /* BE6D0 800CDED0 00000000 */  nop
    /* BE6D4 800CDED4 04006DAD */  sw         $t5, 0x4($t3)
    /* BE6D8 800CDED8 21004104 */  bgez       $v0, .L800CDF60
    /* BE6DC 800CDEDC 00000000 */   nop
    /* BE6E0 800CDEE0 FFFF2B21 */  addi       $t3, $t1, -0x1 /* handwritten instruction */
    /* BE6E4 800CDEE4 1E006011 */  beqz       $t3, .L800CDF60
    /* BE6E8 800CDEE8 00000000 */   nop
    /* BE6EC 800CDEEC 0600CB94 */  lhu        $t3, 0x6($a2)
    /* BE6F0 800CDEF0 00000000 */  nop
    /* BE6F4 800CDEF4 C2110B00 */  srl        $v0, $t3, 7
    /* BE6F8 800CDEF8 F8004230 */  andi       $v0, $v0, 0xF8
    /* BE6FC 800CDEFC 07004128 */  slti       $at, $v0, 0x7
    /* BE700 800CDF00 02002014 */  bnez       $at, .L800CDF0C
    /* BE704 800CDF04 00000000 */   nop
    /* BE708 800CDF08 07000224 */  addiu      $v0, $zero, 0x7
  .L800CDF0C:
    /* BE70C 800CDF0C C2680200 */  srl        $t5, $v0, 3
    /* BE710 800CDF10 806A0D00 */  sll        $t5, $t5, 10
    /* BE714 800CDF14 82100B00 */  srl        $v0, $t3, 2
    /* BE718 800CDF18 F8004230 */  andi       $v0, $v0, 0xF8
    /* BE71C 800CDF1C 0D004128 */  slti       $at, $v0, 0xD
    /* BE720 800CDF20 02002014 */  bnez       $at, .L800CDF2C
    /* BE724 800CDF24 00000000 */   nop
    /* BE728 800CDF28 0D000224 */  addiu      $v0, $zero, 0xD
  .L800CDF2C:
    /* BE72C 800CDF2C C2080200 */  srl        $at, $v0, 3
    /* BE730 800CDF30 40090100 */  sll        $at, $at, 5
    /* BE734 800CDF34 2568A101 */  or         $t5, $t5, $at
    /* BE738 800CDF38 C0100B00 */  sll        $v0, $t3, 3
    /* BE73C 800CDF3C F8004230 */  andi       $v0, $v0, 0xF8
    /* BE740 800CDF40 12004128 */  slti       $at, $v0, 0x12
    /* BE744 800CDF44 02002014 */  bnez       $at, .L800CDF50
    /* BE748 800CDF48 00000000 */   nop
    /* BE74C 800CDF4C 12000224 */  addiu      $v0, $zero, 0x12
  .L800CDF50:
    /* BE750 800CDF50 C2080200 */  srl        $at, $v0, 3
    /* BE754 800CDF54 2568A101 */  or         $t5, $t5, $at
    /* BE758 800CDF58 0080AD35 */  ori        $t5, $t5, 0x8000
    /* BE75C 800CDF5C 0600CDA4 */  sh         $t5, 0x6($a2)
  .L800CDF60:
    /* BE760 800CDF60 0000A28F */  lw         $v0, 0x0($sp)
    /* BE764 800CDF64 00000000 */  nop
    /* BE768 800CDF68 04004D84 */  lh         $t5, 0x4($v0)
    /* BE76C 800CDF6C 06004F84 */  lh         $t7, 0x6($v0)
    /* BE770 800CDF70 08004E84 */  lh         $t6, 0x8($v0)
    /* BE774 800CDF74 0A005884 */  lh         $t8, 0xA($v0)
    /* BE778 800CDF78 0800BF8F */  lw         $ra, 0x8($sp)
    /* BE77C 800CDF7C 0C00BD27 */  addiu      $sp, $sp, 0xC
  .L800CDF80:
    /* BE780 800CDF80 0800E003 */  jr         $ra
    /* BE784 800CDF84 00000000 */   nop
endlabel func_800CDE1C

/* Handwritten function */

glabel func_800CDF88
    /* BE788 800CDF88 21C80000 */  addu       $t9, $zero, $zero
    /* BE78C 800CDF8C 801F023C */  lui        $v0, (0x1F8003C0 >> 16)
    /* BE790 800CDF90 C0034234 */  ori        $v0, $v0, (0x1F8003C0 & 0xFFFF)
  .L800CDF94:
    /* BE794 800CDF94 04004D84 */  lh         $t5, 0x4($v0)
    /* BE798 800CDF98 06004F84 */  lh         $t7, 0x6($v0)
    /* BE79C 800CDF9C 08004E84 */  lh         $t6, 0x8($v0)
    /* BE7A0 800CDFA0 0A005884 */  lh         $t8, 0xA($v0)
    /* BE7A4 800CDFA4 005C1500 */  sll        $t3, $s5, 16
    /* BE7A8 800CDFA8 035C0B00 */  sra        $t3, $t3, 16
    /* BE7AC 800CDFAC 22586D01 */  sub        $t3, $t3, $t5 /* handwritten instruction */
    /* BE7B0 800CDFB0 02006105 */  bgez       $t3, .L800CDFBC
    /* BE7B4 800CDFB4 00000000 */   nop
    /* BE7B8 800CDFB8 22580B00 */  neg        $t3, $t3 /* handwritten instruction */
  .L800CDFBC:
    /* BE7BC 800CDFBC 22387801 */  sub        $a3, $t3, $t8 /* handwritten instruction */
    /* BE7C0 800CDFC0 1800E01C */  bgtz       $a3, .L800CE024
    /* BE7C4 800CDFC4 00000000 */   nop
    /* BE7C8 800CDFC8 04000C85 */  lh         $t4, 0x4($t0)
    /* BE7CC 800CDFCC 00000000 */  nop
    /* BE7D0 800CDFD0 22608E01 */  sub        $t4, $t4, $t6 /* handwritten instruction */
    /* BE7D4 800CDFD4 02008105 */  bgez       $t4, .L800CDFE0
    /* BE7D8 800CDFD8 035C1500 */   sra       $t3, $s5, 16
    /* BE7DC 800CDFDC 22600C00 */  neg        $t4, $t4 /* handwritten instruction */
  .L800CDFE0:
    /* BE7E0 800CDFE0 22389801 */  sub        $a3, $t4, $t8 /* handwritten instruction */
    /* BE7E4 800CDFE4 0F00E01C */  bgtz       $a3, .L800CE024
    /* BE7E8 800CDFE8 00000000 */   nop
    /* BE7EC 800CDFEC 22586F01 */  sub        $t3, $t3, $t7 /* handwritten instruction */
    /* BE7F0 800CDFF0 02006105 */  bgez       $t3, .L800CDFFC
    /* BE7F4 800CDFF4 00000000 */   nop
    /* BE7F8 800CDFF8 22580B00 */  neg        $t3, $t3 /* handwritten instruction */
  .L800CDFFC:
    /* BE7FC 800CDFFC 78FE6721 */  addi       $a3, $t3, -0x188 /* handwritten instruction */
    /* BE800 800CE000 0800E01C */  bgtz       $a3, .L800CE024
    /* BE804 800CE004 04004B25 */   addiu     $t3, $t2, 0x4
    /* BE808 800CE008 FCFFBD23 */  addi       $sp, $sp, -0x4 /* handwritten instruction */
    /* BE80C 800CE00C 0000BFAF */  sw         $ra, 0x0($sp)
    /* BE810 800CE010 00000625 */  addiu      $a2, $t0, 0x0
    /* BE814 800CE014 8737030C */  jal        func_800CDE1C
    /* BE818 800CE018 00000000 */   nop
    /* BE81C 800CE01C 0000BF8F */  lw         $ra, 0x0($sp)
    /* BE820 800CE020 0400BD23 */  addi       $sp, $sp, 0x4 /* handwritten instruction */
  .L800CE024:
    /* BE824 800CE024 005C1600 */  sll        $t3, $s6, 16
    /* BE828 800CE028 035C0B00 */  sra        $t3, $t3, 16
    /* BE82C 800CE02C 22586D01 */  sub        $t3, $t3, $t5 /* handwritten instruction */
    /* BE830 800CE030 02006105 */  bgez       $t3, .L800CE03C
    /* BE834 800CE034 00000000 */   nop
    /* BE838 800CE038 22580B00 */  neg        $t3, $t3 /* handwritten instruction */
  .L800CE03C:
    /* BE83C 800CE03C 22387801 */  sub        $a3, $t3, $t8 /* handwritten instruction */
    /* BE840 800CE040 1800E01C */  bgtz       $a3, .L800CE0A4
    /* BE844 800CE044 00000000 */   nop
    /* BE848 800CE048 0C000C85 */  lh         $t4, 0xC($t0)
    /* BE84C 800CE04C 00000000 */  nop
    /* BE850 800CE050 22608E01 */  sub        $t4, $t4, $t6 /* handwritten instruction */
    /* BE854 800CE054 02008105 */  bgez       $t4, .L800CE060
    /* BE858 800CE058 035C1600 */   sra       $t3, $s6, 16
    /* BE85C 800CE05C 22600C00 */  neg        $t4, $t4 /* handwritten instruction */
  .L800CE060:
    /* BE860 800CE060 22389801 */  sub        $a3, $t4, $t8 /* handwritten instruction */
    /* BE864 800CE064 0F00E01C */  bgtz       $a3, .L800CE0A4
    /* BE868 800CE068 00000000 */   nop
    /* BE86C 800CE06C 22586F01 */  sub        $t3, $t3, $t7 /* handwritten instruction */
    /* BE870 800CE070 02006105 */  bgez       $t3, .L800CE07C
    /* BE874 800CE074 00000000 */   nop
    /* BE878 800CE078 22580B00 */  neg        $t3, $t3 /* handwritten instruction */
  .L800CE07C:
    /* BE87C 800CE07C 78FE6721 */  addi       $a3, $t3, -0x188 /* handwritten instruction */
    /* BE880 800CE080 0800E01C */  bgtz       $a3, .L800CE0A4
    /* BE884 800CE084 10004B25 */   addiu     $t3, $t2, 0x10
    /* BE888 800CE088 FCFFBD23 */  addi       $sp, $sp, -0x4 /* handwritten instruction */
    /* BE88C 800CE08C 0000BFAF */  sw         $ra, 0x0($sp)
    /* BE890 800CE090 08000625 */  addiu      $a2, $t0, 0x8
    /* BE894 800CE094 8737030C */  jal        func_800CDE1C
    /* BE898 800CE098 00000000 */   nop
    /* BE89C 800CE09C 0000BF8F */  lw         $ra, 0x0($sp)
    /* BE8A0 800CE0A0 0400BD23 */  addi       $sp, $sp, 0x4 /* handwritten instruction */
  .L800CE0A4:
    /* BE8A4 800CE0A4 005C1700 */  sll        $t3, $s7, 16
    /* BE8A8 800CE0A8 035C0B00 */  sra        $t3, $t3, 16
    /* BE8AC 800CE0AC 22586D01 */  sub        $t3, $t3, $t5 /* handwritten instruction */
    /* BE8B0 800CE0B0 02006105 */  bgez       $t3, .L800CE0BC
    /* BE8B4 800CE0B4 00000000 */   nop
    /* BE8B8 800CE0B8 22580B00 */  neg        $t3, $t3 /* handwritten instruction */
  .L800CE0BC:
    /* BE8BC 800CE0BC 22387801 */  sub        $a3, $t3, $t8 /* handwritten instruction */
    /* BE8C0 800CE0C0 1800E01C */  bgtz       $a3, .L800CE124
    /* BE8C4 800CE0C4 00000000 */   nop
    /* BE8C8 800CE0C8 14000C85 */  lh         $t4, 0x14($t0)
    /* BE8CC 800CE0CC 00000000 */  nop
    /* BE8D0 800CE0D0 22608E01 */  sub        $t4, $t4, $t6 /* handwritten instruction */
    /* BE8D4 800CE0D4 02008105 */  bgez       $t4, .L800CE0E0
    /* BE8D8 800CE0D8 035C1700 */   sra       $t3, $s7, 16
    /* BE8DC 800CE0DC 22600C00 */  neg        $t4, $t4 /* handwritten instruction */
  .L800CE0E0:
    /* BE8E0 800CE0E0 22389801 */  sub        $a3, $t4, $t8 /* handwritten instruction */
    /* BE8E4 800CE0E4 0F00E01C */  bgtz       $a3, .L800CE124
    /* BE8E8 800CE0E8 00000000 */   nop
    /* BE8EC 800CE0EC 22586F01 */  sub        $t3, $t3, $t7 /* handwritten instruction */
    /* BE8F0 800CE0F0 02006105 */  bgez       $t3, .L800CE0FC
    /* BE8F4 800CE0F4 00000000 */   nop
    /* BE8F8 800CE0F8 22580B00 */  neg        $t3, $t3 /* handwritten instruction */
  .L800CE0FC:
    /* BE8FC 800CE0FC 78FE6721 */  addi       $a3, $t3, -0x188 /* handwritten instruction */
    /* BE900 800CE100 0800E01C */  bgtz       $a3, .L800CE124
    /* BE904 800CE104 1C004B25 */   addiu     $t3, $t2, 0x1C
    /* BE908 800CE108 FCFFBD23 */  addi       $sp, $sp, -0x4 /* handwritten instruction */
    /* BE90C 800CE10C 0000BFAF */  sw         $ra, 0x0($sp)
    /* BE910 800CE110 10000625 */  addiu      $a2, $t0, 0x10
    /* BE914 800CE114 8737030C */  jal        func_800CDE1C
    /* BE918 800CE118 00000000 */   nop
    /* BE91C 800CE11C 0000BF8F */  lw         $ra, 0x0($sp)
    /* BE920 800CE120 0400BD23 */  addi       $sp, $sp, 0x4 /* handwritten instruction */
  .L800CE124:
    /* BE924 800CE124 01003923 */  addi       $t9, $t9, 0x1 /* handwritten instruction */
    /* BE928 800CE128 9AFF3017 */  bne        $t9, $s0, .L800CDF94
    /* BE92C 800CE12C 10004224 */   addiu     $v0, $v0, 0x10
    /* BE930 800CE130 0800E003 */  jr         $ra
    /* BE934 800CE134 00000000 */   nop
endlabel func_800CDF88

/* Handwritten function */

glabel EGSDisplaySortSector
    /* BE938 800CE138 94FFBD27 */  addiu      $sp, $sp, -0x6C
    /* BE93C 800CE13C 1800B1AF */  sw         $s1, 0x18($sp)
    /* BE940 800CE140 1C00B2AF */  sw         $s2, 0x1C($sp)
    /* BE944 800CE144 2000B3AF */  sw         $s3, 0x20($sp)
    /* BE948 800CE148 2400B4AF */  sw         $s4, 0x24($sp)
    /* BE94C 800CE14C 2800B5AF */  sw         $s5, 0x28($sp)
    /* BE950 800CE150 2C00B6AF */  sw         $s6, 0x2C($sp)
    /* BE954 800CE154 3000B7AF */  sw         $s7, 0x30($sp)
    /* BE958 800CE158 3400B0AF */  sw         $s0, 0x34($sp)
    /* BE95C 800CE15C 3800BFAF */  sw         $ra, 0x38($sp)
    /* BE960 800CE160 3C00BEAF */  sw         $fp, 0x3C($sp)
    /* BE964 800CE164 801F033C */  lui        $v1, (0x1F8003A8 >> 16)
    /* BE968 800CE168 F40360A0 */  sb         $zero, (0x1F8003F4 & 0xFFFF)($v1)
    /* BE96C 800CE16C 1180083C */  lui        $t0, %hi(gGabeZ)
    /* BE970 800CE170 7CFE088D */  lw         $t0, %lo(gGabeZ)($t0)
    /* BE974 800CE174 1180093C */  lui        $t1, %hi(gPacketAreaEnd)
    /* BE978 800CE178 F8FD298D */  lw         $t1, %lo(gPacketAreaEnd)($t1)
    /* BE97C 800CE17C 02008A84 */  lh         $t2, 0x2($a0)
    /* BE980 800CE180 FA0368A4 */  sh         $t0, (0x1F8003FA & 0xFFFF)($v1)
    /* BE984 800CE184 D8FF2921 */  addi       $t1, $t1, -0x28 /* handwritten instruction */
    /* BE988 800CE188 F00309AC */  sw         $t1, 0x3F0($zero)
    /* BE98C 800CE18C F7036AA0 */  sb         $t2, (0x1F8003F7 & 0xFFFF)($v1)
    /* BE990 800CE190 00D04C48 */  cfc2       $t4, $26 /* handwritten instruction */
    /* BE994 800CE194 FFFFA930 */  andi       $t1, $a1, 0xFFFF
    /* BE998 800CE198 18008901 */  mult       $t4, $t1
    /* BE99C 800CE19C 12400000 */  mflo       $t0
    /* BE9A0 800CE1A0 26000924 */  addiu      $t1, $zero, 0x26
    /* BE9A4 800CE1A4 00000000 */  nop
    /* BE9A8 800CE1A8 1A000901 */  div        $zero, $t0, $t1
    /* BE9AC 800CE1AC 12400000 */  mflo       $t0
    /* BE9B0 800CE1B0 0100013C */  lui        $at, (0x10000 >> 16)
    /* BE9B4 800CE1B4 2A080101 */  slt        $at, $t0, $at
    /* BE9B8 800CE1B8 02002014 */  bnez       $at, .L800CE1C4
    /* BE9BC 800CE1BC 00000000 */   nop
    /* BE9C0 800CE1C0 FFFF0834 */  ori        $t0, $zero, 0xFFFF
  .L800CE1C4:
    /* BE9C4 800CE1C4 FFFF093C */  lui        $t1, (0xFFFF0000 >> 16)
    /* BE9C8 800CE1C8 2428A900 */  and        $a1, $a1, $t1
    /* BE9CC 800CE1CC 2528A800 */  or         $a1, $a1, $t0
    /* BE9D0 800CE1D0 08000924 */  addiu      $t1, $zero, 0x8
    /* BE9D4 800CE1D4 18008901 */  mult       $t4, $t1
    /* BE9D8 800CE1D8 1400E884 */  lh         $t0, 0x14($a3)
    /* BE9DC 800CE1DC 1180093C */  lui        $t1, %hi(gGabeInCamera)
    /* BE9E0 800CE1E0 40032981 */  lb         $t1, %lo(gGabeInCamera)($t1)
    /* BE9E4 800CE1E4 9C0368AC */  sw         $t0, (0x1F80039C & 0xFFFF)($v1)
    /* BE9E8 800CE1E8 F60369A0 */  sb         $t1, (0x1F8003F6 & 0xFFFF)($v1)
    /* BE9EC 800CE1EC AC0360AC */  sw         $zero, (0x1F8003AC & 0xFFFF)($v1)
    /* BE9F0 800CE1F0 12400000 */  mflo       $t0
    /* BE9F4 800CE1F4 F80368A4 */  sh         $t0, (0x1F8003F8 & 0xFFFF)($v1)
    /* BE9F8 800CE1F8 C0000924 */  addiu      $t1, $zero, 0xC0
    /* BE9FC 800CE1FC 00D04B48 */  cfc2       $t3, $26 /* handwritten instruction */
    /* BEA00 800CE200 00000000 */  nop
    /* BEA04 800CE204 21406001 */  addu       $t0, $t3, $zero
    /* BEA08 800CE208 18000901 */  mult       $t0, $t1
    /* BEA0C 800CE20C 12400000 */  mflo       $t0
    /* BEA10 800CE210 26000924 */  addiu      $t1, $zero, 0x26
    /* BEA14 800CE214 00000000 */  nop
    /* BEA18 800CE218 1A000901 */  div        $zero, $t0, $t1
    /* BEA1C 800CE21C 12500000 */  mflo       $t2
    /* BEA20 800CE220 78000924 */  addiu      $t1, $zero, 0x78
    /* BEA24 800CE224 00000000 */  nop
    /* BEA28 800CE228 18006901 */  mult       $t3, $t1
    /* BEA2C 800CE22C 12400000 */  mflo       $t0
    /* BEA30 800CE230 26000924 */  addiu      $t1, $zero, 0x26
    /* BEA34 800CE234 00000000 */  nop
    /* BEA38 800CE238 1A000901 */  div        $zero, $t0, $t1
    /* BEA3C 800CE23C 12480000 */  mflo       $t1
    /* BEA40 800CE240 004C0900 */  sll        $t1, $t1, 16
    /* BEA44 800CE244 25504901 */  or         $t2, $t2, $t1
    /* BEA48 800CE248 A0036AAC */  sw         $t2, (0x1F8003A0 & 0xFFFF)($v1)
    /* BEA4C 800CE24C 1180083C */  lui        $t0, %hi(gFogFlag)
    /* BEA50 800CE250 ACFD088D */  lw         $t0, %lo(gFogFlag)($t0)
    /* BEA54 800CE254 1380133C */  lui        $s3, %hi(GsOUT_PACKET_P)
    /* BEA58 800CE258 E8C8738E */  lw         $s3, %lo(GsOUT_PACKET_P)($s3)
    /* BEA5C 800CE25C A80368AC */  sw         $t0, (0x1F8003A8 & 0xFFFF)($v1)
    /* BEA60 800CE260 02440500 */  srl        $t0, $a1, 16
    /* BEA64 800CE264 6400A8AF */  sw         $t0, 0x64($sp)
    /* BEA68 800CE268 FFFFA530 */  andi       $a1, $a1, 0xFFFF
    /* BEA6C 800CE26C 18006501 */  mult       $t3, $a1
    /* BEA70 800CE270 12400000 */  mflo       $t0
    /* BEA74 800CE274 26000924 */  addiu      $t1, $zero, 0x26
    /* BEA78 800CE278 00000000 */  nop
    /* BEA7C 800CE27C 1A000901 */  div        $zero, $t0, $t1
    /* BEA80 800CE280 12280000 */  mflo       $a1
    /* BEA84 800CE284 1380023C */  lui        $v0, %hi(gPointSourceArray)
    /* BEA88 800CE288 C0FB4224 */  addiu      $v0, $v0, %lo(gPointSourceArray)
    /* BEA8C 800CE28C 5C00A2AF */  sw         $v0, 0x5C($sp)
    /* BEA90 800CE290 4C00A4AF */  sw         $a0, 0x4C($sp)
    /* BEA94 800CE294 6000A6AF */  sw         $a2, 0x60($sp)
    /* BEA98 800CE298 AA380308 */  j          .L800CE2A8
    /* BEA9C 800CE29C FCFF8924 */   addiu     $t1, $a0, -0x4
  .L800CE2A0:
    /* BEAA0 800CE2A0 4C00A48F */  lw         $a0, 0x4C($sp)
    /* BEAA4 800CE2A4 6800A98F */  lw         $t1, 0x68($sp)
  .L800CE2A8:
    /* BEAA8 800CE2A8 6400BE8F */  lw         $fp, 0x64($sp)
    /* BEAAC 800CE2AC 04002925 */  addiu      $t1, $t1, 0x4
    /* BEAB0 800CE2B0 04002C8D */  lw         $t4, 0x4($t1)
    /* BEAB4 800CE2B4 FFFF0124 */  addiu      $at, $zero, -0x1
    /* BEAB8 800CE2B8 9E048111 */  beq        $t4, $at, .L800CF534
    /* BEABC 800CE2BC 00000000 */   nop
    /* BEAC0 800CE2C0 6800A9AF */  sw         $t1, 0x68($sp)
    /* BEAC4 800CE2C4 21208001 */  addu       $a0, $t4, $zero
    /* BEAC8 800CE2C8 5C00A28F */  lw         $v0, 0x5C($sp)
    /* BEACC 800CE2CC 801F033C */  lui        $v1, (0x1F8003A8 >> 16)
    /* BEAD0 800CE2D0 10004D84 */  lh         $t5, 0x10($v0)
    /* BEAD4 800CE2D4 14004E84 */  lh         $t6, 0x14($v0)
    /* BEAD8 800CE2D8 16005884 */  lh         $t8, 0x16($v0)
    /* BEADC 800CE2DC 10009984 */  lh         $t9, 0x10($a0)
    /* BEAE0 800CE2E0 12008F84 */  lh         $t7, 0x12($a0)
    /* BEAE4 800CE2E4 00000000 */  nop
    /* BEAE8 800CE2E8 22C8F901 */  sub        $t9, $t7, $t9 /* handwritten instruction */
    /* BEAEC 800CE2EC 43C81900 */  sra        $t9, $t9, 1
    /* BEAF0 800CE2F0 2278F901 */  sub        $t7, $t7, $t9 /* handwritten instruction */
    /* BEAF4 800CE2F4 007C0F00 */  sll        $t7, $t7, 16
    /* BEAF8 800CE2F8 1180193C */  lui        $t9, %hi(gFogEnd)
    /* BEAFC 800CE2FC B0FD398F */  lw         $t9, %lo(gFogEnd)($t9)
    /* BEB00 800CE300 00000000 */  nop
    /* BEB04 800CE304 82401900 */  srl        $t0, $t9, 2
    /* BEB08 800CE308 20C82803 */  add        $t9, $t9, $t0 /* handwritten instruction */
    /* BEB0C 800CE30C 42400800 */  srl        $t0, $t0, 1
    /* BEB10 800CE310 20C82803 */  add        $t9, $t9, $t0 /* handwritten instruction */
    /* BEB14 800CE314 08009484 */  lh         $s4, 0x8($a0)
    /* BEB18 800CE318 0A009584 */  lh         $s5, 0xA($a0)
    /* BEB1C 800CE31C 0C009684 */  lh         $s6, 0xC($a0)
    /* BEB20 800CE320 0E009784 */  lh         $s7, 0xE($a0)
    /* BEB24 800CE324 FFFF8832 */  andi       $t0, $s4, 0xFFFF
    /* BEB28 800CE328 25400F01 */  or         $t0, $t0, $t7
    /* BEB2C 800CE32C FFFFA932 */  andi       $t1, $s5, 0xFFFF
    /* BEB30 800CE330 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* BEB34 800CE334 00088948 */  mtc2       $t1, $1 /* handwritten instruction */
    /* BEB38 800CE338 FFFFE932 */  andi       $t1, $s7, 0xFFFF
    /* BEB3C 800CE33C 00108848 */  mtc2       $t0, $2 /* handwritten instruction */
    /* BEB40 800CE340 00188948 */  mtc2       $t1, $3 /* handwritten instruction */
    /* BEB44 800CE344 FFFFC832 */  andi       $t0, $s6, 0xFFFF
    /* BEB48 800CE348 25400F01 */  or         $t0, $t0, $t7
    /* BEB4C 800CE34C 00208848 */  mtc2       $t0, $4 /* handwritten instruction */
    /* BEB50 800CE350 00288948 */  mtc2       $t1, $5 /* handwritten instruction */
    /* BEB54 800CE354 00000000 */  nop
    /* BEB58 800CE358 00000000 */  nop
    /* BEB5C 800CE35C 3000284A */  rtpt
    /* BEB60 800CE360 801F083C */  lui        $t0, (0x1F80039C >> 16)
    /* BEB64 800CE364 9C03088D */  lw         $t0, (0x1F80039C & 0xFFFF)($t0)
    /* BEB68 800CE368 21800000 */  addu       $s0, $zero, $zero
    /* BEB6C 800CE36C 14000015 */  bnez       $t0, .L800CE3C0
    /* BEB70 800CE370 22408D02 */   sub       $t0, $s4, $t5 /* handwritten instruction */
    /* BEB74 800CE374 D0FE0821 */  addi       $t0, $t0, -0x130 /* handwritten instruction */
    /* BEB78 800CE378 1100001D */  bgtz       $t0, .L800CE3C0
    /* BEB7C 800CE37C 2248CD02 */   sub       $t1, $s6, $t5 /* handwritten instruction */
    /* BEB80 800CE380 30012921 */  addi       $t1, $t1, 0x130 /* handwritten instruction */
    /* BEB84 800CE384 0E002005 */  bltz       $t1, .L800CE3C0
    /* BEB88 800CE388 2240AE02 */   sub       $t0, $s5, $t6 /* handwritten instruction */
    /* BEB8C 800CE38C D0FE0821 */  addi       $t0, $t0, -0x130 /* handwritten instruction */
    /* BEB90 800CE390 0B00001D */  bgtz       $t0, .L800CE3C0
    /* BEB94 800CE394 2248EE02 */   sub       $t1, $s7, $t6 /* handwritten instruction */
    /* BEB98 800CE398 30012921 */  addi       $t1, $t1, 0x130 /* handwritten instruction */
    /* BEB9C 800CE39C 08002005 */  bltz       $t1, .L800CE3C0
    /* BEBA0 800CE3A0 801F033C */   lui       $v1, (0x1F8003A8 >> 16)
    /* BEBA4 800CE3A4 01001024 */  addiu      $s0, $zero, 0x1
    /* BEBA8 800CE3A8 C00362AC */  sw         $v0, (0x1F8003C0 & 0xFFFF)($v1)
    /* BEBAC 800CE3AC 12004984 */  lh         $t1, 0x12($v0)
    /* BEBB0 800CE3B0 C4036DA4 */  sh         $t5, (0x1F8003C4 & 0xFFFF)($v1)
    /* BEBB4 800CE3B4 C60369A4 */  sh         $t1, (0x1F8003C6 & 0xFFFF)($v1)
    /* BEBB8 800CE3B8 C8036EA4 */  sh         $t6, (0x1F8003C8 & 0xFFFF)($v1)
    /* BEBBC 800CE3BC CA0378A4 */  sh         $t8, (0x1F8003CA & 0xFFFF)($v1)
  .L800CE3C0:
    /* BEBC0 800CE3C0 9C03688C */  lw         $t0, (0x1F80039C & 0xFFFF)($v1)
    /* BEBC4 800CE3C4 FC03698C */  lw         $t1, (0x1F8003FC & 0xFFFF)($v1)
    /* BEBC8 800CE3C8 11000015 */  bnez       $t0, .L800CE410
    /* BEBCC 800CE3CC 03540900 */   sra       $t2, $t1, 16
    /* BEBD0 800CE3D0 005C0900 */  sll        $t3, $t1, 16
    /* BEBD4 800CE3D4 035C0B00 */  sra        $t3, $t3, 16
    /* BEBD8 800CE3D8 22408B02 */  sub        $t0, $s4, $t3 /* handwritten instruction */
    /* BEBDC 800CE3DC D0FE0821 */  addi       $t0, $t0, -0x130 /* handwritten instruction */
    /* BEBE0 800CE3E0 0B00001D */  bgtz       $t0, .L800CE410
    /* BEBE4 800CE3E4 2248CB02 */   sub       $t1, $s6, $t3 /* handwritten instruction */
    /* BEBE8 800CE3E8 30012921 */  addi       $t1, $t1, 0x130 /* handwritten instruction */
    /* BEBEC 800CE3EC 08002005 */  bltz       $t1, .L800CE410
    /* BEBF0 800CE3F0 2240AA02 */   sub       $t0, $s5, $t2 /* handwritten instruction */
    /* BEBF4 800CE3F4 D0FE0821 */  addi       $t0, $t0, -0x130 /* handwritten instruction */
    /* BEBF8 800CE3F8 0500001D */  bgtz       $t0, .L800CE410
    /* BEBFC 800CE3FC 2248EA02 */   sub       $t1, $s7, $t2 /* handwritten instruction */
    /* BEC00 800CE400 30012921 */  addi       $t1, $t1, 0x130 /* handwritten instruction */
    /* BEC04 800CE404 02002005 */  bltz       $t1, .L800CE410
    /* BEC08 800CE408 01000822 */   addi      $t0, $s0, 0x1 /* handwritten instruction */
    /* BEC0C 800CE40C 55390308 */  j          .L800CE554
  .L800CE410:
    /* BEC10 800CE410 A803698C */   lw        $t1, (0x1F8003A8 & 0xFFFF)($v1)
    /* BEC14 800CE414 00000000 */  nop
    /* BEC18 800CE418 01C02921 */  addi       $t1, $t1, -0x3FFF /* handwritten instruction */
    /* BEC1C 800CE41C 4D002011 */  beqz       $t1, .L800CE554
    /* BEC20 800CE420 00000000 */   nop
    /* BEC24 800CE424 4B000016 */  bnez       $s0, .L800CE554
    /* BEC28 800CE428 00000000 */   nop
    /* BEC2C 800CE42C 00880948 */  mfc2       $t1, $17 /* handwritten instruction */
    /* BEC30 800CE430 00000000 */  nop
    /* BEC34 800CE434 0D002019 */  blez       $t1, .L800CE46C
    /* BEC38 800CE438 22483901 */   sub       $t1, $t1, $t9 /* handwritten instruction */
    /* BEC3C 800CE43C 0B00201D */  bgtz       $t1, .L800CE46C
    /* BEC40 800CE440 00000000 */   nop
    /* BEC44 800CE444 00600A48 */  mfc2       $t2, $12 /* handwritten instruction */
    /* BEC48 800CE448 00000000 */  nop
    /* BEC4C 800CE44C 00540A00 */  sll        $t2, $t2, 16
    /* BEC50 800CE450 03540A00 */  sra        $t2, $t2, 16
    /* BEC54 800CE454 02004105 */  bgez       $t2, .L800CE460
    /* BEC58 800CE458 00000000 */   nop
    /* BEC5C 800CE45C 22500A00 */  neg        $t2, $t2 /* handwritten instruction */
  .L800CE460:
    /* BEC60 800CE460 22504501 */  sub        $t2, $t2, $a1 /* handwritten instruction */
    /* BEC64 800CE464 3B004019 */  blez       $t2, .L800CE554
    /* BEC68 800CE468 00000000 */   nop
  .L800CE46C:
    /* BEC6C 800CE46C 00900948 */  mfc2       $t1, $18 /* handwritten instruction */
    /* BEC70 800CE470 00000000 */  nop
    /* BEC74 800CE474 0D002019 */  blez       $t1, .L800CE4AC
    /* BEC78 800CE478 22483901 */   sub       $t1, $t1, $t9 /* handwritten instruction */
    /* BEC7C 800CE47C 0B00201D */  bgtz       $t1, .L800CE4AC
    /* BEC80 800CE480 00000000 */   nop
    /* BEC84 800CE484 00680A48 */  mfc2       $t2, $13 /* handwritten instruction */
    /* BEC88 800CE488 00000000 */  nop
    /* BEC8C 800CE48C 00540A00 */  sll        $t2, $t2, 16
    /* BEC90 800CE490 03540A00 */  sra        $t2, $t2, 16
    /* BEC94 800CE494 02004105 */  bgez       $t2, .L800CE4A0
    /* BEC98 800CE498 00000000 */   nop
    /* BEC9C 800CE49C 22500A00 */  neg        $t2, $t2 /* handwritten instruction */
  .L800CE4A0:
    /* BECA0 800CE4A0 22504501 */  sub        $t2, $t2, $a1 /* handwritten instruction */
    /* BECA4 800CE4A4 2B004019 */  blez       $t2, .L800CE554
    /* BECA8 800CE4A8 00000000 */   nop
  .L800CE4AC:
    /* BECAC 800CE4AC 00980948 */  mfc2       $t1, $19 /* handwritten instruction */
    /* BECB0 800CE4B0 00000000 */  nop
    /* BECB4 800CE4B4 0D002019 */  blez       $t1, .L800CE4EC
    /* BECB8 800CE4B8 22483901 */   sub       $t1, $t1, $t9 /* handwritten instruction */
    /* BECBC 800CE4BC 0B00201D */  bgtz       $t1, .L800CE4EC
    /* BECC0 800CE4C0 00000000 */   nop
    /* BECC4 800CE4C4 00700A48 */  mfc2       $t2, $14 /* handwritten instruction */
    /* BECC8 800CE4C8 00000000 */  nop
    /* BECCC 800CE4CC 00540A00 */  sll        $t2, $t2, 16
    /* BECD0 800CE4D0 03540A00 */  sra        $t2, $t2, 16
    /* BECD4 800CE4D4 02004105 */  bgez       $t2, .L800CE4E0
    /* BECD8 800CE4D8 00000000 */   nop
    /* BECDC 800CE4DC 22500A00 */  neg        $t2, $t2 /* handwritten instruction */
  .L800CE4E0:
    /* BECE0 800CE4E0 22504501 */  sub        $t2, $t2, $a1 /* handwritten instruction */
    /* BECE4 800CE4E4 1B004019 */  blez       $t2, .L800CE554
    /* BECE8 800CE4E8 00000000 */   nop
  .L800CE4EC:
    /* BECEC 800CE4EC FFFFC832 */  andi       $t0, $s6, 0xFFFF
    /* BECF0 800CE4F0 25400F01 */  or         $t0, $t0, $t7
    /* BECF4 800CE4F4 FFFFA932 */  andi       $t1, $s5, 0xFFFF
    /* BECF8 800CE4F8 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* BECFC 800CE4FC 00088948 */  mtc2       $t1, $1 /* handwritten instruction */
    /* BED00 800CE500 00000000 */  nop
    /* BED04 800CE504 00000000 */  nop
    /* BED08 800CE508 0100184A */  rtps
    /* BED0C 800CE50C 00980948 */  mfc2       $t1, $19 /* handwritten instruction */
    /* BED10 800CE510 00000000 */  nop
    /* BED14 800CE514 62FF2019 */  blez       $t1, .L800CE2A0
    /* BED18 800CE518 22483901 */   sub       $t1, $t1, $t9 /* handwritten instruction */
    /* BED1C 800CE51C 60FF201D */  bgtz       $t1, .L800CE2A0
    /* BED20 800CE520 00000000 */   nop
    /* BED24 800CE524 00700A48 */  mfc2       $t2, $14 /* handwritten instruction */
    /* BED28 800CE528 00000000 */  nop
    /* BED2C 800CE52C 00540A00 */  sll        $t2, $t2, 16
    /* BED30 800CE530 03540A00 */  sra        $t2, $t2, 16
    /* BED34 800CE534 02004105 */  bgez       $t2, .L800CE540
    /* BED38 800CE538 00000000 */   nop
    /* BED3C 800CE53C 22500A00 */  neg        $t2, $t2 /* handwritten instruction */
  .L800CE540:
    /* BED40 800CE540 22504501 */  sub        $t2, $t2, $a1 /* handwritten instruction */
    /* BED44 800CE544 03004019 */  blez       $t2, .L800CE554
    /* BED48 800CE548 00000000 */   nop
    /* BED4C 800CE54C A8380308 */  j          .L800CE2A0
    /* BED50 800CE550 00000000 */   nop
  .L800CE554:
    /* BED54 800CE554 9C036A8C */  lw         $t2, (0x1F80039C & 0xFFFF)($v1)
    /* BED58 800CE558 11800B3C */  lui        $t3, %hi(gCurrentCamera)
    /* BED5C 800CE55C AAFD6B85 */  lh         $t3, %lo(gCurrentCamera)($t3)
    /* BED60 800CE560 5C00A88F */  lw         $t0, 0x5C($sp)
    /* BED64 800CE564 20004015 */  bnez       $t2, .L800CE5E8
    /* BED68 800CE568 801F033C */   lui       $v1, (0x1F800000 >> 16)
    /* BED6C 800CE56C 1E006015 */  bnez       $t3, .L800CE5E8
  .L800CE570:
    /* BED70 800CE570 2C000825 */   addiu     $t0, $t0, 0x2C
    /* BED74 800CE574 0400098D */  lw         $t1, 0x4($t0)
    /* BED78 800CE578 10000D85 */  lh         $t5, 0x10($t0)
    /* BED7C 800CE57C 1A002011 */  beqz       $t1, .L800CE5E8
    /* BED80 800CE580 14000E85 */   lh        $t6, 0x14($t0)
    /* BED84 800CE584 22508D02 */  sub        $t2, $s4, $t5 /* handwritten instruction */
    /* BED88 800CE588 D0FE4A21 */  addi       $t2, $t2, -0x130 /* handwritten instruction */
    /* BED8C 800CE58C F8FF401D */  bgtz       $t2, .L800CE570
    /* BED90 800CE590 2258CD02 */   sub       $t3, $s6, $t5 /* handwritten instruction */
    /* BED94 800CE594 30016B21 */  addi       $t3, $t3, 0x130 /* handwritten instruction */
    /* BED98 800CE598 F5FF6005 */  bltz       $t3, .L800CE570
    /* BED9C 800CE59C 2250AE02 */   sub       $t2, $s5, $t6 /* handwritten instruction */
    /* BEDA0 800CE5A0 D0FE4A21 */  addi       $t2, $t2, -0x130 /* handwritten instruction */
    /* BEDA4 800CE5A4 F2FF401D */  bgtz       $t2, .L800CE570
    /* BEDA8 800CE5A8 2258EE02 */   sub       $t3, $s7, $t6 /* handwritten instruction */
    /* BEDAC 800CE5AC 30016B21 */  addi       $t3, $t3, 0x130 /* handwritten instruction */
    /* BEDB0 800CE5B0 EFFF6005 */  bltz       $t3, .L800CE570
    /* BEDB4 800CE5B4 12000F85 */   lh        $t7, 0x12($t0)
    /* BEDB8 800CE5B8 00511000 */  sll        $t2, $s0, 4
    /* BEDBC 800CE5BC 20504301 */  add        $t2, $t2, $v1 /* handwritten instruction */
    /* BEDC0 800CE5C0 16000985 */  lh         $t1, 0x16($t0)
    /* BEDC4 800CE5C4 C00348AD */  sw         $t0, 0x3C0($t2)
    /* BEDC8 800CE5C8 C4034DA5 */  sh         $t5, 0x3C4($t2)
    /* BEDCC 800CE5CC C6034FA5 */  sh         $t7, 0x3C6($t2)
    /* BEDD0 800CE5D0 C8034EA5 */  sh         $t6, 0x3C8($t2)
    /* BEDD4 800CE5D4 CA0349A5 */  sh         $t1, 0x3CA($t2)
    /* BEDD8 800CE5D8 01001022 */  addi       $s0, $s0, 0x1 /* handwritten instruction */
    /* BEDDC 800CE5DC 03000124 */  addiu      $at, $zero, 0x3
    /* BEDE0 800CE5E0 E3FF0116 */  bne        $s0, $at, .L800CE570
    /* BEDE4 800CE5E4 00000000 */   nop
  .L800CE5E8:
    /* BEDE8 800CE5E8 06008984 */  lh         $t1, 0x6($a0)
    /* BEDEC 800CE5EC 00000000 */  nop
    /* BEDF0 800CE5F0 02002925 */  addiu      $t1, $t1, 0x2
    /* BEDF4 800CE5F4 03000A24 */  addiu      $t2, $zero, 0x3
    /* BEDF8 800CE5F8 1A002A01 */  div        $zero, $t1, $t2
    /* BEDFC 800CE5FC 801F033C */  lui        $v1, (0x1F80001C >> 16)
    /* BEE00 800CE600 2400928C */  lw         $s2, 0x24($a0)
    /* BEE04 800CE604 2C009124 */  addiu      $s1, $a0, 0x2C
    /* BEE08 800CE608 20904402 */  add        $s2, $s2, $a0 /* handwritten instruction */
    /* BEE0C 800CE60C 21404002 */  addu       $t0, $s2, $zero
    /* BEE10 800CE610 06008984 */  lh         $t1, 0x6($a0)
    /* BEE14 800CE614 21506000 */  addu       $t2, $v1, $zero
    /* BEE18 800CE618 21C00000 */  addu       $t8, $zero, $zero
  .L800CE61C:
    /* BEE1C 800CE61C 06000F95 */  lhu        $t7, 0x6($t0)
    /* BEE20 800CE620 FFFF2921 */  addi       $t1, $t1, -0x1 /* handwritten instruction */
    /* BEE24 800CE624 C2590F00 */  srl        $t3, $t7, 7
    /* BEE28 800CE628 F8006B31 */  andi       $t3, $t3, 0xF8
    /* BEE2C 800CE62C 82600F00 */  srl        $t4, $t7, 2
    /* BEE30 800CE630 F8008C31 */  andi       $t4, $t4, 0xF8
    /* BEE34 800CE634 C0680F00 */  sll        $t5, $t7, 3
    /* BEE38 800CE638 F800AD31 */  andi       $t5, $t5, 0xF8
    /* BEE3C 800CE63C 25587801 */  or         $t3, $t3, $t8
    /* BEE40 800CE640 00740B00 */  sll        $t6, $t3, 16
    /* BEE44 800CE644 00620C00 */  sll        $t4, $t4, 8
    /* BEE48 800CE648 2570CC01 */  or         $t6, $t6, $t4
    /* BEE4C 800CE64C 2570CD01 */  or         $t6, $t6, $t5
    /* BEE50 800CE650 0200E105 */  bgez       $t7, .L800CE65C
    /* BEE54 800CE654 00800C3C */   lui       $t4, (0x80000000 >> 16)
    /* BEE58 800CE658 2570CC01 */  or         $t6, $t6, $t4
  .L800CE65C:
    /* BEE5C 800CE65C 040040AD */  sw         $zero, (0x1F800004 & 0xFFFF)($t2)
    /* BEE60 800CE660 08004EAD */  sw         $t6, (0x1F800008 & 0xFFFF)($t2)
    /* BEE64 800CE664 08000825 */  addiu      $t0, $t0, 0x8
    /* BEE68 800CE668 00011827 */  addiu      $t8, $t8, 0x100
    /* BEE6C 800CE66C EBFF2015 */  bnez       $t1, .L800CE61C
    /* BEE70 800CE670 0C004A25 */   addiu     $t2, $t2, (0x1F80000C & 0xFFFF)
    /* BEE74 800CE674 0080C833 */  andi       $t0, $fp, 0x8000
    /* BEE78 800CE678 4B000011 */  beqz       $t0, .L800CE7A8
    /* BEE7C 800CE67C 00000000 */   nop
    /* BEE80 800CE680 FE000B3C */  lui        $t3, (0xFEFEFE >> 16)
    /* BEE84 800CE684 FEFE6B35 */  ori        $t3, $t3, (0xFEFEFE & 0xFFFF)
    /* BEE88 800CE688 11006001 */  mthi       $t3
    /* BEE8C 800CE68C 11800E3C */  lui        $t6, %hi(gFlashlightList)
    /* BEE90 800CE690 C0FDCE8D */  lw         $t6, %lo(gFlashlightList)($t6)
    /* BEE94 800CE694 00000000 */  nop
    /* BEE98 800CE698 4300C011 */  beqz       $t6, .L800CE7A8
    /* BEE9C 800CE69C 00000000 */   nop
    /* BEEA0 800CE6A0 5800AEAF */  sw         $t6, 0x58($sp)
  .L800CE6A4:
    /* BEEA4 800CE6A4 0000CE8D */  lw         $t6, 0x0($t6)
    /* BEEA8 800CE6A8 00000000 */  nop
    /* BEEAC 800CE6AC 2000CD25 */  addiu      $t5, $t6, 0x20
    /* BEEB0 800CE6B0 5037030C */  jal        func_800CDD40
    /* BEEB4 800CE6B4 00000000 */   nop
    /* BEEB8 800CE6B8 21404002 */  addu       $t0, $s2, $zero
    /* BEEBC 800CE6BC 12480000 */  mflo       $t1
    /* BEEC0 800CE6C0 21506000 */  addu       $t2, $v1, $zero
    /* BEEC4 800CE6C4 0C00CB8D */  lw         $t3, 0xC($t6)
    /* BEEC8 800CE6C8 1000C28D */  lw         $v0, 0x10($t6)
    /* BEECC 800CE6CC 1400CC8D */  lw         $t4, 0x14($t6)
    /* BEED0 800CE6D0 1800D88D */  lw         $t8, 0x18($t6)
    /* BEED4 800CE6D4 00640C00 */  sll        $t4, $t4, 16
    /* BEED8 800CE6D8 25104C00 */  or         $v0, $v0, $t4
    /* BEEDC 800CE6DC 1C00CE8D */  lw         $t6, 0x1C($t6)
  .L800CE6E0:
    /* BEEE0 800CE6E0 000000C9 */  lwc2       $0, 0x0($t0)
    /* BEEE4 800CE6E4 040001C9 */  lwc2       $1, 0x4($t0)
    /* BEEE8 800CE6E8 080002C9 */  lwc2       $2, 0x8($t0)
    /* BEEEC 800CE6EC 0C0003C9 */  lwc2       $3, 0xC($t0)
    /* BEEF0 800CE6F0 100004C9 */  lwc2       $4, 0x10($t0)
    /* BEEF4 800CE6F4 140005C9 */  lwc2       $5, 0x14($t0)
    /* BEEF8 800CE6F8 00000000 */  nop
    /* BEEFC 800CE6FC 00000000 */  nop
    /* BEF00 800CE700 3000284A */  rtpt
    /* BEF04 800CE704 18000825 */  addiu      $t0, $t0, 0x18
    /* BEF08 800CE708 FFFF2921 */  addi       $t1, $t1, -0x1 /* handwritten instruction */
    /* BEF0C 800CE70C 00881948 */  mfc2       $t9, $17 /* handwritten instruction */
    /* BEF10 800CE710 00000000 */  nop
    /* BEF14 800CE714 0600201B */  blez       $t9, .L800CE730
    /* BEF18 800CE718 00000000 */   nop
    /* BEF1C 800CE71C 00600C48 */  mfc2       $t4, $12 /* handwritten instruction */
    /* BEF20 800CE720 2D37030C */  jal        func_800CDCB4
    /* BEF24 800CE724 08004D8D */   lw        $t5, 0x8($t2)
    /* BEF28 800CE728 00000000 */  nop
    /* BEF2C 800CE72C 08004DAD */  sw         $t5, 0x8($t2)
  .L800CE730:
    /* BEF30 800CE730 00901948 */  mfc2       $t9, $18 /* handwritten instruction */
    /* BEF34 800CE734 00000000 */  nop
    /* BEF38 800CE738 0600201B */  blez       $t9, .L800CE754
    /* BEF3C 800CE73C 00000000 */   nop
    /* BEF40 800CE740 00680C48 */  mfc2       $t4, $13 /* handwritten instruction */
    /* BEF44 800CE744 2D37030C */  jal        func_800CDCB4
    /* BEF48 800CE748 14004D8D */   lw        $t5, 0x14($t2)
    /* BEF4C 800CE74C 00000000 */  nop
    /* BEF50 800CE750 14004DAD */  sw         $t5, 0x14($t2)
  .L800CE754:
    /* BEF54 800CE754 00981948 */  mfc2       $t9, $19 /* handwritten instruction */
    /* BEF58 800CE758 00000000 */  nop
    /* BEF5C 800CE75C 0600201B */  blez       $t9, .L800CE778
    /* BEF60 800CE760 00000000 */   nop
    /* BEF64 800CE764 00700C48 */  mfc2       $t4, $14 /* handwritten instruction */
    /* BEF68 800CE768 2D37030C */  jal        func_800CDCB4
    /* BEF6C 800CE76C 20004D8D */   lw        $t5, 0x20($t2)
    /* BEF70 800CE770 00000000 */  nop
    /* BEF74 800CE774 20004DAD */  sw         $t5, 0x20($t2)
  .L800CE778:
    /* BEF78 800CE778 D9FF2015 */  bnez       $t1, .L800CE6E0
    /* BEF7C 800CE77C 24004A25 */   addiu     $t2, $t2, 0x24
    /* BEF80 800CE780 5800AE8F */  lw         $t6, 0x58($sp)
    /* BEF84 800CE784 00000000 */  nop
    /* BEF88 800CE788 0800CE8D */  lw         $t6, 0x8($t6)
    /* BEF8C 800CE78C 00000000 */  nop
    /* BEF90 800CE790 C4FFC015 */  bnez       $t6, .L800CE6A4
    /* BEF94 800CE794 5800AEAF */   sw        $t6, 0x58($sp)
    /* BEF98 800CE798 13800D3C */  lui        $t5, %hi(gCameraWSMatrix)
    /* BEF9C 800CE79C 7068AD25 */  addiu      $t5, $t5, %lo(gCameraWSMatrix)
    /* BEFA0 800CE7A0 5037030C */  jal        func_800CDD40
    /* BEFA4 800CE7A4 00000000 */   nop
  .L800CE7A8:
    /* BEFA8 800CE7A8 21404002 */  addu       $t0, $s2, $zero
    /* BEFAC 800CE7AC 12480000 */  mflo       $t1
    /* BEFB0 800CE7B0 21506000 */  addu       $t2, $v1, $zero
    /* BEFB4 800CE7B4 1180183C */  lui        $t8, %hi(gCollideXZ)
    /* BEFB8 800CE7B8 10FE188F */  lw         $t8, %lo(gCollideXZ)($t8)
    /* BEFBC 800CE7BC FE000B3C */  lui        $t3, (0xFEFEFE >> 16)
    /* BEFC0 800CE7C0 FEFE6B35 */  ori        $t3, $t3, (0xFEFEFE & 0xFFFF)
    /* BEFC4 800CE7C4 11006001 */  mthi       $t3
  .L800CE7C8:
    /* BEFC8 800CE7C8 000000C9 */  lwc2       $0, 0x0($t0)
    /* BEFCC 800CE7CC 040001C9 */  lwc2       $1, 0x4($t0)
    /* BEFD0 800CE7D0 080002C9 */  lwc2       $2, 0x8($t0)
    /* BEFD4 800CE7D4 0C0003C9 */  lwc2       $3, 0xC($t0)
    /* BEFD8 800CE7D8 100004C9 */  lwc2       $4, 0x10($t0)
    /* BEFDC 800CE7DC 140005C9 */  lwc2       $5, 0x14($t0)
    /* BEFE0 800CE7E0 00001548 */  mfc2       $s5, $0 /* handwritten instruction */
    /* BEFE4 800CE7E4 00101648 */  mfc2       $s6, $2 /* handwritten instruction */
    /* BEFE8 800CE7E8 00201748 */  mfc2       $s7, $4 /* handwritten instruction */
    /* BEFEC 800CE7EC 3000284A */  rtpt
    /* BEFF0 800CE7F0 03000012 */  beqz       $s0, .L800CE800
    /* BEFF4 800CE7F4 00000000 */   nop
    /* BEFF8 800CE7F8 E237030C */  jal        func_800CDF88
    /* BEFFC 800CE7FC 00000000 */   nop
  .L800CE800:
    /* BF000 800CE800 18000825 */  addiu      $t0, $t0, 0x18
    /* BF004 800CE804 FFFF2921 */  addi       $t1, $t1, -0x1 /* handwritten instruction */
    /* BF008 800CE808 00004CE9 */  swc2       $12, (0x1F800000 & 0xFFFF)($t2)
    /* BF00C 800CE80C 0C004DE9 */  swc2       $13, (0x1F80000C & 0xFFFF)($t2)
    /* BF010 800CE810 18004EE9 */  swc2       $14, (0x1F800018 & 0xFFFF)($t2)
    /* BF014 800CE814 24000016 */  bnez       $s0, .L800CE8A8
    /* BF018 800CE818 00000000 */   nop
    /* BF01C 800CE81C A0036784 */  lh         $a3, (0x1F8003A0 & 0xFFFF)($v1)
    /* BF020 800CE820 00004B85 */  lh         $t3, (0x1F800000 & 0xFFFF)($t2)
    /* BF024 800CE824 00880C48 */  mfc2       $t4, $17 /* handwritten instruction */
    /* BF028 800CE828 02006105 */  bgez       $t3, .L800CE834
    /* BF02C 800CE82C 21586001 */   addu      $t3, $t3, $zero
    /* BF030 800CE830 22580B00 */  neg        $t3, $t3 /* handwritten instruction */
  .L800CE834:
    /* BF034 800CE834 2A08EB00 */  slt        $at, $a3, $t3
    /* BF038 800CE838 02002010 */  beqz       $at, .L800CE844
    /* BF03C 800CE83C 0100193C */   lui       $t9, (0x10000 >> 16)
    /* BF040 800CE840 25609901 */  or         $t4, $t4, $t9
  .L800CE844:
    /* BF044 800CE844 04004CAD */  sw         $t4, (0x1F800004 & 0xFFFF)($t2)
    /* BF048 800CE848 0C004B85 */  lh         $t3, (0x1F80000C & 0xFFFF)($t2)
    /* BF04C 800CE84C 00900C48 */  mfc2       $t4, $18 /* handwritten instruction */
    /* BF050 800CE850 02006105 */  bgez       $t3, .L800CE85C
    /* BF054 800CE854 21586001 */   addu      $t3, $t3, $zero
    /* BF058 800CE858 22580B00 */  neg        $t3, $t3 /* handwritten instruction */
  .L800CE85C:
    /* BF05C 800CE85C 2A08EB00 */  slt        $at, $a3, $t3
    /* BF060 800CE860 02002010 */  beqz       $at, .L800CE86C
    /* BF064 800CE864 00000000 */   nop
    /* BF068 800CE868 25609901 */  or         $t4, $t4, $t9
  .L800CE86C:
    /* BF06C 800CE86C 10004CAD */  sw         $t4, (0x1F800010 & 0xFFFF)($t2)
    /* BF070 800CE870 18004B85 */  lh         $t3, (0x1F800018 & 0xFFFF)($t2)
    /* BF074 800CE874 00980C48 */  mfc2       $t4, $19 /* handwritten instruction */
    /* BF078 800CE878 02006105 */  bgez       $t3, .L800CE884
    /* BF07C 800CE87C 21586001 */   addu      $t3, $t3, $zero
    /* BF080 800CE880 22580B00 */  neg        $t3, $t3 /* handwritten instruction */
  .L800CE884:
    /* BF084 800CE884 2A08EB00 */  slt        $at, $a3, $t3
    /* BF088 800CE888 02002010 */  beqz       $at, .L800CE894
    /* BF08C 800CE88C 00000000 */   nop
    /* BF090 800CE890 25609901 */  or         $t4, $t4, $t9
  .L800CE894:
    /* BF094 800CE894 1C004CAD */  sw         $t4, (0x1F80001C & 0xFFFF)($t2)
    /* BF098 800CE898 CBFF2015 */  bnez       $t1, .L800CE7C8
    /* BF09C 800CE89C 24004A25 */   addiu     $t2, $t2, (0x1F800024 & 0xFFFF)
    /* BF0A0 800CE8A0 3B3A0308 */  j          .L800CE8EC
    /* BF0A4 800CE8A4 00000000 */   nop
  .L800CE8A8:
    /* BF0A8 800CE8A8 04004C8D */  lw         $t4, (0x1F800004 & 0xFFFF)($t2)
    /* BF0AC 800CE8AC 00880B48 */  mfc2       $t3, $17 /* handwritten instruction */
    /* BF0B0 800CE8B0 00000000 */  nop
    /* BF0B4 800CE8B4 25586C01 */  or         $t3, $t3, $t4
    /* BF0B8 800CE8B8 04004BAD */  sw         $t3, (0x1F800004 & 0xFFFF)($t2)
    /* BF0BC 800CE8BC 10004C8D */  lw         $t4, (0x1F800010 & 0xFFFF)($t2)
    /* BF0C0 800CE8C0 00900B48 */  mfc2       $t3, $18 /* handwritten instruction */
    /* BF0C4 800CE8C4 00000000 */  nop
    /* BF0C8 800CE8C8 25586C01 */  or         $t3, $t3, $t4
    /* BF0CC 800CE8CC 10004BAD */  sw         $t3, (0x1F800010 & 0xFFFF)($t2)
    /* BF0D0 800CE8D0 1C004C8D */  lw         $t4, (0x1F80001C & 0xFFFF)($t2)
    /* BF0D4 800CE8D4 00980B48 */  mfc2       $t3, $19 /* handwritten instruction */
    /* BF0D8 800CE8D8 00000000 */  nop
    /* BF0DC 800CE8DC 25586C01 */  or         $t3, $t3, $t4
    /* BF0E0 800CE8E0 1C004BAD */  sw         $t3, (0x1F80001C & 0xFFFF)($t2)
    /* BF0E4 800CE8E4 B8FF2015 */  bnez       $t1, .L800CE7C8
    /* BF0E8 800CE8E8 24004A25 */   addiu     $t2, $t2, (0x1F800024 & 0xFFFF)
  .L800CE8EC:
    /* BF0EC 800CE8EC FE00083C */  lui        $t0, (0xFEFEFE >> 16)
    /* BF0F0 800CE8F0 FEFE0835 */  ori        $t0, $t0, (0xFEFEFE & 0xFFFF)
    /* BF0F4 800CE8F4 11000001 */  mthi       $t0
    /* BF0F8 800CE8F8 5600C013 */  beqz       $fp, .L800CEA54
    /* BF0FC 800CE8FC 0020CA33 */   andi      $t2, $fp, 0x2000
    /* BF100 800CE900 1A004015 */  bnez       $t2, .L800CE96C
  .L800CE904:
    /* BF104 800CE904 0010CA33 */   andi      $t2, $fp, 0x1000
    /* BF108 800CE908 39004015 */  bnez       $t2, .L800CE9F0
  .L800CE90C:
    /* BF10C 800CE90C 0040CA33 */   andi      $t2, $fp, 0x4000
    /* BF110 800CE910 03004015 */  bnez       $t2, .L800CE920
    /* BF114 800CE914 00000000 */   nop
  .L800CE918:
    /* BF118 800CE918 953A0308 */  j          .L800CEA54
    /* BF11C 800CE91C 00000000 */   nop
  .L800CE920:
    /* BF120 800CE920 06008884 */  lh         $t0, 0x6($a0)
    /* BF124 800CE924 21506000 */  addu       $t2, $v1, $zero
    /* BF128 800CE928 0D800B3C */  lui        $t3, %hi(gFlashIntensity)
    /* BF12C 800CE92C F4DA6B8D */  lw         $t3, %lo(gFlashIntensity)($t3)
    /* BF130 800CE930 FF000E24 */  addiu      $t6, $zero, 0xFF
    /* BF134 800CE934 01001924 */  addiu      $t9, $zero, 0x1
    /* BF138 800CE938 1000023C */  lui        $v0, (0x100010 >> 16)
    /* BF13C 800CE93C 10004234 */  ori        $v0, $v0, (0x100010 & 0xFFFF)
  .L800CE940:
    /* BF140 800CE940 21600000 */  addu       $t4, $zero, $zero
    /* BF144 800CE944 21C00000 */  addu       $t8, $zero, $zero
    /* BF148 800CE948 2D37030C */  jal        func_800CDCB4
    /* BF14C 800CE94C 14004D8D */   lw        $t5, 0x14($t2)
    /* BF150 800CE950 00000000 */  nop
    /* BF154 800CE954 14004DAD */  sw         $t5, 0x14($t2)
    /* BF158 800CE958 FFFF0821 */  addi       $t0, $t0, -0x1 /* handwritten instruction */
    /* BF15C 800CE95C F8FF0015 */  bnez       $t0, .L800CE940
    /* BF160 800CE960 0C004A25 */   addiu     $t2, $t2, 0xC
    /* BF164 800CE964 463A0308 */  j          .L800CE918
    /* BF168 800CE968 00000000 */   nop
  .L800CE96C:
    /* BF16C 800CE96C 21506000 */  addu       $t2, $v1, $zero
    /* BF170 800CE970 1180183C */  lui        $t8, %hi(gInfraredColor)
    /* BF174 800CE974 3404188F */  lw         $t8, %lo(gInfraredColor)($t8)
    /* BF178 800CE978 12480000 */  mflo       $t1
    /* BF17C 800CE97C 0200001B */  blez       $t8, .L800CE988
    /* BF180 800CE980 02000C24 */   addiu     $t4, $zero, 0x2
    /* BF184 800CE984 F4036CA0 */  sb         $t4, 0x3F4($v1)
  .L800CE988:
    /* BF188 800CE988 08004C8D */  lw         $t4, 0x8($t2)
    /* BF18C 800CE98C 14004D8D */  lw         $t5, 0x14($t2)
    /* BF190 800CE990 20004E8D */  lw         $t6, 0x20($t2)
    /* BF194 800CE994 0500001F */  bgtz       $t8, .L800CE9AC
    /* BF198 800CE998 00000000 */   nop
    /* BF19C 800CE99C 24609801 */  and        $t4, $t4, $t8
    /* BF1A0 800CE9A0 2468B801 */  and        $t5, $t5, $t8
    /* BF1A4 800CE9A4 743A0308 */  j          .L800CE9D0
    /* BF1A8 800CE9A8 2470D801 */   and       $t6, $t6, $t8
  .L800CE9AC:
    /* BF1AC 800CE9AC 00FF0B3C */  lui        $t3, (0xFF000000 >> 16)
    /* BF1B0 800CE9B0 27C86001 */  not        $t9, $t3
    /* BF1B4 800CE9B4 24C83803 */  and        $t9, $t9, $t8
    /* BF1B8 800CE9B8 24608B01 */  and        $t4, $t4, $t3
    /* BF1BC 800CE9BC 25609901 */  or         $t4, $t4, $t9
    /* BF1C0 800CE9C0 2468AB01 */  and        $t5, $t5, $t3
    /* BF1C4 800CE9C4 2568B901 */  or         $t5, $t5, $t9
    /* BF1C8 800CE9C8 2470CB01 */  and        $t6, $t6, $t3
    /* BF1CC 800CE9CC 2570D901 */  or         $t6, $t6, $t9
  .L800CE9D0:
    /* BF1D0 800CE9D0 08004CAD */  sw         $t4, 0x8($t2)
    /* BF1D4 800CE9D4 14004DAD */  sw         $t5, 0x14($t2)
    /* BF1D8 800CE9D8 20004EAD */  sw         $t6, 0x20($t2)
    /* BF1DC 800CE9DC FFFF2925 */  addiu      $t1, $t1, -0x1
    /* BF1E0 800CE9E0 E9FF2015 */  bnez       $t1, .L800CE988
    /* BF1E4 800CE9E4 24004A25 */   addiu     $t2, $t2, 0x24
    /* BF1E8 800CE9E8 413A0308 */  j          .L800CE904
    /* BF1EC 800CE9EC 00000000 */   nop
  .L800CE9F0:
    /* BF1F0 800CE9F0 21506000 */  addu       $t2, $v1, $zero
    /* BF1F4 800CE9F4 12480000 */  mflo       $t1
    /* BF1F8 800CE9F8 00FF183C */  lui        $t8, (0xFF000000 >> 16)
    /* BF1FC 800CE9FC 18000F3C */  lui        $t7, (0x181818 >> 16)
    /* BF200 800CEA00 1818EF35 */  ori        $t7, $t7, (0x181818 & 0xFFFF)
  .L800CEA04:
    /* BF204 800CEA04 08004C8D */  lw         $t4, 0x8($t2)
    /* BF208 800CEA08 14004D8D */  lw         $t5, 0x14($t2)
    /* BF20C 800CEA0C 20004E8D */  lw         $t6, 0x20($t2)
    /* BF210 800CEA10 FF008B31 */  andi       $t3, $t4, 0xFF
    /* BF214 800CEA14 E8FF6B21 */  addi       $t3, $t3, -0x18 /* handwritten instruction */
    /* BF218 800CEA18 09006005 */  bltz       $t3, .L800CEA40
    /* BF21C 800CEA1C 24609801 */   and       $t4, $t4, $t8
    /* BF220 800CEA20 2468B801 */  and        $t5, $t5, $t8
    /* BF224 800CEA24 2470D801 */  and        $t6, $t6, $t8
    /* BF228 800CEA28 20608F01 */  add        $t4, $t4, $t7 /* handwritten instruction */
    /* BF22C 800CEA2C 2068AF01 */  add        $t5, $t5, $t7 /* handwritten instruction */
    /* BF230 800CEA30 2070CF01 */  add        $t6, $t6, $t7 /* handwritten instruction */
    /* BF234 800CEA34 08004CAD */  sw         $t4, 0x8($t2)
    /* BF238 800CEA38 14004DAD */  sw         $t5, 0x14($t2)
    /* BF23C 800CEA3C 20004EAD */  sw         $t6, 0x20($t2)
  .L800CEA40:
    /* BF240 800CEA40 FFFF2925 */  addiu      $t1, $t1, -0x1
    /* BF244 800CEA44 EFFF2015 */  bnez       $t1, .L800CEA04
    /* BF248 800CEA48 24004A25 */   addiu     $t2, $t2, 0x24
    /* BF24C 800CEA4C 433A0308 */  j          .L800CE90C
    /* BF250 800CEA50 00000000 */   nop
  .L800CEA54:
    /* BF254 800CEA54 6000B48F */  lw         $s4, 0x60($sp)
    /* BF258 800CEA58 801F1E3C */  lui        $fp, (0x1F8003A8 >> 16)
    /* BF25C 800CEA5C A803DE8F */  lw         $fp, (0x1F8003A8 & 0xFFFF)($fp)
    /* BF260 800CEA60 04009784 */  lh         $s7, 0x4($a0)
    /* BF264 800CEA64 0600C013 */  beqz       $fp, .L800CEA80
    /* BF268 800CEA68 FF071524 */   addiu     $s5, $zero, 0x7FF
    /* BF26C 800CEA6C FFFFD533 */  andi       $s5, $fp, 0xFFFF
    /* BF270 800CEA70 02F41E00 */  srl        $fp, $fp, 16
    /* BF274 800CEA74 0010A12A */  slti       $at, $s5, 0x1000
    /* BF278 800CEA78 20002010 */  beqz       $at, .L800CEAFC
    /* BF27C 800CEA7C 00000000 */   nop
  .L800CEA80:
    /* BF280 800CEA80 06008984 */  lh         $t1, 0x6($a0)
    /* BF284 800CEA84 21506000 */  addu       $t2, $v1, $zero
    /* BF288 800CEA88 21400000 */  addu       $t0, $zero, $zero
  .L800CEA8C:
    /* BF28C 800CEA8C 04004B8D */  lw         $t3, 0x4($t2)
    /* BF290 800CEA90 00000000 */  nop
    /* BF294 800CEA94 FFFF6B31 */  andi       $t3, $t3, 0xFFFF
    /* BF298 800CEA98 20606B01 */  add        $t4, $t3, $t3 /* handwritten instruction */
    /* BF29C 800CEA9C 20586C01 */  add        $t3, $t3, $t4 /* handwritten instruction */
    /* BF2A0 800CEAA0 82580B00 */  srl        $t3, $t3, 2
    /* BF2A4 800CEAA4 22587501 */  sub        $t3, $t3, $s5 /* handwritten instruction */
    /* BF2A8 800CEAA8 02000011 */  beqz       $t0, .L800CEAB4
    /* BF2AC 800CEAAC F4FF4821 */   addi      $t0, $t2, -0xC /* handwritten instruction */
    /* BF2B0 800CEAB0 080016E9 */  swc2       $22, 0x8($t0)
  .L800CEAB4:
    /* BF2B4 800CEAB4 21400000 */  addu       $t0, $zero, $zero
    /* BF2B8 800CEAB8 09006019 */  blez       $t3, .L800CEAE0
    /* BF2BC 800CEABC 0458CB03 */   sllv      $t3, $t3, $fp
    /* BF2C0 800CEAC0 01156129 */  slti       $at, $t3, 0x1501
    /* BF2C4 800CEAC4 06002010 */  beqz       $at, .L800CEAE0
    /* BF2C8 800CEAC8 00000000 */   nop
    /* BF2CC 800CEACC 080046C9 */  lwc2       $6, 0x8($t2)
    /* BF2D0 800CEAD0 00408B48 */  mtc2       $t3, $8 /* handwritten instruction */
    /* BF2D4 800CEAD4 01000824 */  addiu      $t0, $zero, 0x1
    /* BF2D8 800CEAD8 00000000 */  nop
    /* BF2DC 800CEADC 1000784A */  dpcs
  .L800CEAE0:
    /* BF2E0 800CEAE0 0C004A25 */  addiu      $t2, $t2, 0xC
    /* BF2E4 800CEAE4 FFFF2921 */  addi       $t1, $t1, -0x1 /* handwritten instruction */
    /* BF2E8 800CEAE8 E8FF2015 */  bnez       $t1, .L800CEA8C
    /* BF2EC 800CEAEC 00000000 */   nop
    /* BF2F0 800CEAF0 02000011 */  beqz       $t0, .L800CEAFC
    /* BF2F4 800CEAF4 F4FF4821 */   addi      $t0, $t2, -0xC /* handwritten instruction */
    /* BF2F8 800CEAF8 080016E9 */  swc2       $22, 0x8($t0)
  .L800CEAFC:
    /* BF2FC 800CEAFC 0000388E */  lw         $t8, 0x0($s1)
    /* BF300 800CEB00 0400298E */  lw         $t1, 0x4($s1)
    /* BF304 800CEB04 08002A8E */  lw         $t2, 0x8($s1)
    /* BF308 800CEB08 B00378AC */  sw         $t8, 0x3B0($v1)
    /* BF30C 800CEB0C B40369AC */  sw         $t1, 0x3B4($v1)
    /* BF310 800CEB10 B8036AAC */  sw         $t2, 0x3B8($v1)
    /* BF314 800CEB14 82450900 */  srl        $t0, $t1, 22
    /* BF318 800CEB18 FC030831 */  andi       $t0, $t0, 0x3FC
    /* BF31C 800CEB1C 824B0A00 */  srl        $t1, $t2, 14
    /* BF320 800CEB20 FC032931 */  andi       $t1, $t1, 0x3FC
    /* BF324 800CEB24 80C80A00 */  sll        $t9, $t2, 2
    /* BF328 800CEB28 FC033933 */  andi       $t9, $t9, 0x3FC
    /* BF32C 800CEB2C 82550A00 */  srl        $t2, $t2, 22
    /* BF330 800CEB30 FC034A31 */  andi       $t2, $t2, 0x3FC
    /* BF334 800CEB34 21400301 */  addu       $t0, $t0, $v1
    /* BF338 800CEB38 21482301 */  addu       $t1, $t1, $v1
    /* BF33C 800CEB3C 21504301 */  addu       $t2, $t2, $v1
    /* BF340 800CEB40 21C82303 */  addu       $t9, $t9, $v1
    /* BF344 800CEB44 04000C8D */  lw         $t4, 0x4($t0)
    /* BF348 800CEB48 04002D8D */  lw         $t5, 0x4($t1)
    /* BF34C 800CEB4C 04004E8D */  lw         $t6, 0x4($t2)
    /* BF350 800CEB50 02000107 */  bgez       $t8, .L800CEB5C
    /* BF354 800CEB54 01000F3C */   lui       $t7, (0x10000 >> 16)
    /* BF358 800CEB58 04002F8F */  lw         $t7, 0x4($t9)
  .L800CEB5C:
    /* BF35C 800CEB5C 21608D01 */  addu       $t4, $t4, $t5
    /* BF360 800CEB60 21608E01 */  addu       $t4, $t4, $t6
    /* BF364 800CEB64 21588F01 */  addu       $t3, $t4, $t7
    /* BF368 800CEB68 405B0B00 */  sll        $t3, $t3, 13
    /* BF36C 800CEB6C 54006005 */  bltz       $t3, .L800CECC0
    /* BF370 800CEB70 04000B8D */   lw        $t3, 0x4($t0)
    /* BF374 800CEB74 00000CC9 */  lwc2       $12, 0x0($t0)
    /* BF378 800CEB78 00002DC9 */  lwc2       $13, 0x0($t1)
    /* BF37C 800CEB7C 00004EC9 */  lwc2       $14, 0x0($t2)
    /* BF380 800CEB80 24586D01 */  and        $t3, $t3, $t5
    /* BF384 800CEB84 24586E01 */  and        $t3, $t3, $t6
    /* BF388 800CEB88 0600404B */  nclip
    /* BF38C 800CEB8C F50360A0 */  sb         $zero, 0x3F5($v1)
    /* BF390 800CEB90 FFFF8C31 */  andi       $t4, $t4, 0xFFFF
    /* BF394 800CEB94 F0FF0D3C */  lui        $t5, (0xFFF00000 >> 16)
    /* BF398 800CEB98 24586D01 */  and        $t3, $t3, $t5
    /* BF39C 800CEB9C F4036F80 */  lb         $t7, 0x3F4($v1)
    /* BF3A0 800CEBA0 00D08048 */  mtc2       $zero, $26 /* handwritten instruction */
    /* BF3A4 800CEBA4 08000D8D */  lw         $t5, 0x8($t0)
    /* BF3A8 800CEBA8 080035C9 */  lwc2       $21, 0x8($t1)
    /* BF3AC 800CEBAC 080056C9 */  lwc2       $22, 0x8($t2)
    /* BF3B0 800CEBB0 006A0D00 */  sll        $t5, $t5, 8
    /* BF3B4 800CEBB4 026A0D00 */  srl        $t5, $t5, 8
    /* BF3B8 800CEBB8 0034013C */  lui        $at, (0x34000000 >> 16)
    /* BF3BC 800CEBBC 2568A101 */  or         $t5, $t5, $at
    /* BF3C0 800CEBC0 007E0F00 */  sll        $t7, $t7, 24
    /* BF3C4 800CEBC4 2568AF01 */  or         $t5, $t5, $t7
    /* BF3C8 800CEBC8 00A08D48 */  mtc2       $t5, $20 /* handwritten instruction */
    /* BF3CC 800CEBCC 03006011 */  beqz       $t3, .L800CEBDC
    /* BF3D0 800CEBD0 01000D24 */   addiu     $t5, $zero, 0x1
    /* BF3D4 800CEBD4 1F3C0308 */  j          .L800CF07C
    /* BF3D8 800CEBD8 21680000 */   addu      $t5, $zero, $zero
  .L800CEBDC:
    /* BF3DC 800CEBDC 1100A001 */  mthi       $t5
    /* BF3E0 800CEBE0 38000013 */  beqz       $t8, .L800CECC4
    /* BF3E4 800CEBE4 FFFFF722 */   addi      $s7, $s7, -0x1 /* handwritten instruction */
    /* BF3E8 800CEBE8 82B00C00 */  srl        $s6, $t4, 2
    /* BF3EC 800CEBEC 2260D502 */  sub        $t4, $s6, $s5 /* handwritten instruction */
    /* BF3F0 800CEBF0 0400C013 */  beqz       $fp, .L800CEC04
    /* BF3F4 800CEBF4 0460CC03 */   sllv      $t4, $t4, $fp
    /* BF3F8 800CEBF8 01108129 */  slti       $at, $t4, 0x1001
    /* BF3FC 800CEBFC 31002010 */  beqz       $at, .L800CECC4
    /* BF400 800CEC00 00000000 */   nop
  .L800CEC04:
    /* BF404 800CEC04 00C00F48 */  mfc2       $t7, $24 /* handwritten instruction */
    /* BF408 800CEC08 FFFE0E3C */  lui        $t6, (0xFEFFFFFF >> 16)
    /* BF40C 800CEC0C 3D02E019 */  blez       $t7, .L800CF504
    /* BF410 800CEC10 FFFFCE35 */   ori       $t6, $t6, (0xFEFFFFFF & 0xFFFF)
    /* BF414 800CEC14 21600003 */  addu       $t4, $t8, $zero
    /* BF418 800CEC18 2A008012 */  beqz       $s4, .L800CECC4
    /* BF41C 800CEC1C 00000000 */   nop
    /* BF420 800CEC20 2800C012 */  beqz       $s6, .L800CECC4
    /* BF424 800CEC24 00000000 */   nop
    /* BF428 800CEC28 2B008005 */  bltz       $t4, .L800CECD8
    /* BF42C 800CEC2C 000C0C3C */   lui       $t4, (0xC000000 >> 16)
    /* BF430 800CEC30 F91FC12A */  slti       $at, $s6, 0x1FF9
    /* BF434 800CEC34 02002014 */  bnez       $at, .L800CEC40
    /* BF438 800CEC38 00000000 */   nop
    /* BF43C 800CEC3C F81F1624 */  addiu      $s6, $zero, 0x1FF8
  .L800CEC40:
    /* BF440 800CEC40 2000C012 */  beqz       $s6, .L800CECC4
    /* BF444 800CEC44 026C1800 */   srl       $t5, $t8, 16
    /* BF448 800CEC48 C007AD31 */  andi       $t5, $t5, 0x7C0
    /* BF44C 800CEC4C 3078AD35 */  ori        $t5, $t5, 0x7830
    /* BF450 800CEC50 006C0D00 */  sll        $t5, $t5, 16
    /* BF454 800CEC54 FFFF1833 */  andi       $t8, $t8, 0xFFFF
    /* BF458 800CEC58 25C00D03 */  or         $t8, $t8, $t5
    /* BF45C 800CEC5C 0009193C */  lui        $t9, (0x9000000 >> 16)
    /* BF460 800CEC60 FCFFCF32 */  andi       $t7, $s6, 0xFFFC
    /* BF464 800CEC64 2140F401 */  addu       $t0, $t7, $s4
    /* BF468 800CEC68 00000F8D */  lw         $t7, 0x0($t0)
    /* BF46C 800CEC6C 00000000 */  nop
    /* BF470 800CEC70 2578F901 */  or         $t7, $t7, $t9
    /* BF474 800CEC74 00006FAE */  sw         $t7, 0x0($s3)
    /* BF478 800CEC78 B4036D8C */  lw         $t5, 0x3B4($v1)
    /* BF47C 800CEC7C 00000000 */  nop
    /* BF480 800CEC80 2468AE01 */  and        $t5, $t5, $t6
    /* BF484 800CEC84 B8036E8C */  lw         $t6, 0x3B8($v1)
    /* BF488 800CEC88 040074EA */  swc2       $20, 0x4($s3)
    /* BF48C 800CEC8C 08006CEA */  swc2       $12, 0x8($s3)
    /* BF490 800CEC90 0C0078AE */  sw         $t8, 0xC($s3)
    /* BF494 800CEC94 100075EA */  swc2       $21, 0x10($s3)
    /* BF498 800CEC98 14006DEA */  swc2       $13, 0x14($s3)
    /* BF49C 800CEC9C 18006DAE */  sw         $t5, 0x18($s3)
    /* BF4A0 800CECA0 1C0076EA */  swc2       $22, 0x1C($s3)
    /* BF4A4 800CECA4 20006EEA */  swc2       $14, 0x20($s3)
    /* BF4A8 800CECA8 24006EAE */  sw         $t6, 0x24($s3)
    /* BF4AC 800CECAC 000013AD */  sw         $s3, 0x0($t0)
    /* BF4B0 800CECB0 28007326 */  addiu      $s3, $s3, 0x28
    /* BF4B4 800CECB4 11006002 */  mthi       $s3
    /* BF4B8 800CECB8 A63B0308 */  j          .L800CEE98
    /* BF4BC 800CECBC 030000A1 */   sb        $zero, 0x3($t0)
  .L800CECC0:
    /* BF4C0 800CECC0 FFFFF722 */  addi       $s7, $s7, -0x1 /* handwritten instruction */
  .L800CECC4:
    /* BF4C4 800CECC4 10003126 */  addiu      $s1, $s1, 0x10
    /* BF4C8 800CECC8 8CFFE01E */  bgtz       $s7, .L800CEAFC
    /* BF4CC 800CECCC 00000000 */   nop
    /* BF4D0 800CECD0 A8380308 */  j          .L800CE2A0
    /* BF4D4 800CECD4 00000000 */   nop
  .L800CECD8:
    /* BF4D8 800CECD8 04002F8F */  lw         $t7, 0x4($t9)
    /* BF4DC 800CECDC 026C1800 */  srl        $t5, $t8, 16
    /* BF4E0 800CECE0 FF7FAD31 */  andi       $t5, $t5, 0x7FFF
    /* BF4E4 800CECE4 F7FFA011 */  beqz       $t5, .L800CECC4
    /* BF4E8 800CECE8 C007AD31 */   andi      $t5, $t5, 0x7C0
    /* BF4EC 800CECEC 3078AD35 */  ori        $t5, $t5, 0x7830
    /* BF4F0 800CECF0 006C0D00 */  sll        $t5, $t5, 16
    /* BF4F4 800CECF4 FFFF1833 */  andi       $t8, $t8, 0xFFFF
    /* BF4F8 800CECF8 25C00D03 */  or         $t8, $t8, $t5
    /* BF4FC 800CECFC FFFFEF31 */  andi       $t7, $t7, 0xFFFF
    /* BF500 800CED00 82780F00 */  srl        $t7, $t7, 2
    /* BF504 800CED04 20B0CF02 */  add        $s6, $s6, $t7 /* handwritten instruction */
    /* BF508 800CED08 2078D602 */  add        $t7, $s6, $s6 /* handwritten instruction */
    /* BF50C 800CED0C 20B0CF02 */  add        $s6, $s6, $t7 /* handwritten instruction */
    /* BF510 800CED10 F7036F90 */  lbu        $t7, 0x3F7($v1)
    /* BF514 800CED14 82B01600 */  srl        $s6, $s6, 2
    /* BF518 800CED18 F0000124 */  addiu      $at, $zero, 0xF0
    /* BF51C 800CED1C 0200E115 */  bne        $t7, $at, .L800CED28
    /* BF520 800CED20 00000000 */   nop
    /* BF524 800CED24 FC1F1624 */  addiu      $s6, $zero, 0x1FFC
  .L800CED28:
    /* BF528 800CED28 F91FC12A */  slti       $at, $s6, 0x1FF9
    /* BF52C 800CED2C 02002014 */  bnez       $at, .L800CED38
    /* BF530 800CED30 00000000 */   nop
    /* BF534 800CED34 F81F1624 */  addiu      $s6, $zero, 0x1FF8
  .L800CED38:
    /* BF538 800CED38 E2FFC012 */  beqz       $s6, .L800CECC4
    /* BF53C 800CED3C FCFFCF32 */   andi      $t7, $s6, 0xFFFC
    /* BF540 800CED40 2140F401 */  addu       $t0, $t7, $s4
    /* BF544 800CED44 00000F8D */  lw         $t7, 0x0($t0)
    /* BF548 800CED48 B4036D8C */  lw         $t5, 0x3B4($v1)
    /* BF54C 800CED4C 2578EC01 */  or         $t7, $t7, $t4
    /* BF550 800CED50 00006FAE */  sw         $t7, 0x0($s3)
    /* BF554 800CED54 2468AE01 */  and        $t5, $t5, $t6
    /* BF558 800CED58 B8036E8C */  lw         $t6, 0x3B8($v1)
    /* BF55C 800CED5C 00A00B48 */  mfc2       $t3, $20 /* handwritten instruction */
    /* BF560 800CED60 00080F3C */  lui        $t7, (0x8000000 >> 16)
    /* BF564 800CED64 25586F01 */  or         $t3, $t3, $t7
    /* BF568 800CED68 04006BAE */  sw         $t3, 0x4($s3)
    /* BF56C 800CED6C 08006CEA */  swc2       $12, 0x8($s3)
    /* BF570 800CED70 0008CF31 */  andi       $t7, $t6, 0x800
    /* BF574 800CED74 0200E011 */  beqz       $t7, .L800CED80
    /* BF578 800CED78 1F000F24 */   addiu     $t7, $zero, 0x1F
    /* BF57C 800CED7C 0F000F24 */  addiu      $t7, $zero, 0xF
  .L800CED80:
    /* BF580 800CED80 0002CB31 */  andi       $t3, $t6, 0x200
    /* BF584 800CED84 25006015 */  bnez       $t3, .L800CEE1C
    /* BF588 800CED88 0C0078AE */   sw        $t8, 0xC($s3)
    /* BF58C 800CED8C 100075EA */  swc2       $21, 0x10($s3)
    /* BF590 800CED90 14006DEA */  swc2       $13, 0x14($s3)
    /* BF594 800CED94 FFFF1833 */  andi       $t8, $t8, 0xFFFF
    /* BF598 800CED98 20580F03 */  add        $t3, $t8, $t7 /* handwritten instruction */
    /* BF59C 800CED9C 026C0D00 */  srl        $t5, $t5, 16
    /* BF5A0 800CEDA0 006C0D00 */  sll        $t5, $t5, 16
    /* BF5A4 800CEDA4 2568AB01 */  or         $t5, $t5, $t3
    /* BF5A8 800CEDA8 18006DAE */  sw         $t5, 0x18($s3)
    /* BF5AC 800CEDAC 1C0076EA */  swc2       $22, 0x1C($s3)
    /* BF5B0 800CEDB0 20006EEA */  swc2       $14, 0x20($s3)
    /* BF5B4 800CEDB4 0001CB31 */  andi       $t3, $t6, 0x100
    /* BF5B8 800CEDB8 0C006015 */  bnez       $t3, .L800CEDEC
    /* BF5BC 800CEDBC 003F0B23 */   addi      $t3, $t8, 0x3F00 /* handwritten instruction */
    /* BF5C0 800CEDC0 24006BAE */  sw         $t3, 0x24($s3)
    /* BF5C4 800CEDC4 08002E8F */  lw         $t6, 0x8($t9)
    /* BF5C8 800CEDC8 0000218F */  lw         $at, 0x0($t9)
    /* BF5CC 800CEDCC 28006EAE */  sw         $t6, 0x28($s3)
    /* BF5D0 800CEDD0 2C0061AE */  sw         $at, 0x2C($s3)
    /* BF5D4 800CEDD4 20586F01 */  add        $t3, $t3, $t7 /* handwritten instruction */
    /* BF5D8 800CEDD8 30006BAE */  sw         $t3, 0x30($s3)
    /* BF5DC 800CEDDC 000013AD */  sw         $s3, 0x0($t0)
    /* BF5E0 800CEDE0 34007326 */  addiu      $s3, $s3, 0x34
    /* BF5E4 800CEDE4 A83B0308 */  j          .L800CEEA0
    /* BF5E8 800CEDE8 030000A1 */   sb        $zero, 0x3($t0)
  .L800CEDEC:
    /* BF5EC 800CEDEC 001F0B23 */  addi       $t3, $t8, 0x1F00 /* handwritten instruction */
    /* BF5F0 800CEDF0 24006BAE */  sw         $t3, 0x24($s3)
    /* BF5F4 800CEDF4 08002E8F */  lw         $t6, 0x8($t9)
    /* BF5F8 800CEDF8 0000218F */  lw         $at, 0x0($t9)
    /* BF5FC 800CEDFC 28006EAE */  sw         $t6, 0x28($s3)
    /* BF600 800CEE00 2C0061AE */  sw         $at, 0x2C($s3)
    /* BF604 800CEE04 20586F01 */  add        $t3, $t3, $t7 /* handwritten instruction */
  .L800CEE08:
    /* BF608 800CEE08 30006BAE */  sw         $t3, 0x30($s3)
    /* BF60C 800CEE0C 000013AD */  sw         $s3, 0x0($t0)
    /* BF610 800CEE10 34007326 */  addiu      $s3, $s3, 0x34
    /* BF614 800CEE14 A83B0308 */  j          .L800CEEA0
    /* BF618 800CEE18 030000A1 */   sb        $zero, 0x3($t0)
  .L800CEE1C:
    /* BF61C 800CEE1C 20580F03 */  add        $t3, $t8, $t7 /* handwritten instruction */
    /* BF620 800CEE20 0C006BAE */  sw         $t3, 0xC($s3)
    /* BF624 800CEE24 100075EA */  swc2       $21, 0x10($s3)
    /* BF628 800CEE28 14006DEA */  swc2       $13, 0x14($s3)
    /* BF62C 800CEE2C FFFF1833 */  andi       $t8, $t8, 0xFFFF
    /* BF630 800CEE30 026C0D00 */  srl        $t5, $t5, 16
    /* BF634 800CEE34 006C0D00 */  sll        $t5, $t5, 16
    /* BF638 800CEE38 2568B801 */  or         $t5, $t5, $t8
    /* BF63C 800CEE3C 18006DAE */  sw         $t5, 0x18($s3)
    /* BF640 800CEE40 1C0076EA */  swc2       $22, 0x1C($s3)
    /* BF644 800CEE44 20006EEA */  swc2       $14, 0x20($s3)
    /* BF648 800CEE48 0001CB31 */  andi       $t3, $t6, 0x100
    /* BF64C 800CEE4C 09006015 */  bnez       $t3, .L800CEE74
    /* BF650 800CEE50 003F0B23 */   addi      $t3, $t8, 0x3F00 /* handwritten instruction */
    /* BF654 800CEE54 20586F01 */  add        $t3, $t3, $t7 /* handwritten instruction */
    /* BF658 800CEE58 24006BAE */  sw         $t3, 0x24($s3)
    /* BF65C 800CEE5C 08002E8F */  lw         $t6, 0x8($t9)
    /* BF660 800CEE60 00002B8F */  lw         $t3, 0x0($t9)
    /* BF664 800CEE64 28006EAE */  sw         $t6, 0x28($s3)
    /* BF668 800CEE68 2C006BAE */  sw         $t3, 0x2C($s3)
    /* BF66C 800CEE6C 823B0308 */  j          .L800CEE08
    /* BF670 800CEE70 003F0B23 */   addi      $t3, $t8, 0x3F00 /* handwritten instruction */
  .L800CEE74:
    /* BF674 800CEE74 001F0B23 */  addi       $t3, $t8, 0x1F00 /* handwritten instruction */
    /* BF678 800CEE78 20586F01 */  add        $t3, $t3, $t7 /* handwritten instruction */
    /* BF67C 800CEE7C 24006BAE */  sw         $t3, 0x24($s3)
    /* BF680 800CEE80 08002E8F */  lw         $t6, 0x8($t9)
    /* BF684 800CEE84 00002B8F */  lw         $t3, 0x0($t9)
    /* BF688 800CEE88 28006EAE */  sw         $t6, 0x28($s3)
    /* BF68C 800CEE8C 2C006BAE */  sw         $t3, 0x2C($s3)
    /* BF690 800CEE90 823B0308 */  j          .L800CEE08
    /* BF694 800CEE94 001F0B23 */   addi      $t3, $t8, 0x1F00 /* handwritten instruction */
  .L800CEE98:
    /* BF698 800CEE98 A93B0308 */  j          .L800CEEA4
    /* BF69C 800CEE9C 21C80000 */   addu      $t9, $zero, $zero
  .L800CEEA0:
    /* BF6A0 800CEEA0 11000000 */  mthi       $zero
  .L800CEEA4:
    /* BF6A4 800CEEA4 B2036E84 */  lh         $t6, 0x3B2($v1)
    /* BF6A8 800CEEA8 F8037884 */  lh         $t8, 0x3F8($v1)
    /* BF6AC 800CEEAC 0010C831 */  andi       $t0, $t6, 0x1000
    /* BF6B0 800CEEB0 84FF0015 */  bnez       $t0, .L800CECC4
    /* BF6B4 800CEEB4 00000000 */   nop
    /* BF6B8 800CEEB8 F5036880 */  lb         $t0, 0x3F5($v1)
    /* BF6BC 800CEEBC 00000000 */  nop
    /* BF6C0 800CEEC0 03000011 */  beqz       $t0, .L800CEED0
    /* BF6C4 800CEEC4 00000000 */   nop
    /* BF6C8 800CEEC8 B53B0308 */  j          .L800CEED4
    /* BF6CC 800CEECC 40C01800 */   sll       $t8, $t8, 1
  .L800CEED0:
    /* BF6D0 800CEED0 0020C831 */  andi       $t0, $t6, 0x2000
  .L800CEED4:
    /* BF6D4 800CEED4 00308848 */  mtc2       $t0, $6 /* handwritten instruction */
    /* BF6D8 800CEED8 02000011 */  beqz       $t0, .L800CEEE4
    /* BF6DC 800CEEDC 00000000 */   nop
    /* BF6E0 800CEEE0 40C01800 */  sll        $t8, $t8, 1
  .L800CEEE4:
    /* BF6E4 800CEEE4 02002013 */  beqz       $t9, .L800CEEF0
    /* BF6E8 800CEEE8 F0036F8C */   lw        $t7, 0x3F0($v1)
    /* BF6EC 800CEEEC 00002B8F */  lw         $t3, 0x0($t9)
  .L800CEEF0:
    /* BF6F0 800CEEF0 74FFC012 */  beqz       $s6, .L800CECC4
    /* BF6F4 800CEEF4 00000000 */   nop
    /* BF6F8 800CEEF8 2A08F301 */  slt        $at, $t7, $s3
    /* BF6FC 800CEEFC B5012014 */  bnez       $at, .L800CF5D4
    /* BF700 800CEF00 00000000 */   nop
    /* BF704 800CEF04 2A081603 */  slt        $at, $t8, $s6
    /* BF708 800CEF08 6EFF2014 */  bnez       $at, .L800CECC4
    /* BF70C 800CEF0C 00000000 */   nop
    /* BF710 800CEF10 10780000 */  mfhi       $t7
    /* BF714 800CEF14 7A3D030C */  jal        func_800CF5E8
    /* BF718 800CEF18 00000000 */   nop
    /* BF71C 800CEF1C 05004014 */  bnez       $v0, .L800CEF34
    /* BF720 800CEF20 03000724 */   addiu     $a3, $zero, 0x3
    /* BF724 800CEF24 00300E48 */  mfc2       $t6, $6 /* handwritten instruction */
    /* BF728 800CEF28 00000000 */  nop
    /* BF72C 800CEF2C 65FFC011 */  beqz       $t6, .L800CECC4
    /* BF730 800CEF30 01000724 */   addiu     $a3, $zero, 0x1
  .L800CEF34:
    /* BF734 800CEF34 21206002 */  addu       $a0, $s3, $zero
    /* BF738 800CEF38 0200E011 */  beqz       $t7, .L800CEF44
    /* BF73C 800CEF3C CCFF8420 */   addi      $a0, $a0, -0x34 /* handwritten instruction */
    /* BF740 800CEF40 0C008420 */  addi       $a0, $a0, 0xC /* handwritten instruction */
  .L800CEF44:
    /* BF744 800CEF44 B0FFC822 */  addi       $t0, $s6, -0x50 /* handwritten instruction */
    /* BF748 800CEF48 1300001D */  bgtz       $t0, .L800CEF98
    /* BF74C 800CEF4C F6036880 */   lb        $t0, 0x3F6($v1)
    /* BF750 800CEF50 0200E015 */  bnez       $t7, .L800CEF5C
    /* BF754 800CEF54 21580000 */   addu      $t3, $zero, $zero
    /* BF758 800CEF58 00002B8F */  lw         $t3, 0x0($t9)
  .L800CEF5C:
    /* BF75C 800CEF5C 0E000011 */  beqz       $t0, .L800CEF98
    /* BF760 800CEF60 00000000 */   nop
    /* BF764 800CEF64 00600848 */  mfc2       $t0, $12 /* handwritten instruction */
    /* BF768 800CEF68 00680948 */  mfc2       $t1, $13 /* handwritten instruction */
    /* BF76C 800CEF6C 00700A48 */  mfc2       $t2, $14 /* handwritten instruction */
    /* BF770 800CEF70 26600B01 */  xor        $t4, $t0, $t3
    /* BF774 800CEF74 00808C31 */  andi       $t4, $t4, 0x8000
    /* BF778 800CEF78 52FF8015 */  bnez       $t4, .L800CECC4
    /* BF77C 800CEF7C 26600901 */   xor       $t4, $t0, $t1
    /* BF780 800CEF80 00808C31 */  andi       $t4, $t4, 0x8000
    /* BF784 800CEF84 4FFF8015 */  bnez       $t4, .L800CECC4
    /* BF788 800CEF88 26600A01 */   xor       $t4, $t0, $t2
    /* BF78C 800CEF8C 00808C31 */  andi       $t4, $t4, 0x8000
    /* BF790 800CEF90 4CFF8015 */  bnez       $t4, .L800CECC4
    /* BF794 800CEF94 00000000 */   nop
  .L800CEF98:
    /* BF798 800CEF98 1180083C */  lui        $t0, %hi(gSubdivideCount)
    /* BF79C 800CEF9C 6802088D */  lw         $t0, %lo(gSubdivideCount)($t0)
    /* BF7A0 800CEFA0 12800B3C */  lui        $t3, %hi(gSubdividePolys)
    /* BF7A4 800CEFA4 987F6B25 */  addiu      $t3, $t3, %lo(gSubdividePolys)
    /* BF7A8 800CEFA8 11800D3C */  lui        $t5, %hi(gSectorOffset)
    /* BF7AC 800CEFAC B1FEAD81 */  lb         $t5, %lo(gSectorOffset)($t5)
    /* BF7B0 800CEFB0 40000129 */  slti       $at, $t0, 0x40
    /* BF7B4 800CEFB4 43FF2010 */  beqz       $at, .L800CECC4
    /* BF7B8 800CEFB8 00510800 */   sll       $t2, $t0, 4
    /* BF7BC 800CEFBC 20586A01 */  add        $t3, $t3, $t2 /* handwritten instruction */
    /* BF7C0 800CEFC0 2060B601 */  add        $t4, $t5, $s6 /* handwritten instruction */
    /* BF7C4 800CEFC4 21B0A001 */  addu       $s6, $t5, $zero
    /* BF7C8 800CEFC8 00540C00 */  sll        $t2, $t4, 16
    /* BF7CC 800CEFCC 2538EA00 */  or         $a3, $a3, $t2
    /* BF7D0 800CEFD0 01000825 */  addiu      $t0, $t0, 0x1
    /* BF7D4 800CEFD4 1180013C */  lui        $at, %hi(gSubdivideCount)
    /* BF7D8 800CEFD8 680228AC */  sw         $t0, %lo(gSubdivideCount)($at)
    /* BF7DC 800CEFDC 000064AD */  sw         $a0, 0x0($t3)
    /* BF7E0 800CEFE0 040067AD */  sw         $a3, 0x4($t3)
    /* BF7E4 800CEFE4 F5036880 */  lb         $t0, 0x3F5($v1)
    /* BF7E8 800CEFE8 B003788C */  lw         $t8, 0x3B0($v1)
    /* BF7EC 800CEFEC 35FF0011 */  beqz       $t0, .L800CECC4
    /* BF7F0 800CEFF0 080060AD */   sw        $zero, 0x8($t3)
    /* BF7F4 800CEFF4 B403698C */  lw         $t1, 0x3B4($v1)
    /* BF7F8 800CEFF8 B8036A8C */  lw         $t2, 0x3B8($v1)
    /* BF7FC 800CEFFC 82450900 */  srl        $t0, $t1, 22
    /* BF800 800CF000 FC030831 */  andi       $t0, $t0, 0x3FC
    /* BF804 800CF004 824B0A00 */  srl        $t1, $t2, 14
    /* BF808 800CF008 FC032931 */  andi       $t1, $t1, 0x3FC
    /* BF80C 800CF00C 80C80A00 */  sll        $t9, $t2, 2
    /* BF810 800CF010 FC033933 */  andi       $t9, $t9, 0x3FC
    /* BF814 800CF014 82550A00 */  srl        $t2, $t2, 22
    /* BF818 800CF018 FC034A31 */  andi       $t2, $t2, 0x3FC
    /* BF81C 800CF01C 21400301 */  addu       $t0, $t0, $v1
    /* BF820 800CF020 21482301 */  addu       $t1, $t1, $v1
    /* BF824 800CF024 21504301 */  addu       $t2, $t2, $v1
    /* BF828 800CF028 21C82303 */  addu       $t9, $t9, $v1
    /* BF82C 800CF02C 04000C8D */  lw         $t4, 0x4($t0)
    /* BF830 800CF030 04002D8D */  lw         $t5, 0x4($t1)
    /* BF834 800CF034 04004E8D */  lw         $t6, 0x4($t2)
    /* BF838 800CF038 02000107 */  bgez       $t8, .L800CF044
    /* BF83C 800CF03C 21780000 */   addu      $t7, $zero, $zero
    /* BF840 800CF040 04002F8F */  lw         $t7, 0x4($t9)
  .L800CF044:
    /* BF844 800CF044 FFFF8C31 */  andi       $t4, $t4, 0xFFFF
    /* BF848 800CF048 20609601 */  add        $t4, $t4, $s6 /* handwritten instruction */
    /* BF84C 800CF04C 08006CA5 */  sh         $t4, 0x8($t3)
    /* BF850 800CF050 FFFFAD31 */  andi       $t5, $t5, 0xFFFF
    /* BF854 800CF054 2068B601 */  add        $t5, $t5, $s6 /* handwritten instruction */
    /* BF858 800CF058 0A006DA5 */  sh         $t5, 0xA($t3)
    /* BF85C 800CF05C FFFFCE31 */  andi       $t6, $t6, 0xFFFF
    /* BF860 800CF060 2070D601 */  add        $t6, $t6, $s6 /* handwritten instruction */
    /* BF864 800CF064 0C006EA5 */  sh         $t6, 0xC($t3)
    /* BF868 800CF068 FFFFEF31 */  andi       $t7, $t7, 0xFFFF
    /* BF86C 800CF06C 2078F601 */  add        $t7, $t7, $s6 /* handwritten instruction */
    /* BF870 800CF070 0E006FA5 */  sh         $t7, 0xE($t3)
    /* BF874 800CF074 313B0308 */  j          .L800CECC4
    /* BF878 800CF078 00000000 */   nop
  .L800CF07C:
    /* BF87C 800CF07C 801F013C */  lui        $at, (0x1F8003A4 >> 16)
    /* BF880 800CF080 A40339AC */  sw         $t9, (0x1F8003A4 & 0xFFFF)($at)
    /* BF884 800CF084 00C88C48 */  mtc2       $t4, $25 /* handwritten instruction */
    /* BF888 800CF088 11800C3C */  lui        $t4, %hi(gFineCollideXZ)
    /* BF88C 800CF08C 14FE8C8D */  lw         $t4, %lo(gFineCollideXZ)($t4)
  .L800CF090:
    /* BF890 800CF090 00F08B48 */  mtc2       $t3, $30 /* handwritten instruction */
    /* BF894 800CF094 00000000 */  nop
    /* BF898 800CF098 00000000 */  nop
    /* BF89C 800CF09C 00F80248 */  mfc2       $v0, $31 /* handwritten instruction */
    /* BF8A0 800CF0A0 00800E3C */  lui        $t6, (0x80000000 >> 16)
    /* BF8A4 800CF0A4 06704E00 */  srlv       $t6, $t6, $v0
    /* BF8A8 800CF0A8 2770C001 */  not        $t6, $t6
    /* BF8AC 800CF0AC 24586E01 */  and        $t3, $t3, $t6
    /* BF8B0 800CF0B0 00D88B48 */  mtc2       $t3, $27 /* handwritten instruction */
    /* BF8B4 800CF0B4 FFFF4220 */  addi       $v0, $v0, -0x1 /* handwritten instruction */
    /* BF8B8 800CF0B8 00110200 */  sll        $v0, $v0, 4
    /* BF8BC 800CF0BC 20104300 */  add        $v0, $v0, $v1 /* handwritten instruction */
    /* BF8C0 800CF0C0 0A001104 */  bal        func_800CF0EC /* handwritten instruction */
    /* BF8C4 800CF0C4 C003428C */   lw        $v0, 0x3C0($v0)
    /* BF8C8 800CF0C8 00D80B48 */  mfc2       $t3, $27 /* handwritten instruction */
    /* BF8CC 800CF0CC 00000000 */  nop
    /* BF8D0 800CF0D0 03006011 */  beqz       $t3, .L800CF0E0
    /* BF8D4 800CF0D4 00000000 */   nop
    /* BF8D8 800CF0D8 243C0308 */  j          .L800CF090
    /* BF8DC 800CF0DC 00000000 */   nop
  .L800CF0E0:
    /* BF8E0 800CF0E0 00C80C48 */  mfc2       $t4, $25 /* handwritten instruction */
    /* BF8E4 800CF0E4 F73A0308 */  j          .L800CEBDC
    /* BF8E8 800CF0E8 00000000 */   nop
endlabel EGSDisplaySortSector

/* Handwritten function */

glabel func_800CF0EC
    /* BF8EC 800CF0EC 0C002E8E */  lw         $t6, 0xC($s1)
    /* BF8F0 800CF0F0 08004D8C */  lw         $t5, 0x8($v0)
    /* BF8F4 800CF0F4 0B01C011 */  beqz       $t6, .L800CF524
    /* BF8F8 800CF0F8 FFFF0B3C */   lui       $t3, (0xFFFF0000 >> 16)
    /* BF8FC 800CF0FC 0901A011 */  beqz       $t5, .L800CF524
    /* BF900 800CF100 10004D84 */   lh        $t5, 0x10($v0)
    /* BF904 800CF104 14004E84 */  lh         $t6, 0x14($v0)
    /* BF908 800CF108 12004F84 */  lh         $t7, 0x12($v0)
    /* BF90C 800CF10C 13000000 */  mtlo       $zero
    /* BF910 800CF110 0B000B81 */  lb         $t3, 0xB($t0)
    /* BF914 800CF114 00000000 */  nop
    /* BF918 800CF118 C0580B00 */  sll        $t3, $t3, 3
    /* BF91C 800CF11C 21587201 */  addu       $t3, $t3, $s2
    /* BF920 800CF120 00007885 */  lh         $t8, 0x0($t3)
    /* BF924 800CF124 04007985 */  lh         $t9, 0x4($t3)
    /* BF928 800CF128 22C00D03 */  sub        $t8, $t8, $t5 /* handwritten instruction */
    /* BF92C 800CF12C 02000107 */  bgez       $t8, .L800CF138
    /* BF930 800CF130 22C82E03 */   sub       $t9, $t9, $t6 /* handwritten instruction */
    /* BF934 800CF134 22C01800 */  neg        $t8, $t8 /* handwritten instruction */
  .L800CF138:
    /* BF938 800CF138 22C00C03 */  sub        $t8, $t8, $t4 /* handwritten instruction */
    /* BF93C 800CF13C 0E00001F */  bgtz       $t8, .L800CF178
    /* BF940 800CF140 02007885 */   lh        $t8, 0x2($t3)
    /* BF944 800CF144 02002107 */  bgez       $t9, .L800CF150
    /* BF948 800CF148 22C00F03 */   sub       $t8, $t8, $t7 /* handwritten instruction */
    /* BF94C 800CF14C 22C81900 */  neg        $t9, $t9 /* handwritten instruction */
  .L800CF150:
    /* BF950 800CF150 22C82C03 */  sub        $t9, $t9, $t4 /* handwritten instruction */
    /* BF954 800CF154 0800201F */  bgtz       $t9, .L800CF178
    /* BF958 800CF158 00000000 */   nop
    /* BF95C 800CF15C 02000107 */  bgez       $t8, .L800CF168
    /* BF960 800CF160 00000000 */   nop
    /* BF964 800CF164 22C01800 */  neg        $t8, $t8 /* handwritten instruction */
  .L800CF168:
    /* BF968 800CF168 22C00C03 */  sub        $t8, $t8, $t4 /* handwritten instruction */
    /* BF96C 800CF16C 6100001B */  blez       $t8, .L800CF2F4
    /* BF970 800CF170 01001924 */   addiu     $t9, $zero, 0x1
    /* BF974 800CF174 13002003 */  mtlo       $t9
  .L800CF178:
    /* BF978 800CF178 00000000 */  nop
    /* BF97C 800CF17C 0B002B81 */  lb         $t3, 0xB($t1)
    /* BF980 800CF180 00000000 */  nop
    /* BF984 800CF184 C0580B00 */  sll        $t3, $t3, 3
    /* BF988 800CF188 21587201 */  addu       $t3, $t3, $s2
    /* BF98C 800CF18C 00007885 */  lh         $t8, 0x0($t3)
    /* BF990 800CF190 04007985 */  lh         $t9, 0x4($t3)
    /* BF994 800CF194 22C00D03 */  sub        $t8, $t8, $t5 /* handwritten instruction */
    /* BF998 800CF198 02000107 */  bgez       $t8, .L800CF1A4
    /* BF99C 800CF19C 22C82E03 */   sub       $t9, $t9, $t6 /* handwritten instruction */
    /* BF9A0 800CF1A0 22C01800 */  neg        $t8, $t8 /* handwritten instruction */
  .L800CF1A4:
    /* BF9A4 800CF1A4 22C00C03 */  sub        $t8, $t8, $t4 /* handwritten instruction */
    /* BF9A8 800CF1A8 0E00001F */  bgtz       $t8, .L800CF1E4
    /* BF9AC 800CF1AC 02007885 */   lh        $t8, 0x2($t3)
    /* BF9B0 800CF1B0 02002107 */  bgez       $t9, .L800CF1BC
    /* BF9B4 800CF1B4 22C00F03 */   sub       $t8, $t8, $t7 /* handwritten instruction */
    /* BF9B8 800CF1B8 22C81900 */  neg        $t9, $t9 /* handwritten instruction */
  .L800CF1BC:
    /* BF9BC 800CF1BC 22C82C03 */  sub        $t9, $t9, $t4 /* handwritten instruction */
    /* BF9C0 800CF1C0 0800201F */  bgtz       $t9, .L800CF1E4
    /* BF9C4 800CF1C4 00000000 */   nop
    /* BF9C8 800CF1C8 02000107 */  bgez       $t8, .L800CF1D4
    /* BF9CC 800CF1CC 00000000 */   nop
    /* BF9D0 800CF1D0 22C01800 */  neg        $t8, $t8 /* handwritten instruction */
  .L800CF1D4:
    /* BF9D4 800CF1D4 22C00C03 */  sub        $t8, $t8, $t4 /* handwritten instruction */
    /* BF9D8 800CF1D8 4600001B */  blez       $t8, .L800CF2F4
    /* BF9DC 800CF1DC 01001924 */   addiu     $t9, $zero, 0x1
    /* BF9E0 800CF1E0 13002003 */  mtlo       $t9
  .L800CF1E4:
    /* BF9E4 800CF1E4 00000000 */  nop
    /* BF9E8 800CF1E8 0B004B81 */  lb         $t3, 0xB($t2)
    /* BF9EC 800CF1EC 00000000 */  nop
    /* BF9F0 800CF1F0 C0580B00 */  sll        $t3, $t3, 3
    /* BF9F4 800CF1F4 21587201 */  addu       $t3, $t3, $s2
    /* BF9F8 800CF1F8 00007885 */  lh         $t8, 0x0($t3)
    /* BF9FC 800CF1FC 04007985 */  lh         $t9, 0x4($t3)
    /* BFA00 800CF200 22C00D03 */  sub        $t8, $t8, $t5 /* handwritten instruction */
    /* BFA04 800CF204 02000107 */  bgez       $t8, .L800CF210
    /* BFA08 800CF208 22C82E03 */   sub       $t9, $t9, $t6 /* handwritten instruction */
    /* BFA0C 800CF20C 22C01800 */  neg        $t8, $t8 /* handwritten instruction */
  .L800CF210:
    /* BFA10 800CF210 22C00C03 */  sub        $t8, $t8, $t4 /* handwritten instruction */
    /* BFA14 800CF214 0E00001F */  bgtz       $t8, .L800CF250
    /* BFA18 800CF218 02007885 */   lh        $t8, 0x2($t3)
    /* BFA1C 800CF21C 02002107 */  bgez       $t9, .L800CF228
    /* BFA20 800CF220 22C00F03 */   sub       $t8, $t8, $t7 /* handwritten instruction */
    /* BFA24 800CF224 22C81900 */  neg        $t9, $t9 /* handwritten instruction */
  .L800CF228:
    /* BFA28 800CF228 22C82C03 */  sub        $t9, $t9, $t4 /* handwritten instruction */
    /* BFA2C 800CF22C 0800201F */  bgtz       $t9, .L800CF250
    /* BFA30 800CF230 00000000 */   nop
    /* BFA34 800CF234 02000107 */  bgez       $t8, .L800CF240
    /* BFA38 800CF238 00000000 */   nop
    /* BFA3C 800CF23C 22C01800 */  neg        $t8, $t8 /* handwritten instruction */
  .L800CF240:
    /* BFA40 800CF240 22C00C03 */  sub        $t8, $t8, $t4 /* handwritten instruction */
    /* BFA44 800CF244 2B00001B */  blez       $t8, .L800CF2F4
    /* BFA48 800CF248 01001924 */   addiu     $t9, $zero, 0x1
    /* BFA4C 800CF24C 13002003 */  mtlo       $t9
  .L800CF250:
    /* BFA50 800CF250 00000000 */  nop
    /* BFA54 800CF254 B0036B8C */  lw         $t3, 0x3B0($v1)
    /* BFA58 800CF258 00000000 */  nop
    /* BFA5C 800CF25C 2000601D */  bgtz       $t3, .L800CF2E0
    /* BFA60 800CF260 B8036B8C */   lw        $t3, 0x3B8($v1)
    /* BFA64 800CF264 00000000 */  nop
    /* BFA68 800CF268 FF006B31 */  andi       $t3, $t3, 0xFF
    /* BFA6C 800CF26C 80580B00 */  sll        $t3, $t3, 2
    /* BFA70 800CF270 21586301 */  addu       $t3, $t3, $v1
    /* BFA74 800CF274 0B006B81 */  lb         $t3, 0xB($t3)
    /* BFA78 800CF278 00000000 */  nop
    /* BFA7C 800CF27C C0580B00 */  sll        $t3, $t3, 3
    /* BFA80 800CF280 21587201 */  addu       $t3, $t3, $s2
    /* BFA84 800CF284 00007885 */  lh         $t8, 0x0($t3)
    /* BFA88 800CF288 04007985 */  lh         $t9, 0x4($t3)
    /* BFA8C 800CF28C 22C00D03 */  sub        $t8, $t8, $t5 /* handwritten instruction */
    /* BFA90 800CF290 02000107 */  bgez       $t8, .L800CF29C
    /* BFA94 800CF294 22C82E03 */   sub       $t9, $t9, $t6 /* handwritten instruction */
    /* BFA98 800CF298 22C01800 */  neg        $t8, $t8 /* handwritten instruction */
  .L800CF29C:
    /* BFA9C 800CF29C 22C00C03 */  sub        $t8, $t8, $t4 /* handwritten instruction */
    /* BFAA0 800CF2A0 0E00001F */  bgtz       $t8, .L800CF2DC
    /* BFAA4 800CF2A4 02007885 */   lh        $t8, 0x2($t3)
    /* BFAA8 800CF2A8 02002107 */  bgez       $t9, .L800CF2B4
    /* BFAAC 800CF2AC 22C00F03 */   sub       $t8, $t8, $t7 /* handwritten instruction */
    /* BFAB0 800CF2B0 22C81900 */  neg        $t9, $t9 /* handwritten instruction */
  .L800CF2B4:
    /* BFAB4 800CF2B4 22C82C03 */  sub        $t9, $t9, $t4 /* handwritten instruction */
    /* BFAB8 800CF2B8 0800201F */  bgtz       $t9, .L800CF2DC
    /* BFABC 800CF2BC 00000000 */   nop
    /* BFAC0 800CF2C0 02000107 */  bgez       $t8, .L800CF2CC
    /* BFAC4 800CF2C4 00000000 */   nop
    /* BFAC8 800CF2C8 22C01800 */  neg        $t8, $t8 /* handwritten instruction */
  .L800CF2CC:
    /* BFACC 800CF2CC 22C00C03 */  sub        $t8, $t8, $t4 /* handwritten instruction */
    /* BFAD0 800CF2D0 0800001B */  blez       $t8, .L800CF2F4
    /* BFAD4 800CF2D4 01001924 */   addiu     $t9, $zero, 0x1
    /* BFAD8 800CF2D8 13002003 */  mtlo       $t9
  .L800CF2DC:
    /* BFADC 800CF2DC 00000000 */  nop
  .L800CF2E0:
    /* BFAE0 800CF2E0 12580000 */  mflo       $t3
    /* BFAE4 800CF2E4 8F006011 */  beqz       $t3, .L800CF524
    /* BFAE8 800CF2E8 FFFF0B3C */   lui       $t3, (0xFFFF0000 >> 16)
    /* BFAEC 800CF2EC BE3C0308 */  j          .L800CF2F8
    /* BFAF0 800CF2F0 00000000 */   nop
  .L800CF2F4:
    /* BFAF4 800CF2F4 13000000 */  mtlo       $zero
  .L800CF2F8:
    /* BFAF8 800CF2F8 04000B85 */  lh         $t3, 0x4($t0)
    /* BFAFC 800CF2FC 04002E85 */  lh         $t6, 0x4($t1)
    /* BFB00 800CF300 04004F85 */  lh         $t7, 0x4($t2)
    /* BFB04 800CF304 21686001 */  addu       $t5, $t3, $zero
    /* BFB08 800CF308 2A08CB01 */  slt        $at, $t6, $t3
    /* BFB0C 800CF30C 02002014 */  bnez       $at, .L800CF318
    /* BFB10 800CF310 00000000 */   nop
    /* BFB14 800CF314 2158C001 */  addu       $t3, $t6, $zero
  .L800CF318:
    /* BFB18 800CF318 2A08AE01 */  slt        $at, $t5, $t6
    /* BFB1C 800CF31C 02002014 */  bnez       $at, .L800CF328
    /* BFB20 800CF320 00000000 */   nop
    /* BFB24 800CF324 2168C001 */  addu       $t5, $t6, $zero
  .L800CF328:
    /* BFB28 800CF328 2A08EB01 */  slt        $at, $t7, $t3
    /* BFB2C 800CF32C 02002014 */  bnez       $at, .L800CF338
    /* BFB30 800CF330 00000000 */   nop
    /* BFB34 800CF334 2158E001 */  addu       $t3, $t7, $zero
  .L800CF338:
    /* BFB38 800CF338 2A08AF01 */  slt        $at, $t5, $t7
    /* BFB3C 800CF33C 02002014 */  bnez       $at, .L800CF348
    /* BFB40 800CF340 00000000 */   nop
    /* BFB44 800CF344 2168E001 */  addu       $t5, $t7, $zero
  .L800CF348:
    /* BFB48 800CF348 FA036E84 */  lh         $t6, 0x3FA($v1)
    /* BFB4C 800CF34C 0C006B21 */  addi       $t3, $t3, 0xC /* handwritten instruction */
    /* BFB50 800CF350 2A086E01 */  slt        $at, $t3, $t6
    /* BFB54 800CF354 05002014 */  bnez       $at, .L800CF36C
    /* BFB58 800CF358 F4FFAD21 */   addi      $t5, $t5, -0xC /* handwritten instruction */
    /* BFB5C 800CF35C 2A08CD01 */  slt        $at, $t6, $t5
    /* BFB60 800CF360 02002014 */  bnez       $at, .L800CF36C
    /* BFB64 800CF364 01000E24 */   addiu     $t6, $zero, 0x1
    /* BFB68 800CF368 F5036EA0 */  sb         $t6, 0x3F5($v1)
  .L800CF36C:
    /* BFB6C 800CF36C 11800E3C */  lui        $t6, %hi(gColorCollisionFaces)
    /* BFB70 800CF370 0CFECE8D */  lw         $t6, %lo(gColorCollisionFaces)($t6)
    /* BFB74 800CF374 00340B3C */  lui        $t3, (0x34000000 >> 16)
    /* BFB78 800CF378 0600C011 */  beqz       $t6, .L800CF394
    /* BFB7C 800CF37C 80721100 */   sll       $t6, $s1, 10
    /* BFB80 800CF380 02720E00 */  srl        $t6, $t6, 8
    /* BFB84 800CF384 25586E01 */  or         $t3, $t3, $t6
    /* BFB88 800CF388 00A08B48 */  mtc2       $t3, $20 /* handwritten instruction */
    /* BFB8C 800CF38C 00A88B48 */  mtc2       $t3, $21 /* handwritten instruction */
    /* BFB90 800CF390 00B08B48 */  mtc2       $t3, $22 /* handwritten instruction */
  .L800CF394:
    /* BFB94 800CF394 08004D8C */  lw         $t5, 0x8($v0)
    /* BFB98 800CF398 11800F3C */  lui        $t7, %hi(gFaceCache)
    /* BFB9C 800CF39C 24FEEF8D */  lw         $t7, %lo(gFaceCache)($t7)
    /* BFBA0 800CF3A0 2800AE25 */  addiu      $t6, $t5, 0x28
    /* BFBA4 800CF3A4 5F00E011 */  beqz       $t7, .L800CF524
    /* BFBA8 800CF3A8 0000CB8D */   lw        $t3, 0x0($t6)
    /* BFBAC 800CF3AC 0400ED8D */  lw         $t5, 0x4($t7)
    /* BFBB0 800CF3B0 0000CFAD */  sw         $t7, 0x0($t6)
    /* BFBB4 800CF3B4 1180013C */  lui        $at, %hi(gFaceCache)
    /* BFBB8 800CF3B8 24FE2DAC */  sw         $t5, %lo(gFaceCache)($at)
    /* BFBBC 800CF3BC 0400EBAD */  sw         $t3, 0x4($t7)
    /* BFBC0 800CF3C0 B0036E8C */  lw         $t6, 0x3B0($v1)
    /* BFBC4 800CF3C4 00000000 */  nop
    /* BFBC8 800CF3C8 3000C005 */  bltz       $t6, .L800CF48C
    /* BFBCC 800CF3CC 04000E24 */   addiu     $t6, $zero, 0x4
    /* BFBD0 800CF3D0 03000E24 */  addiu      $t6, $zero, 0x3
    /* BFBD4 800CF3D4 0800EEAD */  sw         $t6, 0x8($t7)
    /* BFBD8 800CF3D8 0B000B81 */  lb         $t3, 0xB($t0)
    /* BFBDC 800CF3DC 00000000 */  nop
    /* BFBE0 800CF3E0 C0580B00 */  sll        $t3, $t3, 3
    /* BFBE4 800CF3E4 0B002D81 */  lb         $t5, 0xB($t1)
    /* BFBE8 800CF3E8 00000000 */  nop
    /* BFBEC 800CF3EC C0680D00 */  sll        $t5, $t5, 3
    /* BFBF0 800CF3F0 21704B02 */  addu       $t6, $s2, $t3
    /* BFBF4 800CF3F4 1C00EEAD */  sw         $t6, 0x1C($t7)
    /* BFBF8 800CF3F8 0B004B81 */  lb         $t3, 0xB($t2)
    /* BFBFC 800CF3FC 00000000 */  nop
    /* BFC00 800CF400 C0580B00 */  sll        $t3, $t3, 3
    /* BFC04 800CF404 21704D02 */  addu       $t6, $s2, $t5
    /* BFC08 800CF408 2000EEAD */  sw         $t6, 0x20($t7)
    /* BFC0C 800CF40C 21704B02 */  addu       $t6, $s2, $t3
    /* BFC10 800CF410 2400EEAD */  sw         $t6, 0x24($t7)
    /* BFC14 800CF414 0F002E22 */  addi       $t6, $s1, 0xF /* handwritten instruction */
    /* BFC18 800CF418 0C00EEAD */  sw         $t6, 0xC($t7)
    /* BFC1C 800CF41C 01000D24 */  addiu      $t5, $zero, 0x1
  .L800CF420:
    /* BFC20 800CF420 1400EE25 */  addiu      $t6, $t7, 0x14
    /* BFC24 800CF424 1000EEAD */  sw         $t6, 0x10($t7)
    /* BFC28 800CF428 0C002E8E */  lw         $t6, 0xC($s1)
    /* BFC2C 800CF42C 00000000 */  nop
    /* BFC30 800CF430 005E0E00 */  sll        $t3, $t6, 24
    /* BFC34 800CF434 835C0B00 */  sra        $t3, $t3, 18
    /* BFC38 800CF438 1400EBA5 */  sh         $t3, 0x14($t7)
    /* BFC3C 800CF43C 00FFCB31 */  andi       $t3, $t6, 0xFF00
    /* BFC40 800CF440 005C0B00 */  sll        $t3, $t3, 16
    /* BFC44 800CF444 835C0B00 */  sra        $t3, $t3, 18
    /* BFC48 800CF448 1600EBA5 */  sh         $t3, 0x16($t7)
    /* BFC4C 800CF44C 00720E00 */  sll        $t6, $t6, 8
    /* BFC50 800CF450 83740E00 */  sra        $t6, $t6, 18
    /* BFC54 800CF454 C0FFCE31 */  andi       $t6, $t6, 0xFFC0
    /* BFC58 800CF458 1800EEA5 */  sh         $t6, 0x18($t7)
    /* BFC5C 800CF45C 12700000 */  mflo       $t6
    /* BFC60 800CF460 1A00EEA5 */  sh         $t6, 0x1A($t7)
    /* BFC64 800CF464 08004E8C */  lw         $t6, 0x8($v0)
    /* BFC68 800CF468 AC036B8C */  lw         $t3, 0x3AC($v1)
    /* BFC6C 800CF46C 1400CE85 */  lh         $t6, 0x14($t6)
    /* BFC70 800CF470 21586D01 */  addu       $t3, $t3, $t5
    /* BFC74 800CF474 0300C011 */  beqz       $t6, .L800CF484
    /* BFC78 800CF478 00000000 */   nop
    /* BFC7C 800CF47C AC036BAC */  sw         $t3, 0x3AC($v1)
    /* BFC80 800CF480 00D08D48 */  mtc2       $t5, $26 /* handwritten instruction */
  .L800CF484:
    /* BFC84 800CF484 493D0308 */  j          .L800CF524
    /* BFC88 800CF488 21580000 */   addu      $t3, $zero, $zero
  .L800CF48C:
    /* BFC8C 800CF48C 0800EEAD */  sw         $t6, 0x8($t7)
    /* BFC90 800CF490 0B000B81 */  lb         $t3, 0xB($t0)
    /* BFC94 800CF494 00000000 */  nop
    /* BFC98 800CF498 C0580B00 */  sll        $t3, $t3, 3
    /* BFC9C 800CF49C 0B002D81 */  lb         $t5, 0xB($t1)
    /* BFCA0 800CF4A0 00000000 */  nop
    /* BFCA4 800CF4A4 C0680D00 */  sll        $t5, $t5, 3
    /* BFCA8 800CF4A8 21704B02 */  addu       $t6, $s2, $t3
    /* BFCAC 800CF4AC 1C00EEAD */  sw         $t6, 0x1C($t7)
    /* BFCB0 800CF4B0 0B004B81 */  lb         $t3, 0xB($t2)
    /* BFCB4 800CF4B4 00000000 */  nop
    /* BFCB8 800CF4B8 C0580B00 */  sll        $t3, $t3, 3
    /* BFCBC 800CF4BC 21704D02 */  addu       $t6, $s2, $t5
    /* BFCC0 800CF4C0 2000EEAD */  sw         $t6, 0x20($t7)
    /* BFCC4 800CF4C4 21704B02 */  addu       $t6, $s2, $t3
    /* BFCC8 800CF4C8 2800EEAD */  sw         $t6, 0x28($t7)
    /* BFCCC 800CF4CC B8036D8C */  lw         $t5, 0x3B8($v1)
    /* BFCD0 800CF4D0 21704B02 */  addu       $t6, $s2, $t3
    /* BFCD4 800CF4D4 FF00AD31 */  andi       $t5, $t5, 0xFF
    /* BFCD8 800CF4D8 80680D00 */  sll        $t5, $t5, 2
    /* BFCDC 800CF4DC 2168A301 */  addu       $t5, $t5, $v1
    /* BFCE0 800CF4E0 0B00AD81 */  lb         $t5, 0xB($t5)
    /* BFCE4 800CF4E4 00000000 */  nop
    /* BFCE8 800CF4E8 C0680D00 */  sll        $t5, $t5, 3
    /* BFCEC 800CF4EC 21704D02 */  addu       $t6, $s2, $t5
    /* BFCF0 800CF4F0 2400EEAD */  sw         $t6, 0x24($t7)
    /* BFCF4 800CF4F4 04002E22 */  addi       $t6, $s1, 0x4 /* handwritten instruction */
    /* BFCF8 800CF4F8 02000D24 */  addiu      $t5, $zero, 0x2
    /* BFCFC 800CF4FC 083D0308 */  j          .L800CF420
    /* BFD00 800CF500 0C00EEAD */   sw        $t6, 0xC($t7)
  .L800CF504:
    /* BFD04 800CF504 00D00E48 */  mfc2       $t6, $26 /* handwritten instruction */
    /* BFD08 800CF508 AC036B8C */  lw         $t3, 0x3AC($v1)
    /* BFD0C 800CF50C EDFDC011 */  beqz       $t6, .L800CECC4
    /* BFD10 800CF510 00000000 */   nop
    /* BFD14 800CF514 EBFD6011 */  beqz       $t3, .L800CECC4
    /* BFD18 800CF518 FFFF6B25 */   addiu     $t3, $t3, -0x1
    /* BFD1C 800CF51C 313B0308 */  j          .L800CECC4
    /* BFD20 800CF520 AC036BAC */   sw        $t3, 0x3AC($v1)
  .L800CF524:
    /* BFD24 800CF524 801F193C */  lui        $t9, (0x1F8003A4 >> 16)
    /* BFD28 800CF528 A403398F */  lw         $t9, (0x1F8003A4 & 0xFFFF)($t9)
    /* BFD2C 800CF52C 0800E003 */  jr         $ra
    /* BFD30 800CF530 0000388E */   lw        $t8, 0x0($s1)
  .L800CF534:
    /* BFD34 800CF534 21100000 */  addu       $v0, $zero, $zero
    /* BFD38 800CF538 4C00A88F */  lw         $t0, 0x4C($sp)
    /* BFD3C 800CF53C 1180093C */  lui        $t1, %hi(gSectorsCollidedArray)
    /* BFD40 800CF540 E8FD298D */  lw         $t1, %lo(gSectorsCollidedArray)($t1)
    /* BFD44 800CF544 02000A85 */  lh         $t2, 0x2($t0)
    /* BFD48 800CF548 09002011 */  beqz       $t1, .L800CF570
    /* BFD4C 800CF54C 20482A01 */   add       $t1, $t1, $t2 /* handwritten instruction */
    /* BFD50 800CF550 07004005 */  bltz       $t2, .L800CF570
    /* BFD54 800CF554 00000000 */   nop
    /* BFD58 800CF558 801F083C */  lui        $t0, (0x1F8003AC >> 16)
    /* BFD5C 800CF55C AC03088D */  lw         $t0, (0x1F8003AC & 0xFFFF)($t0)
    /* BFD60 800CF560 00000000 */  nop
    /* BFD64 800CF564 02000005 */  bltz       $t0, .L800CF570
    /* BFD68 800CF568 00000000 */   nop
    /* BFD6C 800CF56C 000028A1 */  sb         $t0, 0x0($t1)
  .L800CF570:
    /* BFD70 800CF570 1380013C */  lui        $at, %hi(GsOUT_PACKET_P)
    /* BFD74 800CF574 E8C833AC */  sw         $s3, %lo(GsOUT_PACKET_P)($at)
    /* BFD78 800CF578 3C00BE8F */  lw         $fp, 0x3C($sp)
    /* BFD7C 800CF57C 3800BF8F */  lw         $ra, 0x38($sp)
    /* BFD80 800CF580 3400B08F */  lw         $s0, 0x34($sp)
    /* BFD84 800CF584 3000B78F */  lw         $s7, 0x30($sp)
    /* BFD88 800CF588 2C00B68F */  lw         $s6, 0x2C($sp)
    /* BFD8C 800CF58C 2800B58F */  lw         $s5, 0x28($sp)
    /* BFD90 800CF590 2400B48F */  lw         $s4, 0x24($sp)
    /* BFD94 800CF594 2000B38F */  lw         $s3, 0x20($sp)
    /* BFD98 800CF598 1C00B28F */  lw         $s2, 0x1C($sp)
    /* BFD9C 800CF59C 1800B18F */  lw         $s1, 0x18($sp)
    /* BFDA0 800CF5A0 6C00BD27 */  addiu      $sp, $sp, 0x6C
    /* BFDA4 800CF5A4 0800E003 */  jr         $ra
    /* BFDA8 800CF5A8 00000000 */   nop
    /* BFDAC 800CF5AC F0036C8C */  lw         $t4, 0x3F0($v1)
    /* BFDB0 800CF5B0 04000824 */  addiu      $t0, $zero, 0x4
    /* BFDB4 800CF5B4 0440E800 */  sllv       $t0, $t0, $a3
    /* BFDB8 800CF5B8 C0080800 */  sll        $at, $t0, 3
    /* BFDBC 800CF5BC 40410800 */  sll        $t0, $t0, 5
    /* BFDC0 800CF5C0 20400101 */  add        $t0, $t0, $at /* handwritten instruction */
    /* BFDC4 800CF5C4 20401301 */  add        $t0, $t0, $s3 /* handwritten instruction */
    /* BFDC8 800CF5C8 2A088801 */  slt        $at, $t4, $t0
    /* BFDCC 800CF5CC 01002014 */  bnez       $at, .L800CF5D4
    /* BFDD0 800CF5D0 00000000 */   nop
  .L800CF5D4:
    /* BFDD4 800CF5D4 01000824 */  addiu      $t0, $zero, 0x1
    /* BFDD8 800CF5D8 1180013C */  lui        $at, %hi(gPacketAreaFull)
    /* BFDDC 800CF5DC F4FD28AC */  sw         $t0, %lo(gPacketAreaFull)($at)
    /* BFDE0 800CF5E0 4D3D0308 */  j          .L800CF534
    /* BFDE4 800CF5E4 00000000 */   nop
endlabel func_800CF0EC

/* Handwritten function */

glabel func_800CF5E8
    /* BFDE8 800CF5E8 00600848 */  mfc2       $t0, $12 /* handwritten instruction */
    /* BFDEC 800CF5EC 00680948 */  mfc2       $t1, $13 /* handwritten instruction */
    /* BFDF0 800CF5F0 00700A48 */  mfc2       $t2, $14 /* handwritten instruction */
    /* BFDF4 800CF5F4 21C06001 */  addu       $t8, $t3, $zero
    /* BFDF8 800CF5F8 03440800 */  sra        $t0, $t0, 16
    /* BFDFC 800CF5FC 034C0900 */  sra        $t1, $t1, 16
    /* BFE00 800CF600 03540A00 */  sra        $t2, $t2, 16
    /* BFE04 800CF604 035C0B00 */  sra        $t3, $t3, 16
    /* BFE08 800CF608 21600001 */  addu       $t4, $t0, $zero
    /* BFE0C 800CF60C 21680001 */  addu       $t5, $t0, $zero
    /* BFE10 800CF610 2A082C01 */  slt        $at, $t1, $t4
    /* BFE14 800CF614 02002014 */  bnez       $at, .L800CF620
    /* BFE18 800CF618 00000000 */   nop
    /* BFE1C 800CF61C 21602001 */  addu       $t4, $t1, $zero
  .L800CF620:
    /* BFE20 800CF620 2A08A901 */  slt        $at, $t5, $t1
    /* BFE24 800CF624 02002014 */  bnez       $at, .L800CF630
    /* BFE28 800CF628 00000000 */   nop
    /* BFE2C 800CF62C 21682001 */  addu       $t5, $t1, $zero
  .L800CF630:
    /* BFE30 800CF630 2A084C01 */  slt        $at, $t2, $t4
    /* BFE34 800CF634 02002014 */  bnez       $at, .L800CF640
    /* BFE38 800CF638 00000000 */   nop
    /* BFE3C 800CF63C 21604001 */  addu       $t4, $t2, $zero
  .L800CF640:
    /* BFE40 800CF640 2A08AA01 */  slt        $at, $t5, $t2
    /* BFE44 800CF644 02002014 */  bnez       $at, .L800CF650
    /* BFE48 800CF648 00000000 */   nop
    /* BFE4C 800CF64C 21684001 */  addu       $t5, $t2, $zero
  .L800CF650:
    /* BFE50 800CF650 0900E015 */  bnez       $t7, .L800CF678
    /* BFE54 800CF654 00000000 */   nop
    /* BFE58 800CF658 2A086C01 */  slt        $at, $t3, $t4
    /* BFE5C 800CF65C 02002014 */  bnez       $at, .L800CF668
    /* BFE60 800CF660 00000000 */   nop
    /* BFE64 800CF664 21606001 */  addu       $t4, $t3, $zero
  .L800CF668:
    /* BFE68 800CF668 2A08AB01 */  slt        $at, $t5, $t3
    /* BFE6C 800CF66C 02002014 */  bnez       $at, .L800CF678
    /* BFE70 800CF670 00000000 */   nop
    /* BFE74 800CF674 21686001 */  addu       $t5, $t3, $zero
  .L800CF678:
    /* BFE78 800CF678 88FFAE21 */  addi       $t6, $t5, -0x78 /* handwritten instruction */
    /* BFE7C 800CF67C 3A00C01D */  bgtz       $t6, .L800CF768
    /* BFE80 800CF680 78008E21 */   addi      $t6, $t4, 0x78 /* handwritten instruction */
    /* BFE84 800CF684 3800C005 */  bltz       $t6, .L800CF768
    /* BFE88 800CF688 00000000 */   nop
    /* BFE8C 800CF68C 22608D01 */  sub        $t4, $t4, $t5 /* handwritten instruction */
    /* BFE90 800CF690 F5018129 */  slti       $at, $t4, 0x1F5
    /* BFE94 800CF694 36002010 */  beqz       $at, .L800CF770
    /* BFE98 800CF698 00000000 */   nop
    /* BFE9C 800CF69C 00600848 */  mfc2       $t0, $12 /* handwritten instruction */
    /* BFEA0 800CF6A0 00680948 */  mfc2       $t1, $13 /* handwritten instruction */
    /* BFEA4 800CF6A4 00700A48 */  mfc2       $t2, $14 /* handwritten instruction */
    /* BFEA8 800CF6A8 0200E015 */  bnez       $t7, .L800CF6B4
    /* BFEAC 800CF6AC 00000000 */   nop
    /* BFEB0 800CF6B0 21580003 */  addu       $t3, $t8, $zero
  .L800CF6B4:
    /* BFEB4 800CF6B4 00440800 */  sll        $t0, $t0, 16
    /* BFEB8 800CF6B8 03440800 */  sra        $t0, $t0, 16
    /* BFEBC 800CF6BC 004C0900 */  sll        $t1, $t1, 16
    /* BFEC0 800CF6C0 034C0900 */  sra        $t1, $t1, 16
    /* BFEC4 800CF6C4 00540A00 */  sll        $t2, $t2, 16
    /* BFEC8 800CF6C8 03540A00 */  sra        $t2, $t2, 16
    /* BFECC 800CF6CC 005C0B00 */  sll        $t3, $t3, 16
    /* BFED0 800CF6D0 035C0B00 */  sra        $t3, $t3, 16
    /* BFED4 800CF6D4 21600001 */  addu       $t4, $t0, $zero
    /* BFED8 800CF6D8 21680001 */  addu       $t5, $t0, $zero
    /* BFEDC 800CF6DC 2A082C01 */  slt        $at, $t1, $t4
    /* BFEE0 800CF6E0 02002014 */  bnez       $at, .L800CF6EC
    /* BFEE4 800CF6E4 00000000 */   nop
    /* BFEE8 800CF6E8 21602001 */  addu       $t4, $t1, $zero
  .L800CF6EC:
    /* BFEEC 800CF6EC 2A08A901 */  slt        $at, $t5, $t1
    /* BFEF0 800CF6F0 02002014 */  bnez       $at, .L800CF6FC
    /* BFEF4 800CF6F4 00000000 */   nop
    /* BFEF8 800CF6F8 21682001 */  addu       $t5, $t1, $zero
  .L800CF6FC:
    /* BFEFC 800CF6FC 2A084C01 */  slt        $at, $t2, $t4
    /* BFF00 800CF700 02002014 */  bnez       $at, .L800CF70C
    /* BFF04 800CF704 00000000 */   nop
    /* BFF08 800CF708 21604001 */  addu       $t4, $t2, $zero
  .L800CF70C:
    /* BFF0C 800CF70C 2A08AA01 */  slt        $at, $t5, $t2
    /* BFF10 800CF710 02002014 */  bnez       $at, .L800CF71C
    /* BFF14 800CF714 00000000 */   nop
    /* BFF18 800CF718 21684001 */  addu       $t5, $t2, $zero
  .L800CF71C:
    /* BFF1C 800CF71C 0900E015 */  bnez       $t7, .L800CF744
    /* BFF20 800CF720 00000000 */   nop
    /* BFF24 800CF724 2A086C01 */  slt        $at, $t3, $t4
    /* BFF28 800CF728 02002014 */  bnez       $at, .L800CF734
    /* BFF2C 800CF72C 00000000 */   nop
    /* BFF30 800CF730 21606001 */  addu       $t4, $t3, $zero
  .L800CF734:
    /* BFF34 800CF734 2A08AB01 */  slt        $at, $t5, $t3
    /* BFF38 800CF738 02002014 */  bnez       $at, .L800CF744
    /* BFF3C 800CF73C 00000000 */   nop
    /* BFF40 800CF740 21686001 */  addu       $t5, $t3, $zero
  .L800CF744:
    /* BFF44 800CF744 40FFAE21 */  addi       $t6, $t5, -0xC0 /* handwritten instruction */
    /* BFF48 800CF748 0700C01D */  bgtz       $t6, .L800CF768
    /* BFF4C 800CF74C C0008E21 */   addi      $t6, $t4, 0xC0 /* handwritten instruction */
    /* BFF50 800CF750 0500C005 */  bltz       $t6, .L800CF768
    /* BFF54 800CF754 00000000 */   nop
    /* BFF58 800CF758 22608D01 */  sub        $t4, $t4, $t5 /* handwritten instruction */
    /* BFF5C 800CF75C 85038129 */  slti       $at, $t4, 0x385
    /* BFF60 800CF760 03002010 */  beqz       $at, .L800CF770
    /* BFF64 800CF764 00000000 */   nop
  .L800CF768:
    /* BFF68 800CF768 0800E003 */  jr         $ra
    /* BFF6C 800CF76C 21100000 */   addu      $v0, $zero, $zero
  .L800CF770:
    /* BFF70 800CF770 0800E003 */  jr         $ra
    /* BFF74 800CF774 01000224 */   addiu     $v0, $zero, 0x1
endlabel func_800CF5E8
    /* BFF78 800CF778 00000000 */  nop
    /* BFF7C 800CF77C 00000000 */  nop

/* Handwritten function */

glabel EGSDisplaySubdivideEMDPoly
    /* BFF80 800CF780 DCFFBD27 */  addiu      $sp, $sp, -0x24
    /* BFF84 800CF784 1400BFAF */  sw         $ra, 0x14($sp)
    /* BFF88 800CF788 1800B3AF */  sw         $s3, 0x18($sp)
    /* BFF8C 800CF78C 1C00B4AF */  sw         $s4, 0x1C($sp)
    /* BFF90 800CF790 2000B6AF */  sw         $s6, 0x20($sp)
    /* BFF94 800CF794 00008A8C */  lw         $t2, 0x0($a0)
    /* BFF98 800CF798 04008B8C */  lw         $t3, 0x4($a0)
    /* BFF9C 800CF79C 21A0A000 */  addu       $s4, $a1, $zero
    /* BFFA0 800CF7A0 02B40B00 */  srl        $s6, $t3, 16
    /* BFFA4 800CF7A4 1380133C */  lui        $s3, %hi(GsOUT_PACKET_P)
    /* BFFA8 800CF7A8 E8C8738E */  lw         $s3, %lo(GsOUT_PACKET_P)($s3)
    /* BFFAC 800CF7AC FFFF6731 */  andi       $a3, $t3, 0xFFFF
    /* BFFB0 800CF7B0 801F0C3C */  lui        $t4, (0x1F8003F0 >> 16)
    /* BFFB4 800CF7B4 F0038C8D */  lw         $t4, (0x1F8003F0 & 0xFFFF)($t4)
    /* BFFB8 800CF7B8 04000824 */  addiu      $t0, $zero, 0x4
    /* BFFBC 800CF7BC 0440E800 */  sllv       $t0, $t0, $a3
    /* BFFC0 800CF7C0 C0480800 */  sll        $t1, $t0, 3
    /* BFFC4 800CF7C4 40410800 */  sll        $t0, $t0, 5
    /* BFFC8 800CF7C8 20400901 */  add        $t0, $t0, $t1 /* handwritten instruction */
    /* BFFCC 800CF7CC 20401301 */  add        $t0, $t0, $s3 /* handwritten instruction */
    /* BFFD0 800CF7D0 2A088801 */  slt        $at, $t4, $t0
    /* BFFD4 800CF7D4 45002014 */  bnez       $at, .L800CF8EC
    /* BFFD8 800CF7D8 00000000 */   nop
    /* BFFDC 800CF7DC 801F183C */  lui        $t8, (0x1F800010 >> 16)
    /* BFFE0 800CF7E0 10001837 */  ori        $t8, $t8, (0x1F800010 & 0xFFFF)
    /* BFFE4 800CF7E4 000016AF */  sw         $s6, 0x0($t8)
    /* BFFE8 800CF7E8 040016AF */  sw         $s6, 0x4($t8)
    /* BFFEC 800CF7EC 080016AF */  sw         $s6, 0x8($t8)
    /* BFFF0 800CF7F0 0C0016AF */  sw         $s6, 0xC($t8)
    /* BFFF4 800CF7F4 0800888C */  lw         $t0, 0x8($a0)
    /* BFFF8 800CF7F8 21288000 */  addu       $a1, $a0, $zero
    /* BFFFC 800CF7FC 2F000011 */  beqz       $t0, .L800CF8BC
    /* C0000 800CF800 21204001 */   addu      $a0, $t2, $zero
    /* C0004 800CF804 024C0800 */  srl        $t1, $t0, 16
    /* C0008 800CF808 FFFF0831 */  andi       $t0, $t0, 0xFFFF
    /* C000C 800CF80C 0C00AA84 */  lh         $t2, 0xC($a1)
    /* C0010 800CF810 0E00AB84 */  lh         $t3, 0xE($a1)
    /* C0014 800CF814 20600901 */  add        $t4, $t0, $t1 /* handwritten instruction */
    /* C0018 800CF818 42600C00 */  srl        $t4, $t4, 1
    /* C001C 800CF81C 20680A01 */  add        $t5, $t0, $t2 /* handwritten instruction */
    /* C0020 800CF820 42680D00 */  srl        $t5, $t5, 1
    /* C0024 800CF824 20702B01 */  add        $t6, $t1, $t3 /* handwritten instruction */
    /* C0028 800CF828 42700E00 */  srl        $t6, $t6, 1
    /* C002C 800CF82C 20784B01 */  add        $t7, $t2, $t3 /* handwritten instruction */
    /* C0030 800CF830 42780F00 */  srl        $t7, $t7, 1
    /* C0034 800CF834 20C08D01 */  add        $t8, $t4, $t5 /* handwritten instruction */
    /* C0038 800CF838 20C00E03 */  add        $t8, $t8, $t6 /* handwritten instruction */
    /* C003C 800CF83C 20C00F03 */  add        $t8, $t8, $t7 /* handwritten instruction */
    /* C0040 800CF840 82C01800 */  srl        $t8, $t8, 2
    /* C0044 800CF844 20C80C01 */  add        $t9, $t0, $t4 /* handwritten instruction */
    /* C0048 800CF848 20C82A03 */  add        $t9, $t9, $t2 /* handwritten instruction */
    /* C004C 800CF84C 20C83803 */  add        $t9, $t9, $t8 /* handwritten instruction */
    /* C0050 800CF850 20083903 */  add        $at, $t9, $t9 /* handwritten instruction */
    /* C0054 800CF854 20C82103 */  add        $t9, $t9, $at /* handwritten instruction */
    /* C0058 800CF858 02411900 */  srl        $t0, $t9, 4
    /* C005C 800CF85C 20C88901 */  add        $t9, $t4, $t1 /* handwritten instruction */
    /* C0060 800CF860 20C82E03 */  add        $t9, $t9, $t6 /* handwritten instruction */
    /* C0064 800CF864 20C83803 */  add        $t9, $t9, $t8 /* handwritten instruction */
    /* C0068 800CF868 20083903 */  add        $at, $t9, $t9 /* handwritten instruction */
    /* C006C 800CF86C 20C82103 */  add        $t9, $t9, $at /* handwritten instruction */
    /* C0070 800CF870 02491900 */  srl        $t1, $t9, 4
    /* C0074 800CF874 20C84F01 */  add        $t9, $t2, $t7 /* handwritten instruction */
    /* C0078 800CF878 20C82D03 */  add        $t9, $t9, $t5 /* handwritten instruction */
    /* C007C 800CF87C 20C83803 */  add        $t9, $t9, $t8 /* handwritten instruction */
    /* C0080 800CF880 20083903 */  add        $at, $t9, $t9 /* handwritten instruction */
    /* C0084 800CF884 20C82103 */  add        $t9, $t9, $at /* handwritten instruction */
    /* C0088 800CF888 02511900 */  srl        $t2, $t9, 4
    /* C008C 800CF88C 20C8EB01 */  add        $t9, $t7, $t3 /* handwritten instruction */
    /* C0090 800CF890 20C82E03 */  add        $t9, $t9, $t6 /* handwritten instruction */
    /* C0094 800CF894 20C83803 */  add        $t9, $t9, $t8 /* handwritten instruction */
    /* C0098 800CF898 20083903 */  add        $at, $t9, $t9 /* handwritten instruction */
    /* C009C 800CF89C 20C82103 */  add        $t9, $t9, $at /* handwritten instruction */
    /* C00A0 800CF8A0 02591900 */  srl        $t3, $t9, 4
    /* C00A4 800CF8A4 801F183C */  lui        $t8, (0x1F800010 >> 16)
    /* C00A8 800CF8A8 10001837 */  ori        $t8, $t8, (0x1F800010 & 0xFFFF)
    /* C00AC 800CF8AC 000008AF */  sw         $t0, 0x0($t8)
    /* C00B0 800CF8B0 040009AF */  sw         $t1, 0x4($t8)
    /* C00B4 800CF8B4 08000AAF */  sw         $t2, 0x8($t8)
    /* C00B8 800CF8B8 0C000BAF */  sw         $t3, 0xC($t8)
  .L800CF8BC:
    /* C00BC 800CF8BC 403E030C */  jal        iegsSubdivideH4
    /* C00C0 800CF8C0 00000000 */   nop
    /* C00C4 800CF8C4 1380013C */  lui        $at, %hi(GsOUT_PACKET_P)
    /* C00C8 800CF8C8 E8C833AC */  sw         $s3, %lo(GsOUT_PACKET_P)($at)
    /* C00CC 800CF8CC 01000224 */  addiu      $v0, $zero, 0x1
  .L800CF8D0:
    /* C00D0 800CF8D0 2000B68F */  lw         $s6, 0x20($sp)
    /* C00D4 800CF8D4 1C00B48F */  lw         $s4, 0x1C($sp)
    /* C00D8 800CF8D8 1800B38F */  lw         $s3, 0x18($sp)
    /* C00DC 800CF8DC 1400BF8F */  lw         $ra, 0x14($sp)
    /* C00E0 800CF8E0 2400BD27 */  addiu      $sp, $sp, 0x24
    /* C00E4 800CF8E4 0800E003 */  jr         $ra
    /* C00E8 800CF8E8 00000000 */   nop
  .L800CF8EC:
    /* C00EC 800CF8EC 01000824 */  addiu      $t0, $zero, 0x1
    /* C00F0 800CF8F0 1180013C */  lui        $at, %hi(gPacketAreaFull)
    /* C00F4 800CF8F4 F4FD28AC */  sw         $t0, %lo(gPacketAreaFull)($at)
    /* C00F8 800CF8F8 343E0308 */  j          .L800CF8D0
    /* C00FC 800CF8FC 21100000 */   addu      $v0, $zero, $zero
endlabel EGSDisplaySubdivideEMDPoly

/* Handwritten function */

glabel iegsSubdivideH4
    /* C0100 800CF900 ACFFBD27 */  addiu      $sp, $sp, -0x54
    /* C0104 800CF904 0000A0AF */  sw         $zero, 0x0($sp)
    /* C0108 800CF908 0400A0AF */  sw         $zero, 0x4($sp)
    /* C010C 800CF90C 0800A0AF */  sw         $zero, 0x8($sp)
    /* C0110 800CF910 0C00A0AF */  sw         $zero, 0xC($sp)
    /* C0114 800CF914 1000A0AF */  sw         $zero, 0x10($sp)
    /* C0118 800CF918 1800B1AF */  sw         $s1, 0x18($sp)
    /* C011C 800CF91C 1C00B2AF */  sw         $s2, 0x1C($sp)
    /* C0120 800CF920 2400B4AF */  sw         $s4, 0x24($sp)
    /* C0124 800CF924 2800B5AF */  sw         $s5, 0x28($sp)
    /* C0128 800CF928 2C00B6AF */  sw         $s6, 0x2C($sp)
    /* C012C 800CF92C 3000B7AF */  sw         $s7, 0x30($sp)
    /* C0130 800CF930 3400B0AF */  sw         $s0, 0x34($sp)
    /* C0134 800CF934 3800BFAF */  sw         $ra, 0x38($sp)
    /* C0138 800CF938 3C00BEAF */  sw         $fp, 0x3C($sp)
    /* C013C 800CF93C 4000A4AF */  sw         $a0, 0x40($sp)
    /* C0140 800CF940 4400A5AF */  sw         $a1, 0x44($sp)
    /* C0144 800CF944 4800A6AF */  sw         $a2, 0x48($sp)
    /* C0148 800CF948 4C00A3AF */  sw         $v1, 0x4C($sp)
    /* C014C 800CF94C FFFFE720 */  addi       $a3, $a3, -0x1 /* handwritten instruction */
    /* C0150 800CF950 5000A7AF */  sw         $a3, 0x50($sp)
    /* C0154 800CF954 07008590 */  lbu        $a1, 0x7($a0)
    /* C0158 800CF958 030080A0 */  sb         $zero, 0x3($a0)
    /* C015C 800CF95C 0800A530 */  andi       $a1, $a1, 0x8
    /* C0160 800CF960 0200A014 */  bnez       $a1, .L800CF96C
    /* C0164 800CF964 21100000 */   addu      $v0, $zero, $zero
    /* C0168 800CF968 01000224 */  addiu      $v0, $zero, 0x1
  .L800CF96C:
    /* C016C 800CF96C 11004000 */  mthi       $v0
    /* C0170 800CF970 0C008894 */  lhu        $t0, 0xC($a0)
    /* C0174 800CF974 18008994 */  lhu        $t1, 0x18($a0)
    /* C0178 800CF978 24008A94 */  lhu        $t2, 0x24($a0)
    /* C017C 800CF97C 02004010 */  beqz       $v0, .L800CF988
    /* C0180 800CF980 30008B94 */   lhu       $t3, 0x30($a0)
    /* C0184 800CF984 0C008B94 */  lhu        $t3, 0xC($a0)
  .L800CF988:
    /* C0188 800CF988 FF000531 */  andi       $a1, $t0, 0xFF
    /* C018C 800CF98C FF002231 */  andi       $v0, $t1, 0xFF
    /* C0190 800CF990 2238A200 */  sub        $a3, $a1, $v0 /* handwritten instruction */
    /* C0194 800CF994 43380700 */  sra        $a3, $a3, 1
    /* C0198 800CF998 2260A700 */  sub        $t4, $a1, $a3 /* handwritten instruction */
    /* C019C 800CF99C 022A0800 */  srl        $a1, $t0, 8
    /* C01A0 800CF9A0 02120900 */  srl        $v0, $t1, 8
    /* C01A4 800CF9A4 2238A200 */  sub        $a3, $a1, $v0 /* handwritten instruction */
    /* C01A8 800CF9A8 43380700 */  sra        $a3, $a3, 1
    /* C01AC 800CF9AC 2228A700 */  sub        $a1, $a1, $a3 /* handwritten instruction */
    /* C01B0 800CF9B0 002A0500 */  sll        $a1, $a1, 8
    /* C01B4 800CF9B4 25608501 */  or         $t4, $t4, $a1
    /* C01B8 800CF9B8 FF000531 */  andi       $a1, $t0, 0xFF
    /* C01BC 800CF9BC FF004231 */  andi       $v0, $t2, 0xFF
    /* C01C0 800CF9C0 2238A200 */  sub        $a3, $a1, $v0 /* handwritten instruction */
    /* C01C4 800CF9C4 43380700 */  sra        $a3, $a3, 1
    /* C01C8 800CF9C8 2268A700 */  sub        $t5, $a1, $a3 /* handwritten instruction */
    /* C01CC 800CF9CC 022A0800 */  srl        $a1, $t0, 8
    /* C01D0 800CF9D0 02120A00 */  srl        $v0, $t2, 8
    /* C01D4 800CF9D4 2238A200 */  sub        $a3, $a1, $v0 /* handwritten instruction */
    /* C01D8 800CF9D8 43380700 */  sra        $a3, $a3, 1
    /* C01DC 800CF9DC 2228A700 */  sub        $a1, $a1, $a3 /* handwritten instruction */
    /* C01E0 800CF9E0 002A0500 */  sll        $a1, $a1, 8
    /* C01E4 800CF9E4 2568A501 */  or         $t5, $t5, $a1
    /* C01E8 800CF9E8 FF002531 */  andi       $a1, $t1, 0xFF
    /* C01EC 800CF9EC FF006231 */  andi       $v0, $t3, 0xFF
    /* C01F0 800CF9F0 2238A200 */  sub        $a3, $a1, $v0 /* handwritten instruction */
    /* C01F4 800CF9F4 43380700 */  sra        $a3, $a3, 1
    /* C01F8 800CF9F8 2270A700 */  sub        $t6, $a1, $a3 /* handwritten instruction */
    /* C01FC 800CF9FC 022A0900 */  srl        $a1, $t1, 8
    /* C0200 800CFA00 02120B00 */  srl        $v0, $t3, 8
    /* C0204 800CFA04 2238A200 */  sub        $a3, $a1, $v0 /* handwritten instruction */
    /* C0208 800CFA08 43380700 */  sra        $a3, $a3, 1
    /* C020C 800CFA0C 2228A700 */  sub        $a1, $a1, $a3 /* handwritten instruction */
    /* C0210 800CFA10 002A0500 */  sll        $a1, $a1, 8
    /* C0214 800CFA14 2570C501 */  or         $t6, $t6, $a1
    /* C0218 800CFA18 FF004531 */  andi       $a1, $t2, 0xFF
    /* C021C 800CFA1C FF006231 */  andi       $v0, $t3, 0xFF
    /* C0220 800CFA20 2238A200 */  sub        $a3, $a1, $v0 /* handwritten instruction */
    /* C0224 800CFA24 43380700 */  sra        $a3, $a3, 1
    /* C0228 800CFA28 2278A700 */  sub        $t7, $a1, $a3 /* handwritten instruction */
    /* C022C 800CFA2C 022A0A00 */  srl        $a1, $t2, 8
    /* C0230 800CFA30 02120B00 */  srl        $v0, $t3, 8
    /* C0234 800CFA34 2238A200 */  sub        $a3, $a1, $v0 /* handwritten instruction */
    /* C0238 800CFA38 43380700 */  sra        $a3, $a3, 1
    /* C023C 800CFA3C 2228A700 */  sub        $a1, $a1, $a3 /* handwritten instruction */
    /* C0240 800CFA40 002A0500 */  sll        $a1, $a1, 8
    /* C0244 800CFA44 2578E501 */  or         $t7, $t7, $a1
    /* C0248 800CFA48 10280000 */  mfhi       $a1
    /* C024C 800CFA4C 0F00A010 */  beqz       $a1, .L800CFA8C
    /* C0250 800CFA50 00000000 */   nop
    /* C0254 800CFA54 FF002531 */  andi       $a1, $t1, 0xFF
    /* C0258 800CFA58 FF004231 */  andi       $v0, $t2, 0xFF
    /* C025C 800CFA5C 2238A200 */  sub        $a3, $a1, $v0 /* handwritten instruction */
    /* C0260 800CFA60 43380700 */  sra        $a3, $a3, 1
    /* C0264 800CFA64 22C0A700 */  sub        $t8, $a1, $a3 /* handwritten instruction */
    /* C0268 800CFA68 022A0900 */  srl        $a1, $t1, 8
    /* C026C 800CFA6C 02120A00 */  srl        $v0, $t2, 8
    /* C0270 800CFA70 2238A200 */  sub        $a3, $a1, $v0 /* handwritten instruction */
    /* C0274 800CFA74 43380700 */  sra        $a3, $a3, 1
    /* C0278 800CFA78 2228A700 */  sub        $a1, $a1, $a3 /* handwritten instruction */
    /* C027C 800CFA7C 002A0500 */  sll        $a1, $a1, 8
    /* C0280 800CFA80 25C00503 */  or         $t8, $t8, $a1
    /* C0284 800CFA84 AF3E0308 */  j          .L800CFABC
    /* C0288 800CFA88 00000000 */   nop
  .L800CFA8C:
    /* C028C 800CFA8C FF000531 */  andi       $a1, $t0, 0xFF
    /* C0290 800CFA90 FF006231 */  andi       $v0, $t3, 0xFF
    /* C0294 800CFA94 2238A200 */  sub        $a3, $a1, $v0 /* handwritten instruction */
    /* C0298 800CFA98 43380700 */  sra        $a3, $a3, 1
    /* C029C 800CFA9C 22C0A700 */  sub        $t8, $a1, $a3 /* handwritten instruction */
    /* C02A0 800CFAA0 022A0800 */  srl        $a1, $t0, 8
    /* C02A4 800CFAA4 02120B00 */  srl        $v0, $t3, 8
    /* C02A8 800CFAA8 2238A200 */  sub        $a3, $a1, $v0 /* handwritten instruction */
    /* C02AC 800CFAAC 43380700 */  sra        $a3, $a3, 1
    /* C02B0 800CFAB0 2228A700 */  sub        $a1, $a1, $a3 /* handwritten instruction */
    /* C02B4 800CFAB4 002A0500 */  sll        $a1, $a1, 8
    /* C02B8 800CFAB8 25C00503 */  or         $t8, $t8, $a1
  .L800CFABC:
    /* C02BC 800CFABC 21306002 */  addu       $a2, $s3, $zero
    /* C02C0 800CFAC0 0C00828C */  lw         $v0, 0xC($a0)
    /* C02C4 800CFAC4 1800878C */  lw         $a3, 0x18($a0)
    /* C02C8 800CFAC8 FFFF193C */  lui        $t9, (0xFFFF0000 >> 16)
    /* C02CC 800CFACC 24285900 */  and        $a1, $v0, $t9
    /* C02D0 800CFAD0 2528A800 */  or         $a1, $a1, $t0
    /* C02D4 800CFAD4 0C00C5AC */  sw         $a1, 0xC($a2)
    /* C02D8 800CFAD8 2428F900 */  and        $a1, $a3, $t9
    /* C02DC 800CFADC 2528AC00 */  or         $a1, $a1, $t4
    /* C02E0 800CFAE0 1800C5AC */  sw         $a1, 0x18($a2)
    /* C02E4 800CFAE4 2400CDAC */  sw         $t5, 0x24($a2)
    /* C02E8 800CFAE8 3000D8AC */  sw         $t8, 0x30($a2)
    /* C02EC 800CFAEC 3400C624 */  addiu      $a2, $a2, 0x34
    /* C02F0 800CFAF0 FFFF193C */  lui        $t9, (0xFFFF0000 >> 16)
    /* C02F4 800CFAF4 24285900 */  and        $a1, $v0, $t9
    /* C02F8 800CFAF8 2528AC00 */  or         $a1, $a1, $t4
    /* C02FC 800CFAFC 0C00C5AC */  sw         $a1, 0xC($a2)
    /* C0300 800CFB00 2428F900 */  and        $a1, $a3, $t9
    /* C0304 800CFB04 2528A900 */  or         $a1, $a1, $t1
    /* C0308 800CFB08 1800C5AC */  sw         $a1, 0x18($a2)
    /* C030C 800CFB0C 2400D8AC */  sw         $t8, 0x24($a2)
    /* C0310 800CFB10 3000CEAC */  sw         $t6, 0x30($a2)
    /* C0314 800CFB14 10280000 */  mfhi       $a1
    /* C0318 800CFB18 0200A014 */  bnez       $a1, .L800CFB24
    /* C031C 800CFB1C 2800C624 */   addiu     $a2, $a2, 0x28
    /* C0320 800CFB20 0C00C624 */  addiu      $a2, $a2, 0xC
  .L800CFB24:
    /* C0324 800CFB24 FFFF193C */  lui        $t9, (0xFFFF0000 >> 16)
    /* C0328 800CFB28 24285900 */  and        $a1, $v0, $t9
    /* C032C 800CFB2C 2528AD00 */  or         $a1, $a1, $t5
    /* C0330 800CFB30 0C00C5AC */  sw         $a1, 0xC($a2)
    /* C0334 800CFB34 2428F900 */  and        $a1, $a3, $t9
    /* C0338 800CFB38 2528B800 */  or         $a1, $a1, $t8
    /* C033C 800CFB3C 1800C5AC */  sw         $a1, 0x18($a2)
    /* C0340 800CFB40 2400CAAC */  sw         $t2, 0x24($a2)
    /* C0344 800CFB44 3000CFAC */  sw         $t7, 0x30($a2)
    /* C0348 800CFB48 10280000 */  mfhi       $a1
    /* C034C 800CFB4C 0200A014 */  bnez       $a1, .L800CFB58
    /* C0350 800CFB50 2800C624 */   addiu     $a2, $a2, 0x28
    /* C0354 800CFB54 0C00C624 */  addiu      $a2, $a2, 0xC
  .L800CFB58:
    /* C0358 800CFB58 FFFF193C */  lui        $t9, (0xFFFF0000 >> 16)
    /* C035C 800CFB5C 24285900 */  and        $a1, $v0, $t9
    /* C0360 800CFB60 2528B800 */  or         $a1, $a1, $t8
    /* C0364 800CFB64 0C00C5AC */  sw         $a1, 0xC($a2)
    /* C0368 800CFB68 2428F900 */  and        $a1, $a3, $t9
    /* C036C 800CFB6C 2528AE00 */  or         $a1, $a1, $t6
    /* C0370 800CFB70 1800C5AC */  sw         $a1, 0x18($a2)
    /* C0374 800CFB74 2400CFAC */  sw         $t7, 0x24($a2)
    /* C0378 800CFB78 3000CBAC */  sw         $t3, 0x30($a2)
    /* C037C 800CFB7C 0800888C */  lw         $t0, 0x8($a0)
    /* C0380 800CFB80 1400898C */  lw         $t1, 0x14($a0)
    /* C0384 800CFB84 20008A8C */  lw         $t2, 0x20($a0)
    /* C0388 800CFB88 10280000 */  mfhi       $a1
    /* C038C 800CFB8C 0200A010 */  beqz       $a1, .L800CFB98
    /* C0390 800CFB90 2C008B8C */   lw        $t3, 0x2C($a0)
    /* C0394 800CFB94 08008B8C */  lw         $t3, 0x8($a0)
  .L800CFB98:
    /* C0398 800CFB98 002C0800 */  sll        $a1, $t0, 16
    /* C039C 800CFB9C 032C0500 */  sra        $a1, $a1, 16
    /* C03A0 800CFBA0 00140900 */  sll        $v0, $t1, 16
    /* C03A4 800CFBA4 03140200 */  sra        $v0, $v0, 16
    /* C03A8 800CFBA8 22384500 */  sub        $a3, $v0, $a1 /* handwritten instruction */
    /* C03AC 800CFBAC 43380700 */  sra        $a3, $a3, 1
    /* C03B0 800CFBB0 2060A700 */  add        $t4, $a1, $a3 /* handwritten instruction */
    /* C03B4 800CFBB4 032C0800 */  sra        $a1, $t0, 16
    /* C03B8 800CFBB8 03140900 */  sra        $v0, $t1, 16
    /* C03BC 800CFBBC 22104500 */  sub        $v0, $v0, $a1 /* handwritten instruction */
    /* C03C0 800CFBC0 07004010 */  beqz       $v0, .L800CFBE0
    /* C03C4 800CFBC4 00000000 */   nop
    /* C03C8 800CFBC8 0300401C */  bgtz       $v0, .L800CFBD8
    /* C03CC 800CFBCC 00000000 */   nop
    /* C03D0 800CFBD0 F83E0308 */  j          .L800CFBE0
    /* C03D4 800CFBD4 FFFF8C21 */   addi      $t4, $t4, -0x1 /* handwritten instruction */
  .L800CFBD8:
    /* C03D8 800CFBD8 F83E0308 */  j          .L800CFBE0
    /* C03DC 800CFBDC 01008C21 */   addi      $t4, $t4, 0x1 /* handwritten instruction */
  .L800CFBE0:
    /* C03E0 800CFBE0 FFFF8C31 */  andi       $t4, $t4, 0xFFFF
    /* C03E4 800CFBE4 032C0800 */  sra        $a1, $t0, 16
    /* C03E8 800CFBE8 03140900 */  sra        $v0, $t1, 16
    /* C03EC 800CFBEC 22384500 */  sub        $a3, $v0, $a1 /* handwritten instruction */
    /* C03F0 800CFBF0 43380700 */  sra        $a3, $a3, 1
    /* C03F4 800CFBF4 2008A700 */  add        $at, $a1, $a3 /* handwritten instruction */
    /* C03F8 800CFBF8 002C0800 */  sll        $a1, $t0, 16
    /* C03FC 800CFBFC 032C0500 */  sra        $a1, $a1, 16
    /* C0400 800CFC00 00140900 */  sll        $v0, $t1, 16
    /* C0404 800CFC04 03140200 */  sra        $v0, $v0, 16
    /* C0408 800CFC08 22104500 */  sub        $v0, $v0, $a1 /* handwritten instruction */
    /* C040C 800CFC0C 07004010 */  beqz       $v0, .L800CFC2C
    /* C0410 800CFC10 00000000 */   nop
    /* C0414 800CFC14 0300401C */  bgtz       $v0, .L800CFC24
    /* C0418 800CFC18 00000000 */   nop
    /* C041C 800CFC1C 0B3F0308 */  j          .L800CFC2C
    /* C0420 800CFC20 01002120 */   addi      $at, $at, 0x1 /* handwritten instruction */
  .L800CFC24:
    /* C0424 800CFC24 0B3F0308 */  j          .L800CFC2C
    /* C0428 800CFC28 FFFF2120 */   addi      $at, $at, -0x1 /* handwritten instruction */
  .L800CFC2C:
    /* C042C 800CFC2C 002C0100 */  sll        $a1, $at, 16
    /* C0430 800CFC30 25608501 */  or         $t4, $t4, $a1
    /* C0434 800CFC34 002C0A00 */  sll        $a1, $t2, 16
    /* C0438 800CFC38 032C0500 */  sra        $a1, $a1, 16
    /* C043C 800CFC3C 00140800 */  sll        $v0, $t0, 16
    /* C0440 800CFC40 03140200 */  sra        $v0, $v0, 16
    /* C0444 800CFC44 22384500 */  sub        $a3, $v0, $a1 /* handwritten instruction */
    /* C0448 800CFC48 43380700 */  sra        $a3, $a3, 1
    /* C044C 800CFC4C 2068A700 */  add        $t5, $a1, $a3 /* handwritten instruction */
    /* C0450 800CFC50 032C0A00 */  sra        $a1, $t2, 16
    /* C0454 800CFC54 03140800 */  sra        $v0, $t0, 16
    /* C0458 800CFC58 22104500 */  sub        $v0, $v0, $a1 /* handwritten instruction */
    /* C045C 800CFC5C 07004010 */  beqz       $v0, .L800CFC7C
    /* C0460 800CFC60 00000000 */   nop
    /* C0464 800CFC64 0300401C */  bgtz       $v0, .L800CFC74
    /* C0468 800CFC68 00000000 */   nop
    /* C046C 800CFC6C 1F3F0308 */  j          .L800CFC7C
    /* C0470 800CFC70 FFFFAD21 */   addi      $t5, $t5, -0x1 /* handwritten instruction */
  .L800CFC74:
    /* C0474 800CFC74 1F3F0308 */  j          .L800CFC7C
    /* C0478 800CFC78 0100AD21 */   addi      $t5, $t5, 0x1 /* handwritten instruction */
  .L800CFC7C:
    /* C047C 800CFC7C FFFFAD31 */  andi       $t5, $t5, 0xFFFF
    /* C0480 800CFC80 032C0A00 */  sra        $a1, $t2, 16
    /* C0484 800CFC84 03140800 */  sra        $v0, $t0, 16
    /* C0488 800CFC88 22384500 */  sub        $a3, $v0, $a1 /* handwritten instruction */
    /* C048C 800CFC8C 43380700 */  sra        $a3, $a3, 1
    /* C0490 800CFC90 2008A700 */  add        $at, $a1, $a3 /* handwritten instruction */
    /* C0494 800CFC94 002C0A00 */  sll        $a1, $t2, 16
    /* C0498 800CFC98 032C0500 */  sra        $a1, $a1, 16
    /* C049C 800CFC9C 00140800 */  sll        $v0, $t0, 16
    /* C04A0 800CFCA0 03140200 */  sra        $v0, $v0, 16
    /* C04A4 800CFCA4 22104500 */  sub        $v0, $v0, $a1 /* handwritten instruction */
    /* C04A8 800CFCA8 07004010 */  beqz       $v0, .L800CFCC8
    /* C04AC 800CFCAC 00000000 */   nop
    /* C04B0 800CFCB0 0300401C */  bgtz       $v0, .L800CFCC0
    /* C04B4 800CFCB4 00000000 */   nop
    /* C04B8 800CFCB8 323F0308 */  j          .L800CFCC8
    /* C04BC 800CFCBC 01002120 */   addi      $at, $at, 0x1 /* handwritten instruction */
  .L800CFCC0:
    /* C04C0 800CFCC0 323F0308 */  j          .L800CFCC8
    /* C04C4 800CFCC4 FFFF2120 */   addi      $at, $at, -0x1 /* handwritten instruction */
  .L800CFCC8:
    /* C04C8 800CFCC8 002C0100 */  sll        $a1, $at, 16
    /* C04CC 800CFCCC 2568A501 */  or         $t5, $t5, $a1
    /* C04D0 800CFCD0 002C0900 */  sll        $a1, $t1, 16
    /* C04D4 800CFCD4 032C0500 */  sra        $a1, $a1, 16
    /* C04D8 800CFCD8 00140B00 */  sll        $v0, $t3, 16
    /* C04DC 800CFCDC 03140200 */  sra        $v0, $v0, 16
    /* C04E0 800CFCE0 22384500 */  sub        $a3, $v0, $a1 /* handwritten instruction */
    /* C04E4 800CFCE4 43380700 */  sra        $a3, $a3, 1
    /* C04E8 800CFCE8 2070A700 */  add        $t6, $a1, $a3 /* handwritten instruction */
    /* C04EC 800CFCEC 032C0900 */  sra        $a1, $t1, 16
    /* C04F0 800CFCF0 03140B00 */  sra        $v0, $t3, 16
    /* C04F4 800CFCF4 22104500 */  sub        $v0, $v0, $a1 /* handwritten instruction */
    /* C04F8 800CFCF8 07004010 */  beqz       $v0, .L800CFD18
    /* C04FC 800CFCFC 00000000 */   nop
    /* C0500 800CFD00 0300401C */  bgtz       $v0, .L800CFD10
    /* C0504 800CFD04 00000000 */   nop
    /* C0508 800CFD08 463F0308 */  j          .L800CFD18
    /* C050C 800CFD0C FFFFCE21 */   addi      $t6, $t6, -0x1 /* handwritten instruction */
  .L800CFD10:
    /* C0510 800CFD10 463F0308 */  j          .L800CFD18
    /* C0514 800CFD14 0100CE21 */   addi      $t6, $t6, 0x1 /* handwritten instruction */
  .L800CFD18:
    /* C0518 800CFD18 FFFFCE31 */  andi       $t6, $t6, 0xFFFF
    /* C051C 800CFD1C 032C0900 */  sra        $a1, $t1, 16
    /* C0520 800CFD20 03140B00 */  sra        $v0, $t3, 16
    /* C0524 800CFD24 22384500 */  sub        $a3, $v0, $a1 /* handwritten instruction */
    /* C0528 800CFD28 43380700 */  sra        $a3, $a3, 1
    /* C052C 800CFD2C 2008A700 */  add        $at, $a1, $a3 /* handwritten instruction */
    /* C0530 800CFD30 002C0900 */  sll        $a1, $t1, 16
    /* C0534 800CFD34 032C0500 */  sra        $a1, $a1, 16
    /* C0538 800CFD38 00140B00 */  sll        $v0, $t3, 16
    /* C053C 800CFD3C 03140200 */  sra        $v0, $v0, 16
    /* C0540 800CFD40 22104500 */  sub        $v0, $v0, $a1 /* handwritten instruction */
    /* C0544 800CFD44 07004010 */  beqz       $v0, .L800CFD64
    /* C0548 800CFD48 00000000 */   nop
    /* C054C 800CFD4C 0300401C */  bgtz       $v0, .L800CFD5C
    /* C0550 800CFD50 00000000 */   nop
    /* C0554 800CFD54 593F0308 */  j          .L800CFD64
    /* C0558 800CFD58 01002120 */   addi      $at, $at, 0x1 /* handwritten instruction */
  .L800CFD5C:
    /* C055C 800CFD5C 593F0308 */  j          .L800CFD64
    /* C0560 800CFD60 FFFF2120 */   addi      $at, $at, -0x1 /* handwritten instruction */
  .L800CFD64:
    /* C0564 800CFD64 002C0100 */  sll        $a1, $at, 16
    /* C0568 800CFD68 2570C501 */  or         $t6, $t6, $a1
    /* C056C 800CFD6C 002C0B00 */  sll        $a1, $t3, 16
    /* C0570 800CFD70 032C0500 */  sra        $a1, $a1, 16
    /* C0574 800CFD74 00140A00 */  sll        $v0, $t2, 16
    /* C0578 800CFD78 03140200 */  sra        $v0, $v0, 16
    /* C057C 800CFD7C 22384500 */  sub        $a3, $v0, $a1 /* handwritten instruction */
    /* C0580 800CFD80 43380700 */  sra        $a3, $a3, 1
    /* C0584 800CFD84 2078A700 */  add        $t7, $a1, $a3 /* handwritten instruction */
    /* C0588 800CFD88 032C0B00 */  sra        $a1, $t3, 16
    /* C058C 800CFD8C 03140A00 */  sra        $v0, $t2, 16
    /* C0590 800CFD90 22104500 */  sub        $v0, $v0, $a1 /* handwritten instruction */
    /* C0594 800CFD94 07004010 */  beqz       $v0, .L800CFDB4
    /* C0598 800CFD98 00000000 */   nop
    /* C059C 800CFD9C 0300401C */  bgtz       $v0, .L800CFDAC
    /* C05A0 800CFDA0 00000000 */   nop
    /* C05A4 800CFDA4 6D3F0308 */  j          .L800CFDB4
    /* C05A8 800CFDA8 FFFFEF21 */   addi      $t7, $t7, -0x1 /* handwritten instruction */
  .L800CFDAC:
    /* C05AC 800CFDAC 6D3F0308 */  j          .L800CFDB4
    /* C05B0 800CFDB0 0100EF21 */   addi      $t7, $t7, 0x1 /* handwritten instruction */
  .L800CFDB4:
    /* C05B4 800CFDB4 FFFFEF31 */  andi       $t7, $t7, 0xFFFF
    /* C05B8 800CFDB8 032C0B00 */  sra        $a1, $t3, 16
    /* C05BC 800CFDBC 03140A00 */  sra        $v0, $t2, 16
    /* C05C0 800CFDC0 22384500 */  sub        $a3, $v0, $a1 /* handwritten instruction */
    /* C05C4 800CFDC4 43380700 */  sra        $a3, $a3, 1
    /* C05C8 800CFDC8 2008A700 */  add        $at, $a1, $a3 /* handwritten instruction */
    /* C05CC 800CFDCC 002C0B00 */  sll        $a1, $t3, 16
    /* C05D0 800CFDD0 032C0500 */  sra        $a1, $a1, 16
    /* C05D4 800CFDD4 00140A00 */  sll        $v0, $t2, 16
    /* C05D8 800CFDD8 03140200 */  sra        $v0, $v0, 16
    /* C05DC 800CFDDC 22104500 */  sub        $v0, $v0, $a1 /* handwritten instruction */
    /* C05E0 800CFDE0 07004010 */  beqz       $v0, .L800CFE00
    /* C05E4 800CFDE4 00000000 */   nop
    /* C05E8 800CFDE8 0300401C */  bgtz       $v0, .L800CFDF8
    /* C05EC 800CFDEC 00000000 */   nop
    /* C05F0 800CFDF0 803F0308 */  j          .L800CFE00
    /* C05F4 800CFDF4 01002120 */   addi      $at, $at, 0x1 /* handwritten instruction */
  .L800CFDF8:
    /* C05F8 800CFDF8 803F0308 */  j          .L800CFE00
    /* C05FC 800CFDFC FFFF2120 */   addi      $at, $at, -0x1 /* handwritten instruction */
  .L800CFE00:
    /* C0600 800CFE00 002C0100 */  sll        $a1, $at, 16
    /* C0604 800CFE04 2578E501 */  or         $t7, $t7, $a1
    /* C0608 800CFE08 10280000 */  mfhi       $a1
    /* C060C 800CFE0C 2A00A010 */  beqz       $a1, .L800CFEB8
    /* C0610 800CFE10 00000000 */   nop
    /* C0614 800CFE14 002C0900 */  sll        $a1, $t1, 16
    /* C0618 800CFE18 032C0500 */  sra        $a1, $a1, 16
    /* C061C 800CFE1C 00140A00 */  sll        $v0, $t2, 16
    /* C0620 800CFE20 03140200 */  sra        $v0, $v0, 16
    /* C0624 800CFE24 22384500 */  sub        $a3, $v0, $a1 /* handwritten instruction */
    /* C0628 800CFE28 43380700 */  sra        $a3, $a3, 1
    /* C062C 800CFE2C 20C0A700 */  add        $t8, $a1, $a3 /* handwritten instruction */
    /* C0630 800CFE30 032C0900 */  sra        $a1, $t1, 16
    /* C0634 800CFE34 03140A00 */  sra        $v0, $t2, 16
    /* C0638 800CFE38 22104500 */  sub        $v0, $v0, $a1 /* handwritten instruction */
    /* C063C 800CFE3C 07004010 */  beqz       $v0, .L800CFE5C
    /* C0640 800CFE40 00000000 */   nop
    /* C0644 800CFE44 0300401C */  bgtz       $v0, .L800CFE54
    /* C0648 800CFE48 00000000 */   nop
    /* C064C 800CFE4C 973F0308 */  j          .L800CFE5C
    /* C0650 800CFE50 FFFF1823 */   addi      $t8, $t8, -0x1 /* handwritten instruction */
  .L800CFE54:
    /* C0654 800CFE54 973F0308 */  j          .L800CFE5C
    /* C0658 800CFE58 01001823 */   addi      $t8, $t8, 0x1 /* handwritten instruction */
  .L800CFE5C:
    /* C065C 800CFE5C FFFF1833 */  andi       $t8, $t8, 0xFFFF
    /* C0660 800CFE60 032C0900 */  sra        $a1, $t1, 16
    /* C0664 800CFE64 03140A00 */  sra        $v0, $t2, 16
    /* C0668 800CFE68 22384500 */  sub        $a3, $v0, $a1 /* handwritten instruction */
    /* C066C 800CFE6C 43380700 */  sra        $a3, $a3, 1
    /* C0670 800CFE70 2008A700 */  add        $at, $a1, $a3 /* handwritten instruction */
    /* C0674 800CFE74 002C0900 */  sll        $a1, $t1, 16
    /* C0678 800CFE78 032C0500 */  sra        $a1, $a1, 16
    /* C067C 800CFE7C 00140A00 */  sll        $v0, $t2, 16
    /* C0680 800CFE80 03140200 */  sra        $v0, $v0, 16
    /* C0684 800CFE84 22104500 */  sub        $v0, $v0, $a1 /* handwritten instruction */
    /* C0688 800CFE88 07004010 */  beqz       $v0, .L800CFEA8
    /* C068C 800CFE8C 00000000 */   nop
    /* C0690 800CFE90 0300401C */  bgtz       $v0, .L800CFEA0
    /* C0694 800CFE94 00000000 */   nop
    /* C0698 800CFE98 AA3F0308 */  j          .L800CFEA8
    /* C069C 800CFE9C 01002120 */   addi      $at, $at, 0x1 /* handwritten instruction */
  .L800CFEA0:
    /* C06A0 800CFEA0 AA3F0308 */  j          .L800CFEA8
    /* C06A4 800CFEA4 FFFF2120 */   addi      $at, $at, -0x1 /* handwritten instruction */
  .L800CFEA8:
    /* C06A8 800CFEA8 002C0100 */  sll        $a1, $at, 16
    /* C06AC 800CFEAC 25C00503 */  or         $t8, $t8, $a1
    /* C06B0 800CFEB0 23400308 */  j          .L800D008C
    /* C06B4 800CFEB4 00000000 */   nop
  .L800CFEB8:
    /* C06B8 800CFEB8 002C0800 */  sll        $a1, $t0, 16
    /* C06BC 800CFEBC 032C0500 */  sra        $a1, $a1, 16
    /* C06C0 800CFEC0 00140B00 */  sll        $v0, $t3, 16
    /* C06C4 800CFEC4 03140200 */  sra        $v0, $v0, 16
    /* C06C8 800CFEC8 22384500 */  sub        $a3, $v0, $a1 /* handwritten instruction */
    /* C06CC 800CFECC 43380700 */  sra        $a3, $a3, 1
    /* C06D0 800CFED0 20F0A700 */  add        $fp, $a1, $a3 /* handwritten instruction */
    /* C06D4 800CFED4 032C0800 */  sra        $a1, $t0, 16
    /* C06D8 800CFED8 03140B00 */  sra        $v0, $t3, 16
    /* C06DC 800CFEDC 22104500 */  sub        $v0, $v0, $a1 /* handwritten instruction */
    /* C06E0 800CFEE0 07004010 */  beqz       $v0, .L800CFF00
    /* C06E4 800CFEE4 00000000 */   nop
    /* C06E8 800CFEE8 0300401C */  bgtz       $v0, .L800CFEF8
    /* C06EC 800CFEEC 00000000 */   nop
    /* C06F0 800CFEF0 C03F0308 */  j          .L800CFF00
    /* C06F4 800CFEF4 FFFFDE23 */   addi      $fp, $fp, -0x1 /* handwritten instruction */
  .L800CFEF8:
    /* C06F8 800CFEF8 C03F0308 */  j          .L800CFF00
    /* C06FC 800CFEFC 0100DE23 */   addi      $fp, $fp, 0x1 /* handwritten instruction */
  .L800CFF00:
    /* C0700 800CFF00 FFFFDE33 */  andi       $fp, $fp, 0xFFFF
    /* C0704 800CFF04 032C0800 */  sra        $a1, $t0, 16
    /* C0708 800CFF08 03140B00 */  sra        $v0, $t3, 16
    /* C070C 800CFF0C 22384500 */  sub        $a3, $v0, $a1 /* handwritten instruction */
    /* C0710 800CFF10 43380700 */  sra        $a3, $a3, 1
    /* C0714 800CFF14 2008A700 */  add        $at, $a1, $a3 /* handwritten instruction */
    /* C0718 800CFF18 002C0800 */  sll        $a1, $t0, 16
    /* C071C 800CFF1C 032C0500 */  sra        $a1, $a1, 16
    /* C0720 800CFF20 00140B00 */  sll        $v0, $t3, 16
    /* C0724 800CFF24 03140200 */  sra        $v0, $v0, 16
    /* C0728 800CFF28 22104500 */  sub        $v0, $v0, $a1 /* handwritten instruction */
    /* C072C 800CFF2C 07004010 */  beqz       $v0, .L800CFF4C
    /* C0730 800CFF30 00000000 */   nop
    /* C0734 800CFF34 0300401C */  bgtz       $v0, .L800CFF44
    /* C0738 800CFF38 00000000 */   nop
    /* C073C 800CFF3C D33F0308 */  j          .L800CFF4C
    /* C0740 800CFF40 01002120 */   addi      $at, $at, 0x1 /* handwritten instruction */
  .L800CFF44:
    /* C0744 800CFF44 D33F0308 */  j          .L800CFF4C
    /* C0748 800CFF48 FFFF2120 */   addi      $at, $at, -0x1 /* handwritten instruction */
  .L800CFF4C:
    /* C074C 800CFF4C 002C0100 */  sll        $a1, $at, 16
    /* C0750 800CFF50 25F0C503 */  or         $fp, $fp, $a1
    /* C0754 800CFF54 002C0900 */  sll        $a1, $t1, 16
    /* C0758 800CFF58 032C0500 */  sra        $a1, $a1, 16
    /* C075C 800CFF5C 00140A00 */  sll        $v0, $t2, 16
    /* C0760 800CFF60 03140200 */  sra        $v0, $v0, 16
    /* C0764 800CFF64 22384500 */  sub        $a3, $v0, $a1 /* handwritten instruction */
    /* C0768 800CFF68 43380700 */  sra        $a3, $a3, 1
    /* C076C 800CFF6C 20B8A700 */  add        $s7, $a1, $a3 /* handwritten instruction */
    /* C0770 800CFF70 032C0900 */  sra        $a1, $t1, 16
    /* C0774 800CFF74 03140A00 */  sra        $v0, $t2, 16
    /* C0778 800CFF78 22104500 */  sub        $v0, $v0, $a1 /* handwritten instruction */
    /* C077C 800CFF7C 07004010 */  beqz       $v0, .L800CFF9C
    /* C0780 800CFF80 00000000 */   nop
    /* C0784 800CFF84 0300401C */  bgtz       $v0, .L800CFF94
    /* C0788 800CFF88 00000000 */   nop
    /* C078C 800CFF8C E73F0308 */  j          .L800CFF9C
    /* C0790 800CFF90 FFFFF722 */   addi      $s7, $s7, -0x1 /* handwritten instruction */
  .L800CFF94:
    /* C0794 800CFF94 E73F0308 */  j          .L800CFF9C
    /* C0798 800CFF98 0100F722 */   addi      $s7, $s7, 0x1 /* handwritten instruction */
  .L800CFF9C:
    /* C079C 800CFF9C FFFFF732 */  andi       $s7, $s7, 0xFFFF
    /* C07A0 800CFFA0 032C0900 */  sra        $a1, $t1, 16
    /* C07A4 800CFFA4 03140A00 */  sra        $v0, $t2, 16
    /* C07A8 800CFFA8 22384500 */  sub        $a3, $v0, $a1 /* handwritten instruction */
    /* C07AC 800CFFAC 43380700 */  sra        $a3, $a3, 1
    /* C07B0 800CFFB0 2008A700 */  add        $at, $a1, $a3 /* handwritten instruction */
    /* C07B4 800CFFB4 002C0900 */  sll        $a1, $t1, 16
    /* C07B8 800CFFB8 032C0500 */  sra        $a1, $a1, 16
    /* C07BC 800CFFBC 00140A00 */  sll        $v0, $t2, 16
    /* C07C0 800CFFC0 03140200 */  sra        $v0, $v0, 16
    /* C07C4 800CFFC4 22104500 */  sub        $v0, $v0, $a1 /* handwritten instruction */
    /* C07C8 800CFFC8 07004010 */  beqz       $v0, .L800CFFE8
    /* C07CC 800CFFCC 00000000 */   nop
    /* C07D0 800CFFD0 0300401C */  bgtz       $v0, .L800CFFE0
    /* C07D4 800CFFD4 00000000 */   nop
    /* C07D8 800CFFD8 FA3F0308 */  j          .L800CFFE8
    /* C07DC 800CFFDC 01002120 */   addi      $at, $at, 0x1 /* handwritten instruction */
  .L800CFFE0:
    /* C07E0 800CFFE0 FA3F0308 */  j          .L800CFFE8
    /* C07E4 800CFFE4 FFFF2120 */   addi      $at, $at, -0x1 /* handwritten instruction */
  .L800CFFE8:
    /* C07E8 800CFFE8 002C0100 */  sll        $a1, $at, 16
    /* C07EC 800CFFEC 25B8E502 */  or         $s7, $s7, $a1
    /* C07F0 800CFFF0 002C1E00 */  sll        $a1, $fp, 16
    /* C07F4 800CFFF4 032C0500 */  sra        $a1, $a1, 16
    /* C07F8 800CFFF8 00141700 */  sll        $v0, $s7, 16
    /* C07FC 800CFFFC 03140200 */  sra        $v0, $v0, 16
    /* C0800 800D0000 22384500 */  sub        $a3, $v0, $a1 /* handwritten instruction */
    /* C0804 800D0004 43380700 */  sra        $a3, $a3, 1
    /* C0808 800D0008 20C0A700 */  add        $t8, $a1, $a3 /* handwritten instruction */
    /* C080C 800D000C 032C1E00 */  sra        $a1, $fp, 16
    /* C0810 800D0010 03141700 */  sra        $v0, $s7, 16
    /* C0814 800D0014 22104500 */  sub        $v0, $v0, $a1 /* handwritten instruction */
    /* C0818 800D0018 07004010 */  beqz       $v0, .L800D0038
    /* C081C 800D001C 00000000 */   nop
    /* C0820 800D0020 0300401C */  bgtz       $v0, .L800D0030
    /* C0824 800D0024 00000000 */   nop
    /* C0828 800D0028 0E400308 */  j          .L800D0038
    /* C082C 800D002C FFFF1823 */   addi      $t8, $t8, -0x1 /* handwritten instruction */
  .L800D0030:
    /* C0830 800D0030 0E400308 */  j          .L800D0038
    /* C0834 800D0034 01001823 */   addi      $t8, $t8, 0x1 /* handwritten instruction */
  .L800D0038:
    /* C0838 800D0038 FFFF1833 */  andi       $t8, $t8, 0xFFFF
    /* C083C 800D003C 032C1E00 */  sra        $a1, $fp, 16
    /* C0840 800D0040 03141700 */  sra        $v0, $s7, 16
    /* C0844 800D0044 22384500 */  sub        $a3, $v0, $a1 /* handwritten instruction */
    /* C0848 800D0048 43380700 */  sra        $a3, $a3, 1
    /* C084C 800D004C 2008A700 */  add        $at, $a1, $a3 /* handwritten instruction */
    /* C0850 800D0050 002C1E00 */  sll        $a1, $fp, 16
    /* C0854 800D0054 032C0500 */  sra        $a1, $a1, 16
    /* C0858 800D0058 00141700 */  sll        $v0, $s7, 16
    /* C085C 800D005C 03140200 */  sra        $v0, $v0, 16
    /* C0860 800D0060 22104500 */  sub        $v0, $v0, $a1 /* handwritten instruction */
    /* C0864 800D0064 07004010 */  beqz       $v0, .L800D0084
    /* C0868 800D0068 00000000 */   nop
    /* C086C 800D006C 0300401C */  bgtz       $v0, .L800D007C
    /* C0870 800D0070 00000000 */   nop
    /* C0874 800D0074 21400308 */  j          .L800D0084
    /* C0878 800D0078 01002120 */   addi      $at, $at, 0x1 /* handwritten instruction */
  .L800D007C:
    /* C087C 800D007C 21400308 */  j          .L800D0084
    /* C0880 800D0080 FFFF2120 */   addi      $at, $at, -0x1 /* handwritten instruction */
  .L800D0084:
    /* C0884 800D0084 002C0100 */  sll        $a1, $at, 16
    /* C0888 800D0088 25C00503 */  or         $t8, $t8, $a1
  .L800D008C:
    /* C088C 800D008C 0400908C */  lw         $s0, 0x4($a0)
    /* C0890 800D0090 1000918C */  lw         $s1, 0x10($a0)
    /* C0894 800D0094 1C00928C */  lw         $s2, 0x1C($a0)
    /* C0898 800D0098 10280000 */  mfhi       $a1
    /* C089C 800D009C 0200A010 */  beqz       $a1, .L800D00A8
    /* C08A0 800D00A0 2800878C */   lw        $a3, 0x28($a0)
    /* C08A4 800D00A4 0400878C */  lw         $a3, 0x4($a0)
  .L800D00A8:
    /* C08A8 800D00A8 FF00153C */  lui        $s5, (0xFF0000 >> 16)
    /* C08AC 800D00AC 24281502 */  and        $a1, $s0, $s5
    /* C08B0 800D00B0 24103502 */  and        $v0, $s1, $s5
    /* C08B4 800D00B4 2028A200 */  add        $a1, $a1, $v0 /* handwritten instruction */
    /* C08B8 800D00B8 42280500 */  srl        $a1, $a1, 1
    /* C08BC 800D00BC 24A8B500 */  and        $s5, $a1, $s5
    /* C08C0 800D00C0 00FF013C */  lui        $at, (0xFF000000 >> 16)
    /* C08C4 800D00C4 24100102 */  and        $v0, $s0, $at
    /* C08C8 800D00C8 25A8A202 */  or         $s5, $s5, $v0
    /* C08CC 800D00CC 00FF0532 */  andi       $a1, $s0, 0xFF00
    /* C08D0 800D00D0 00FF2232 */  andi       $v0, $s1, 0xFF00
    /* C08D4 800D00D4 2028A200 */  add        $a1, $a1, $v0 /* handwritten instruction */
    /* C08D8 800D00D8 42280500 */  srl        $a1, $a1, 1
    /* C08DC 800D00DC 00FFA530 */  andi       $a1, $a1, 0xFF00
    /* C08E0 800D00E0 25A8A502 */  or         $s5, $s5, $a1
    /* C08E4 800D00E4 FF000532 */  andi       $a1, $s0, 0xFF
    /* C08E8 800D00E8 FF002232 */  andi       $v0, $s1, 0xFF
    /* C08EC 800D00EC 2028A200 */  add        $a1, $a1, $v0 /* handwritten instruction */
    /* C08F0 800D00F0 42280500 */  srl        $a1, $a1, 1
    /* C08F4 800D00F4 FF00A530 */  andi       $a1, $a1, 0xFF
    /* C08F8 800D00F8 25A8A502 */  or         $s5, $s5, $a1
    /* C08FC 800D00FC FF00033C */  lui        $v1, (0xFF0000 >> 16)
    /* C0900 800D0100 24280302 */  and        $a1, $s0, $v1
    /* C0904 800D0104 24104302 */  and        $v0, $s2, $v1
    /* C0908 800D0108 2028A200 */  add        $a1, $a1, $v0 /* handwritten instruction */
    /* C090C 800D010C 42280500 */  srl        $a1, $a1, 1
    /* C0910 800D0110 2418A300 */  and        $v1, $a1, $v1
    /* C0914 800D0114 00FF013C */  lui        $at, (0xFF000000 >> 16)
    /* C0918 800D0118 24100102 */  and        $v0, $s0, $at
    /* C091C 800D011C 25186200 */  or         $v1, $v1, $v0
    /* C0920 800D0120 00FF0532 */  andi       $a1, $s0, 0xFF00
    /* C0924 800D0124 00FF4232 */  andi       $v0, $s2, 0xFF00
    /* C0928 800D0128 2028A200 */  add        $a1, $a1, $v0 /* handwritten instruction */
    /* C092C 800D012C 42280500 */  srl        $a1, $a1, 1
    /* C0930 800D0130 00FFA530 */  andi       $a1, $a1, 0xFF00
    /* C0934 800D0134 25186500 */  or         $v1, $v1, $a1
    /* C0938 800D0138 FF000532 */  andi       $a1, $s0, 0xFF
    /* C093C 800D013C FF004232 */  andi       $v0, $s2, 0xFF
    /* C0940 800D0140 2028A200 */  add        $a1, $a1, $v0 /* handwritten instruction */
    /* C0944 800D0144 42280500 */  srl        $a1, $a1, 1
    /* C0948 800D0148 FF00A530 */  andi       $a1, $a1, 0xFF
    /* C094C 800D014C 25186500 */  or         $v1, $v1, $a1
    /* C0950 800D0150 FF00173C */  lui        $s7, (0xFF0000 >> 16)
    /* C0954 800D0154 24283702 */  and        $a1, $s1, $s7
    /* C0958 800D0158 2410F700 */  and        $v0, $a3, $s7
    /* C095C 800D015C 2028A200 */  add        $a1, $a1, $v0 /* handwritten instruction */
    /* C0960 800D0160 42280500 */  srl        $a1, $a1, 1
    /* C0964 800D0164 24B8B700 */  and        $s7, $a1, $s7
    /* C0968 800D0168 00FF013C */  lui        $at, (0xFF000000 >> 16)
    /* C096C 800D016C 24102102 */  and        $v0, $s1, $at
    /* C0970 800D0170 25B8E202 */  or         $s7, $s7, $v0
    /* C0974 800D0174 00FF2532 */  andi       $a1, $s1, 0xFF00
    /* C0978 800D0178 00FFE230 */  andi       $v0, $a3, 0xFF00
    /* C097C 800D017C 2028A200 */  add        $a1, $a1, $v0 /* handwritten instruction */
    /* C0980 800D0180 42280500 */  srl        $a1, $a1, 1
    /* C0984 800D0184 00FFA530 */  andi       $a1, $a1, 0xFF00
    /* C0988 800D0188 25B8E502 */  or         $s7, $s7, $a1
    /* C098C 800D018C FF002532 */  andi       $a1, $s1, 0xFF
    /* C0990 800D0190 FF00E230 */  andi       $v0, $a3, 0xFF
    /* C0994 800D0194 2028A200 */  add        $a1, $a1, $v0 /* handwritten instruction */
    /* C0998 800D0198 42280500 */  srl        $a1, $a1, 1
    /* C099C 800D019C FF00A530 */  andi       $a1, $a1, 0xFF
    /* C09A0 800D01A0 25B8E502 */  or         $s7, $s7, $a1
    /* C09A4 800D01A4 FF001E3C */  lui        $fp, (0xFF0000 >> 16)
    /* C09A8 800D01A8 24285E02 */  and        $a1, $s2, $fp
    /* C09AC 800D01AC 2410FE00 */  and        $v0, $a3, $fp
    /* C09B0 800D01B0 2028A200 */  add        $a1, $a1, $v0 /* handwritten instruction */
    /* C09B4 800D01B4 42280500 */  srl        $a1, $a1, 1
    /* C09B8 800D01B8 24F0BE00 */  and        $fp, $a1, $fp
    /* C09BC 800D01BC 00FF013C */  lui        $at, (0xFF000000 >> 16)
    /* C09C0 800D01C0 24104102 */  and        $v0, $s2, $at
    /* C09C4 800D01C4 25F0C203 */  or         $fp, $fp, $v0
    /* C09C8 800D01C8 00FF4532 */  andi       $a1, $s2, 0xFF00
    /* C09CC 800D01CC 00FFE230 */  andi       $v0, $a3, 0xFF00
    /* C09D0 800D01D0 2028A200 */  add        $a1, $a1, $v0 /* handwritten instruction */
    /* C09D4 800D01D4 42280500 */  srl        $a1, $a1, 1
    /* C09D8 800D01D8 00FFA530 */  andi       $a1, $a1, 0xFF00
    /* C09DC 800D01DC 25F0C503 */  or         $fp, $fp, $a1
    /* C09E0 800D01E0 FF004532 */  andi       $a1, $s2, 0xFF
    /* C09E4 800D01E4 FF00E230 */  andi       $v0, $a3, 0xFF
    /* C09E8 800D01E8 2028A200 */  add        $a1, $a1, $v0 /* handwritten instruction */
    /* C09EC 800D01EC 42280500 */  srl        $a1, $a1, 1
    /* C09F0 800D01F0 FF00A530 */  andi       $a1, $a1, 0xFF
    /* C09F4 800D01F4 25F0C503 */  or         $fp, $fp, $a1
    /* C09F8 800D01F8 10280000 */  mfhi       $a1
    /* C09FC 800D01FC 1800A010 */  beqz       $a1, .L800D0260
    /* C0A00 800D0200 00000000 */   nop
    /* C0A04 800D0204 FF00193C */  lui        $t9, (0xFF0000 >> 16)
    /* C0A08 800D0208 24283902 */  and        $a1, $s1, $t9
    /* C0A0C 800D020C 24105902 */  and        $v0, $s2, $t9
    /* C0A10 800D0210 2028A200 */  add        $a1, $a1, $v0 /* handwritten instruction */
    /* C0A14 800D0214 42280500 */  srl        $a1, $a1, 1
    /* C0A18 800D0218 24C8B900 */  and        $t9, $a1, $t9
    /* C0A1C 800D021C 00FF013C */  lui        $at, (0xFF000000 >> 16)
    /* C0A20 800D0220 24102102 */  and        $v0, $s1, $at
    /* C0A24 800D0224 25C82203 */  or         $t9, $t9, $v0
    /* C0A28 800D0228 00FF2532 */  andi       $a1, $s1, 0xFF00
    /* C0A2C 800D022C 00FF4232 */  andi       $v0, $s2, 0xFF00
    /* C0A30 800D0230 2028A200 */  add        $a1, $a1, $v0 /* handwritten instruction */
    /* C0A34 800D0234 42280500 */  srl        $a1, $a1, 1
    /* C0A38 800D0238 00FFA530 */  andi       $a1, $a1, 0xFF00
    /* C0A3C 800D023C 25C82503 */  or         $t9, $t9, $a1
    /* C0A40 800D0240 FF002532 */  andi       $a1, $s1, 0xFF
    /* C0A44 800D0244 FF004232 */  andi       $v0, $s2, 0xFF
    /* C0A48 800D0248 2028A200 */  add        $a1, $a1, $v0 /* handwritten instruction */
    /* C0A4C 800D024C 42280500 */  srl        $a1, $a1, 1
    /* C0A50 800D0250 FF00A530 */  andi       $a1, $a1, 0xFF
    /* C0A54 800D0254 25C82503 */  or         $t9, $t9, $a1
    /* C0A58 800D0258 DB400308 */  j          .L800D036C
    /* C0A5C 800D025C 00000000 */   nop
  .L800D0260:
    /* C0A60 800D0260 00C89548 */  mtc2       $s5, $25 /* handwritten instruction */
    /* C0A64 800D0264 00D08348 */  mtc2       $v1, $26 /* handwritten instruction */
    /* C0A68 800D0268 FF00153C */  lui        $s5, (0xFF0000 >> 16)
    /* C0A6C 800D026C 24281502 */  and        $a1, $s0, $s5
    /* C0A70 800D0270 2410F500 */  and        $v0, $a3, $s5
    /* C0A74 800D0274 2028A200 */  add        $a1, $a1, $v0 /* handwritten instruction */
    /* C0A78 800D0278 42280500 */  srl        $a1, $a1, 1
    /* C0A7C 800D027C 24A8B500 */  and        $s5, $a1, $s5
    /* C0A80 800D0280 00FF013C */  lui        $at, (0xFF000000 >> 16)
    /* C0A84 800D0284 24100102 */  and        $v0, $s0, $at
    /* C0A88 800D0288 25A8A202 */  or         $s5, $s5, $v0
    /* C0A8C 800D028C 00FF0532 */  andi       $a1, $s0, 0xFF00
    /* C0A90 800D0290 00FFE230 */  andi       $v0, $a3, 0xFF00
    /* C0A94 800D0294 2028A200 */  add        $a1, $a1, $v0 /* handwritten instruction */
    /* C0A98 800D0298 42280500 */  srl        $a1, $a1, 1
    /* C0A9C 800D029C 00FFA530 */  andi       $a1, $a1, 0xFF00
    /* C0AA0 800D02A0 25A8A502 */  or         $s5, $s5, $a1
    /* C0AA4 800D02A4 FF000532 */  andi       $a1, $s0, 0xFF
    /* C0AA8 800D02A8 FF00E230 */  andi       $v0, $a3, 0xFF
    /* C0AAC 800D02AC 2028A200 */  add        $a1, $a1, $v0 /* handwritten instruction */
    /* C0AB0 800D02B0 42280500 */  srl        $a1, $a1, 1
    /* C0AB4 800D02B4 FF00A530 */  andi       $a1, $a1, 0xFF
    /* C0AB8 800D02B8 25A8A502 */  or         $s5, $s5, $a1
    /* C0ABC 800D02BC FF00033C */  lui        $v1, (0xFF0000 >> 16)
    /* C0AC0 800D02C0 24282302 */  and        $a1, $s1, $v1
    /* C0AC4 800D02C4 24104302 */  and        $v0, $s2, $v1
    /* C0AC8 800D02C8 2028A200 */  add        $a1, $a1, $v0 /* handwritten instruction */
    /* C0ACC 800D02CC 42280500 */  srl        $a1, $a1, 1
    /* C0AD0 800D02D0 2418A300 */  and        $v1, $a1, $v1
    /* C0AD4 800D02D4 00FF013C */  lui        $at, (0xFF000000 >> 16)
    /* C0AD8 800D02D8 24102102 */  and        $v0, $s1, $at
    /* C0ADC 800D02DC 25186200 */  or         $v1, $v1, $v0
    /* C0AE0 800D02E0 00FF2532 */  andi       $a1, $s1, 0xFF00
    /* C0AE4 800D02E4 00FF4232 */  andi       $v0, $s2, 0xFF00
    /* C0AE8 800D02E8 2028A200 */  add        $a1, $a1, $v0 /* handwritten instruction */
    /* C0AEC 800D02EC 42280500 */  srl        $a1, $a1, 1
    /* C0AF0 800D02F0 00FFA530 */  andi       $a1, $a1, 0xFF00
    /* C0AF4 800D02F4 25186500 */  or         $v1, $v1, $a1
    /* C0AF8 800D02F8 FF002532 */  andi       $a1, $s1, 0xFF
    /* C0AFC 800D02FC FF004232 */  andi       $v0, $s2, 0xFF
    /* C0B00 800D0300 2028A200 */  add        $a1, $a1, $v0 /* handwritten instruction */
    /* C0B04 800D0304 42280500 */  srl        $a1, $a1, 1
    /* C0B08 800D0308 FF00A530 */  andi       $a1, $a1, 0xFF
    /* C0B0C 800D030C 25186500 */  or         $v1, $v1, $a1
    /* C0B10 800D0310 FF00193C */  lui        $t9, (0xFF0000 >> 16)
    /* C0B14 800D0314 2428B902 */  and        $a1, $s5, $t9
    /* C0B18 800D0318 24107900 */  and        $v0, $v1, $t9
    /* C0B1C 800D031C 2028A200 */  add        $a1, $a1, $v0 /* handwritten instruction */
    /* C0B20 800D0320 42280500 */  srl        $a1, $a1, 1
    /* C0B24 800D0324 24C8B900 */  and        $t9, $a1, $t9
    /* C0B28 800D0328 00FF013C */  lui        $at, (0xFF000000 >> 16)
    /* C0B2C 800D032C 2410A102 */  and        $v0, $s5, $at
    /* C0B30 800D0330 25C82203 */  or         $t9, $t9, $v0
    /* C0B34 800D0334 00FFA532 */  andi       $a1, $s5, 0xFF00
    /* C0B38 800D0338 00FF6230 */  andi       $v0, $v1, 0xFF00
    /* C0B3C 800D033C 2028A200 */  add        $a1, $a1, $v0 /* handwritten instruction */
    /* C0B40 800D0340 42280500 */  srl        $a1, $a1, 1
    /* C0B44 800D0344 00FFA530 */  andi       $a1, $a1, 0xFF00
    /* C0B48 800D0348 25C82503 */  or         $t9, $t9, $a1
    /* C0B4C 800D034C FF00A532 */  andi       $a1, $s5, 0xFF
    /* C0B50 800D0350 FF006230 */  andi       $v0, $v1, 0xFF
    /* C0B54 800D0354 2028A200 */  add        $a1, $a1, $v0 /* handwritten instruction */
    /* C0B58 800D0358 42280500 */  srl        $a1, $a1, 1
    /* C0B5C 800D035C FF00A530 */  andi       $a1, $a1, 0xFF
    /* C0B60 800D0360 25C82503 */  or         $t9, $t9, $a1
    /* C0B64 800D0364 00C81548 */  mfc2       $s5, $25 /* handwritten instruction */
    /* C0B68 800D0368 00D00348 */  mfc2       $v1, $26 /* handwritten instruction */
  .L800D036C:
    /* C0B6C 800D036C 21280000 */  addu       $a1, $zero, $zero
    /* C0B70 800D0370 0008023C */  lui        $v0, (0x8000000 >> 16)
    /* C0B74 800D0374 27084000 */  not        $at, $v0
    /* C0B78 800D0378 0200A010 */  beqz       $a1, .L800D0384
    /* C0B7C 800D037C 24800102 */   and       $s0, $s0, $at
    /* C0B80 800D0380 21100000 */  addu       $v0, $zero, $zero
  .L800D0384:
    /* C0B84 800D0384 25800202 */  or         $s0, $s0, $v0
    /* C0B88 800D0388 040070AE */  sw         $s0, 0x4($s3)
    /* C0B8C 800D038C 080068AE */  sw         $t0, 0x8($s3)
    /* C0B90 800D0390 100075AE */  sw         $s5, 0x10($s3)
    /* C0B94 800D0394 14006CAE */  sw         $t4, 0x14($s3)
    /* C0B98 800D0398 1C0063AE */  sw         $v1, 0x1C($s3)
    /* C0B9C 800D039C 20006DAE */  sw         $t5, 0x20($s3)
    /* C0BA0 800D03A0 280079AE */  sw         $t9, 0x28($s3)
    /* C0BA4 800D03A4 2C0078AE */  sw         $t8, 0x2C($s3)
    /* C0BA8 800D03A8 801F163C */  lui        $s6, (0x1F800010 >> 16)
    /* C0BAC 800D03AC 1000D68E */  lw         $s6, (0x1F800010 & 0xFFFF)($s6)
    /* C0BB0 800D03B0 00000000 */  nop
    /* C0BB4 800D03B4 FCFFC532 */  andi       $a1, $s6, 0xFFFC
    /* C0BB8 800D03B8 2128B400 */  addu       $a1, $a1, $s4
    /* C0BBC 800D03BC 0000A28C */  lw         $v0, 0x0($a1)
    /* C0BC0 800D03C0 00000000 */  nop
    /* C0BC4 800D03C4 000062AE */  sw         $v0, 0x0($s3)
    /* C0BC8 800D03C8 0C000224 */  addiu      $v0, $zero, 0xC
    /* C0BCC 800D03CC 030062A2 */  sb         $v0, 0x3($s3)
    /* C0BD0 800D03D0 0000B3AC */  sw         $s3, 0x0($a1)
    /* C0BD4 800D03D4 0300A0A0 */  sb         $zero, 0x3($a1)
    /* C0BD8 800D03D8 1000A58F */  lw         $a1, 0x10($sp)
    /* C0BDC 800D03DC 00000000 */  nop
    /* C0BE0 800D03E0 2110BD00 */  addu       $v0, $a1, $sp
    /* C0BE4 800D03E4 000053AC */  sw         $s3, 0x0($v0)
    /* C0BE8 800D03E8 0400A524 */  addiu      $a1, $a1, 0x4
    /* C0BEC 800D03EC 1000A5AF */  sw         $a1, 0x10($sp)
    /* C0BF0 800D03F0 0008053C */  lui        $a1, (0x8000000 >> 16)
    /* C0BF4 800D03F4 2428B000 */  and        $a1, $a1, $s0
    /* C0BF8 800D03F8 0500A014 */  bnez       $a1, .L800D0410
    /* C0BFC 800D03FC 00000000 */   nop
    /* C0C00 800D0400 09000524 */  addiu      $a1, $zero, 0x9
    /* C0C04 800D0404 030065A2 */  sb         $a1, 0x3($s3)
    /* C0C08 800D0408 05410308 */  j          .L800D0414
    /* C0C0C 800D040C 28007326 */   addiu     $s3, $s3, 0x28
  .L800D0410:
    /* C0C10 800D0410 34007326 */  addiu      $s3, $s3, 0x34
  .L800D0414:
    /* C0C14 800D0414 10280000 */  mfhi       $a1
    /* C0C18 800D0418 0008023C */  lui        $v0, (0x8000000 >> 16)
    /* C0C1C 800D041C 27084000 */  not        $at, $v0
    /* C0C20 800D0420 0200A010 */  beqz       $a1, .L800D042C
    /* C0C24 800D0424 24A8A102 */   and       $s5, $s5, $at
    /* C0C28 800D0428 21100000 */  addu       $v0, $zero, $zero
  .L800D042C:
    /* C0C2C 800D042C 25A8A202 */  or         $s5, $s5, $v0
    /* C0C30 800D0430 040075AE */  sw         $s5, 0x4($s3)
    /* C0C34 800D0434 08006CAE */  sw         $t4, 0x8($s3)
    /* C0C38 800D0438 100071AE */  sw         $s1, 0x10($s3)
    /* C0C3C 800D043C 140069AE */  sw         $t1, 0x14($s3)
    /* C0C40 800D0440 1C0079AE */  sw         $t9, 0x1C($s3)
    /* C0C44 800D0444 200078AE */  sw         $t8, 0x20($s3)
    /* C0C48 800D0448 280077AE */  sw         $s7, 0x28($s3)
    /* C0C4C 800D044C 2C006EAE */  sw         $t6, 0x2C($s3)
    /* C0C50 800D0450 801F163C */  lui        $s6, (0x1F800014 >> 16)
    /* C0C54 800D0454 1400D68E */  lw         $s6, (0x1F800014 & 0xFFFF)($s6)
    /* C0C58 800D0458 00000000 */  nop
    /* C0C5C 800D045C FCFFC532 */  andi       $a1, $s6, 0xFFFC
    /* C0C60 800D0460 2128B400 */  addu       $a1, $a1, $s4
    /* C0C64 800D0464 0000A28C */  lw         $v0, 0x0($a1)
    /* C0C68 800D0468 00000000 */  nop
    /* C0C6C 800D046C 000062AE */  sw         $v0, 0x0($s3)
    /* C0C70 800D0470 0C000224 */  addiu      $v0, $zero, 0xC
    /* C0C74 800D0474 030062A2 */  sb         $v0, 0x3($s3)
    /* C0C78 800D0478 0000B3AC */  sw         $s3, 0x0($a1)
    /* C0C7C 800D047C 0300A0A0 */  sb         $zero, 0x3($a1)
    /* C0C80 800D0480 1000A58F */  lw         $a1, 0x10($sp)
    /* C0C84 800D0484 00000000 */  nop
    /* C0C88 800D0488 2110BD00 */  addu       $v0, $a1, $sp
    /* C0C8C 800D048C 000053AC */  sw         $s3, 0x0($v0)
    /* C0C90 800D0490 0400A524 */  addiu      $a1, $a1, 0x4
    /* C0C94 800D0494 1000A5AF */  sw         $a1, 0x10($sp)
    /* C0C98 800D0498 0008053C */  lui        $a1, (0x8000000 >> 16)
    /* C0C9C 800D049C 2428B500 */  and        $a1, $a1, $s5
    /* C0CA0 800D04A0 0500A014 */  bnez       $a1, .L800D04B8
    /* C0CA4 800D04A4 00000000 */   nop
    /* C0CA8 800D04A8 09000524 */  addiu      $a1, $zero, 0x9
    /* C0CAC 800D04AC 030065A2 */  sb         $a1, 0x3($s3)
    /* C0CB0 800D04B0 2F410308 */  j          .L800D04BC
    /* C0CB4 800D04B4 28007326 */   addiu     $s3, $s3, 0x28
  .L800D04B8:
    /* C0CB8 800D04B8 34007326 */  addiu      $s3, $s3, 0x34
  .L800D04BC:
    /* C0CBC 800D04BC 10280000 */  mfhi       $a1
    /* C0CC0 800D04C0 0008023C */  lui        $v0, (0x8000000 >> 16)
    /* C0CC4 800D04C4 27084000 */  not        $at, $v0
    /* C0CC8 800D04C8 0200A010 */  beqz       $a1, .L800D04D4
    /* C0CCC 800D04CC 24186100 */   and       $v1, $v1, $at
    /* C0CD0 800D04D0 21100000 */  addu       $v0, $zero, $zero
  .L800D04D4:
    /* C0CD4 800D04D4 25186200 */  or         $v1, $v1, $v0
    /* C0CD8 800D04D8 040063AE */  sw         $v1, 0x4($s3)
    /* C0CDC 800D04DC 08006DAE */  sw         $t5, 0x8($s3)
    /* C0CE0 800D04E0 100079AE */  sw         $t9, 0x10($s3)
    /* C0CE4 800D04E4 140078AE */  sw         $t8, 0x14($s3)
    /* C0CE8 800D04E8 1C0072AE */  sw         $s2, 0x1C($s3)
    /* C0CEC 800D04EC 20006AAE */  sw         $t2, 0x20($s3)
    /* C0CF0 800D04F0 28007EAE */  sw         $fp, 0x28($s3)
    /* C0CF4 800D04F4 2C006FAE */  sw         $t7, 0x2C($s3)
    /* C0CF8 800D04F8 801F163C */  lui        $s6, (0x1F800018 >> 16)
    /* C0CFC 800D04FC 1800D68E */  lw         $s6, (0x1F800018 & 0xFFFF)($s6)
    /* C0D00 800D0500 00000000 */  nop
    /* C0D04 800D0504 FCFFC532 */  andi       $a1, $s6, 0xFFFC
    /* C0D08 800D0508 2128B400 */  addu       $a1, $a1, $s4
    /* C0D0C 800D050C 0000A28C */  lw         $v0, 0x0($a1)
    /* C0D10 800D0510 00000000 */  nop
    /* C0D14 800D0514 000062AE */  sw         $v0, 0x0($s3)
    /* C0D18 800D0518 0C000224 */  addiu      $v0, $zero, 0xC
    /* C0D1C 800D051C 030062A2 */  sb         $v0, 0x3($s3)
    /* C0D20 800D0520 0000B3AC */  sw         $s3, 0x0($a1)
    /* C0D24 800D0524 0300A0A0 */  sb         $zero, 0x3($a1)
    /* C0D28 800D0528 1000A58F */  lw         $a1, 0x10($sp)
    /* C0D2C 800D052C 00000000 */  nop
    /* C0D30 800D0530 2110BD00 */  addu       $v0, $a1, $sp
    /* C0D34 800D0534 000053AC */  sw         $s3, 0x0($v0)
    /* C0D38 800D0538 0400A524 */  addiu      $a1, $a1, 0x4
    /* C0D3C 800D053C 1000A5AF */  sw         $a1, 0x10($sp)
    /* C0D40 800D0540 0008053C */  lui        $a1, (0x8000000 >> 16)
    /* C0D44 800D0544 2428A300 */  and        $a1, $a1, $v1
    /* C0D48 800D0548 0500A014 */  bnez       $a1, .L800D0560
    /* C0D4C 800D054C 00000000 */   nop
    /* C0D50 800D0550 09000524 */  addiu      $a1, $zero, 0x9
    /* C0D54 800D0554 030065A2 */  sb         $a1, 0x3($s3)
    /* C0D58 800D0558 59410308 */  j          .L800D0564
    /* C0D5C 800D055C 28007326 */   addiu     $s3, $s3, 0x28
  .L800D0560:
    /* C0D60 800D0560 34007326 */  addiu      $s3, $s3, 0x34
  .L800D0564:
    /* C0D64 800D0564 10280000 */  mfhi       $a1
    /* C0D68 800D0568 2A00A014 */  bnez       $a1, .L800D0614
    /* C0D6C 800D056C 00000000 */   nop
    /* C0D70 800D0570 0008023C */  lui        $v0, (0x8000000 >> 16)
    /* C0D74 800D0574 27084000 */  not        $at, $v0
    /* C0D78 800D0578 0200A010 */  beqz       $a1, .L800D0584
    /* C0D7C 800D057C 24C82103 */   and       $t9, $t9, $at
    /* C0D80 800D0580 21100000 */  addu       $v0, $zero, $zero
  .L800D0584:
    /* C0D84 800D0584 25C82203 */  or         $t9, $t9, $v0
    /* C0D88 800D0588 040079AE */  sw         $t9, 0x4($s3)
    /* C0D8C 800D058C 080078AE */  sw         $t8, 0x8($s3)
    /* C0D90 800D0590 100077AE */  sw         $s7, 0x10($s3)
    /* C0D94 800D0594 14006EAE */  sw         $t6, 0x14($s3)
    /* C0D98 800D0598 1C007EAE */  sw         $fp, 0x1C($s3)
    /* C0D9C 800D059C 20006FAE */  sw         $t7, 0x20($s3)
    /* C0DA0 800D05A0 280067AE */  sw         $a3, 0x28($s3)
    /* C0DA4 800D05A4 2C006BAE */  sw         $t3, 0x2C($s3)
    /* C0DA8 800D05A8 801F163C */  lui        $s6, (0x1F80001C >> 16)
    /* C0DAC 800D05AC 1C00D68E */  lw         $s6, (0x1F80001C & 0xFFFF)($s6)
    /* C0DB0 800D05B0 00000000 */  nop
    /* C0DB4 800D05B4 FCFFC532 */  andi       $a1, $s6, 0xFFFC
    /* C0DB8 800D05B8 2128B400 */  addu       $a1, $a1, $s4
    /* C0DBC 800D05BC 0000A28C */  lw         $v0, 0x0($a1)
    /* C0DC0 800D05C0 00000000 */  nop
    /* C0DC4 800D05C4 000062AE */  sw         $v0, 0x0($s3)
    /* C0DC8 800D05C8 0C000224 */  addiu      $v0, $zero, 0xC
    /* C0DCC 800D05CC 030062A2 */  sb         $v0, 0x3($s3)
    /* C0DD0 800D05D0 0000B3AC */  sw         $s3, 0x0($a1)
    /* C0DD4 800D05D4 0300A0A0 */  sb         $zero, 0x3($a1)
    /* C0DD8 800D05D8 1000A58F */  lw         $a1, 0x10($sp)
    /* C0DDC 800D05DC 00000000 */  nop
    /* C0DE0 800D05E0 2110BD00 */  addu       $v0, $a1, $sp
    /* C0DE4 800D05E4 000053AC */  sw         $s3, 0x0($v0)
    /* C0DE8 800D05E8 0400A524 */  addiu      $a1, $a1, 0x4
    /* C0DEC 800D05EC 1000A5AF */  sw         $a1, 0x10($sp)
    /* C0DF0 800D05F0 0008053C */  lui        $a1, (0x8000000 >> 16)
    /* C0DF4 800D05F4 2428B900 */  and        $a1, $a1, $t9
    /* C0DF8 800D05F8 0500A014 */  bnez       $a1, .L800D0610
    /* C0DFC 800D05FC 00000000 */   nop
    /* C0E00 800D0600 09000524 */  addiu      $a1, $zero, 0x9
    /* C0E04 800D0604 030065A2 */  sb         $a1, 0x3($s3)
    /* C0E08 800D0608 85410308 */  j          .L800D0614
    /* C0E0C 800D060C 28007326 */   addiu     $s3, $s3, 0x28
  .L800D0610:
    /* C0E10 800D0610 34007326 */  addiu      $s3, $s3, 0x34
  .L800D0614:
    /* C0E14 800D0614 5000A78F */  lw         $a3, 0x50($sp)
    /* C0E18 800D0618 1000A68F */  lw         $a2, 0x10($sp)
    /* C0E1C 800D061C 1800E010 */  beqz       $a3, .L800D0680
    /* C0E20 800D0620 82300600 */   srl       $a2, $a2, 2
    /* C0E24 800D0624 2118A003 */  addu       $v1, $sp, $zero
  .L800D0628:
    /* C0E28 800D0628 1500C010 */  beqz       $a2, .L800D0680
    /* C0E2C 800D062C 0000648C */   lw        $a0, 0x0($v1)
    /* C0E30 800D0630 00000000 */  nop
    /* C0E34 800D0634 04008F8C */  lw         $t7, 0x4($a0)
    /* C0E38 800D0638 08008CC8 */  lwc2       $12, 0x8($a0)
    /* C0E3C 800D063C 14008DC8 */  lwc2       $13, 0x14($a0)
    /* C0E40 800D0640 20008EC8 */  lwc2       $14, 0x20($a0)
    /* C0E44 800D0644 2C008B8C */  lw         $t3, 0x2C($a0)
    /* C0E48 800D0648 00080E3C */  lui        $t6, (0x8000000 >> 16)
    /* C0E4C 800D064C 2478EE01 */  and        $t7, $t7, $t6
    /* C0E50 800D0650 2678E001 */  xor        $t7, $t7, $zero
    /* C0E54 800D0654 0100EF2D */  sltiu      $t7, $t7, 0x1
    /* C0E58 800D0658 7A3D030C */  jal        func_800CF5E8
    /* C0E5C 800D065C 00000000 */   nop
    /* C0E60 800D0660 03004010 */  beqz       $v0, .L800D0670
    /* C0E64 800D0664 00000000 */   nop
    /* C0E68 800D0668 403E030C */  jal        iegsSubdivideH4
    /* C0E6C 800D066C 00000000 */   nop
  .L800D0670:
    /* C0E70 800D0670 5000A78F */  lw         $a3, 0x50($sp)
    /* C0E74 800D0674 FFFFC620 */  addi       $a2, $a2, -0x1 /* handwritten instruction */
    /* C0E78 800D0678 8A410308 */  j          .L800D0628
    /* C0E7C 800D067C 04006324 */   addiu     $v1, $v1, 0x4
  .L800D0680:
    /* C0E80 800D0680 5000A78F */  lw         $a3, 0x50($sp)
    /* C0E84 800D0684 4C00A38F */  lw         $v1, 0x4C($sp)
    /* C0E88 800D0688 4800A68F */  lw         $a2, 0x48($sp)
    /* C0E8C 800D068C 4400A58F */  lw         $a1, 0x44($sp)
    /* C0E90 800D0690 4000A48F */  lw         $a0, 0x40($sp)
    /* C0E94 800D0694 3C00BE8F */  lw         $fp, 0x3C($sp)
    /* C0E98 800D0698 3800BF8F */  lw         $ra, 0x38($sp)
    /* C0E9C 800D069C 3400B08F */  lw         $s0, 0x34($sp)
    /* C0EA0 800D06A0 3000B78F */  lw         $s7, 0x30($sp)
    /* C0EA4 800D06A4 2C00B68F */  lw         $s6, 0x2C($sp)
    /* C0EA8 800D06A8 2800B58F */  lw         $s5, 0x28($sp)
    /* C0EAC 800D06AC 2400B48F */  lw         $s4, 0x24($sp)
    /* C0EB0 800D06B0 1C00B28F */  lw         $s2, 0x1C($sp)
    /* C0EB4 800D06B4 1800B18F */  lw         $s1, 0x18($sp)
    /* C0EB8 800D06B8 5400BD27 */  addiu      $sp, $sp, 0x54
    /* C0EBC 800D06BC 0800E003 */  jr         $ra
    /* C0EC0 800D06C0 00000000 */   nop
endlabel iegsSubdivideH4

/* Handwritten function */

glabel EGSDisplayEMDOnScreen
    /* C0EC4 800D06C4 00008048 */  mtc2       $zero, $0 /* handwritten instruction */
    /* C0EC8 800D06C8 00088048 */  mtc2       $zero, $1 /* handwritten instruction */
    /* C0ECC 800D06CC 00000000 */  nop
    /* C0ED0 800D06D0 00000000 */  nop
    /* C0ED4 800D06D4 0100184A */  rtps
    /* C0ED8 800D06D8 00000000 */  nop
    /* C0EDC 800D06DC 00980948 */  mfc2       $t1, $19 /* handwritten instruction */
    /* C0EE0 800D06E0 00000000 */  nop
    /* C0EE4 800D06E4 21582001 */  addu       $t3, $t1, $zero
    /* C0EE8 800D06E8 12002019 */  blez       $t1, .L800D0734
    /* C0EEC 800D06EC 21100000 */   addu      $v0, $zero, $zero
    /* C0EF0 800D06F0 22482401 */  sub        $t1, $t1, $a0 /* handwritten instruction */
    /* C0EF4 800D06F4 0F00201D */  bgtz       $t1, .L800D0734
    /* C0EF8 800D06F8 21100000 */   addu      $v0, $zero, $zero
    /* C0EFC 800D06FC 00700948 */  mfc2       $t1, $14 /* handwritten instruction */
    /* C0F00 800D0700 00000000 */  nop
    /* C0F04 800D0704 FFFF2A31 */  andi       $t2, $t1, 0xFFFF
    /* C0F08 800D0708 00540A00 */  sll        $t2, $t2, 16
    /* C0F0C 800D070C 03540A00 */  sra        $t2, $t2, 16
    /* C0F10 800D0710 02004105 */  bgez       $t2, .L800D071C
    /* C0F14 800D0714 00000000 */   nop
    /* C0F18 800D0718 22500A00 */  neg        $t2, $t2 /* handwritten instruction */
  .L800D071C:
    /* C0F1C 800D071C 22504501 */  sub        $t2, $t2, $a1 /* handwritten instruction */
    /* C0F20 800D0720 04004105 */  bgez       $t2, .L800D0734
    /* C0F24 800D0724 21100000 */   addu      $v0, $zero, $zero
    /* C0F28 800D0728 20106B01 */  add        $v0, $t3, $t3 /* handwritten instruction */
    /* C0F2C 800D072C 20104B00 */  add        $v0, $v0, $t3 /* handwritten instruction */
    /* C0F30 800D0730 82100200 */  srl        $v0, $v0, 2
  .L800D0734:
    /* C0F34 800D0734 0800E003 */  jr         $ra
    /* C0F38 800D0738 00000000 */   nop
endlabel EGSDisplayEMDOnScreen

/* Handwritten function */

glabel EGSDisplaySortDamage
    /* C0F3C 800D073C 282E183C */  lui        $t8, (0x2E282828 >> 16)
    /* C0F40 800D0740 28281837 */  ori        $t8, $t8, (0x2E282828 & 0xFFFF)
    /* C0F44 800D0744 0300A010 */  beqz       $a1, .L800D0754
    /* C0F48 800D0748 00000000 */   nop
    /* C0F4C 800D074C 002E183C */  lui        $t8, (0x2E002800 >> 16)
    /* C0F50 800D0750 00281837 */  ori        $t8, $t8, (0x2E002800 & 0xFFFF)
  .L800D0754:
    /* C0F54 800D0754 1380053C */  lui        $a1, %hi(GsOUT_PACKET_P)
    /* C0F58 800D0758 E8C8A58C */  lw         $a1, %lo(GsOUT_PACKET_P)($a1)
    /* C0F5C 800D075C 09000D24 */  addiu      $t5, $zero, 0x9
    /* C0F60 800D0760 000080C8 */  lwc2       $0, 0x0($a0)
    /* C0F64 800D0764 040081C8 */  lwc2       $1, 0x4($a0)
    /* C0F68 800D0768 080082C8 */  lwc2       $2, 0x8($a0)
    /* C0F6C 800D076C 0C0083C8 */  lwc2       $3, 0xC($a0)
    /* C0F70 800D0770 180084C8 */  lwc2       $4, 0x18($a0)
    /* C0F74 800D0774 1C0085C8 */  lwc2       $5, 0x1C($a0)
    /* C0F78 800D0778 00000000 */  nop
    /* C0F7C 800D077C 00000000 */  nop
    /* C0F80 800D0780 3000284A */  rtpt
    /* C0F84 800D0784 00800E48 */  mfc2       $t6, $16 /* handwritten instruction */
    /* C0F88 800D0788 00880948 */  mfc2       $t1, $17 /* handwritten instruction */
    /* C0F8C 800D078C 00000000 */  nop
    /* C0F90 800D0790 2070C901 */  add        $t6, $t6, $t1 /* handwritten instruction */
    /* C0F94 800D0794 00900948 */  mfc2       $t1, $18 /* handwritten instruction */
    /* C0F98 800D0798 00000000 */  nop
    /* C0F9C 800D079C 2070C901 */  add        $t6, $t6, $t1 /* handwritten instruction */
    /* C0FA0 800D07A0 82700E00 */  srl        $t6, $t6, 2
    /* C0FA4 800D07A4 CEFFCE21 */  addi       $t6, $t6, -0x32 /* handwritten instruction */
    /* C0FA8 800D07A8 3200C129 */  slti       $at, $t6, 0x32
    /* C0FAC 800D07AC 2C002014 */  bnez       $at, .L800D0860
    /* C0FB0 800D07B0 00000000 */   nop
    /* C0FB4 800D07B4 0110C129 */  slti       $at, $t6, 0x1001
    /* C0FB8 800D07B8 29002010 */  beqz       $at, .L800D0860
    /* C0FBC 800D07BC 00000000 */   nop
    /* C0FC0 800D07C0 0600404B */  nclip
    /* C0FC4 800D07C4 00C00848 */  mfc2       $t0, $24 /* handwritten instruction */
    /* C0FC8 800D07C8 00000000 */  nop
    /* C0FCC 800D07CC 24000005 */  bltz       $t0, .L800D0860
    /* C0FD0 800D07D0 00000000 */   nop
    /* C0FD4 800D07D4 0400B8AC */  sw         $t8, 0x4($a1)
    /* C0FD8 800D07D8 0800ACE8 */  swc2       $12, 0x8($a1)
    /* C0FDC 800D07DC 0000E88C */  lw         $t0, 0x0($a3)
    /* C0FE0 800D07E0 00000000 */  nop
    /* C0FE4 800D07E4 0C00A8AC */  sw         $t0, 0xC($a1)
    /* C0FE8 800D07E8 1000ADE8 */  swc2       $13, 0x10($a1)
    /* C0FEC 800D07EC 0400E88C */  lw         $t0, 0x4($a3)
    /* C0FF0 800D07F0 00000000 */  nop
    /* C0FF4 800D07F4 1400A8AC */  sw         $t0, 0x14($a1)
    /* C0FF8 800D07F8 1800AEE8 */  swc2       $14, 0x18($a1)
    /* C0FFC 800D07FC 0800E88C */  lw         $t0, 0x8($a3)
    /* C1000 800D0800 00000000 */  nop
    /* C1004 800D0804 1C00A8AC */  sw         $t0, 0x1C($a1)
    /* C1008 800D0808 100080C8 */  lwc2       $0, 0x10($a0)
    /* C100C 800D080C 140081C8 */  lwc2       $1, 0x14($a0)
    /* C1010 800D0810 00000000 */  nop
    /* C1014 800D0814 00000000 */  nop
    /* C1018 800D0818 0100184A */  rtps
    /* C101C 800D081C 00000000 */  nop
    /* C1020 800D0820 2000AEE8 */  swc2       $14, 0x20($a1)
    /* C1024 800D0824 0C00E88C */  lw         $t0, 0xC($a3)
    /* C1028 800D0828 00000000 */  nop
    /* C102C 800D082C 2400A8AC */  sw         $t0, 0x24($a1)
    /* C1030 800D0830 FCFFC831 */  andi       $t0, $t6, 0xFFFC
    /* C1034 800D0834 2148C000 */  addu       $t1, $a2, $zero
    /* C1038 800D0838 21400901 */  addu       $t0, $t0, $t1
    /* C103C 800D083C 0000098D */  lw         $t1, 0x0($t0)
    /* C1040 800D0840 00000000 */  nop
    /* C1044 800D0844 0000A9AC */  sw         $t1, 0x0($a1)
    /* C1048 800D0848 0300ADA0 */  sb         $t5, 0x3($a1)
    /* C104C 800D084C 000005AD */  sw         $a1, 0x0($t0)
    /* C1050 800D0850 030000A1 */  sb         $zero, 0x3($t0)
    /* C1054 800D0854 2800A524 */  addiu      $a1, $a1, 0x28
    /* C1058 800D0858 1380013C */  lui        $at, %hi(GsOUT_PACKET_P)
    /* C105C 800D085C E8C825AC */  sw         $a1, %lo(GsOUT_PACKET_P)($at)
  .L800D0860:
    /* C1060 800D0860 0800E003 */  jr         $ra
    /* C1064 800D0864 00000000 */   nop
endlabel EGSDisplaySortDamage

/* Handwritten function */

glabel EGSDisplaySectorOnScreen
    /* C1068 800D0868 0000888C */  lw         $t0, 0x0($a0)
    /* C106C 800D086C 0800898C */  lw         $t1, 0x8($a0)
    /* C1070 800D0870 10008A8C */  lw         $t2, 0x10($a0)
    /* C1074 800D0874 18008B8C */  lw         $t3, 0x18($a0)
    /* C1078 800D0878 04008C8C */  lw         $t4, 0x4($a0)
    /* C107C 800D087C 14008D8C */  lw         $t5, 0x14($a0)
    /* C1080 800D0880 FFFF0831 */  andi       $t0, $t0, 0xFFFF
    /* C1084 800D0884 FFFF2931 */  andi       $t1, $t1, 0xFFFF
    /* C1088 800D0888 FFFF4A31 */  andi       $t2, $t2, 0xFFFF
    /* C108C 800D088C FFFF6B31 */  andi       $t3, $t3, 0xFFFF
    /* C1090 800D0890 00640C00 */  sll        $t4, $t4, 16
    /* C1094 800D0894 25700C01 */  or         $t6, $t0, $t4
    /* C1098 800D0898 00008E48 */  mtc2       $t6, $0 /* handwritten instruction */
    /* C109C 800D089C 00088948 */  mtc2       $t1, $1 /* handwritten instruction */
    /* C10A0 800D08A0 00108E48 */  mtc2       $t6, $2 /* handwritten instruction */
    /* C10A4 800D08A4 00188B48 */  mtc2       $t3, $3 /* handwritten instruction */
    /* C10A8 800D08A8 25704C01 */  or         $t6, $t2, $t4
    /* C10AC 800D08AC 00208E48 */  mtc2       $t6, $4 /* handwritten instruction */
    /* C10B0 800D08B0 00288948 */  mtc2       $t1, $5 /* handwritten instruction */
    /* C10B4 800D08B4 00000000 */  nop
    /* C10B8 800D08B8 00000000 */  nop
    /* C10BC 800D08BC 3000284A */  rtpt
    /* C10C0 800D08C0 00000000 */  nop
    /* C10C4 800D08C4 00880F48 */  mfc2       $t7, $17 /* handwritten instruction */
    /* C10C8 800D08C8 00901848 */  mfc2       $t8, $18 /* handwritten instruction */
    /* C10CC 800D08CC 00981948 */  mfc2       $t9, $19 /* handwritten instruction */
    /* C10D0 800D08D0 2078F801 */  add        $t7, $t7, $t8 /* handwritten instruction */
    /* C10D4 800D08D4 2078F901 */  add        $t7, $t7, $t9 /* handwritten instruction */
    /* C10D8 800D08D8 2300E015 */  bnez       $t7, .L800D0968
    /* C10DC 800D08DC 01001924 */   addiu     $t9, $zero, 0x1
    /* C10E0 800D08E0 00008E48 */  mtc2       $t6, $0 /* handwritten instruction */
    /* C10E4 800D08E4 00088B48 */  mtc2       $t3, $1 /* handwritten instruction */
    /* C10E8 800D08E8 FFFFCE31 */  andi       $t6, $t6, 0xFFFF
    /* C10EC 800D08EC 006C0D00 */  sll        $t5, $t5, 16
    /* C10F0 800D08F0 2570CD01 */  or         $t6, $t6, $t5
    /* C10F4 800D08F4 00108E48 */  mtc2       $t6, $2 /* handwritten instruction */
    /* C10F8 800D08F8 00188B48 */  mtc2       $t3, $3 /* handwritten instruction */
    /* C10FC 800D08FC 00208E48 */  mtc2       $t6, $4 /* handwritten instruction */
    /* C1100 800D0900 00288948 */  mtc2       $t1, $5 /* handwritten instruction */
    /* C1104 800D0904 00000000 */  nop
    /* C1108 800D0908 00000000 */  nop
    /* C110C 800D090C 3000284A */  rtpt
    /* C1110 800D0910 00000000 */  nop
    /* C1114 800D0914 00880F48 */  mfc2       $t7, $17 /* handwritten instruction */
    /* C1118 800D0918 00901848 */  mfc2       $t8, $18 /* handwritten instruction */
    /* C111C 800D091C 00981948 */  mfc2       $t9, $19 /* handwritten instruction */
    /* C1120 800D0920 2078F801 */  add        $t7, $t7, $t8 /* handwritten instruction */
    /* C1124 800D0924 2078F901 */  add        $t7, $t7, $t9 /* handwritten instruction */
    /* C1128 800D0928 0F00E015 */  bnez       $t7, .L800D0968
    /* C112C 800D092C 01001924 */   addiu     $t9, $zero, 0x1
    /* C1130 800D0930 00740D00 */  sll        $t6, $t5, 16
    /* C1134 800D0934 2570C801 */  or         $t6, $t6, $t0
    /* C1138 800D0938 00008E48 */  mtc2       $t6, $0 /* handwritten instruction */
    /* C113C 800D093C 00088B48 */  mtc2       $t3, $1 /* handwritten instruction */
    /* C1140 800D0940 00108E48 */  mtc2       $t6, $2 /* handwritten instruction */
    /* C1144 800D0944 00188948 */  mtc2       $t1, $3 /* handwritten instruction */
    /* C1148 800D0948 00000000 */  nop
    /* C114C 800D094C 00000000 */  nop
    /* C1150 800D0950 3000284A */  rtpt
    /* C1154 800D0954 00000000 */  nop
    /* C1158 800D0958 00901948 */  mfc2       $t9, $18 /* handwritten instruction */
    /* C115C 800D095C 00981848 */  mfc2       $t8, $19 /* handwritten instruction */
    /* C1160 800D0960 00000000 */  nop
    /* C1164 800D0964 20C83803 */  add        $t9, $t9, $t8 /* handwritten instruction */
  .L800D0968:
    /* C1168 800D0968 0800E003 */  jr         $ra
    /* C116C 800D096C 21102003 */   addu      $v0, $t9, $zero
endlabel EGSDisplaySectorOnScreen

dlabel gTotal
    .word 0x00000000
enddlabel gTotal

dlabel gIn
    .word 0x00000000
enddlabel gIn

/* Handwritten function */

glabel EGSDisplayLOSSectorPolys
    /* C1178 800D0978 94FFBD27 */  addiu      $sp, $sp, -0x6C
    /* C117C 800D097C 1800B1AF */  sw         $s1, 0x18($sp)
    /* C1180 800D0980 1C00B2AF */  sw         $s2, 0x1C($sp)
    /* C1184 800D0984 2000B3AF */  sw         $s3, 0x20($sp)
    /* C1188 800D0988 2400B4AF */  sw         $s4, 0x24($sp)
    /* C118C 800D098C 2800B5AF */  sw         $s5, 0x28($sp)
    /* C1190 800D0990 2C00B6AF */  sw         $s6, 0x2C($sp)
    /* C1194 800D0994 3000B7AF */  sw         $s7, 0x30($sp)
    /* C1198 800D0998 3400B0AF */  sw         $s0, 0x34($sp)
    /* C119C 800D099C 3800BFAF */  sw         $ra, 0x38($sp)
    /* C11A0 800D09A0 3C00BEAF */  sw         $fp, 0x3C($sp)
    /* C11A4 800D09A4 4C00A4AF */  sw         $a0, 0x4C($sp)
    /* C11A8 800D09A8 6E420308 */  j          .L800D09B8
    /* C11AC 800D09AC FCFF8924 */   addiu     $t1, $a0, -0x4
  .L800D09B0:
    /* C11B0 800D09B0 4C00A48F */  lw         $a0, 0x4C($sp)
    /* C11B4 800D09B4 6800A98F */  lw         $t1, 0x68($sp)
  .L800D09B8:
    /* C11B8 800D09B8 6400BE8F */  lw         $fp, 0x64($sp)
    /* C11BC 800D09BC 04002925 */  addiu      $t1, $t1, 0x4
    /* C11C0 800D09C0 04002C8D */  lw         $t4, 0x4($t1)
    /* C11C4 800D09C4 FFFF0124 */  addiu      $at, $zero, -0x1
    /* C11C8 800D09C8 AC008111 */  beq        $t4, $at, .L800D0C7C
    /* C11CC 800D09CC 00000000 */   nop
    /* C11D0 800D09D0 6800A9AF */  sw         $t1, 0x68($sp)
    /* C11D4 800D09D4 21208001 */  addu       $a0, $t4, $zero
    /* C11D8 800D09D8 0D80083C */  lui        $t0, %hi(gTotal)
    /* C11DC 800D09DC 7009088D */  lw         $t0, %lo(gTotal)($t0)
    /* C11E0 800D09E0 00000000 */  nop
    /* C11E4 800D09E4 01000825 */  addiu      $t0, $t0, 0x1
    /* C11E8 800D09E8 0D80013C */  lui        $at, %hi(gTotal)
    /* C11EC 800D09EC 700928AC */  sw         $t0, %lo(gTotal)($at)
    /* C11F0 800D09F0 3600A014 */  bnez       $a1, .L800D0ACC
    /* C11F4 800D09F4 10009984 */   lh        $t9, 0x10($a0)
    /* C11F8 800D09F8 12008F84 */  lh         $t7, 0x12($a0)
    /* C11FC 800D09FC 08009484 */  lh         $s4, 0x8($a0)
    /* C1200 800D0A00 0A009584 */  lh         $s5, 0xA($a0)
    /* C1204 800D0A04 0C009684 */  lh         $s6, 0xC($a0)
    /* C1208 800D0A08 0E009784 */  lh         $s7, 0xE($a0)
    /* C120C 800D0A0C 2078F901 */  add        $t7, $t7, $t9 /* handwritten instruction */
    /* C1210 800D0A10 43780F00 */  sra        $t7, $t7, 1
    /* C1214 800D0A14 007C0F00 */  sll        $t7, $t7, 16
    /* C1218 800D0A18 FFFF9432 */  andi       $s4, $s4, 0xFFFF
    /* C121C 800D0A1C 25A08F02 */  or         $s4, $s4, $t7
    /* C1220 800D0A20 FFFFD632 */  andi       $s6, $s6, 0xFFFF
    /* C1224 800D0A24 25B0CF02 */  or         $s6, $s6, $t7
    /* C1228 800D0A28 00009448 */  mtc2       $s4, $0 /* handwritten instruction */
    /* C122C 800D0A2C 00089548 */  mtc2       $s5, $1 /* handwritten instruction */
    /* C1230 800D0A30 00109448 */  mtc2       $s4, $2 /* handwritten instruction */
    /* C1234 800D0A34 00189748 */  mtc2       $s7, $3 /* handwritten instruction */
    /* C1238 800D0A38 00209648 */  mtc2       $s6, $4 /* handwritten instruction */
    /* C123C 800D0A3C 00289548 */  mtc2       $s5, $5 /* handwritten instruction */
    /* C1240 800D0A40 00000000 */  nop
    /* C1244 800D0A44 00000000 */  nop
    /* C1248 800D0A48 3000284A */  rtpt
    /* C124C 800D0A4C 00880848 */  mfc2       $t0, $17 /* handwritten instruction */
    /* C1250 800D0A50 00900948 */  mfc2       $t1, $18 /* handwritten instruction */
    /* C1254 800D0A54 00980A48 */  mfc2       $t2, $19 /* handwritten instruction */
    /* C1258 800D0A58 00600F48 */  mfc2       $t7, $12 /* handwritten instruction */
    /* C125C 800D0A5C 00681848 */  mfc2       $t8, $13 /* handwritten instruction */
    /* C1260 800D0A60 00701948 */  mfc2       $t9, $14 /* handwritten instruction */
    /* C1264 800D0A64 00009648 */  mtc2       $s6, $0 /* handwritten instruction */
    /* C1268 800D0A68 00089748 */  mtc2       $s7, $1 /* handwritten instruction */
    /* C126C 800D0A6C 00000000 */  nop
    /* C1270 800D0A70 00000000 */  nop
    /* C1274 800D0A74 0100184A */  rtps
    /* C1278 800D0A78 00980B48 */  mfc2       $t3, $19 /* handwritten instruction */
    /* C127C 800D0A7C 20600901 */  add        $t4, $t0, $t1 /* handwritten instruction */
    /* C1280 800D0A80 20608A01 */  add        $t4, $t4, $t2 /* handwritten instruction */
    /* C1284 800D0A84 20608B01 */  add        $t4, $t4, $t3 /* handwritten instruction */
    /* C1288 800D0A88 C9FF8011 */  beqz       $t4, .L800D09B0
    /* C128C 800D0A8C 007C0F00 */   sll       $t7, $t7, 16
    /* C1290 800D0A90 0E000011 */  beqz       $t0, .L800D0ACC
    /* C1294 800D0A94 00C41800 */   sll       $t8, $t8, 16
    /* C1298 800D0A98 0C002011 */  beqz       $t1, .L800D0ACC
    /* C129C 800D0A9C 00CC1900 */   sll       $t9, $t9, 16
    /* C12A0 800D0AA0 00700E48 */  mfc2       $t6, $14 /* handwritten instruction */
    /* C12A4 800D0AA4 09004011 */  beqz       $t2, .L800D0ACC
    /* C12A8 800D0AA8 00740E00 */   sll       $t6, $t6, 16
    /* C12AC 800D0AAC 07006011 */  beqz       $t3, .L800D0ACC
    /* C12B0 800D0AB0 2640F801 */   xor       $t0, $t7, $t8
    /* C12B4 800D0AB4 05000005 */  bltz       $t0, .L800D0ACC
    /* C12B8 800D0AB8 2640F901 */   xor       $t0, $t7, $t9
    /* C12BC 800D0ABC 03000005 */  bltz       $t0, .L800D0ACC
    /* C12C0 800D0AC0 2640EE01 */   xor       $t0, $t7, $t6
    /* C12C4 800D0AC4 BAFF0105 */  bgez       $t0, .L800D09B0
    /* C12C8 800D0AC8 00000000 */   nop
  .L800D0ACC:
    /* C12CC 800D0ACC 0D80083C */  lui        $t0, %hi(gIn)
    /* C12D0 800D0AD0 7409088D */  lw         $t0, %lo(gIn)($t0)
    /* C12D4 800D0AD4 00000000 */  nop
    /* C12D8 800D0AD8 01000825 */  addiu      $t0, $t0, 0x1
    /* C12DC 800D0ADC 0D80013C */  lui        $at, %hi(gIn)
    /* C12E0 800D0AE0 740928AC */  sw         $t0, %lo(gIn)($at)
    /* C12E4 800D0AE4 06008984 */  lh         $t1, 0x6($a0)
    /* C12E8 800D0AE8 00000000 */  nop
    /* C12EC 800D0AEC 02002925 */  addiu      $t1, $t1, 0x2
    /* C12F0 800D0AF0 03000A24 */  addiu      $t2, $zero, 0x3
    /* C12F4 800D0AF4 1A002A01 */  div        $zero, $t1, $t2
    /* C12F8 800D0AF8 801F033C */  lui        $v1, (0x1F800000 >> 16)
    /* C12FC 800D0AFC 2400928C */  lw         $s2, 0x24($a0)
    /* C1300 800D0B00 2C009124 */  addiu      $s1, $a0, 0x2C
    /* C1304 800D0B04 20904402 */  add        $s2, $s2, $a0 /* handwritten instruction */
    /* C1308 800D0B08 21404002 */  addu       $t0, $s2, $zero
    /* C130C 800D0B0C 12480000 */  mflo       $t1
    /* C1310 800D0B10 21506000 */  addu       $t2, $v1, $zero
  .L800D0B14:
    /* C1314 800D0B14 000000C9 */  lwc2       $0, 0x0($t0)
    /* C1318 800D0B18 040001C9 */  lwc2       $1, 0x4($t0)
    /* C131C 800D0B1C 080002C9 */  lwc2       $2, 0x8($t0)
    /* C1320 800D0B20 0C0003C9 */  lwc2       $3, 0xC($t0)
    /* C1324 800D0B24 100004C9 */  lwc2       $4, 0x10($t0)
    /* C1328 800D0B28 140005C9 */  lwc2       $5, 0x14($t0)
    /* C132C 800D0B2C 00000000 */  nop
    /* C1330 800D0B30 00000000 */  nop
    /* C1334 800D0B34 3000284A */  rtpt
    /* C1338 800D0B38 18000825 */  addiu      $t0, $t0, 0x18
    /* C133C 800D0B3C FFFF2921 */  addi       $t1, $t1, -0x1 /* handwritten instruction */
    /* C1340 800D0B40 00004CE9 */  swc2       $12, (0x1F800000 & 0xFFFF)($t2)
    /* C1344 800D0B44 040051E9 */  swc2       $17, (0x1F800004 & 0xFFFF)($t2)
    /* C1348 800D0B48 0C004DE9 */  swc2       $13, (0x1F80000C & 0xFFFF)($t2)
    /* C134C 800D0B4C 100052E9 */  swc2       $18, (0x1F800010 & 0xFFFF)($t2)
    /* C1350 800D0B50 18004EE9 */  swc2       $14, (0x1F800018 & 0xFFFF)($t2)
    /* C1354 800D0B54 1C0053E9 */  swc2       $19, (0x1F80001C & 0xFFFF)($t2)
    /* C1358 800D0B58 EEFF2015 */  bnez       $t1, .L800D0B14
    /* C135C 800D0B5C 24004A25 */   addiu     $t2, $t2, (0x1F800024 & 0xFFFF)
    /* C1360 800D0B60 04009784 */  lh         $s7, 0x4($a0)
    /* C1364 800D0B64 FF7F103C */  lui        $s0, (0x7FFFFFFF >> 16)
    /* C1368 800D0B68 FFFF1036 */  ori        $s0, $s0, (0x7FFFFFFF & 0xFFFF)
  .L800D0B6C:
    /* C136C 800D0B6C 0000388E */  lw         $t8, 0x0($s1)
    /* C1370 800D0B70 0400298E */  lw         $t1, 0x4($s1)
    /* C1374 800D0B74 08002A8E */  lw         $t2, 0x8($s1)
    /* C1378 800D0B78 82450900 */  srl        $t0, $t1, 22
    /* C137C 800D0B7C FC030831 */  andi       $t0, $t0, 0x3FC
    /* C1380 800D0B80 824B0A00 */  srl        $t1, $t2, 14
    /* C1384 800D0B84 FC032931 */  andi       $t1, $t1, 0x3FC
    /* C1388 800D0B88 80C80A00 */  sll        $t9, $t2, 2
    /* C138C 800D0B8C FC033933 */  andi       $t9, $t9, 0x3FC
    /* C1390 800D0B90 82550A00 */  srl        $t2, $t2, 22
    /* C1394 800D0B94 FC034A31 */  andi       $t2, $t2, 0x3FC
    /* C1398 800D0B98 21400301 */  addu       $t0, $t0, $v1
    /* C139C 800D0B9C 21482301 */  addu       $t1, $t1, $v1
    /* C13A0 800D0BA0 21504301 */  addu       $t2, $t2, $v1
    /* C13A4 800D0BA4 21C82303 */  addu       $t9, $t9, $v1
    /* C13A8 800D0BA8 00000B8D */  lw         $t3, (0x1F800000 & 0xFFFF)($t0)
    /* C13AC 800D0BAC 00002C8D */  lw         $t4, (0x1F800000 & 0xFFFF)($t1)
    /* C13B0 800D0BB0 00004D8D */  lw         $t5, (0x1F800000 & 0xFFFF)($t2)
    /* C13B4 800D0BB4 00002E8F */  lw         $t6, (0x1F800000 & 0xFFFF)($t9)
    /* C13B8 800D0BB8 24781003 */  and        $t7, $t8, $s0
    /* C13BC 800D0BBC 2900E011 */  beqz       $t7, .L800D0C64
    /* C13C0 800D0BC0 26786C01 */   xor       $t7, $t3, $t4
    /* C13C4 800D0BC4 0700E005 */  bltz       $t7, .L800D0BE4
    /* C13C8 800D0BC8 26786D01 */   xor       $t7, $t3, $t5
    /* C13CC 800D0BCC 0500E005 */  bltz       $t7, .L800D0BE4
    /* C13D0 800D0BD0 26786E01 */   xor       $t7, $t3, $t6
    /* C13D4 800D0BD4 23000107 */  bgez       $t8, .L800D0C64
    /* C13D8 800D0BD8 00000000 */   nop
    /* C13DC 800D0BDC 2100E105 */  bgez       $t7, .L800D0C64
    /* C13E0 800D0BE0 00000000 */   nop
  .L800D0BE4:
    /* C13E4 800D0BE4 005C0B00 */  sll        $t3, $t3, 16
    /* C13E8 800D0BE8 00640C00 */  sll        $t4, $t4, 16
    /* C13EC 800D0BEC 006C0D00 */  sll        $t5, $t5, 16
    /* C13F0 800D0BF0 00740E00 */  sll        $t6, $t6, 16
    /* C13F4 800D0BF4 26786C01 */  xor        $t7, $t3, $t4
    /* C13F8 800D0BF8 0700E005 */  bltz       $t7, .L800D0C18
    /* C13FC 800D0BFC 26786D01 */   xor       $t7, $t3, $t5
    /* C1400 800D0C00 0500E005 */  bltz       $t7, .L800D0C18
    /* C1404 800D0C04 26786E01 */   xor       $t7, $t3, $t6
    /* C1408 800D0C08 16000107 */  bgez       $t8, .L800D0C64
    /* C140C 800D0C0C 00000000 */   nop
    /* C1410 800D0C10 1400E105 */  bgez       $t7, .L800D0C64
    /* C1414 800D0C14 00000000 */   nop
  .L800D0C18:
    /* C1418 800D0C18 1180183C */  lui        $t8, %hi(losSectorHitCount)
    /* C141C 800D0C1C 64031827 */  addiu      $t8, $t8, %lo(losSectorHitCount)
    /* C1420 800D0C20 00000E8F */  lw         $t6, 0x0($t8)
    /* C1424 800D0C24 13800F3C */  lui        $t7, %hi(losSectorHitArray)
    /* C1428 800D0C28 90FDEF25 */  addiu      $t7, $t7, %lo(losSectorHitArray)
    /* C142C 800D0C2C 1A00C129 */  slti       $at, $t6, 0x1A
    /* C1430 800D0C30 0C002010 */  beqz       $at, .L800D0C64
    /* C1434 800D0C34 00002C8E */   lw        $t4, 0x0($s1)
    /* C1438 800D0C38 C0680E00 */  sll        $t5, $t6, 3
    /* C143C 800D0C3C 0400C014 */  bnez       $a2, .L800D0C50
    /* C1440 800D0C40 00400B3C */   lui       $t3, (0x40000000 >> 16)
    /* C1444 800D0C44 24608B01 */  and        $t4, $t4, $t3
    /* C1448 800D0C48 06008015 */  bnez       $t4, .L800D0C64
    /* C144C 800D0C4C 00000000 */   nop
  .L800D0C50:
    /* C1450 800D0C50 2078ED01 */  add        $t7, $t7, $t5 /* handwritten instruction */
    /* C1454 800D0C54 0000F1AD */  sw         $s1, 0x0($t7)
    /* C1458 800D0C58 0400F2AD */  sw         $s2, 0x4($t7)
    /* C145C 800D0C5C 0100CE25 */  addiu      $t6, $t6, 0x1
    /* C1460 800D0C60 00000EAF */  sw         $t6, 0x0($t8)
  .L800D0C64:
    /* C1464 800D0C64 FFFFF722 */  addi       $s7, $s7, -0x1 /* handwritten instruction */
    /* C1468 800D0C68 10003126 */  addiu      $s1, $s1, 0x10
    /* C146C 800D0C6C BFFFE01E */  bgtz       $s7, .L800D0B6C
    /* C1470 800D0C70 00000000 */   nop
    /* C1474 800D0C74 6C420308 */  j          .L800D09B0
    /* C1478 800D0C78 00000000 */   nop
  .L800D0C7C:
    /* C147C 800D0C7C 21100000 */  addu       $v0, $zero, $zero
    /* C1480 800D0C80 3C00BE8F */  lw         $fp, 0x3C($sp)
    /* C1484 800D0C84 3800BF8F */  lw         $ra, 0x38($sp)
    /* C1488 800D0C88 3400B08F */  lw         $s0, 0x34($sp)
    /* C148C 800D0C8C 3000B78F */  lw         $s7, 0x30($sp)
    /* C1490 800D0C90 2C00B68F */  lw         $s6, 0x2C($sp)
    /* C1494 800D0C94 2800B58F */  lw         $s5, 0x28($sp)
    /* C1498 800D0C98 2400B48F */  lw         $s4, 0x24($sp)
    /* C149C 800D0C9C 2000B38F */  lw         $s3, 0x20($sp)
    /* C14A0 800D0CA0 1C00B28F */  lw         $s2, 0x1C($sp)
    /* C14A4 800D0CA4 1800B18F */  lw         $s1, 0x18($sp)
    /* C14A8 800D0CA8 6C00BD27 */  addiu      $sp, $sp, 0x6C
    /* C14AC 800D0CAC 0800E003 */  jr         $ra
    /* C14B0 800D0CB0 00000000 */   nop
endlabel EGSDisplayLOSSectorPolys

/* Handwritten function */

glabel EGSDisplaySortFog
    /* C14B4 800D0CB4 94FFBD27 */  addiu      $sp, $sp, -0x6C
    /* C14B8 800D0CB8 1800B1AF */  sw         $s1, 0x18($sp)
    /* C14BC 800D0CBC 1C00B2AF */  sw         $s2, 0x1C($sp)
    /* C14C0 800D0CC0 2000B3AF */  sw         $s3, 0x20($sp)
    /* C14C4 800D0CC4 2400B4AF */  sw         $s4, 0x24($sp)
    /* C14C8 800D0CC8 2800B5AF */  sw         $s5, 0x28($sp)
    /* C14CC 800D0CCC 2C00B6AF */  sw         $s6, 0x2C($sp)
    /* C14D0 800D0CD0 3000B7AF */  sw         $s7, 0x30($sp)
    /* C14D4 800D0CD4 3400B0AF */  sw         $s0, 0x34($sp)
    /* C14D8 800D0CD8 3800BFAF */  sw         $ra, 0x38($sp)
    /* C14DC 800D0CDC 3C00BEAF */  sw         $fp, 0x3C($sp)
    /* C14E0 800D0CE0 1380133C */  lui        $s3, %hi(GsOUT_PACKET_P)
    /* C14E4 800D0CE4 E8C8738E */  lw         $s3, %lo(GsOUT_PACKET_P)($s3)
    /* C14E8 800D0CE8 08001024 */  addiu      $s0, $zero, 0x8
    /* C14EC 800D0CEC 801F033C */  lui        $v1, (0x1F800000 >> 16)
    /* C14F0 800D0CF0 04008C8C */  lw         $t4, 0x4($a0)
    /* C14F4 800D0CF4 0000888C */  lw         $t0, 0x0($a0)
    /* C14F8 800D0CF8 0C00898C */  lw         $t1, 0xC($a0)
    /* C14FC 800D0CFC 21506000 */  addu       $t2, $v1, $zero
    /* C1500 800D0D00 024C0900 */  srl        $t1, $t1, 16
    /* C1504 800D0D04 02002921 */  addi       $t1, $t1, 0x2 /* handwritten instruction */
    /* C1508 800D0D08 03000B24 */  addiu      $t3, $zero, 0x3
    /* C150C 800D0D0C 1A002B01 */  div        $zero, $t1, $t3
    /* C1510 800D0D10 12480000 */  mflo       $t1
  .L800D0D14:
    /* C1514 800D0D14 000000C9 */  lwc2       $0, 0x0($t0)
    /* C1518 800D0D18 040001C9 */  lwc2       $1, 0x4($t0)
    /* C151C 800D0D1C 080002C9 */  lwc2       $2, 0x8($t0)
    /* C1520 800D0D20 0C0003C9 */  lwc2       $3, 0xC($t0)
    /* C1524 800D0D24 100004C9 */  lwc2       $4, 0x10($t0)
    /* C1528 800D0D28 140005C9 */  lwc2       $5, 0x14($t0)
    /* C152C 800D0D2C 00000000 */  nop
    /* C1530 800D0D30 00000000 */  nop
    /* C1534 800D0D34 3000284A */  rtpt
    /* C1538 800D0D38 18000825 */  addiu      $t0, $t0, 0x18
    /* C153C 800D0D3C FFFF2921 */  addi       $t1, $t1, -0x1 /* handwritten instruction */
    /* C1540 800D0D40 00008D8D */  lw         $t5, 0x0($t4)
    /* C1544 800D0D44 04008E8D */  lw         $t6, 0x4($t4)
    /* C1548 800D0D48 08008F8D */  lw         $t7, 0x8($t4)
    /* C154C 800D0D4C 00004CE9 */  swc2       $12, (0x1F800000 & 0xFFFF)($t2)
    /* C1550 800D0D50 04004DAD */  sw         $t5, (0x1F800004 & 0xFFFF)($t2)
    /* C1554 800D0D54 08004DE9 */  swc2       $13, (0x1F800008 & 0xFFFF)($t2)
    /* C1558 800D0D58 0C004EAD */  sw         $t6, (0x1F80000C & 0xFFFF)($t2)
    /* C155C 800D0D5C 10004EE9 */  swc2       $14, (0x1F800010 & 0xFFFF)($t2)
    /* C1560 800D0D60 14004FAD */  sw         $t7, (0x1F800014 & 0xFFFF)($t2)
    /* C1564 800D0D64 0C008C25 */  addiu      $t4, $t4, 0xC
    /* C1568 800D0D68 EAFF2015 */  bnez       $t1, .L800D0D14
    /* C156C 800D0D6C 18004A25 */   addiu     $t2, $t2, (0x1F800018 & 0xFFFF)
    /* C1570 800D0D70 0C009784 */  lh         $s7, 0xC($a0)
    /* C1574 800D0D74 0800918C */  lw         $s1, 0x8($a0)
  .L800D0D78:
    /* C1578 800D0D78 00000000 */  nop
    /* C157C 800D0D7C 00002C8E */  lw         $t4, 0x0($s1)
    /* C1580 800D0D80 00000000 */  nop
    /* C1584 800D0D84 FF008831 */  andi       $t0, $t4, 0xFF
    /* C1588 800D0D88 C0400800 */  sll        $t0, $t0, 3
    /* C158C 800D0D8C 02620C00 */  srl        $t4, $t4, 8
    /* C1590 800D0D90 FF008931 */  andi       $t1, $t4, 0xFF
    /* C1594 800D0D94 C0480900 */  sll        $t1, $t1, 3
    /* C1598 800D0D98 02620C00 */  srl        $t4, $t4, 8
    /* C159C 800D0D9C FF008A31 */  andi       $t2, $t4, 0xFF
    /* C15A0 800D0DA0 C0500A00 */  sll        $t2, $t2, 3
    /* C15A4 800D0DA4 025A0C00 */  srl        $t3, $t4, 8
    /* C15A8 800D0DA8 FF006B31 */  andi       $t3, $t3, 0xFF
    /* C15AC 800D0DAC C0580B00 */  sll        $t3, $t3, 3
    /* C15B0 800D0DB0 21400301 */  addu       $t0, $t0, $v1
    /* C15B4 800D0DB4 21482301 */  addu       $t1, $t1, $v1
    /* C15B8 800D0DB8 21504301 */  addu       $t2, $t2, $v1
    /* C15BC 800D0DBC 21586301 */  addu       $t3, $t3, $v1
    /* C15C0 800D0DC0 04000D8D */  lw         $t5, (0x1F800004 & 0xFFFF)($t0)
    /* C15C4 800D0DC4 00000E8D */  lw         $t6, (0x1F800000 & 0xFFFF)($t0)
    /* C15C8 800D0DC8 04006DAE */  sw         $t5, 0x4($s3)
    /* C15CC 800D0DCC 08006EAE */  sw         $t6, 0x8($s3)
    /* C15D0 800D0DD0 04002D8D */  lw         $t5, (0x1F800004 & 0xFFFF)($t1)
    /* C15D4 800D0DD4 00002E8D */  lw         $t6, (0x1F800000 & 0xFFFF)($t1)
    /* C15D8 800D0DD8 0C006DAE */  sw         $t5, 0xC($s3)
    /* C15DC 800D0DDC 10006EAE */  sw         $t6, 0x10($s3)
    /* C15E0 800D0DE0 04004D8D */  lw         $t5, (0x1F800004 & 0xFFFF)($t2)
    /* C15E4 800D0DE4 00004E8D */  lw         $t6, (0x1F800000 & 0xFFFF)($t2)
    /* C15E8 800D0DE8 14006DAE */  sw         $t5, 0x14($s3)
    /* C15EC 800D0DEC 18006EAE */  sw         $t6, 0x18($s3)
    /* C15F0 800D0DF0 04006D8D */  lw         $t5, (0x1F800004 & 0xFFFF)($t3)
    /* C15F4 800D0DF4 00006E8D */  lw         $t6, (0x1F800000 & 0xFFFF)($t3)
    /* C15F8 800D0DF8 1C006DAE */  sw         $t5, 0x1C($s3)
    /* C15FC 800D0DFC 20006EAE */  sw         $t6, 0x20($s3)
    /* C1600 800D0E00 21400000 */  addu       $t0, $zero, $zero
    /* C1604 800D0E04 2148A000 */  addu       $t1, $a1, $zero
    /* C1608 800D0E08 21400901 */  addu       $t0, $t0, $t1
    /* C160C 800D0E0C 0000098D */  lw         $t1, 0x0($t0)
    /* C1610 800D0E10 00000000 */  nop
    /* C1614 800D0E14 000069AE */  sw         $t1, 0x0($s3)
    /* C1618 800D0E18 030070A2 */  sb         $s0, 0x3($s3)
    /* C161C 800D0E1C 000013AD */  sw         $s3, 0x0($t0)
    /* C1620 800D0E20 030000A1 */  sb         $zero, 0x3($t0)
    /* C1624 800D0E24 24007326 */  addiu      $s3, $s3, 0x24
    /* C1628 800D0E28 FFFFF722 */  addi       $s7, $s7, -0x1 /* handwritten instruction */
    /* C162C 800D0E2C D2FFE01E */  bgtz       $s7, .L800D0D78
    /* C1630 800D0E30 04003126 */   addiu     $s1, $s1, 0x4
    /* C1634 800D0E34 21100000 */  addu       $v0, $zero, $zero
    /* C1638 800D0E38 1380013C */  lui        $at, %hi(GsOUT_PACKET_P)
    /* C163C 800D0E3C E8C833AC */  sw         $s3, %lo(GsOUT_PACKET_P)($at)
    /* C1640 800D0E40 3C00BE8F */  lw         $fp, 0x3C($sp)
    /* C1644 800D0E44 3800BF8F */  lw         $ra, 0x38($sp)
    /* C1648 800D0E48 3400B08F */  lw         $s0, 0x34($sp)
    /* C164C 800D0E4C 3000B78F */  lw         $s7, 0x30($sp)
    /* C1650 800D0E50 2C00B68F */  lw         $s6, 0x2C($sp)
    /* C1654 800D0E54 2800B58F */  lw         $s5, 0x28($sp)
    /* C1658 800D0E58 2400B48F */  lw         $s4, 0x24($sp)
    /* C165C 800D0E5C 2000B38F */  lw         $s3, 0x20($sp)
    /* C1660 800D0E60 1C00B28F */  lw         $s2, 0x1C($sp)
    /* C1664 800D0E64 1800B18F */  lw         $s1, 0x18($sp)
    /* C1668 800D0E68 6C00BD27 */  addiu      $sp, $sp, 0x6C
    /* C166C 800D0E6C 0800E003 */  jr         $ra
    /* C1670 800D0E70 00000000 */   nop
endlabel EGSDisplaySortFog

.section .sdata, "wa"

dlabel gIndoorsOffset
    /* 1006B0 8010FEB0 */ .byte 0x12
enddlabel gIndoorsOffset

dlabel gSectorOffset
    /* 1006B1 8010FEB1 */ .byte 0x00
    /* 1006B2 8010FEB2 */ .short 0x0000
enddlabel gSectorOffset

dlabel mSortOddFrame
    /* 1006B4 8010FEB4 00000000 */ .word 0x00000000
enddlabel mSortOddFrame
