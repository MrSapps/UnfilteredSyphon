/* egshmdgte: hand-written GTE routines, EGSRotMatYXZ..EGSDisplayFindAnimBoneVertexNearAndFacing,
 * with the words it keeps in .text (the switched-off flat light, gSortInfo). Where this file
 * ends and another asm file begins inside it is not known; the next object, egssort.c, is C. */
.include "macro.inc"

.set noat
.set noreorder

.section .text, "ax"

glabel EGSRotMatYXZ
    /* BC0D8 800CB8D8 00008F84 */  lh         $t7, 0x0($a0)
    /* BC0DC 800CB8DC 2110A000 */  addu       $v0, $a1, $zero
    /* BC0E0 800CB8E0 0E00E105 */  bgez       $t7, .L800CB91C
    /* BC0E4 800CB8E4 FF0FF931 */   andi      $t9, $t7, 0xFFF
    /* BC0E8 800CB8E8 23780F00 */  negu       $t7, $t7
    /* BC0EC 800CB8EC 0100E105 */  bgez       $t7, .L800CB8F4
    /* BC0F0 800CB8F0 FF0FEF31 */   andi      $t7, $t7, 0xFFF
  .L800CB8F4:
    /* BC0F4 800CB8F4 80C00F00 */  sll        $t8, $t7, 2
    /* BC0F8 800CB8F8 1180013C */  lui        $at, %hi(rcossin_tbl)
    /* BC0FC 800CB8FC 21083800 */  addu       $at, $at, $t8
    /* BC100 800CB900 909D398C */  lw         $t9, %lo(rcossin_tbl)($at)
    /* BC104 800CB904 00000000 */  nop
    /* BC108 800CB908 00741900 */  sll        $t6, $t9, 16
    /* BC10C 800CB90C 03740E00 */  sra        $t6, $t6, 16
    /* BC110 800CB910 23580E00 */  negu       $t3, $t6
    /* BC114 800CB914 502E0308 */  j          .L800CB940
    /* BC118 800CB918 03441900 */   sra       $t0, $t9, 16
  .L800CB91C:
    /* BC11C 800CB91C 80C01900 */  sll        $t8, $t9, 2
    /* BC120 800CB920 1180013C */  lui        $at, %hi(rcossin_tbl)
    /* BC124 800CB924 21083800 */  addu       $at, $at, $t8
    /* BC128 800CB928 909D398C */  lw         $t9, %lo(rcossin_tbl)($at)
    /* BC12C 800CB92C 00000000 */  nop
    /* BC130 800CB930 00C41900 */  sll        $t8, $t9, 16
    /* BC134 800CB934 035C1800 */  sra        $t3, $t8, 16
    /* BC138 800CB938 23700B00 */  negu       $t6, $t3
    /* BC13C 800CB93C 03441900 */  sra        $t0, $t9, 16
  .L800CB940:
    /* BC140 800CB940 02008F84 */  lh         $t7, 0x2($a0)
    /* BC144 800CB944 00000000 */  nop
    /* BC148 800CB948 0E00E105 */  bgez       $t7, .L800CB984
    /* BC14C 800CB94C FF0FF931 */   andi      $t9, $t7, 0xFFF
    /* BC150 800CB950 23780F00 */  negu       $t7, $t7
    /* BC154 800CB954 0100E105 */  bgez       $t7, .L800CB95C
    /* BC158 800CB958 FF0FEF31 */   andi      $t7, $t7, 0xFFF
  .L800CB95C:
    /* BC15C 800CB95C 80C00F00 */  sll        $t8, $t7, 2
    /* BC160 800CB960 1180013C */  lui        $at, %hi(rcossin_tbl)
    /* BC164 800CB964 21083800 */  addu       $at, $at, $t8
    /* BC168 800CB968 909D398C */  lw         $t9, %lo(rcossin_tbl)($at)
    /* BC16C 800CB96C 00000000 */  nop
    /* BC170 800CB970 00C41900 */  sll        $t8, $t9, 16
    /* BC174 800CB974 03C41800 */  sra        $t8, $t8, 16
    /* BC178 800CB978 23601800 */  negu       $t4, $t8
    /* BC17C 800CB97C 692E0308 */  j          .L800CB9A4
    /* BC180 800CB980 034C1900 */   sra       $t1, $t9, 16
  .L800CB984:
    /* BC184 800CB984 80C01900 */  sll        $t8, $t9, 2
    /* BC188 800CB988 1180013C */  lui        $at, %hi(rcossin_tbl)
    /* BC18C 800CB98C 21083800 */  addu       $at, $at, $t8
    /* BC190 800CB990 909D398C */  lw         $t9, %lo(rcossin_tbl)($at)
    /* BC194 800CB994 00000000 */  nop
    /* BC198 800CB998 00C41900 */  sll        $t8, $t9, 16
    /* BC19C 800CB99C 03641800 */  sra        $t4, $t8, 16
    /* BC1A0 800CB9A0 034C1900 */  sra        $t1, $t9, 16
  .L800CB9A4:
    /* BC1A4 800CB9A4 19008801 */  multu      $t4, $t0
    /* BC1A8 800CB9A8 04008F84 */  lh         $t7, 0x4($a0)
    /* BC1AC 800CB9AC 0A00AEA4 */  sh         $t6, 0xA($a1)
    /* BC1B0 800CB9B0 12C00000 */  mflo       $t8
    /* BC1B4 800CB9B4 03731800 */  sra        $t6, $t8, 12
    /* BC1B8 800CB9B8 00000000 */  nop
    /* BC1BC 800CB9BC 19002801 */  multu      $t1, $t0
    /* BC1C0 800CB9C0 0400AEA4 */  sh         $t6, 0x4($a1)
    /* BC1C4 800CB9C4 1100E105 */  bgez       $t7, .L800CBA0C
    /* BC1C8 800CB9C8 FF0FF931 */   andi      $t9, $t7, 0xFFF
    /* BC1CC 800CB9CC 12C00000 */  mflo       $t8
    /* BC1D0 800CB9D0 03731800 */  sra        $t6, $t8, 12
    /* BC1D4 800CB9D4 1000AEA4 */  sh         $t6, 0x10($a1)
    /* BC1D8 800CB9D8 23780F00 */  negu       $t7, $t7
    /* BC1DC 800CB9DC 0100E105 */  bgez       $t7, .L800CB9E4
    /* BC1E0 800CB9E0 FF0FEF31 */   andi      $t7, $t7, 0xFFF
  .L800CB9E4:
    /* BC1E4 800CB9E4 80C00F00 */  sll        $t8, $t7, 2
    /* BC1E8 800CB9E8 1180013C */  lui        $at, %hi(rcossin_tbl)
    /* BC1EC 800CB9EC 21083800 */  addu       $at, $at, $t8
    /* BC1F0 800CB9F0 909D398C */  lw         $t9, %lo(rcossin_tbl)($at)
    /* BC1F4 800CB9F4 00000000 */  nop
    /* BC1F8 800CB9F8 00C41900 */  sll        $t8, $t9, 16
    /* BC1FC 800CB9FC 03C41800 */  sra        $t8, $t8, 16
    /* BC200 800CBA00 23681800 */  negu       $t5, $t8
    /* BC204 800CBA04 8E2E0308 */  j          .L800CBA38
    /* BC208 800CBA08 03541900 */   sra       $t2, $t9, 16
  .L800CBA0C:
    /* BC20C 800CBA0C 12780000 */  mflo       $t7
    /* BC210 800CBA10 03730F00 */  sra        $t6, $t7, 12
    /* BC214 800CBA14 1000AEA4 */  sh         $t6, 0x10($a1)
    /* BC218 800CBA18 80C01900 */  sll        $t8, $t9, 2
    /* BC21C 800CBA1C 1180013C */  lui        $at, %hi(rcossin_tbl)
    /* BC220 800CBA20 21083800 */  addu       $at, $at, $t8
    /* BC224 800CBA24 909D398C */  lw         $t9, %lo(rcossin_tbl)($at)
    /* BC228 800CBA28 00000000 */  nop
    /* BC22C 800CBA2C 00C41900 */  sll        $t8, $t9, 16
    /* BC230 800CBA30 036C1800 */  sra        $t5, $t8, 16
    /* BC234 800CBA34 03541900 */  sra        $t2, $t9, 16
  .L800CBA38:
    /* BC238 800CBA38 1900A801 */  multu      $t5, $t0
    /* BC23C 800CBA3C 00000000 */  nop
    /* BC240 800CBA40 00000000 */  nop
    /* BC244 800CBA44 12780000 */  mflo       $t7
    /* BC248 800CBA48 03730F00 */  sra        $t6, $t7, 12
    /* BC24C 800CBA4C 0600AEA4 */  sh         $t6, 0x6($a1)
    /* BC250 800CBA50 19004801 */  multu      $t2, $t0
    /* BC254 800CBA54 00000000 */  nop
    /* BC258 800CBA58 00000000 */  nop
    /* BC25C 800CBA5C 12780000 */  mflo       $t7
    /* BC260 800CBA60 03730F00 */  sra        $t6, $t7, 12
    /* BC264 800CBA64 00000000 */  nop
    /* BC268 800CBA68 19008B01 */  multu      $t4, $t3
    /* BC26C 800CBA6C 0800AEA4 */  sh         $t6, 0x8($a1)
    /* BC270 800CBA70 00000000 */  nop
    /* BC274 800CBA74 12780000 */  mflo       $t7
    /* BC278 800CBA78 03C30F00 */  sra        $t8, $t7, 12
    /* BC27C 800CBA7C 00000000 */  nop
    /* BC280 800CBA80 19000D03 */  multu      $t8, $t5
    /* BC284 800CBA84 00000000 */  nop
    /* BC288 800CBA88 00000000 */  nop
    /* BC28C 800CBA8C 12780000 */  mflo       $t7
    /* BC290 800CBA90 03730F00 */  sra        $t6, $t7, 12
    /* BC294 800CBA94 00000000 */  nop
    /* BC298 800CBA98 19002A01 */  multu      $t1, $t2
    /* BC29C 800CBA9C 00000000 */  nop
    /* BC2A0 800CBAA0 00000000 */  nop
    /* BC2A4 800CBAA4 12780000 */  mflo       $t7
    /* BC2A8 800CBAA8 03CB0F00 */  sra        $t9, $t7, 12
    /* BC2AC 800CBAAC 21782E03 */  addu       $t7, $t9, $t6
    /* BC2B0 800CBAB0 19002D01 */  multu      $t1, $t5
    /* BC2B4 800CBAB4 0000AFA4 */  sh         $t7, 0x0($a1)
    /* BC2B8 800CBAB8 00000000 */  nop
    /* BC2BC 800CBABC 12700000 */  mflo       $t6
    /* BC2C0 800CBAC0 03CB0E00 */  sra        $t9, $t6, 12
    /* BC2C4 800CBAC4 23781900 */  negu       $t7, $t9
    /* BC2C8 800CBAC8 19000A03 */  multu      $t8, $t2
    /* BC2CC 800CBACC 00000000 */  nop
    /* BC2D0 800CBAD0 00000000 */  nop
    /* BC2D4 800CBAD4 12700000 */  mflo       $t6
    /* BC2D8 800CBAD8 03CB0E00 */  sra        $t9, $t6, 12
    /* BC2DC 800CBADC 2170F901 */  addu       $t6, $t7, $t9
    /* BC2E0 800CBAE0 19002B01 */  multu      $t1, $t3
    /* BC2E4 800CBAE4 0200AEA4 */  sh         $t6, 0x2($a1)
    /* BC2E8 800CBAE8 00000000 */  nop
    /* BC2EC 800CBAEC 12780000 */  mflo       $t7
    /* BC2F0 800CBAF0 03C30F00 */  sra        $t8, $t7, 12
    /* BC2F4 800CBAF4 00000000 */  nop
    /* BC2F8 800CBAF8 19000A03 */  multu      $t8, $t2
    /* BC2FC 800CBAFC 00000000 */  nop
    /* BC300 800CBB00 00000000 */  nop
    /* BC304 800CBB04 12780000 */  mflo       $t7
    /* BC308 800CBB08 03730F00 */  sra        $t6, $t7, 12
    /* BC30C 800CBB0C 00000000 */  nop
    /* BC310 800CBB10 19008D01 */  multu      $t4, $t5
    /* BC314 800CBB14 00000000 */  nop
    /* BC318 800CBB18 00000000 */  nop
    /* BC31C 800CBB1C 12780000 */  mflo       $t7
    /* BC320 800CBB20 03CB0F00 */  sra        $t9, $t7, 12
    /* BC324 800CBB24 21782E03 */  addu       $t7, $t9, $t6
    /* BC328 800CBB28 19008A01 */  multu      $t4, $t2
    /* BC32C 800CBB2C 0E00AFA4 */  sh         $t7, 0xE($a1)
    /* BC330 800CBB30 00000000 */  nop
    /* BC334 800CBB34 12700000 */  mflo       $t6
    /* BC338 800CBB38 03CB0E00 */  sra        $t9, $t6, 12
    /* BC33C 800CBB3C 23781900 */  negu       $t7, $t9
    /* BC340 800CBB40 19000D03 */  multu      $t8, $t5
    /* BC344 800CBB44 00000000 */  nop
    /* BC348 800CBB48 00000000 */  nop
    /* BC34C 800CBB4C 12700000 */  mflo       $t6
    /* BC350 800CBB50 03CB0E00 */  sra        $t9, $t6, 12
    /* BC354 800CBB54 2170F901 */  addu       $t6, $t7, $t9
    /* BC358 800CBB58 0C00AEA4 */  sh         $t6, 0xC($a1)
    /* BC35C 800CBB5C 0800E003 */  jr         $ra
    /* BC360 800CBB60 00000000 */   nop
endlabel EGSRotMatYXZ
    /* BC364 800CBB64 00000000 */  nop

/* Handwritten function */

glabel EGSDisplayOnScreen
    /* BC368 800CBB68 00008048 */  mtc2       $zero, $0 /* handwritten instruction */
    /* BC36C 800CBB6C 00088048 */  mtc2       $zero, $1 /* handwritten instruction */
    /* BC370 800CBB70 00000000 */  nop
    /* BC374 800CBB74 00000000 */  nop
    /* BC378 800CBB78 0100184A */  rtps
    /* BC37C 800CBB7C 00000000 */  nop
    /* BC380 800CBB80 00980948 */  mfc2       $t1, $19 /* handwritten instruction */
    /* BC384 800CBB84 00000000 */  nop
    /* BC388 800CBB88 21582001 */  addu       $t3, $t1, $zero
    /* BC38C 800CBB8C 12002019 */  blez       $t1, .L800CBBD8
    /* BC390 800CBB90 21100000 */   addu      $v0, $zero, $zero
    /* BC394 800CBB94 22482401 */  sub        $t1, $t1, $a0 /* handwritten instruction */
    /* BC398 800CBB98 0F00201D */  bgtz       $t1, .L800CBBD8
    /* BC39C 800CBB9C 21100000 */   addu      $v0, $zero, $zero
    /* BC3A0 800CBBA0 00700948 */  mfc2       $t1, $14 /* handwritten instruction */
    /* BC3A4 800CBBA4 00000000 */  nop
    /* BC3A8 800CBBA8 FFFF2A31 */  andi       $t2, $t1, 0xFFFF
    /* BC3AC 800CBBAC 00540A00 */  sll        $t2, $t2, 16
    /* BC3B0 800CBBB0 03540A00 */  sra        $t2, $t2, 16
    /* BC3B4 800CBBB4 02004105 */  bgez       $t2, .L800CBBC0
    /* BC3B8 800CBBB8 00000000 */   nop
    /* BC3BC 800CBBBC 22500A00 */  neg        $t2, $t2 /* handwritten instruction */
  .L800CBBC0:
    /* BC3C0 800CBBC0 22504501 */  sub        $t2, $t2, $a1 /* handwritten instruction */
    /* BC3C4 800CBBC4 04004105 */  bgez       $t2, .L800CBBD8
    /* BC3C8 800CBBC8 21100000 */   addu      $v0, $zero, $zero
    /* BC3CC 800CBBCC 20106B01 */  add        $v0, $t3, $t3 /* handwritten instruction */
    /* BC3D0 800CBBD0 20104B00 */  add        $v0, $v0, $t3 /* handwritten instruction */
    /* BC3D4 800CBBD4 82100200 */  srl        $v0, $v0, 2
  .L800CBBD8:
    /* BC3D8 800CBBD8 0800E003 */  jr         $ra
    /* BC3DC 800CBBDC 00000000 */   nop
endlabel EGSDisplayOnScreen

/* Handwritten function */

glabel EGSDisplaySetGTEAmbient
    /* BC3E0 800CBBE0 0068C448 */  ctc2       $a0, $13 /* handwritten instruction */
    /* BC3E4 800CBBE4 0070C548 */  ctc2       $a1, $14 /* handwritten instruction */
    /* BC3E8 800CBBE8 0078C648 */  ctc2       $a2, $15 /* handwritten instruction */
    /* BC3EC 800CBBEC 0800E003 */  jr         $ra
    /* BC3F0 800CBBF0 00000000 */   nop
endlabel EGSDisplaySetGTEAmbient

/* Handwritten function */

glabel EGSDisplaySetupGTE_SP
    /* BC3F4 800CBBF4 DCFFBD27 */  addiu      $sp, $sp, -0x24
    /* BC3F8 800CBBF8 0000B0AF */  sw         $s0, 0x0($sp)
    /* BC3FC 800CBBFC 0400B1AF */  sw         $s1, 0x4($sp)
    /* BC400 800CBC00 0800B2AF */  sw         $s2, 0x8($sp)
    /* BC404 800CBC04 0C00B3AF */  sw         $s3, 0xC($sp)
    /* BC408 800CBC08 1000B4AF */  sw         $s4, 0x10($sp)
    /* BC40C 800CBC0C 1400B5AF */  sw         $s5, 0x14($sp)
    /* BC410 800CBC10 1800B6AF */  sw         $s6, 0x18($sp)
    /* BC414 800CBC14 1C00B7AF */  sw         $s7, 0x1C($sp)
    /* BC418 800CBC18 2000BEAF */  sw         $fp, 0x20($sp)
    /* BC41C 800CBC1C 801F1E3C */  lui        $fp, (0x1F80013C >> 16)
    /* BC420 800CBC20 0001C88F */  lw         $t0, (0x1F800100 & 0xFFFF)($fp)
    /* BC424 800CBC24 0401C98F */  lw         $t1, (0x1F800104 & 0xFFFF)($fp)
    /* BC428 800CBC28 0801CA8F */  lw         $t2, (0x1F800108 & 0xFFFF)($fp)
    /* BC42C 800CBC2C 0C01CB8F */  lw         $t3, (0x1F80010C & 0xFFFF)($fp)
    /* BC430 800CBC30 1001CC8F */  lw         $t4, (0x1F800110 & 0xFFFF)($fp)
    /* BC434 800CBC34 0000C848 */  ctc2       $t0, $0 /* handwritten instruction */
    /* BC438 800CBC38 0008C948 */  ctc2       $t1, $1 /* handwritten instruction */
    /* BC43C 800CBC3C 0010CA48 */  ctc2       $t2, $2 /* handwritten instruction */
    /* BC440 800CBC40 0018CB48 */  ctc2       $t3, $3 /* handwritten instruction */
    /* BC444 800CBC44 0020CC48 */  ctc2       $t4, $4 /* handwritten instruction */
    /* BC448 800CBC48 00008894 */  lhu        $t0, 0x0($a0)
    /* BC44C 800CBC4C 0400898C */  lw         $t1, 0x4($a0)
    /* BC450 800CBC50 0C008A8C */  lw         $t2, 0xC($a0)
    /* BC454 800CBC54 FFFF183C */  lui        $t8, (0xFFFF0000 >> 16)
    /* BC458 800CBC58 24483801 */  and        $t1, $t1, $t8
    /* BC45C 800CBC5C 25400901 */  or         $t0, $t0, $t1
    /* BC460 800CBC60 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* BC464 800CBC64 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* BC468 800CBC68 00000000 */  nop
    /* BC46C 800CBC6C 00000000 */  nop
    /* BC470 800CBC70 1260484A */  mvmva      1, 0, 0, 3, 0
    /* BC474 800CBC74 02008894 */  lhu        $t0, 0x2($a0)
    /* BC478 800CBC78 0800898C */  lw         $t1, 0x8($a0)
    /* BC47C 800CBC7C 0E008A84 */  lh         $t2, 0xE($a0)
    /* BC480 800CBC80 004C0900 */  sll        $t1, $t1, 16
    /* BC484 800CBC84 25400901 */  or         $t0, $t0, $t1
    /* BC488 800CBC88 00480B48 */  mfc2       $t3, $9 /* handwritten instruction */
    /* BC48C 800CBC8C 00500C48 */  mfc2       $t4, $10 /* handwritten instruction */
    /* BC490 800CBC90 00580D48 */  mfc2       $t5, $11 /* handwritten instruction */
    /* BC494 800CBC94 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* BC498 800CBC98 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* BC49C 800CBC9C 00000000 */  nop
    /* BC4A0 800CBCA0 00000000 */  nop
    /* BC4A4 800CBCA4 1260484A */  mvmva      1, 0, 0, 3, 0
    /* BC4A8 800CBCA8 04008894 */  lhu        $t0, 0x4($a0)
    /* BC4AC 800CBCAC 0800898C */  lw         $t1, 0x8($a0)
    /* BC4B0 800CBCB0 10008A8C */  lw         $t2, 0x10($a0)
    /* BC4B4 800CBCB4 24483801 */  and        $t1, $t1, $t8
    /* BC4B8 800CBCB8 25400901 */  or         $t0, $t0, $t1
    /* BC4BC 800CBCBC 00480E48 */  mfc2       $t6, $9 /* handwritten instruction */
    /* BC4C0 800CBCC0 00500F48 */  mfc2       $t7, $10 /* handwritten instruction */
    /* BC4C4 800CBCC4 00581848 */  mfc2       $t8, $11 /* handwritten instruction */
    /* BC4C8 800CBCC8 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* BC4CC 800CBCCC 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* BC4D0 800CBCD0 00000000 */  nop
    /* BC4D4 800CBCD4 00000000 */  nop
    /* BC4D8 800CBCD8 1260484A */  mvmva      1, 0, 0, 3, 0
    /* BC4DC 800CBCDC FFFF6B31 */  andi       $t3, $t3, 0xFFFF
    /* BC4E0 800CBCE0 00740E00 */  sll        $t6, $t6, 16
    /* BC4E4 800CBCE4 2580CB01 */  or         $s0, $t6, $t3
    /* BC4E8 800CBCE8 FFFFAD31 */  andi       $t5, $t5, 0xFFFF
    /* BC4EC 800CBCEC 00C41800 */  sll        $t8, $t8, 16
    /* BC4F0 800CBCF0 2598B801 */  or         $s3, $t5, $t8
    /* BC4F4 800CBCF4 00480848 */  mfc2       $t0, $9 /* handwritten instruction */
    /* BC4F8 800CBCF8 00500948 */  mfc2       $t1, $10 /* handwritten instruction */
    /* BC4FC 800CBCFC FFFF0831 */  andi       $t0, $t0, 0xFFFF
    /* BC500 800CBD00 00640C00 */  sll        $t4, $t4, 16
    /* BC504 800CBD04 25880C01 */  or         $s1, $t0, $t4
    /* BC508 800CBD08 FFFFEF31 */  andi       $t7, $t7, 0xFFFF
    /* BC50C 800CBD0C 004C0900 */  sll        $t1, $t1, 16
    /* BC510 800CBD10 25902F01 */  or         $s2, $t1, $t7
    /* BC514 800CBD14 00581448 */  mfc2       $s4, $11 /* handwritten instruction */
    /* BC518 800CBD18 0040D048 */  ctc2       $s0, $8 /* handwritten instruction */
    /* BC51C 800CBD1C 0048D148 */  ctc2       $s1, $9 /* handwritten instruction */
    /* BC520 800CBD20 0050D248 */  ctc2       $s2, $10 /* handwritten instruction */
    /* BC524 800CBD24 0058D348 */  ctc2       $s3, $11 /* handwritten instruction */
    /* BC528 800CBD28 0060D448 */  ctc2       $s4, $12 /* handwritten instruction */
    /* BC52C 800CBD2C 2001C88F */  lw         $t0, (0x1F800120 & 0xFFFF)($fp)
    /* BC530 800CBD30 2401C98F */  lw         $t1, (0x1F800124 & 0xFFFF)($fp)
    /* BC534 800CBD34 2801CA8F */  lw         $t2, (0x1F800128 & 0xFFFF)($fp)
    /* BC538 800CBD38 2C01CB8F */  lw         $t3, (0x1F80012C & 0xFFFF)($fp)
    /* BC53C 800CBD3C 3001CC8F */  lw         $t4, (0x1F800130 & 0xFFFF)($fp)
    /* BC540 800CBD40 0000C848 */  ctc2       $t0, $0 /* handwritten instruction */
    /* BC544 800CBD44 0008C948 */  ctc2       $t1, $1 /* handwritten instruction */
    /* BC548 800CBD48 0010CA48 */  ctc2       $t2, $2 /* handwritten instruction */
    /* BC54C 800CBD4C 0018CB48 */  ctc2       $t3, $3 /* handwritten instruction */
    /* BC550 800CBD50 0020CC48 */  ctc2       $t4, $4 /* handwritten instruction */
    /* BC554 800CBD54 140089C8 */  lwc2       $9, 0x14($a0)
    /* BC558 800CBD58 18008AC8 */  lwc2       $10, 0x18($a0)
    /* BC55C 800CBD5C 1C008BC8 */  lwc2       $11, 0x1C($a0)
    /* BC560 800CBD60 00000000 */  nop
    /* BC564 800CBD64 00000000 */  nop
    /* BC568 800CBD68 12E0494A */  mvmva      1, 0, 3, 3, 0
    /* BC56C 800CBD6C 00C81548 */  mfc2       $s5, $25 /* handwritten instruction */
    /* BC570 800CBD70 00D01648 */  mfc2       $s6, $26 /* handwritten instruction */
    /* BC574 800CBD74 00D81748 */  mfc2       $s7, $27 /* handwritten instruction */
    /* BC578 800CBD78 00008894 */  lhu        $t0, 0x0($a0)
    /* BC57C 800CBD7C 0400898C */  lw         $t1, 0x4($a0)
    /* BC580 800CBD80 0C008A8C */  lw         $t2, 0xC($a0)
    /* BC584 800CBD84 FFFF183C */  lui        $t8, (0xFFFF0000 >> 16)
    /* BC588 800CBD88 24483801 */  and        $t1, $t1, $t8
    /* BC58C 800CBD8C 25400901 */  or         $t0, $t0, $t1
    /* BC590 800CBD90 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* BC594 800CBD94 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* BC598 800CBD98 00000000 */  nop
    /* BC59C 800CBD9C 00000000 */  nop
    /* BC5A0 800CBDA0 1260484A */  mvmva      1, 0, 0, 3, 0
    /* BC5A4 800CBDA4 02008894 */  lhu        $t0, 0x2($a0)
    /* BC5A8 800CBDA8 0800898C */  lw         $t1, 0x8($a0)
    /* BC5AC 800CBDAC 0E008A84 */  lh         $t2, 0xE($a0)
    /* BC5B0 800CBDB0 004C0900 */  sll        $t1, $t1, 16
    /* BC5B4 800CBDB4 25400901 */  or         $t0, $t0, $t1
    /* BC5B8 800CBDB8 00480B48 */  mfc2       $t3, $9 /* handwritten instruction */
    /* BC5BC 800CBDBC 00500C48 */  mfc2       $t4, $10 /* handwritten instruction */
    /* BC5C0 800CBDC0 00580D48 */  mfc2       $t5, $11 /* handwritten instruction */
    /* BC5C4 800CBDC4 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* BC5C8 800CBDC8 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* BC5CC 800CBDCC 00000000 */  nop
    /* BC5D0 800CBDD0 00000000 */  nop
    /* BC5D4 800CBDD4 1260484A */  mvmva      1, 0, 0, 3, 0
    /* BC5D8 800CBDD8 04008894 */  lhu        $t0, 0x4($a0)
    /* BC5DC 800CBDDC 0800898C */  lw         $t1, 0x8($a0)
    /* BC5E0 800CBDE0 10008A8C */  lw         $t2, 0x10($a0)
    /* BC5E4 800CBDE4 24483801 */  and        $t1, $t1, $t8
    /* BC5E8 800CBDE8 25400901 */  or         $t0, $t0, $t1
    /* BC5EC 800CBDEC 00480E48 */  mfc2       $t6, $9 /* handwritten instruction */
    /* BC5F0 800CBDF0 00500F48 */  mfc2       $t7, $10 /* handwritten instruction */
    /* BC5F4 800CBDF4 00581848 */  mfc2       $t8, $11 /* handwritten instruction */
    /* BC5F8 800CBDF8 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* BC5FC 800CBDFC 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* BC600 800CBE00 00000000 */  nop
    /* BC604 800CBE04 00000000 */  nop
    /* BC608 800CBE08 1260484A */  mvmva      1, 0, 0, 3, 0
    /* BC60C 800CBE0C FFFF6B31 */  andi       $t3, $t3, 0xFFFF
    /* BC610 800CBE10 00740E00 */  sll        $t6, $t6, 16
    /* BC614 800CBE14 2580CB01 */  or         $s0, $t6, $t3
    /* BC618 800CBE18 FFFFAD31 */  andi       $t5, $t5, 0xFFFF
    /* BC61C 800CBE1C 00C41800 */  sll        $t8, $t8, 16
    /* BC620 800CBE20 2598B801 */  or         $s3, $t5, $t8
    /* BC624 800CBE24 00480848 */  mfc2       $t0, $9 /* handwritten instruction */
    /* BC628 800CBE28 00500948 */  mfc2       $t1, $10 /* handwritten instruction */
    /* BC62C 800CBE2C FFFF0831 */  andi       $t0, $t0, 0xFFFF
    /* BC630 800CBE30 00640C00 */  sll        $t4, $t4, 16
    /* BC634 800CBE34 25880C01 */  or         $s1, $t0, $t4
    /* BC638 800CBE38 FFFFEF31 */  andi       $t7, $t7, 0xFFFF
    /* BC63C 800CBE3C 004C0900 */  sll        $t1, $t1, 16
    /* BC640 800CBE40 25902F01 */  or         $s2, $t1, $t7
    /* BC644 800CBE44 00581448 */  mfc2       $s4, $11 /* handwritten instruction */
    /* BC648 800CBE48 3401C88F */  lw         $t0, (0x1F800134 & 0xFFFF)($fp)
    /* BC64C 800CBE4C 3801C98F */  lw         $t1, (0x1F800138 & 0xFFFF)($fp)
    /* BC650 800CBE50 3C01CA8F */  lw         $t2, (0x1F80013C & 0xFFFF)($fp)
    /* BC654 800CBE54 20A8A802 */  add        $s5, $s5, $t0 /* handwritten instruction */
    /* BC658 800CBE58 20B0C902 */  add        $s6, $s6, $t1 /* handwritten instruction */
    /* BC65C 800CBE5C 20B8EA02 */  add        $s7, $s7, $t2 /* handwritten instruction */
    /* BC660 800CBE60 0000D048 */  ctc2       $s0, $0 /* handwritten instruction */
    /* BC664 800CBE64 0008D148 */  ctc2       $s1, $1 /* handwritten instruction */
    /* BC668 800CBE68 0010D248 */  ctc2       $s2, $2 /* handwritten instruction */
    /* BC66C 800CBE6C 0018D348 */  ctc2       $s3, $3 /* handwritten instruction */
    /* BC670 800CBE70 0020D448 */  ctc2       $s4, $4 /* handwritten instruction */
    /* BC674 800CBE74 0028D548 */  ctc2       $s5, $5 /* handwritten instruction */
    /* BC678 800CBE78 0030D648 */  ctc2       $s6, $6 /* handwritten instruction */
    /* BC67C 800CBE7C 0038D748 */  ctc2       $s7, $7 /* handwritten instruction */
    /* BC680 800CBE80 2000BE8F */  lw         $fp, 0x20($sp)
    /* BC684 800CBE84 1C00B78F */  lw         $s7, 0x1C($sp)
    /* BC688 800CBE88 1800B68F */  lw         $s6, 0x18($sp)
    /* BC68C 800CBE8C 1400B58F */  lw         $s5, 0x14($sp)
    /* BC690 800CBE90 1000B48F */  lw         $s4, 0x10($sp)
    /* BC694 800CBE94 0C00B38F */  lw         $s3, 0xC($sp)
    /* BC698 800CBE98 0800B28F */  lw         $s2, 0x8($sp)
    /* BC69C 800CBE9C 0400B18F */  lw         $s1, 0x4($sp)
    /* BC6A0 800CBEA0 0000B08F */  lw         $s0, 0x0($sp)
    /* BC6A4 800CBEA4 2400BD27 */  addiu      $sp, $sp, 0x24
    /* BC6A8 800CBEA8 0800E003 */  jr         $ra
    /* BC6AC 800CBEAC 00000000 */   nop
endlabel EGSDisplaySetupGTE_SP

/* Handwritten function */

glabel EGSDisplaySortHMD
    /* BC6B0 800CBEB0 B0FFBD27 */  addiu      $sp, $sp, -0x50
    /* BC6B4 800CBEB4 1800B1AF */  sw         $s1, 0x18($sp)
    /* BC6B8 800CBEB8 1C00B2AF */  sw         $s2, 0x1C($sp)
    /* BC6BC 800CBEBC 2000B3AF */  sw         $s3, 0x20($sp)
    /* BC6C0 800CBEC0 2400B4AF */  sw         $s4, 0x24($sp)
    /* BC6C4 800CBEC4 2800B5AF */  sw         $s5, 0x28($sp)
    /* BC6C8 800CBEC8 2C00B6AF */  sw         $s6, 0x2C($sp)
    /* BC6CC 800CBECC 3000B7AF */  sw         $s7, 0x30($sp)
    /* BC6D0 800CBED0 3400B0AF */  sw         $s0, 0x34($sp)
    /* BC6D4 800CBED4 3800BFAF */  sw         $ra, 0x38($sp)
    /* BC6D8 800CBED8 3C00BEAF */  sw         $fp, 0x3C($sp)
    /* BC6DC 800CBEDC 801F0F3C */  lui        $t7, (0x1F8000AC >> 16)
    /* BC6E0 800CBEE0 C000E825 */  addiu      $t0, $t7, (0x1F8000C0 & 0xFFFF)
    /* BC6E4 800CBEE4 BC00E925 */  addiu      $t1, $t7, (0x1F8000BC & 0xFFFF)
    /* BC6E8 800CBEE8 11800A3C */  lui        $t2, %hi(gImageEnd)
    /* BC6EC 800CBEEC 80FE4A8D */  lw         $t2, %lo(gImageEnd)($t2)
    /* BC6F0 800CBEF0 11800B3C */  lui        $t3, %hi(gGouraudLightLevel)
    /* BC6F4 800CBEF4 84FE6B8D */  lw         $t3, %lo(gGouraudLightLevel)($t3)
    /* BC6F8 800CBEF8 000028AD */  sw         $t0, 0x0($t1)
    /* BC6FC 800CBEFC B000EAAD */  sw         $t2, (0x1F8000B0 & 0xFFFF)($t7)
    /* BC700 800CBF00 AC00EBAD */  sw         $t3, (0x1F8000AC & 0xFFFF)($t7)
    /* BC704 800CBF04 1180083C */  lui        $t0, %hi(gCurrentCamera)
    /* BC708 800CBF08 AAFD0885 */  lh         $t0, %lo(gCurrentCamera)($t0)
    /* BC70C 800CBF0C 00000000 */  nop
    /* BC710 800CBF10 0400A8AF */  sw         $t0, 0x4($sp)
    /* BC714 800CBF14 1180083C */  lui        $t0, %hi(gHMDDLA)
    /* BC718 800CBF18 70FE088D */  lw         $t0, %lo(gHMDDLA)($t0)
    /* BC71C 800CBF1C 00000000 */  nop
    /* BC720 800CBF20 0800A8AF */  sw         $t0, 0x8($sp)
    /* BC724 800CBF24 4C00A7AF */  sw         $a3, 0x4C($sp)
    /* BC728 800CBF28 4800A6AF */  sw         $a2, 0x48($sp)
    /* BC72C 800CBF2C 03AC0500 */  sra        $s5, $a1, 16
    /* BC730 800CBF30 FFFFA530 */  andi       $a1, $a1, 0xFFFF
    /* BC734 800CBF34 4400A5AF */  sw         $a1, 0x44($sp)
    /* BC738 800CBF38 13801E3C */  lui        $fp, %hi(GsLIGHTWSMATRIX)
    /* BC73C 800CBF3C 40DDDE27 */  addiu      $fp, $fp, %lo(GsLIGHTWSMATRIX)
    /* BC740 800CBF40 801F173C */  lui        $s7, (0x1F80013C >> 16)
    /* BC744 800CBF44 0000C88F */  lw         $t0, 0x0($fp)
    /* BC748 800CBF48 0400C98F */  lw         $t1, 0x4($fp)
    /* BC74C 800CBF4C 0800CA8F */  lw         $t2, 0x8($fp)
    /* BC750 800CBF50 0C00CB8F */  lw         $t3, 0xC($fp)
    /* BC754 800CBF54 1000CC8F */  lw         $t4, 0x10($fp)
    /* BC758 800CBF58 0001E8AE */  sw         $t0, (0x1F800100 & 0xFFFF)($s7)
    /* BC75C 800CBF5C 0401E9AE */  sw         $t1, (0x1F800104 & 0xFFFF)($s7)
    /* BC760 800CBF60 0801EAAE */  sw         $t2, (0x1F800108 & 0xFFFF)($s7)
    /* BC764 800CBF64 0C01EBAE */  sw         $t3, (0x1F80010C & 0xFFFF)($s7)
    /* BC768 800CBF68 1001ECAE */  sw         $t4, (0x1F800110 & 0xFFFF)($s7)
    /* BC76C 800CBF6C 13801E3C */  lui        $fp, %hi(GsWSMATRIX)
    /* BC770 800CBF70 D812DE27 */  addiu      $fp, $fp, %lo(GsWSMATRIX)
    /* BC774 800CBF74 0000C88F */  lw         $t0, 0x0($fp)
    /* BC778 800CBF78 0400C98F */  lw         $t1, 0x4($fp)
    /* BC77C 800CBF7C 0800CA8F */  lw         $t2, 0x8($fp)
    /* BC780 800CBF80 0C00CB8F */  lw         $t3, 0xC($fp)
    /* BC784 800CBF84 1000CC8F */  lw         $t4, 0x10($fp)
    /* BC788 800CBF88 1400CD8F */  lw         $t5, 0x14($fp)
    /* BC78C 800CBF8C 1800CE8F */  lw         $t6, 0x18($fp)
    /* BC790 800CBF90 1C00CF8F */  lw         $t7, 0x1C($fp)
    /* BC794 800CBF94 2001E8AE */  sw         $t0, (0x1F800120 & 0xFFFF)($s7)
    /* BC798 800CBF98 2401E9AE */  sw         $t1, (0x1F800124 & 0xFFFF)($s7)
    /* BC79C 800CBF9C 2801EAAE */  sw         $t2, (0x1F800128 & 0xFFFF)($s7)
    /* BC7A0 800CBFA0 2C01EBAE */  sw         $t3, (0x1F80012C & 0xFFFF)($s7)
    /* BC7A4 800CBFA4 3001ECAE */  sw         $t4, (0x1F800130 & 0xFFFF)($s7)
    /* BC7A8 800CBFA8 3401EDAE */  sw         $t5, (0x1F800134 & 0xFFFF)($s7)
    /* BC7AC 800CBFAC 3801EEAE */  sw         $t6, (0x1F800138 & 0xFFFF)($s7)
    /* BC7B0 800CBFB0 3C01EFAE */  sw         $t7, (0x1F80013C & 0xFFFF)($s7)
    /* BC7B4 800CBFB4 FF34083C */  lui        $t0, (0x34FFFFFF >> 16)
    /* BC7B8 800CBFB8 FFFF0835 */  ori        $t0, $t0, (0x34FFFFFF & 0xFFFF)
    /* BC7BC 800CBFBC 4000A8AF */  sw         $t0, 0x40($sp)
    /* BC7C0 800CBFC0 24009124 */  addiu      $s1, $a0, 0x24
    /* BC7C4 800CBFC4 1380143C */  lui        $s4, %hi(GsOUT_PACKET_P)
    /* BC7C8 800CBFC8 E8C8948E */  lw         $s4, %lo(GsOUT_PACKET_P)($s4)
    /* BC7CC 800CBFCC 0800898C */  lw         $t1, 0x8($a0)
    /* BC7D0 800CBFD0 24009224 */  addiu      $s2, $a0, 0x24
    /* BC7D4 800CBFD4 80500900 */  sll        $t2, $t1, 2
    /* BC7D8 800CBFD8 20904A02 */  add        $s2, $s2, $t2 /* handwritten instruction */
    /* BC7DC 800CBFDC 4C00A88F */  lw         $t0, 0x4C($sp)
    /* BC7E0 800CBFE0 00000000 */  nop
    /* BC7E4 800CBFE4 1800098D */  lw         $t1, 0x18($t0)
    /* BC7E8 800CBFE8 0400938C */  lw         $s3, 0x4($a0)
    /* BC7EC 800CBFEC 4C00A9AF */  sw         $t1, 0x4C($sp)
    /* BC7F0 800CBFF0 0D80033C */  lui        $v1, %hi(gSortInfo)
    /* BC7F4 800CBFF4 F8D2638C */  lw         $v1, %lo(gSortInfo)($v1)
  .L800CBFF8:
    /* BC7F8 800CBFF8 0000248D */  lw         $a0, 0x0($t1)
    /* BC7FC 800CBFFC FD2E030C */  jal        EGSDisplaySetupGTE_SP
    /* BC800 800CC000 00000000 */   nop
    /* BC804 800CC004 801F0E3C */  lui        $t6, (0x1F8000AC >> 16)
    /* BC808 800CC008 AC00CE8D */  lw         $t6, (0x1F8000AC & 0xFFFF)($t6)
    /* BC80C 800CC00C 0800A88F */  lw         $t0, 0x8($sp)
    /* BC810 800CC010 00640E00 */  sll        $t4, $t6, 16
    /* BC814 800CC014 25688E01 */  or         $t5, $t4, $t6
    /* BC818 800CC018 0000098D */  lw         $t1, 0x0($t0)
    /* BC81C 800CC01C 04000A8D */  lw         $t2, 0x4($t0)
    /* BC820 800CC020 08000B8D */  lw         $t3, 0x8($t0)
    /* BC824 800CC024 25482C01 */  or         $t1, $t1, $t4
    /* BC828 800CC028 0080C948 */  ctc2       $t1, $16 /* handwritten instruction */
    /* BC82C 800CC02C 25504E01 */  or         $t2, $t2, $t6
    /* BC830 800CC030 0088CA48 */  ctc2       $t2, $17 /* handwritten instruction */
    /* BC834 800CC034 0090CD48 */  ctc2       $t5, $18 /* handwritten instruction */
    /* BC838 800CC038 25586C01 */  or         $t3, $t3, $t4
    /* BC83C 800CC03C 0098CB48 */  ctc2       $t3, $19 /* handwritten instruction */
    /* BC840 800CC040 00A0CD48 */  ctc2       $t5, $20 /* handwritten instruction */
    /* BC844 800CC044 0C000825 */  addiu      $t0, $t0, 0xC
    /* BC848 800CC048 0800A8AF */  sw         $t0, 0x8($sp)
    /* BC84C 800CC04C 0800578E */  lw         $s7, 0x8($s2)
    /* BC850 800CC050 44005E26 */  addiu      $fp, $s2, 0x44
    /* BC854 800CC054 21C86000 */  addu       $t9, $v1, $zero
  .L800CC058:
    /* BC858 800CC058 0000C0CB */  lwc2       $0, 0x0($fp)
    /* BC85C 800CC05C 0400C1CB */  lwc2       $1, 0x4($fp)
    /* BC860 800CC060 0800C2CB */  lwc2       $2, 0x8($fp)
    /* BC864 800CC064 0C00C3CB */  lwc2       $3, 0xC($fp)
    /* BC868 800CC068 1000C4CB */  lwc2       $4, 0x10($fp)
    /* BC86C 800CC06C 1400C5CB */  lwc2       $5, 0x14($fp)
    /* BC870 800CC070 00000000 */  nop
    /* BC874 800CC074 00000000 */  nop
    /* BC878 800CC078 3000284A */  rtpt
    /* BC87C 800CC07C FFFFF726 */  addiu      $s7, $s7, -0x1
    /* BC880 800CC080 1800DE27 */  addiu      $fp, $fp, 0x18
    /* BC884 800CC084 00002CEB */  swc2       $12, 0x0($t9)
    /* BC888 800CC088 040031EB */  swc2       $17, 0x4($t9)
    /* BC88C 800CC08C 0C002DEB */  swc2       $13, 0xC($t9)
    /* BC890 800CC090 100032EB */  swc2       $18, 0x10($t9)
    /* BC894 800CC094 18002EEB */  swc2       $14, 0x18($t9)
    /* BC898 800CC098 1C0033EB */  swc2       $19, 0x1C($t9)
    /* BC89C 800CC09C EEFFE016 */  bnez       $s7, .L800CC058
    /* BC8A0 800CC0A0 24003927 */   addiu     $t9, $t9, 0x24
    /* BC8A4 800CC0A4 0C00578E */  lw         $s7, 0xC($s2)
    /* BC8A8 800CC0A8 4000A6CB */  lwc2       $6, 0x40($sp)
    /* BC8AC 800CC0AC 00408048 */  mtc2       $zero, $8 /* handwritten instruction */
    /* BC8B0 800CC0B0 21C86000 */  addu       $t9, $v1, $zero
    /* BC8B4 800CC0B4 00FF0E3C */  lui        $t6, (0xFF0000FF >> 16)
    /* BC8B8 800CC0B8 FF00CE35 */  ori        $t6, $t6, (0xFF0000FF & 0xFFFF)
  .L800CC0BC:
    /* BC8BC 800CC0BC 0000C0CB */  lwc2       $0, 0x0($fp)
    /* BC8C0 800CC0C0 0400C1CB */  lwc2       $1, 0x4($fp)
    /* BC8C4 800CC0C4 0800C2CB */  lwc2       $2, 0x8($fp)
    /* BC8C8 800CC0C8 0C00C3CB */  lwc2       $3, 0xC($fp)
    /* BC8CC 800CC0CC 1000C4CB */  lwc2       $4, 0x10($fp)
    /* BC8D0 800CC0D0 1400C5CB */  lwc2       $5, 0x14($fp)
    /* BC8D4 800CC0D4 00000000 */  nop
    /* BC8D8 800CC0D8 00000000 */  nop
    /* BC8DC 800CC0DC 1604F84A */  ncdt
    /* BC8E0 800CC0E0 801F093C */  lui        $t1, (0x1F8000BC >> 16)
    /* BC8E4 800CC0E4 BC00298D */  lw         $t1, (0x1F8000BC & 0xFFFF)($t1)
    /* BC8E8 800CC0E8 2150C003 */  addu       $t2, $fp, $zero
    /* BC8EC 800CC0EC 00002B8D */  lw         $t3, 0x0($t1)
    /* BC8F0 800CC0F0 00000000 */  nop
    /* BC8F4 800CC0F4 1E006011 */  beqz       $t3, .L800CC170
    /* BC8F8 800CC0F8 21600000 */   addu      $t4, $zero, $zero
    /* BC8FC 800CC0FC 09004B15 */  bne        $t2, $t3, .L800CC124
    /* BC900 800CC100 08004A25 */   addiu     $t2, $t2, 0x8
    /* BC904 800CC104 00A00F48 */  mfc2       $t7, $20 /* handwritten instruction */
    /* BC908 800CC108 00000000 */  nop
    /* BC90C 800CC10C 2478EE01 */  and        $t7, $t7, $t6
    /* BC910 800CC110 00A08F48 */  mtc2       $t7, $20 /* handwritten instruction */
    /* BC914 800CC114 04002925 */  addiu      $t1, $t1, 0x4
    /* BC918 800CC118 00002B8D */  lw         $t3, 0x0($t1)
    /* BC91C 800CC11C 801F013C */  lui        $at, (0x1F8000BC >> 16)
    /* BC920 800CC120 BC0029AC */  sw         $t1, (0x1F8000BC & 0xFFFF)($at)
  .L800CC124:
    /* BC924 800CC124 09004B15 */  bne        $t2, $t3, .L800CC14C
    /* BC928 800CC128 08004A25 */   addiu     $t2, $t2, 0x8
    /* BC92C 800CC12C 00A80F48 */  mfc2       $t7, $21 /* handwritten instruction */
    /* BC930 800CC130 00000000 */  nop
    /* BC934 800CC134 2478EE01 */  and        $t7, $t7, $t6
    /* BC938 800CC138 00A88F48 */  mtc2       $t7, $21 /* handwritten instruction */
    /* BC93C 800CC13C 04002925 */  addiu      $t1, $t1, 0x4
    /* BC940 800CC140 00002B8D */  lw         $t3, 0x0($t1)
    /* BC944 800CC144 801F013C */  lui        $at, (0x1F8000BC >> 16)
    /* BC948 800CC148 BC0029AC */  sw         $t1, (0x1F8000BC & 0xFFFF)($at)
  .L800CC14C:
    /* BC94C 800CC14C 08004B15 */  bne        $t2, $t3, .L800CC170
    /* BC950 800CC150 00000000 */   nop
    /* BC954 800CC154 00B00F48 */  mfc2       $t7, $22 /* handwritten instruction */
    /* BC958 800CC158 00000000 */  nop
    /* BC95C 800CC15C 2478EE01 */  and        $t7, $t7, $t6
    /* BC960 800CC160 00B08F48 */  mtc2       $t7, $22 /* handwritten instruction */
    /* BC964 800CC164 04002925 */  addiu      $t1, $t1, 0x4
    /* BC968 800CC168 801F013C */  lui        $at, (0x1F8000BC >> 16)
    /* BC96C 800CC16C BC0029AC */  sw         $t1, (0x1F8000BC & 0xFFFF)($at)
  .L800CC170:
    /* BC970 800CC170 1800DE27 */  addiu      $fp, $fp, 0x18
    /* BC974 800CC174 080034EB */  swc2       $20, 0x8($t9)
    /* BC978 800CC178 140035EB */  swc2       $21, 0x14($t9)
    /* BC97C 800CC17C 200036EB */  swc2       $22, 0x20($t9)
    /* BC980 800CC180 FFFFF722 */  addi       $s7, $s7, -0x1 /* handwritten instruction */
    /* BC984 800CC184 CDFFE016 */  bnez       $s7, .L800CC0BC
    /* BC988 800CC188 24003927 */   addiu     $t9, $t9, 0x24
    /* BC98C 800CC18C FFFF7326 */  addiu      $s3, $s3, -0x1
    /* BC990 800CC190 0C006012 */  beqz       $s3, .L800CC1C4
    /* BC994 800CC194 0000488E */   lw        $t0, 0x0($s2)
    /* BC998 800CC198 4C00A98F */  lw         $t1, 0x4C($sp)
    /* BC99C 800CC19C 00000000 */  nop
    /* BC9A0 800CC1A0 04002925 */  addiu      $t1, $t1, 0x4
    /* BC9A4 800CC1A4 4C00A9AF */  sw         $t1, 0x4C($sp)
    /* BC9A8 800CC1A8 34004A96 */  lhu        $t2, 0x34($s2)
    /* BC9AC 800CC1AC 0C000B24 */  addiu      $t3, $zero, 0xC
    /* BC9B0 800CC1B0 19004B01 */  multu      $t2, $t3
    /* BC9B4 800CC1B4 12500000 */  mflo       $t2
    /* BC9B8 800CC1B8 20186A00 */  add        $v1, $v1, $t2 /* handwritten instruction */
    /* BC9BC 800CC1BC FE2F0308 */  j          .L800CBFF8
    /* BC9C0 800CC1C0 21904802 */   addu      $s2, $s2, $t0
  .L800CC1C4:
    /* BC9C4 800CC1C4 0400578E */  lw         $s7, 0x4($s2)
    /* BC9C8 800CC1C8 00000000 */  nop
    /* BC9CC 800CC1CC FFFFF726 */  addiu      $s7, $s7, -0x1
    /* BC9D0 800CC1D0 FCFF1024 */  addiu      $s0, $zero, -0x4
    /* BC9D4 800CC1D4 0D80193C */  lui        $t9, %hi(gSortInfo)
    /* BC9D8 800CC1D8 F8D2398F */  lw         $t9, %lo(gSortInfo)($t9)
    /* BC9DC 800CC1DC 4400AE8F */  lw         $t6, 0x44($sp)
    /* BC9E0 800CC1E0 00000000 */  nop
    /* BC9E4 800CC1E4 1100C001 */  mthi       $t6
    /* BC9E8 800CC1E8 4800A98F */  lw         $t1, 0x48($sp)
    /* BC9EC 800CC1EC 00000000 */  nop
    /* BC9F0 800CC1F0 13002001 */  mtlo       $t1
  .L800CC1F4:
    /* BC9F4 800CC1F4 08002A8E */  lw         $t2, 0x8($s1)
    /* BC9F8 800CC1F8 0C00298E */  lw         $t1, 0xC($s1)
    /* BC9FC 800CC1FC 025C0A00 */  srl        $t3, $t2, 16
    /* BCA00 800CC200 20587901 */  add        $t3, $t3, $t9 /* handwritten instruction */
    /* BCA04 800CC204 026C0900 */  srl        $t5, $t1, 16
    /* BCA08 800CC208 2068B901 */  add        $t5, $t5, $t9 /* handwritten instruction */
    /* BCA0C 800CC20C FFFF2C31 */  andi       $t4, $t1, 0xFFFF
    /* BCA10 800CC210 20609901 */  add        $t4, $t4, $t9 /* handwritten instruction */
    /* BCA14 800CC214 00006CC9 */  lwc2       $12, 0x0($t3)
    /* BCA18 800CC218 04006E8D */  lw         $t6, 0x4($t3)
    /* BCA1C 800CC21C 00008DC9 */  lwc2       $13, 0x0($t4)
    /* BCA20 800CC220 04008F8D */  lw         $t7, 0x4($t4)
    /* BCA24 800CC224 0000AEC9 */  lwc2       $14, 0x0($t5)
    /* BCA28 800CC228 0400B88D */  lw         $t8, 0x4($t5)
    /* BCA2C 800CC22C 2070CF01 */  add        $t6, $t6, $t7 /* handwritten instruction */
    /* BCA30 800CC230 0600404B */  nclip
    /* BCA34 800CC234 2070D801 */  add        $t6, $t6, $t8 /* handwritten instruction */
    /* BCA38 800CC238 82B00E00 */  srl        $s6, $t6, 2
    /* BCA3C 800CC23C 3C00C012 */  beqz       $s6, .L800CC330
    /* BCA40 800CC240 10700000 */   mfhi      $t6
    /* BCA44 800CC244 12480000 */  mflo       $t1
    /* BCA48 800CC248 21C0C002 */  addu       $t8, $s6, $zero
    /* BCA4C 800CC24C 22B0CE02 */  sub        $s6, $s6, $t6 /* handwritten instruction */
    /* BCA50 800CC250 2478D002 */  and        $t7, $s6, $s0
    /* BCA54 800CC254 2078E901 */  add        $t7, $t7, $t1 /* handwritten instruction */
    /* BCA58 800CC258 00C00E48 */  mfc2       $t6, $24 /* handwritten instruction */
    /* BCA5C 800CC25C 0000288E */  lw         $t0, 0x0($s1)
    /* BCA60 800CC260 3300C019 */  blez       $t6, .L800CC330
    /* BCA64 800CC264 0400298E */   lw        $t1, 0x4($s1)
    /* BCA68 800CC268 4100C129 */  slti       $at, $t6, 0x41
    /* BCA6C 800CC26C 12002010 */  beqz       $at, .L800CC2B8
    /* BCA70 800CC270 00000000 */   nop
    /* BCA74 800CC274 00601648 */  mfc2       $s6, $12 /* handwritten instruction */
    /* BCA78 800CC278 00000000 */  nop
    /* BCA7C 800CC27C 00741600 */  sll        $t6, $s6, 16
    /* BCA80 800CC280 03740E00 */  sra        $t6, $t6, 16
    /* BCA84 800CC284 0200C01D */  bgtz       $t6, .L800CC290
    /* BCA88 800CC288 00000000 */   nop
    /* BCA8C 800CC28C 22700E00 */  neg        $t6, $t6 /* handwritten instruction */
  .L800CC290:
    /* BCA90 800CC290 C300C129 */  slti       $at, $t6, 0xC3
    /* BCA94 800CC294 26002010 */  beqz       $at, .L800CC330
    /* BCA98 800CC298 00000000 */   nop
    /* BCA9C 800CC29C 03741600 */  sra        $t6, $s6, 16
    /* BCAA0 800CC2A0 0200C01D */  bgtz       $t6, .L800CC2AC
    /* BCAA4 800CC2A4 00000000 */   nop
    /* BCAA8 800CC2A8 22700E00 */  neg        $t6, $t6 /* handwritten instruction */
  .L800CC2AC:
    /* BCAAC 800CC2AC 7B00C129 */  slti       $at, $t6, 0x7B
    /* BCAB0 800CC2B0 1F002010 */  beqz       $at, .L800CC330
    /* BCAB4 800CC2B4 00000000 */   nop
  .L800CC2B8:
    /* BCAB8 800CC2B8 08006B8D */  lw         $t3, 0x8($t3)
    /* BCABC 800CC2BC 0000EE8D */  lw         $t6, 0x0($t7)
    /* BCAC0 800CC2C0 0009163C */  lui        $s6, (0x9000000 >> 16)
    /* BCAC4 800CC2C4 00720E00 */  sll        $t6, $t6, 8
    /* BCAC8 800CC2C8 02720E00 */  srl        $t6, $t6, 8
    /* BCACC 800CC2CC 1000BE32 */  andi       $fp, $s5, 0x10
    /* BCAD0 800CC2D0 4000C017 */  bnez       $fp, .L800CC3D4
    /* BCAD4 800CC2D4 0400BE8F */   lw        $fp, 0x4($sp)
    /* BCAD8 800CC2D8 00000000 */  nop
    /* BCADC 800CC2DC 0100C017 */  bnez       $fp, .L800CC2E4
    /* BCAE0 800CC2E0 00000000 */   nop
  .L800CC2E4:
    /* BCAE4 800CC2E4 2570D601 */  or         $t6, $t6, $s6
    /* BCAE8 800CC2E8 08008C8D */  lw         $t4, 0x8($t4)
    /* BCAEC 800CC2EC 0800AD8D */  lw         $t5, 0x8($t5)
    /* BCAF0 800CC2F0 00008EAE */  sw         $t6, 0x0($s4)
    /* BCAF4 800CC2F4 0200A01E */  bgtz       $s5, .L800CC300
    /* BCAF8 800CC2F8 0002183C */   lui       $t8, (0x2000000 >> 16)
    /* BCAFC 800CC2FC 25587801 */  or         $t3, $t3, $t8
  .L800CC300:
    /* BCB00 800CC300 04008BAE */  sw         $t3, 0x4($s4)
    /* BCB04 800CC304 08008CEA */  swc2       $12, 0x8($s4)
    /* BCB08 800CC308 0C0088AE */  sw         $t0, 0xC($s4)
    /* BCB0C 800CC30C 10008CAE */  sw         $t4, 0x10($s4)
    /* BCB10 800CC310 14008DEA */  swc2       $13, 0x14($s4)
    /* BCB14 800CC314 180089AE */  sw         $t1, 0x18($s4)
    /* BCB18 800CC318 1C008DAE */  sw         $t5, 0x1C($s4)
    /* BCB1C 800CC31C 20008EEA */  swc2       $14, 0x20($s4)
    /* BCB20 800CC320 24008AA6 */  sh         $t2, 0x24($s4)
    /* BCB24 800CC324 0000F4AD */  sw         $s4, 0x0($t7)
    /* BCB28 800CC328 0300E0A1 */  sb         $zero, 0x3($t7)
    /* BCB2C 800CC32C 28009426 */  addiu      $s4, $s4, 0x28
  .L800CC330:
    /* BCB30 800CC330 10003126 */  addiu      $s1, $s1, 0x10
    /* BCB34 800CC334 AFFFE016 */  bnez       $s7, .L800CC1F4
    /* BCB38 800CC338 FFFFF726 */   addiu     $s7, $s7, -0x1
    /* BCB3C 800CC33C 1380013C */  lui        $at, %hi(GsOUT_PACKET_P)
    /* BCB40 800CC340 E8C834AC */  sw         $s4, %lo(GsOUT_PACKET_P)($at)
    /* BCB44 800CC344 3C00BE8F */  lw         $fp, 0x3C($sp)
    /* BCB48 800CC348 3800BF8F */  lw         $ra, 0x38($sp)
    /* BCB4C 800CC34C 3400B08F */  lw         $s0, 0x34($sp)
    /* BCB50 800CC350 3000B78F */  lw         $s7, 0x30($sp)
    /* BCB54 800CC354 2C00B68F */  lw         $s6, 0x2C($sp)
    /* BCB58 800CC358 2800B58F */  lw         $s5, 0x28($sp)
    /* BCB5C 800CC35C 2400B48F */  lw         $s4, 0x24($sp)
    /* BCB60 800CC360 2000B38F */  lw         $s3, 0x20($sp)
    /* BCB64 800CC364 1C00B28F */  lw         $s2, 0x1C($sp)
    /* BCB68 800CC368 1800B18F */  lw         $s1, 0x18($sp)
    /* BCB6C 800CC36C 5000BD27 */  addiu      $sp, $sp, 0x50
    /* BCB70 800CC370 21580000 */  addu       $t3, $zero, $zero
    /* BCB74 800CC374 0080CB48 */  ctc2       $t3, $16 /* handwritten instruction */
    /* BCB78 800CC378 0088CB48 */  ctc2       $t3, $17 /* handwritten instruction */
    /* BCB7C 800CC37C 0090CB48 */  ctc2       $t3, $18 /* handwritten instruction */
    /* BCB80 800CC380 0098CB48 */  ctc2       $t3, $19 /* handwritten instruction */
    /* BCB84 800CC384 00A0CB48 */  ctc2       $t3, $20 /* handwritten instruction */
    /* BCB88 800CC388 0800E003 */  jr         $ra
    /* BCB8C 800CC38C 00000000 */   nop
    /* BCB90 800CC390 0007163C */  lui        $s6, (0x7000000 >> 16)
    /* BCB94 800CC394 2570D601 */  or         $t6, $t6, $s6
    /* BCB98 800CC398 00008EAE */  sw         $t6, 0x0($s4)
    /* BCB9C 800CC39C FFEF0C3C */  lui        $t4, (0xEFFFFFFF >> 16)
    /* BCBA0 800CC3A0 FFFF8C35 */  ori        $t4, $t4, (0xEFFFFFFF & 0xFFFF)
    /* BCBA4 800CC3A4 24586C01 */  and        $t3, $t3, $t4
    /* BCBA8 800CC3A8 04008BAE */  sw         $t3, 0x4($s4)
    /* BCBAC 800CC3AC 08008CEA */  swc2       $12, 0x8($s4)
    /* BCBB0 800CC3B0 0C0088AE */  sw         $t0, 0xC($s4)
    /* BCBB4 800CC3B4 10008DEA */  swc2       $13, 0x10($s4)
    /* BCBB8 800CC3B8 140089AE */  sw         $t1, 0x14($s4)
    /* BCBBC 800CC3BC 18008EEA */  swc2       $14, 0x18($s4)
    /* BCBC0 800CC3C0 1C008AA6 */  sh         $t2, 0x1C($s4)
    /* BCBC4 800CC3C4 0000F4AD */  sw         $s4, 0x0($t7)
    /* BCBC8 800CC3C8 0300E0A1 */  sb         $zero, 0x3($t7)
    /* BCBCC 800CC3CC CC300308 */  j          .L800CC330
    /* BCBD0 800CC3D0 20009426 */   addiu     $s4, $s4, 0x20
  .L800CC3D4:
    /* BCBD4 800CC3D4 801F0B3C */  lui        $t3, (0x1F8000B0 >> 16)
    /* BCBD8 800CC3D8 B0006B8D */  lw         $t3, (0x1F8000B0 & 0xFFFF)($t3)
    /* BCBDC 800CC3DC 0004163C */  lui        $s6, (0x4000000 >> 16)
    /* BCBE0 800CC3E0 2A088B02 */  slt        $at, $s4, $t3
    /* BCBE4 800CC3E4 D2FF2010 */  beqz       $at, .L800CC330
    /* BCBE8 800CC3E8 2570D601 */   or        $t6, $t6, $s6
    /* BCBEC 800CC3EC 00008EAE */  sw         $t6, 0x0($s4)
    /* BCBF0 800CC3F0 00220B3C */  lui        $t3, (0x2200FF48 >> 16)
    /* BCBF4 800CC3F4 48FF6B35 */  ori        $t3, $t3, (0x2200FF48 & 0xFFFF)
    /* BCBF8 800CC3F8 04008BAE */  sw         $t3, 0x4($s4)
    /* BCBFC 800CC3FC 08008CEA */  swc2       $12, 0x8($s4)
    /* BCC00 800CC400 0C008DEA */  swc2       $13, 0xC($s4)
    /* BCC04 800CC404 10008EEA */  swc2       $14, 0x10($s4)
    /* BCC08 800CC408 0000F4AD */  sw         $s4, 0x0($t7)
    /* BCC0C 800CC40C 0300E0A1 */  sb         $zero, 0x3($t7)
    /* BCC10 800CC410 CC300308 */  j          .L800CC330
    /* BCC14 800CC414 14009426 */   addiu     $s4, $s4, 0x14
endlabel EGSDisplaySortHMD

/* Handwritten function */

glabel func_800CC418
    /* BCC18 800CC418 DCFFBD27 */  addiu      $sp, $sp, -0x24
    /* BCC1C 800CC41C 0000B0AF */  sw         $s0, 0x0($sp)
    /* BCC20 800CC420 0400B1AF */  sw         $s1, 0x4($sp)
    /* BCC24 800CC424 0800B2AF */  sw         $s2, 0x8($sp)
    /* BCC28 800CC428 0C00B3AF */  sw         $s3, 0xC($sp)
    /* BCC2C 800CC42C 1000B4AF */  sw         $s4, 0x10($sp)
    /* BCC30 800CC430 1400B5AF */  sw         $s5, 0x14($sp)
    /* BCC34 800CC434 1800B6AF */  sw         $s6, 0x18($sp)
    /* BCC38 800CC438 1C00B7AF */  sw         $s7, 0x1C($sp)
    /* BCC3C 800CC43C 2000BEAF */  sw         $fp, 0x20($sp)
    /* BCC40 800CC440 801F1E3C */  lui        $fp, (0x1F8003EC >> 16)
    /* BCC44 800CC444 B003C88F */  lw         $t0, (0x1F8003B0 & 0xFFFF)($fp)
    /* BCC48 800CC448 B403C98F */  lw         $t1, (0x1F8003B4 & 0xFFFF)($fp)
    /* BCC4C 800CC44C B803CA8F */  lw         $t2, (0x1F8003B8 & 0xFFFF)($fp)
    /* BCC50 800CC450 BC03CB8F */  lw         $t3, (0x1F8003BC & 0xFFFF)($fp)
    /* BCC54 800CC454 C003CC8F */  lw         $t4, (0x1F8003C0 & 0xFFFF)($fp)
    /* BCC58 800CC458 0000C848 */  ctc2       $t0, $0 /* handwritten instruction */
    /* BCC5C 800CC45C 0008C948 */  ctc2       $t1, $1 /* handwritten instruction */
    /* BCC60 800CC460 0010CA48 */  ctc2       $t2, $2 /* handwritten instruction */
    /* BCC64 800CC464 0018CB48 */  ctc2       $t3, $3 /* handwritten instruction */
    /* BCC68 800CC468 0020CC48 */  ctc2       $t4, $4 /* handwritten instruction */
    /* BCC6C 800CC46C 00008894 */  lhu        $t0, 0x0($a0)
    /* BCC70 800CC470 0400898C */  lw         $t1, 0x4($a0)
    /* BCC74 800CC474 0C008A8C */  lw         $t2, 0xC($a0)
    /* BCC78 800CC478 FFFF183C */  lui        $t8, (0xFFFF0000 >> 16)
    /* BCC7C 800CC47C 24483801 */  and        $t1, $t1, $t8
    /* BCC80 800CC480 25400901 */  or         $t0, $t0, $t1
    /* BCC84 800CC484 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* BCC88 800CC488 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* BCC8C 800CC48C 00000000 */  nop
    /* BCC90 800CC490 00000000 */  nop
    /* BCC94 800CC494 1260484A */  mvmva      1, 0, 0, 3, 0
    /* BCC98 800CC498 02008894 */  lhu        $t0, 0x2($a0)
    /* BCC9C 800CC49C 0800898C */  lw         $t1, 0x8($a0)
    /* BCCA0 800CC4A0 0E008A84 */  lh         $t2, 0xE($a0)
    /* BCCA4 800CC4A4 004C0900 */  sll        $t1, $t1, 16
    /* BCCA8 800CC4A8 25400901 */  or         $t0, $t0, $t1
    /* BCCAC 800CC4AC 00480B48 */  mfc2       $t3, $9 /* handwritten instruction */
    /* BCCB0 800CC4B0 00500C48 */  mfc2       $t4, $10 /* handwritten instruction */
    /* BCCB4 800CC4B4 00580D48 */  mfc2       $t5, $11 /* handwritten instruction */
    /* BCCB8 800CC4B8 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* BCCBC 800CC4BC 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* BCCC0 800CC4C0 00000000 */  nop
    /* BCCC4 800CC4C4 00000000 */  nop
    /* BCCC8 800CC4C8 1260484A */  mvmva      1, 0, 0, 3, 0
    /* BCCCC 800CC4CC 04008894 */  lhu        $t0, 0x4($a0)
    /* BCCD0 800CC4D0 0800898C */  lw         $t1, 0x8($a0)
    /* BCCD4 800CC4D4 10008A8C */  lw         $t2, 0x10($a0)
    /* BCCD8 800CC4D8 24483801 */  and        $t1, $t1, $t8
    /* BCCDC 800CC4DC 25400901 */  or         $t0, $t0, $t1
    /* BCCE0 800CC4E0 00480E48 */  mfc2       $t6, $9 /* handwritten instruction */
    /* BCCE4 800CC4E4 00500F48 */  mfc2       $t7, $10 /* handwritten instruction */
    /* BCCE8 800CC4E8 00581848 */  mfc2       $t8, $11 /* handwritten instruction */
    /* BCCEC 800CC4EC 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* BCCF0 800CC4F0 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* BCCF4 800CC4F4 00000000 */  nop
    /* BCCF8 800CC4F8 00000000 */  nop
    /* BCCFC 800CC4FC 1260484A */  mvmva      1, 0, 0, 3, 0
    /* BCD00 800CC500 FFFF6B31 */  andi       $t3, $t3, 0xFFFF
    /* BCD04 800CC504 00740E00 */  sll        $t6, $t6, 16
    /* BCD08 800CC508 2580CB01 */  or         $s0, $t6, $t3
    /* BCD0C 800CC50C FFFFAD31 */  andi       $t5, $t5, 0xFFFF
    /* BCD10 800CC510 00C41800 */  sll        $t8, $t8, 16
    /* BCD14 800CC514 2598B801 */  or         $s3, $t5, $t8
    /* BCD18 800CC518 00480848 */  mfc2       $t0, $9 /* handwritten instruction */
    /* BCD1C 800CC51C 00500948 */  mfc2       $t1, $10 /* handwritten instruction */
    /* BCD20 800CC520 FFFF0831 */  andi       $t0, $t0, 0xFFFF
    /* BCD24 800CC524 00640C00 */  sll        $t4, $t4, 16
    /* BCD28 800CC528 25880C01 */  or         $s1, $t0, $t4
    /* BCD2C 800CC52C FFFFEF31 */  andi       $t7, $t7, 0xFFFF
    /* BCD30 800CC530 004C0900 */  sll        $t1, $t1, 16
    /* BCD34 800CC534 25902F01 */  or         $s2, $t1, $t7
    /* BCD38 800CC538 00581448 */  mfc2       $s4, $11 /* handwritten instruction */
    /* BCD3C 800CC53C 0040D048 */  ctc2       $s0, $8 /* handwritten instruction */
    /* BCD40 800CC540 0048D148 */  ctc2       $s1, $9 /* handwritten instruction */
    /* BCD44 800CC544 0050D248 */  ctc2       $s2, $10 /* handwritten instruction */
    /* BCD48 800CC548 0058D348 */  ctc2       $s3, $11 /* handwritten instruction */
    /* BCD4C 800CC54C 0060D448 */  ctc2       $s4, $12 /* handwritten instruction */
    /* BCD50 800CC550 D003C88F */  lw         $t0, (0x1F8003D0 & 0xFFFF)($fp)
    /* BCD54 800CC554 D403C98F */  lw         $t1, (0x1F8003D4 & 0xFFFF)($fp)
    /* BCD58 800CC558 D803CA8F */  lw         $t2, (0x1F8003D8 & 0xFFFF)($fp)
    /* BCD5C 800CC55C DC03CB8F */  lw         $t3, (0x1F8003DC & 0xFFFF)($fp)
    /* BCD60 800CC560 E003CC8F */  lw         $t4, (0x1F8003E0 & 0xFFFF)($fp)
    /* BCD64 800CC564 0000C848 */  ctc2       $t0, $0 /* handwritten instruction */
    /* BCD68 800CC568 0008C948 */  ctc2       $t1, $1 /* handwritten instruction */
    /* BCD6C 800CC56C 0010CA48 */  ctc2       $t2, $2 /* handwritten instruction */
    /* BCD70 800CC570 0018CB48 */  ctc2       $t3, $3 /* handwritten instruction */
    /* BCD74 800CC574 0020CC48 */  ctc2       $t4, $4 /* handwritten instruction */
    /* BCD78 800CC578 140089C8 */  lwc2       $9, 0x14($a0)
    /* BCD7C 800CC57C 18008AC8 */  lwc2       $10, 0x18($a0)
    /* BCD80 800CC580 1C008BC8 */  lwc2       $11, 0x1C($a0)
    /* BCD84 800CC584 00000000 */  nop
    /* BCD88 800CC588 00000000 */  nop
    /* BCD8C 800CC58C 12E0494A */  mvmva      1, 0, 3, 3, 0
    /* BCD90 800CC590 00C81548 */  mfc2       $s5, $25 /* handwritten instruction */
    /* BCD94 800CC594 00D01648 */  mfc2       $s6, $26 /* handwritten instruction */
    /* BCD98 800CC598 00D81748 */  mfc2       $s7, $27 /* handwritten instruction */
    /* BCD9C 800CC59C 00008894 */  lhu        $t0, 0x0($a0)
    /* BCDA0 800CC5A0 0400898C */  lw         $t1, 0x4($a0)
    /* BCDA4 800CC5A4 0C008A8C */  lw         $t2, 0xC($a0)
    /* BCDA8 800CC5A8 FFFF183C */  lui        $t8, (0xFFFF0000 >> 16)
    /* BCDAC 800CC5AC 24483801 */  and        $t1, $t1, $t8
    /* BCDB0 800CC5B0 25400901 */  or         $t0, $t0, $t1
    /* BCDB4 800CC5B4 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* BCDB8 800CC5B8 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* BCDBC 800CC5BC 00000000 */  nop
    /* BCDC0 800CC5C0 00000000 */  nop
    /* BCDC4 800CC5C4 1260484A */  mvmva      1, 0, 0, 3, 0
    /* BCDC8 800CC5C8 02008894 */  lhu        $t0, 0x2($a0)
    /* BCDCC 800CC5CC 0800898C */  lw         $t1, 0x8($a0)
    /* BCDD0 800CC5D0 0E008A84 */  lh         $t2, 0xE($a0)
    /* BCDD4 800CC5D4 004C0900 */  sll        $t1, $t1, 16
    /* BCDD8 800CC5D8 25400901 */  or         $t0, $t0, $t1
    /* BCDDC 800CC5DC 00480B48 */  mfc2       $t3, $9 /* handwritten instruction */
    /* BCDE0 800CC5E0 00500C48 */  mfc2       $t4, $10 /* handwritten instruction */
    /* BCDE4 800CC5E4 00580D48 */  mfc2       $t5, $11 /* handwritten instruction */
    /* BCDE8 800CC5E8 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* BCDEC 800CC5EC 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* BCDF0 800CC5F0 00000000 */  nop
    /* BCDF4 800CC5F4 00000000 */  nop
    /* BCDF8 800CC5F8 1260484A */  mvmva      1, 0, 0, 3, 0
    /* BCDFC 800CC5FC 04008894 */  lhu        $t0, 0x4($a0)
    /* BCE00 800CC600 0800898C */  lw         $t1, 0x8($a0)
    /* BCE04 800CC604 10008A8C */  lw         $t2, 0x10($a0)
    /* BCE08 800CC608 24483801 */  and        $t1, $t1, $t8
    /* BCE0C 800CC60C 25400901 */  or         $t0, $t0, $t1
    /* BCE10 800CC610 00480E48 */  mfc2       $t6, $9 /* handwritten instruction */
    /* BCE14 800CC614 00500F48 */  mfc2       $t7, $10 /* handwritten instruction */
    /* BCE18 800CC618 00581848 */  mfc2       $t8, $11 /* handwritten instruction */
    /* BCE1C 800CC61C 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* BCE20 800CC620 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* BCE24 800CC624 00000000 */  nop
    /* BCE28 800CC628 00000000 */  nop
    /* BCE2C 800CC62C 1260484A */  mvmva      1, 0, 0, 3, 0
    /* BCE30 800CC630 FFFF6B31 */  andi       $t3, $t3, 0xFFFF
    /* BCE34 800CC634 00740E00 */  sll        $t6, $t6, 16
    /* BCE38 800CC638 2580CB01 */  or         $s0, $t6, $t3
    /* BCE3C 800CC63C FFFFAD31 */  andi       $t5, $t5, 0xFFFF
    /* BCE40 800CC640 00C41800 */  sll        $t8, $t8, 16
    /* BCE44 800CC644 2598B801 */  or         $s3, $t5, $t8
    /* BCE48 800CC648 00480848 */  mfc2       $t0, $9 /* handwritten instruction */
    /* BCE4C 800CC64C 00500948 */  mfc2       $t1, $10 /* handwritten instruction */
    /* BCE50 800CC650 FFFF0831 */  andi       $t0, $t0, 0xFFFF
    /* BCE54 800CC654 00640C00 */  sll        $t4, $t4, 16
    /* BCE58 800CC658 25880C01 */  or         $s1, $t0, $t4
    /* BCE5C 800CC65C FFFFEF31 */  andi       $t7, $t7, 0xFFFF
    /* BCE60 800CC660 004C0900 */  sll        $t1, $t1, 16
    /* BCE64 800CC664 25902F01 */  or         $s2, $t1, $t7
    /* BCE68 800CC668 00581448 */  mfc2       $s4, $11 /* handwritten instruction */
    /* BCE6C 800CC66C E403C88F */  lw         $t0, (0x1F8003E4 & 0xFFFF)($fp)
    /* BCE70 800CC670 E803C98F */  lw         $t1, (0x1F8003E8 & 0xFFFF)($fp)
    /* BCE74 800CC674 EC03CA8F */  lw         $t2, (0x1F8003EC & 0xFFFF)($fp)
    /* BCE78 800CC678 20A8A802 */  add        $s5, $s5, $t0 /* handwritten instruction */
    /* BCE7C 800CC67C 20B0C902 */  add        $s6, $s6, $t1 /* handwritten instruction */
    /* BCE80 800CC680 20B8EA02 */  add        $s7, $s7, $t2 /* handwritten instruction */
    /* BCE84 800CC684 0000D048 */  ctc2       $s0, $0 /* handwritten instruction */
    /* BCE88 800CC688 0008D148 */  ctc2       $s1, $1 /* handwritten instruction */
    /* BCE8C 800CC68C 0010D248 */  ctc2       $s2, $2 /* handwritten instruction */
    /* BCE90 800CC690 0018D348 */  ctc2       $s3, $3 /* handwritten instruction */
    /* BCE94 800CC694 0020D448 */  ctc2       $s4, $4 /* handwritten instruction */
    /* BCE98 800CC698 0028D548 */  ctc2       $s5, $5 /* handwritten instruction */
    /* BCE9C 800CC69C 0030D648 */  ctc2       $s6, $6 /* handwritten instruction */
    /* BCEA0 800CC6A0 0038D748 */  ctc2       $s7, $7 /* handwritten instruction */
    /* BCEA4 800CC6A4 2000BE8F */  lw         $fp, 0x20($sp)
    /* BCEA8 800CC6A8 1C00B78F */  lw         $s7, 0x1C($sp)
    /* BCEAC 800CC6AC 1800B68F */  lw         $s6, 0x18($sp)
    /* BCEB0 800CC6B0 1400B58F */  lw         $s5, 0x14($sp)
    /* BCEB4 800CC6B4 1000B48F */  lw         $s4, 0x10($sp)
    /* BCEB8 800CC6B8 0C00B38F */  lw         $s3, 0xC($sp)
    /* BCEBC 800CC6BC 0800B28F */  lw         $s2, 0x8($sp)
    /* BCEC0 800CC6C0 0400B18F */  lw         $s1, 0x4($sp)
    /* BCEC4 800CC6C4 0000B08F */  lw         $s0, 0x0($sp)
    /* BCEC8 800CC6C8 2400BD27 */  addiu      $sp, $sp, 0x24
    /* BCECC 800CC6CC 0800E003 */  jr         $ra
    /* BCED0 800CC6D0 00000000 */   nop
endlabel func_800CC418

/* Handwritten function */

glabel EGSDisplaySortSmallHMD
    /* BCED4 800CC6D4 B0FFBD27 */  addiu      $sp, $sp, -0x50
    /* BCED8 800CC6D8 1800B1AF */  sw         $s1, 0x18($sp)
    /* BCEDC 800CC6DC 1C00B2AF */  sw         $s2, 0x1C($sp)
    /* BCEE0 800CC6E0 2000B3AF */  sw         $s3, 0x20($sp)
    /* BCEE4 800CC6E4 2400B4AF */  sw         $s4, 0x24($sp)
    /* BCEE8 800CC6E8 2800B5AF */  sw         $s5, 0x28($sp)
    /* BCEEC 800CC6EC 2C00B6AF */  sw         $s6, 0x2C($sp)
    /* BCEF0 800CC6F0 3000B7AF */  sw         $s7, 0x30($sp)
    /* BCEF4 800CC6F4 3400B0AF */  sw         $s0, 0x34($sp)
    /* BCEF8 800CC6F8 3800BFAF */  sw         $ra, 0x38($sp)
    /* BCEFC 800CC6FC 3C00BEAF */  sw         $fp, 0x3C($sp)
    /* BCF00 800CC700 801F0F3C */  lui        $t7, (0x1F8003F4 >> 16)
    /* BCF04 800CC704 C000E825 */  addiu      $t0, $t7, (0x1F8000C0 & 0xFFFF)
    /* BCF08 800CC708 BC00E925 */  addiu      $t1, $t7, (0x1F8000BC & 0xFFFF)
    /* BCF0C 800CC70C 11800A3C */  lui        $t2, %hi(gImageEnd)
    /* BCF10 800CC710 80FE4A8D */  lw         $t2, %lo(gImageEnd)($t2)
    /* BCF14 800CC714 11800B3C */  lui        $t3, %hi(gGouraudLightLevel)
    /* BCF18 800CC718 84FE6B8D */  lw         $t3, %lo(gGouraudLightLevel)($t3)
    /* BCF1C 800CC71C 000028AD */  sw         $t0, 0x0($t1)
    /* BCF20 800CC720 F003EAAD */  sw         $t2, (0x1F8003F0 & 0xFFFF)($t7)
    /* BCF24 800CC724 F403EBAD */  sw         $t3, (0x1F8003F4 & 0xFFFF)($t7)
    /* BCF28 800CC728 1180083C */  lui        $t0, %hi(gCurrentCamera)
    /* BCF2C 800CC72C AAFD0885 */  lh         $t0, %lo(gCurrentCamera)($t0)
    /* BCF30 800CC730 00000000 */  nop
    /* BCF34 800CC734 0400A8AF */  sw         $t0, 0x4($sp)
    /* BCF38 800CC738 1180083C */  lui        $t0, %hi(gHMDDLA)
    /* BCF3C 800CC73C 70FE088D */  lw         $t0, %lo(gHMDDLA)($t0)
    /* BCF40 800CC740 00000000 */  nop
    /* BCF44 800CC744 0800A8AF */  sw         $t0, 0x8($sp)
    /* BCF48 800CC748 4C00A7AF */  sw         $a3, 0x4C($sp)
    /* BCF4C 800CC74C 4800A6AF */  sw         $a2, 0x48($sp)
    /* BCF50 800CC750 03AC0500 */  sra        $s5, $a1, 16
    /* BCF54 800CC754 FFFFA530 */  andi       $a1, $a1, 0xFFFF
    /* BCF58 800CC758 4400A5AF */  sw         $a1, 0x44($sp)
    /* BCF5C 800CC75C 13801E3C */  lui        $fp, %hi(GsLIGHTWSMATRIX)
    /* BCF60 800CC760 40DDDE27 */  addiu      $fp, $fp, %lo(GsLIGHTWSMATRIX)
    /* BCF64 800CC764 801F173C */  lui        $s7, (0x1F8003EC >> 16)
    /* BCF68 800CC768 0000C88F */  lw         $t0, 0x0($fp)
    /* BCF6C 800CC76C 0400C98F */  lw         $t1, 0x4($fp)
    /* BCF70 800CC770 0800CA8F */  lw         $t2, 0x8($fp)
    /* BCF74 800CC774 0C00CB8F */  lw         $t3, 0xC($fp)
    /* BCF78 800CC778 1000CC8F */  lw         $t4, 0x10($fp)
    /* BCF7C 800CC77C B003E8AE */  sw         $t0, (0x1F8003B0 & 0xFFFF)($s7)
    /* BCF80 800CC780 B403E9AE */  sw         $t1, (0x1F8003B4 & 0xFFFF)($s7)
    /* BCF84 800CC784 B803EAAE */  sw         $t2, (0x1F8003B8 & 0xFFFF)($s7)
    /* BCF88 800CC788 BC03EBAE */  sw         $t3, (0x1F8003BC & 0xFFFF)($s7)
    /* BCF8C 800CC78C C003ECAE */  sw         $t4, (0x1F8003C0 & 0xFFFF)($s7)
    /* BCF90 800CC790 13801E3C */  lui        $fp, %hi(GsWSMATRIX)
    /* BCF94 800CC794 D812DE27 */  addiu      $fp, $fp, %lo(GsWSMATRIX)
    /* BCF98 800CC798 0000C88F */  lw         $t0, 0x0($fp)
    /* BCF9C 800CC79C 0400C98F */  lw         $t1, 0x4($fp)
    /* BCFA0 800CC7A0 0800CA8F */  lw         $t2, 0x8($fp)
    /* BCFA4 800CC7A4 0C00CB8F */  lw         $t3, 0xC($fp)
    /* BCFA8 800CC7A8 1000CC8F */  lw         $t4, 0x10($fp)
    /* BCFAC 800CC7AC 1400CD8F */  lw         $t5, 0x14($fp)
    /* BCFB0 800CC7B0 1800CE8F */  lw         $t6, 0x18($fp)
    /* BCFB4 800CC7B4 1C00CF8F */  lw         $t7, 0x1C($fp)
    /* BCFB8 800CC7B8 D003E8AE */  sw         $t0, (0x1F8003D0 & 0xFFFF)($s7)
    /* BCFBC 800CC7BC D403E9AE */  sw         $t1, (0x1F8003D4 & 0xFFFF)($s7)
    /* BCFC0 800CC7C0 D803EAAE */  sw         $t2, (0x1F8003D8 & 0xFFFF)($s7)
    /* BCFC4 800CC7C4 DC03EBAE */  sw         $t3, (0x1F8003DC & 0xFFFF)($s7)
    /* BCFC8 800CC7C8 E003ECAE */  sw         $t4, (0x1F8003E0 & 0xFFFF)($s7)
    /* BCFCC 800CC7CC E403EDAE */  sw         $t5, (0x1F8003E4 & 0xFFFF)($s7)
    /* BCFD0 800CC7D0 E803EEAE */  sw         $t6, (0x1F8003E8 & 0xFFFF)($s7)
    /* BCFD4 800CC7D4 EC03EFAE */  sw         $t7, (0x1F8003EC & 0xFFFF)($s7)
    /* BCFD8 800CC7D8 FF24083C */  lui        $t0, (0x24FFFFFF >> 16)
    /* BCFDC 800CC7DC FFFF0835 */  ori        $t0, $t0, (0x24FFFFFF & 0xFFFF)
    /* BCFE0 800CC7E0 4000A8AF */  sw         $t0, 0x40($sp)
    /* BCFE4 800CC7E4 24009124 */  addiu      $s1, $a0, 0x24
    /* BCFE8 800CC7E8 1380143C */  lui        $s4, %hi(GsOUT_PACKET_P)
    /* BCFEC 800CC7EC E8C8948E */  lw         $s4, %lo(GsOUT_PACKET_P)($s4)
    /* BCFF0 800CC7F0 0800898C */  lw         $t1, 0x8($a0)
    /* BCFF4 800CC7F4 24009224 */  addiu      $s2, $a0, 0x24
    /* BCFF8 800CC7F8 80500900 */  sll        $t2, $t1, 2
    /* BCFFC 800CC7FC 20904A02 */  add        $s2, $s2, $t2 /* handwritten instruction */
    /* BD000 800CC800 4C00A88F */  lw         $t0, 0x4C($sp)
    /* BD004 800CC804 00000000 */  nop
    /* BD008 800CC808 1800098D */  lw         $t1, 0x18($t0)
    /* BD00C 800CC80C 0400938C */  lw         $s3, 0x4($a0)
    /* BD010 800CC810 4C00A9AF */  sw         $t1, 0x4C($sp)
    /* BD014 800CC814 801F033C */  lui        $v1, (0x1F800000 >> 16)
  .L800CC818:
    /* BD018 800CC818 0000248D */  lw         $a0, 0x0($t1)
    /* BD01C 800CC81C 0631030C */  jal        func_800CC418
    /* BD020 800CC820 00000000 */   nop
    /* BD024 800CC824 801F0E3C */  lui        $t6, (0x1F8003F4 >> 16)
    /* BD028 800CC828 F403CE8D */  lw         $t6, (0x1F8003F4 & 0xFFFF)($t6)
    /* BD02C 800CC82C 0800A88F */  lw         $t0, 0x8($sp)
    /* BD030 800CC830 00640E00 */  sll        $t4, $t6, 16
    /* BD034 800CC834 25688E01 */  or         $t5, $t4, $t6
    /* BD038 800CC838 0000098D */  lw         $t1, 0x0($t0)
    /* BD03C 800CC83C 04000A8D */  lw         $t2, 0x4($t0)
    /* BD040 800CC840 08000B8D */  lw         $t3, 0x8($t0)
    /* BD044 800CC844 25482C01 */  or         $t1, $t1, $t4
    /* BD048 800CC848 0080C948 */  ctc2       $t1, $16 /* handwritten instruction */
    /* BD04C 800CC84C 25504E01 */  or         $t2, $t2, $t6
    /* BD050 800CC850 0088CA48 */  ctc2       $t2, $17 /* handwritten instruction */
    /* BD054 800CC854 0090CD48 */  ctc2       $t5, $18 /* handwritten instruction */
    /* BD058 800CC858 25586C01 */  or         $t3, $t3, $t4
    /* BD05C 800CC85C 0098CB48 */  ctc2       $t3, $19 /* handwritten instruction */
    /* BD060 800CC860 00A0CD48 */  ctc2       $t5, $20 /* handwritten instruction */
    /* BD064 800CC864 0C000825 */  addiu      $t0, $t0, 0xC
    /* BD068 800CC868 0800A8AF */  sw         $t0, 0x8($sp)
    /* BD06C 800CC86C 0800578E */  lw         $s7, 0x8($s2)
    /* BD070 800CC870 44005E26 */  addiu      $fp, $s2, 0x44
    /* BD074 800CC874 21C86000 */  addu       $t9, $v1, $zero
  .L800CC878:
    /* BD078 800CC878 0000C0CB */  lwc2       $0, 0x0($fp)
    /* BD07C 800CC87C 0400C1CB */  lwc2       $1, 0x4($fp)
    /* BD080 800CC880 0800C2CB */  lwc2       $2, 0x8($fp)
    /* BD084 800CC884 0C00C3CB */  lwc2       $3, 0xC($fp)
    /* BD088 800CC888 1000C4CB */  lwc2       $4, 0x10($fp)
    /* BD08C 800CC88C 1400C5CB */  lwc2       $5, 0x14($fp)
    /* BD090 800CC890 00000000 */  nop
    /* BD094 800CC894 00000000 */  nop
    /* BD098 800CC898 3000284A */  rtpt
    /* BD09C 800CC89C FFFFF726 */  addiu      $s7, $s7, -0x1
    /* BD0A0 800CC8A0 1800DE27 */  addiu      $fp, $fp, 0x18
    /* BD0A4 800CC8A4 00002CEB */  swc2       $12, 0x0($t9)
    /* BD0A8 800CC8A8 040031EB */  swc2       $17, 0x4($t9)
    /* BD0AC 800CC8AC 08002DEB */  swc2       $13, 0x8($t9)
    /* BD0B0 800CC8B0 0C0032EB */  swc2       $18, 0xC($t9)
    /* BD0B4 800CC8B4 10002EEB */  swc2       $14, 0x10($t9)
    /* BD0B8 800CC8B8 140033EB */  swc2       $19, 0x14($t9)
    /* BD0BC 800CC8BC EEFFE016 */  bnez       $s7, .L800CC878
    /* BD0C0 800CC8C0 18003927 */   addiu     $t9, $t9, 0x18
    /* BD0C4 800CC8C4 FFFF7326 */  addiu      $s3, $s3, -0x1
    /* BD0C8 800CC8C8 0A006012 */  beqz       $s3, .L800CC8F4
    /* BD0CC 800CC8CC 0000488E */   lw        $t0, 0x0($s2)
    /* BD0D0 800CC8D0 4C00A98F */  lw         $t1, 0x4C($sp)
    /* BD0D4 800CC8D4 00000000 */  nop
    /* BD0D8 800CC8D8 04002925 */  addiu      $t1, $t1, 0x4
    /* BD0DC 800CC8DC 34004A96 */  lhu        $t2, 0x34($s2)
    /* BD0E0 800CC8E0 4C00A9AF */  sw         $t1, 0x4C($sp)
    /* BD0E4 800CC8E4 C0500A00 */  sll        $t2, $t2, 3
    /* BD0E8 800CC8E8 20186A00 */  add        $v1, $v1, $t2 /* handwritten instruction */
    /* BD0EC 800CC8EC 06320308 */  j          .L800CC818
    /* BD0F0 800CC8F0 21904802 */   addu      $s2, $s2, $t0
  .L800CC8F4:
    /* BD0F4 800CC8F4 4000A6CB */  lwc2       $6, 0x40($sp)
    /* BD0F8 800CC8F8 00408048 */  mtc2       $zero, $8 /* handwritten instruction */
    /* BD0FC 800CC8FC FF0F0824 */  addiu      $t0, $zero, 0xFFF
    /* BD100 800CC900 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* BD104 800CC904 00088848 */  mtc2       $t0, $1 /* handwritten instruction */
    /* BD108 800CC908 00000000 */  nop
    /* BD10C 800CC90C 00000000 */  nop
    /* BD110 800CC910 1304E84A */  ncds
    /* BD114 800CC914 0400578E */  lw         $s7, 0x4($s2)
    /* BD118 800CC918 00000000 */  nop
    /* BD11C 800CC91C FFFFF726 */  addiu      $s7, $s7, -0x1
    /* BD120 800CC920 FCFF1024 */  addiu      $s0, $zero, -0x4
    /* BD124 800CC924 801F193C */  lui        $t9, (0x1F800000 >> 16)
    /* BD128 800CC928 4400AE8F */  lw         $t6, 0x44($sp)
    /* BD12C 800CC92C 00000000 */  nop
    /* BD130 800CC930 1100C001 */  mthi       $t6
    /* BD134 800CC934 4800A98F */  lw         $t1, 0x48($sp)
    /* BD138 800CC938 00000000 */  nop
    /* BD13C 800CC93C 13002001 */  mtlo       $t1
  .L800CC940:
    /* BD140 800CC940 08002A8E */  lw         $t2, 0x8($s1)
    /* BD144 800CC944 0C00298E */  lw         $t1, 0xC($s1)
    /* BD148 800CC948 025C0A00 */  srl        $t3, $t2, 16
    /* BD14C 800CC94C 20587901 */  add        $t3, $t3, $t9 /* handwritten instruction */
    /* BD150 800CC950 026C0900 */  srl        $t5, $t1, 16
    /* BD154 800CC954 2068B901 */  add        $t5, $t5, $t9 /* handwritten instruction */
    /* BD158 800CC958 FFFF2C31 */  andi       $t4, $t1, 0xFFFF
    /* BD15C 800CC95C 20609901 */  add        $t4, $t4, $t9 /* handwritten instruction */
    /* BD160 800CC960 00006CC9 */  lwc2       $12, 0x0($t3)
    /* BD164 800CC964 04006E8D */  lw         $t6, 0x4($t3)
    /* BD168 800CC968 00008DC9 */  lwc2       $13, 0x0($t4)
    /* BD16C 800CC96C 04008F8D */  lw         $t7, 0x4($t4)
    /* BD170 800CC970 0000AEC9 */  lwc2       $14, 0x0($t5)
    /* BD174 800CC974 0400B88D */  lw         $t8, 0x4($t5)
    /* BD178 800CC978 2070CF01 */  add        $t6, $t6, $t7 /* handwritten instruction */
    /* BD17C 800CC97C 0600404B */  nclip
    /* BD180 800CC980 2070D801 */  add        $t6, $t6, $t8 /* handwritten instruction */
    /* BD184 800CC984 82B00E00 */  srl        $s6, $t6, 2
    /* BD188 800CC988 3200C012 */  beqz       $s6, .L800CCA54
    /* BD18C 800CC98C 10700000 */   mfhi      $t6
    /* BD190 800CC990 12480000 */  mflo       $t1
    /* BD194 800CC994 21C0C002 */  addu       $t8, $s6, $zero
    /* BD198 800CC998 22B0CE02 */  sub        $s6, $s6, $t6 /* handwritten instruction */
    /* BD19C 800CC99C 2478D002 */  and        $t7, $s6, $s0
    /* BD1A0 800CC9A0 2078E901 */  add        $t7, $t7, $t1 /* handwritten instruction */
    /* BD1A4 800CC9A4 00C00E48 */  mfc2       $t6, $24 /* handwritten instruction */
    /* BD1A8 800CC9A8 0000288E */  lw         $t0, 0x0($s1)
    /* BD1AC 800CC9AC 2900C019 */  blez       $t6, .L800CCA54
    /* BD1B0 800CC9B0 0400298E */   lw        $t1, 0x4($s1)
    /* BD1B4 800CC9B4 4100C129 */  slti       $at, $t6, 0x41
    /* BD1B8 800CC9B8 12002010 */  beqz       $at, .L800CCA04
    /* BD1BC 800CC9BC 00000000 */   nop
    /* BD1C0 800CC9C0 00601648 */  mfc2       $s6, $12 /* handwritten instruction */
    /* BD1C4 800CC9C4 00000000 */  nop
    /* BD1C8 800CC9C8 00741600 */  sll        $t6, $s6, 16
    /* BD1CC 800CC9CC 03740E00 */  sra        $t6, $t6, 16
    /* BD1D0 800CC9D0 0200C01D */  bgtz       $t6, .L800CC9DC
    /* BD1D4 800CC9D4 00000000 */   nop
    /* BD1D8 800CC9D8 22700E00 */  neg        $t6, $t6 /* handwritten instruction */
  .L800CC9DC:
    /* BD1DC 800CC9DC C300C129 */  slti       $at, $t6, 0xC3
    /* BD1E0 800CC9E0 1C002010 */  beqz       $at, .L800CCA54
    /* BD1E4 800CC9E4 00000000 */   nop
    /* BD1E8 800CC9E8 03741600 */  sra        $t6, $s6, 16
    /* BD1EC 800CC9EC 0200C01D */  bgtz       $t6, .L800CC9F8
    /* BD1F0 800CC9F0 00000000 */   nop
    /* BD1F4 800CC9F4 22700E00 */  neg        $t6, $t6 /* handwritten instruction */
  .L800CC9F8:
    /* BD1F8 800CC9F8 7B00C129 */  slti       $at, $t6, 0x7B
    /* BD1FC 800CC9FC 15002010 */  beqz       $at, .L800CCA54
    /* BD200 800CCA00 00000000 */   nop
  .L800CCA04:
    /* BD204 800CCA04 0000EE8D */  lw         $t6, 0x0($t7)
    /* BD208 800CCA08 0007163C */  lui        $s6, (0x7000000 >> 16)
    /* BD20C 800CCA0C 00720E00 */  sll        $t6, $t6, 8
    /* BD210 800CCA10 02720E00 */  srl        $t6, $t6, 8
    /* BD214 800CCA14 1000BE32 */  andi       $fp, $s5, 0x10
    /* BD218 800CCA18 2600C017 */  bnez       $fp, .L800CCAB4
    /* BD21C 800CCA1C 0400BE8F */   lw        $fp, 0x4($sp)
    /* BD220 800CCA20 00000000 */  nop
    /* BD224 800CCA24 2570D601 */  or         $t6, $t6, $s6
    /* BD228 800CCA28 00008EAE */  sw         $t6, 0x0($s4)
    /* BD22C 800CCA2C 040096EA */  swc2       $22, 0x4($s4)
    /* BD230 800CCA30 08008CEA */  swc2       $12, 0x8($s4)
    /* BD234 800CCA34 0C0088AE */  sw         $t0, 0xC($s4)
    /* BD238 800CCA38 10008DEA */  swc2       $13, 0x10($s4)
    /* BD23C 800CCA3C 140089AE */  sw         $t1, 0x14($s4)
    /* BD240 800CCA40 18008EEA */  swc2       $14, 0x18($s4)
    /* BD244 800CCA44 1C008AA6 */  sh         $t2, 0x1C($s4)
    /* BD248 800CCA48 0000F4AD */  sw         $s4, 0x0($t7)
    /* BD24C 800CCA4C 0300E0A1 */  sb         $zero, 0x3($t7)
    /* BD250 800CCA50 20009426 */  addiu      $s4, $s4, 0x20
  .L800CCA54:
    /* BD254 800CCA54 10003126 */  addiu      $s1, $s1, 0x10
    /* BD258 800CCA58 B9FFE016 */  bnez       $s7, .L800CC940
    /* BD25C 800CCA5C FFFFF726 */   addiu     $s7, $s7, -0x1
    /* BD260 800CCA60 1380013C */  lui        $at, %hi(GsOUT_PACKET_P)
    /* BD264 800CCA64 E8C834AC */  sw         $s4, %lo(GsOUT_PACKET_P)($at)
    /* BD268 800CCA68 3C00BE8F */  lw         $fp, 0x3C($sp)
    /* BD26C 800CCA6C 3800BF8F */  lw         $ra, 0x38($sp)
    /* BD270 800CCA70 3400B08F */  lw         $s0, 0x34($sp)
    /* BD274 800CCA74 3000B78F */  lw         $s7, 0x30($sp)
    /* BD278 800CCA78 2C00B68F */  lw         $s6, 0x2C($sp)
    /* BD27C 800CCA7C 2800B58F */  lw         $s5, 0x28($sp)
    /* BD280 800CCA80 2400B48F */  lw         $s4, 0x24($sp)
    /* BD284 800CCA84 2000B38F */  lw         $s3, 0x20($sp)
    /* BD288 800CCA88 1C00B28F */  lw         $s2, 0x1C($sp)
    /* BD28C 800CCA8C 1800B18F */  lw         $s1, 0x18($sp)
    /* BD290 800CCA90 5000BD27 */  addiu      $sp, $sp, 0x50
    /* BD294 800CCA94 21580000 */  addu       $t3, $zero, $zero
    /* BD298 800CCA98 0080CB48 */  ctc2       $t3, $16 /* handwritten instruction */
    /* BD29C 800CCA9C 0088CB48 */  ctc2       $t3, $17 /* handwritten instruction */
    /* BD2A0 800CCAA0 0090CB48 */  ctc2       $t3, $18 /* handwritten instruction */
    /* BD2A4 800CCAA4 0098CB48 */  ctc2       $t3, $19 /* handwritten instruction */
    /* BD2A8 800CCAA8 00A0CB48 */  ctc2       $t3, $20 /* handwritten instruction */
    /* BD2AC 800CCAAC 0800E003 */  jr         $ra
    /* BD2B0 800CCAB0 00000000 */   nop
  .L800CCAB4:
    /* BD2B4 800CCAB4 801F0B3C */  lui        $t3, (0x1F8003F0 >> 16)
    /* BD2B8 800CCAB8 F0036B8D */  lw         $t3, (0x1F8003F0 & 0xFFFF)($t3)
    /* BD2BC 800CCABC 0004163C */  lui        $s6, (0x4000000 >> 16)
    /* BD2C0 800CCAC0 2A088B02 */  slt        $at, $s4, $t3
    /* BD2C4 800CCAC4 E3FF2010 */  beqz       $at, .L800CCA54
    /* BD2C8 800CCAC8 0004163C */   lui       $s6, (0x4000000 >> 16)
    /* BD2CC 800CCACC 2570D601 */  or         $t6, $t6, $s6
    /* BD2D0 800CCAD0 00008EAE */  sw         $t6, 0x0($s4)
    /* BD2D4 800CCAD4 00200B3C */  lui        $t3, (0x2000FF48 >> 16)
    /* BD2D8 800CCAD8 48FF6B35 */  ori        $t3, $t3, (0x2000FF48 & 0xFFFF)
    /* BD2DC 800CCADC 04008BAE */  sw         $t3, 0x4($s4)
    /* BD2E0 800CCAE0 08008CEA */  swc2       $12, 0x8($s4)
    /* BD2E4 800CCAE4 0C008DEA */  swc2       $13, 0xC($s4)
    /* BD2E8 800CCAE8 10008EEA */  swc2       $14, 0x10($s4)
    /* BD2EC 800CCAEC 0000F4AD */  sw         $s4, 0x0($t7)
    /* BD2F0 800CCAF0 0300E0A1 */  sb         $zero, 0x3($t7)
    /* BD2F4 800CCAF4 95320308 */  j          .L800CCA54
    /* BD2F8 800CCAF8 14009426 */   addiu     $s4, $s4, 0x14
endlabel EGSDisplaySortSmallHMD

/* Handwritten function */

glabel EGSDisplayGetSectorBox
    /* BD2FC 800CCAFC B0FFBD27 */  addiu      $sp, $sp, -0x50
    /* BD300 800CCB00 1800B1AF */  sw         $s1, 0x18($sp)
    /* BD304 800CCB04 1C00B2AF */  sw         $s2, 0x1C($sp)
    /* BD308 800CCB08 2000B3AF */  sw         $s3, 0x20($sp)
    /* BD30C 800CCB0C 2400B4AF */  sw         $s4, 0x24($sp)
    /* BD310 800CCB10 2800B5AF */  sw         $s5, 0x28($sp)
    /* BD314 800CCB14 2C00B6AF */  sw         $s6, 0x2C($sp)
    /* BD318 800CCB18 3000B7AF */  sw         $s7, 0x30($sp)
    /* BD31C 800CCB1C 3400B0AF */  sw         $s0, 0x34($sp)
    /* BD320 800CCB20 3800BFAF */  sw         $ra, 0x38($sp)
    /* BD324 800CCB24 3C00BEAF */  sw         $fp, 0x3C($sp)
    /* BD328 800CCB28 FCFF0924 */  addiu      $t1, $zero, -0x4
    /* BD32C 800CCB2C 0100113C */  lui        $s1, (0x186A0 >> 16)
    /* BD330 800CCB30 A0863136 */  ori        $s1, $s1, (0x186A0 & 0xFFFF)
    /* BD334 800CCB34 21982002 */  addu       $s3, $s1, $zero
    /* BD338 800CCB38 FEFF123C */  lui        $s2, (0xFFFE7960 >> 16)
    /* BD33C 800CCB3C 60795236 */  ori        $s2, $s2, (0xFFFE7960 & 0xFFFF)
    /* BD340 800CCB40 21A04002 */  addu       $s4, $s2, $zero
    /* BD344 800CCB44 21A82002 */  addu       $s5, $s1, $zero
    /* BD348 800CCB48 21B04002 */  addu       $s6, $s2, $zero
  .L800CCB4C:
    /* BD34C 800CCB4C 04002925 */  addiu      $t1, $t1, 0x4
    /* BD350 800CCB50 21682401 */  addu       $t5, $t1, $a0
    /* BD354 800CCB54 0400AA8D */  lw         $t2, 0x4($t5)
    /* BD358 800CCB58 FFFF0124 */  addiu      $at, $zero, -0x1
    /* BD35C 800CCB5C 22004111 */  beq        $t2, $at, .L800CCBE8
    /* BD360 800CCB60 00000000 */   nop
    /* BD364 800CCB64 21404001 */  addu       $t0, $t2, $zero
    /* BD368 800CCB68 08000B85 */  lh         $t3, 0x8($t0)
    /* BD36C 800CCB6C 0A000C85 */  lh         $t4, 0xA($t0)
    /* BD370 800CCB70 10000F85 */  lh         $t7, 0x10($t0)
    /* BD374 800CCB74 22707101 */  sub        $t6, $t3, $s1 /* handwritten instruction */
    /* BD378 800CCB78 0200C105 */  bgez       $t6, .L800CCB84
    /* BD37C 800CCB7C 00000000 */   nop
    /* BD380 800CCB80 21886001 */  addu       $s1, $t3, $zero
  .L800CCB84:
    /* BD384 800CCB84 22709301 */  sub        $t6, $t4, $s3 /* handwritten instruction */
    /* BD388 800CCB88 0200C105 */  bgez       $t6, .L800CCB94
    /* BD38C 800CCB8C 00000000 */   nop
    /* BD390 800CCB90 21988001 */  addu       $s3, $t4, $zero
  .L800CCB94:
    /* BD394 800CCB94 0C000B85 */  lh         $t3, 0xC($t0)
    /* BD398 800CCB98 0E000C85 */  lh         $t4, 0xE($t0)
    /* BD39C 800CCB9C 12001885 */  lh         $t8, 0x12($t0)
    /* BD3A0 800CCBA0 22707201 */  sub        $t6, $t3, $s2 /* handwritten instruction */
    /* BD3A4 800CCBA4 0200C019 */  blez       $t6, .L800CCBB0
    /* BD3A8 800CCBA8 00000000 */   nop
    /* BD3AC 800CCBAC 21906001 */  addu       $s2, $t3, $zero
  .L800CCBB0:
    /* BD3B0 800CCBB0 22709401 */  sub        $t6, $t4, $s4 /* handwritten instruction */
    /* BD3B4 800CCBB4 0200C019 */  blez       $t6, .L800CCBC0
    /* BD3B8 800CCBB8 00000000 */   nop
    /* BD3BC 800CCBBC 21A08001 */  addu       $s4, $t4, $zero
  .L800CCBC0:
    /* BD3C0 800CCBC0 2270F501 */  sub        $t6, $t7, $s5 /* handwritten instruction */
    /* BD3C4 800CCBC4 0200C105 */  bgez       $t6, .L800CCBD0
    /* BD3C8 800CCBC8 00000000 */   nop
    /* BD3CC 800CCBCC 21A8E001 */  addu       $s5, $t7, $zero
  .L800CCBD0:
    /* BD3D0 800CCBD0 22701603 */  sub        $t6, $t8, $s6 /* handwritten instruction */
    /* BD3D4 800CCBD4 0200C019 */  blez       $t6, .L800CCBE0
    /* BD3D8 800CCBD8 00000000 */   nop
    /* BD3DC 800CCBDC 21B00003 */  addu       $s6, $t8, $zero
  .L800CCBE0:
    /* BD3E0 800CCBE0 D3320308 */  j          .L800CCB4C
    /* BD3E4 800CCBE4 00000000 */   nop
  .L800CCBE8:
    /* BD3E8 800CCBE8 0000B1AC */  sw         $s1, 0x0($a1)
    /* BD3EC 800CCBEC 0400B5AC */  sw         $s5, 0x4($a1)
    /* BD3F0 800CCBF0 0800B3AC */  sw         $s3, 0x8($a1)
    /* BD3F4 800CCBF4 1000B2AC */  sw         $s2, 0x10($a1)
    /* BD3F8 800CCBF8 1400B6AC */  sw         $s6, 0x14($a1)
    /* BD3FC 800CCBFC 1800B4AC */  sw         $s4, 0x18($a1)
    /* BD400 800CCC00 21100000 */  addu       $v0, $zero, $zero
    /* BD404 800CCC04 3C00BE8F */  lw         $fp, 0x3C($sp)
    /* BD408 800CCC08 3800BF8F */  lw         $ra, 0x38($sp)
    /* BD40C 800CCC0C 3400B08F */  lw         $s0, 0x34($sp)
    /* BD410 800CCC10 3000B78F */  lw         $s7, 0x30($sp)
    /* BD414 800CCC14 2C00B68F */  lw         $s6, 0x2C($sp)
    /* BD418 800CCC18 2800B58F */  lw         $s5, 0x28($sp)
    /* BD41C 800CCC1C 2400B48F */  lw         $s4, 0x24($sp)
    /* BD420 800CCC20 2000B38F */  lw         $s3, 0x20($sp)
    /* BD424 800CCC24 1C00B28F */  lw         $s2, 0x1C($sp)
    /* BD428 800CCC28 1800B18F */  lw         $s1, 0x18($sp)
    /* BD42C 800CCC2C 5000BD27 */  addiu      $sp, $sp, 0x50
    /* BD430 800CCC30 0800E003 */  jr         $ra
    /* BD434 800CCC34 00000000 */   nop
endlabel EGSDisplayGetSectorBox

/* Handwritten function */

glabel EGSDisplayPointColor
    /* BD438 800CCC38 B0FFBD27 */  addiu      $sp, $sp, -0x50
    /* BD43C 800CCC3C 1800B1AF */  sw         $s1, 0x18($sp)
    /* BD440 800CCC40 1C00B2AF */  sw         $s2, 0x1C($sp)
    /* BD444 800CCC44 2000B3AF */  sw         $s3, 0x20($sp)
    /* BD448 800CCC48 2400B4AF */  sw         $s4, 0x24($sp)
    /* BD44C 800CCC4C 2800B5AF */  sw         $s5, 0x28($sp)
    /* BD450 800CCC50 2C00B6AF */  sw         $s6, 0x2C($sp)
    /* BD454 800CCC54 3000B7AF */  sw         $s7, 0x30($sp)
    /* BD458 800CCC58 3400B0AF */  sw         $s0, 0x34($sp)
    /* BD45C 800CCC5C 3800BFAF */  sw         $ra, 0x38($sp)
    /* BD460 800CCC60 3C00BEAF */  sw         $fp, 0x3C($sp)
    /* BD464 800CCC64 FCFF0624 */  addiu      $a2, $zero, -0x4
    /* BD468 800CCC68 21A88000 */  addu       $s5, $a0, $zero
    /* BD46C 800CCC6C 21C80000 */  addu       $t9, $zero, $zero
    /* BD470 800CCC70 21B00000 */  addu       $s6, $zero, $zero
    /* BD474 800CCC74 21B80000 */  addu       $s7, $zero, $zero
    /* BD478 800CCC78 21F00000 */  addu       $fp, $zero, $zero
    /* BD47C 800CCC7C 1000AD84 */  lh         $t5, 0x10($a1)
    /* BD480 800CCC80 1400AE84 */  lh         $t6, 0x14($a1)
    /* BD484 800CCC84 1200AF84 */  lh         $t7, 0x12($a1)
  .L800CCC88:
    /* BD488 800CCC88 0400C624 */  addiu      $a2, $a2, 0x4
    /* BD48C 800CCC8C 2158D500 */  addu       $t3, $a2, $s5
    /* BD490 800CCC90 04006A8D */  lw         $t2, 0x4($t3)
    /* BD494 800CCC94 FFFF0124 */  addiu      $at, $zero, -0x1
    /* BD498 800CCC98 5F004111 */  beq        $t2, $at, .L800CCE18
    /* BD49C 800CCC9C 00000000 */   nop
    /* BD4A0 800CCCA0 21204001 */  addu       $a0, $t2, $zero
    /* BD4A4 800CCCA4 06008984 */  lh         $t1, 0x6($a0)
    /* BD4A8 800CCCA8 00000000 */  nop
    /* BD4AC 800CCCAC 02002925 */  addiu      $t1, $t1, 0x2
    /* BD4B0 800CCCB0 03000A24 */  addiu      $t2, $zero, 0x3
    /* BD4B4 800CCCB4 1A002A01 */  div        $zero, $t1, $t2
    /* BD4B8 800CCCB8 2400928C */  lw         $s2, 0x24($a0)
    /* BD4BC 800CCCBC 00000000 */  nop
    /* BD4C0 800CCCC0 20904402 */  add        $s2, $s2, $a0 /* handwritten instruction */
    /* BD4C4 800CCCC4 21404002 */  addu       $t0, $s2, $zero
    /* BD4C8 800CCCC8 12480000 */  mflo       $t1
  .L800CCCCC:
    /* BD4CC 800CCCCC 00000B85 */  lh         $t3, 0x0($t0)
    /* BD4D0 800CCCD0 04000C85 */  lh         $t4, 0x4($t0)
    /* BD4D4 800CCCD4 22586D01 */  sub        $t3, $t3, $t5 /* handwritten instruction */
    /* BD4D8 800CCCD8 02006105 */  bgez       $t3, .L800CCCE4
    /* BD4DC 800CCCDC 22608E01 */   sub       $t4, $t4, $t6 /* handwritten instruction */
    /* BD4E0 800CCCE0 22580B00 */  neg        $t3, $t3 /* handwritten instruction */
  .L800CCCE4:
    /* BD4E4 800CCCE4 A2FE6721 */  addi       $a3, $t3, -0x15E /* handwritten instruction */
    /* BD4E8 800CCCE8 1200E01C */  bgtz       $a3, .L800CCD34
    /* BD4EC 800CCCEC 00000000 */   nop
    /* BD4F0 800CCCF0 02008105 */  bgez       $t4, .L800CCCFC
    /* BD4F4 800CCCF4 00000000 */   nop
    /* BD4F8 800CCCF8 22600C00 */  neg        $t4, $t4 /* handwritten instruction */
  .L800CCCFC:
    /* BD4FC 800CCCFC A2FE8721 */  addi       $a3, $t4, -0x15E /* handwritten instruction */
    /* BD500 800CCD00 0C00E01C */  bgtz       $a3, .L800CCD34
    /* BD504 800CCD04 00000000 */   nop
    /* BD508 800CCD08 06000B95 */  lhu        $t3, 0x6($t0)
    /* BD50C 800CCD0C 01003927 */  addiu      $t9, $t9, 0x1
    /* BD510 800CCD10 C0500B00 */  sll        $t2, $t3, 3
    /* BD514 800CCD14 F8004A31 */  andi       $t2, $t2, 0xF8
    /* BD518 800CCD18 21B0CA02 */  addu       $s6, $s6, $t2
    /* BD51C 800CCD1C 82500B00 */  srl        $t2, $t3, 2
    /* BD520 800CCD20 F8004A31 */  andi       $t2, $t2, 0xF8
    /* BD524 800CCD24 21B8EA02 */  addu       $s7, $s7, $t2
    /* BD528 800CCD28 C2510B00 */  srl        $t2, $t3, 7
    /* BD52C 800CCD2C F8004A31 */  andi       $t2, $t2, 0xF8
    /* BD530 800CCD30 21F0CA03 */  addu       $fp, $fp, $t2
  .L800CCD34:
    /* BD534 800CCD34 08000B85 */  lh         $t3, 0x8($t0)
    /* BD538 800CCD38 0C000C85 */  lh         $t4, 0xC($t0)
    /* BD53C 800CCD3C 22586D01 */  sub        $t3, $t3, $t5 /* handwritten instruction */
    /* BD540 800CCD40 02006105 */  bgez       $t3, .L800CCD4C
    /* BD544 800CCD44 22608E01 */   sub       $t4, $t4, $t6 /* handwritten instruction */
    /* BD548 800CCD48 22580B00 */  neg        $t3, $t3 /* handwritten instruction */
  .L800CCD4C:
    /* BD54C 800CCD4C A2FE6721 */  addi       $a3, $t3, -0x15E /* handwritten instruction */
    /* BD550 800CCD50 1200E01C */  bgtz       $a3, .L800CCD9C
    /* BD554 800CCD54 00000000 */   nop
    /* BD558 800CCD58 02008105 */  bgez       $t4, .L800CCD64
    /* BD55C 800CCD5C 00000000 */   nop
    /* BD560 800CCD60 22600C00 */  neg        $t4, $t4 /* handwritten instruction */
  .L800CCD64:
    /* BD564 800CCD64 A2FE8721 */  addi       $a3, $t4, -0x15E /* handwritten instruction */
    /* BD568 800CCD68 0C00E01C */  bgtz       $a3, .L800CCD9C
    /* BD56C 800CCD6C 00000000 */   nop
    /* BD570 800CCD70 0E000B95 */  lhu        $t3, 0xE($t0)
    /* BD574 800CCD74 01003927 */  addiu      $t9, $t9, 0x1
    /* BD578 800CCD78 C0500B00 */  sll        $t2, $t3, 3
    /* BD57C 800CCD7C F8004A31 */  andi       $t2, $t2, 0xF8
    /* BD580 800CCD80 21B0CA02 */  addu       $s6, $s6, $t2
    /* BD584 800CCD84 82500B00 */  srl        $t2, $t3, 2
    /* BD588 800CCD88 F8004A31 */  andi       $t2, $t2, 0xF8
    /* BD58C 800CCD8C 21B8EA02 */  addu       $s7, $s7, $t2
    /* BD590 800CCD90 C2510B00 */  srl        $t2, $t3, 7
    /* BD594 800CCD94 F8004A31 */  andi       $t2, $t2, 0xF8
    /* BD598 800CCD98 21F0CA03 */  addu       $fp, $fp, $t2
  .L800CCD9C:
    /* BD59C 800CCD9C 10000B85 */  lh         $t3, 0x10($t0)
    /* BD5A0 800CCDA0 14000C85 */  lh         $t4, 0x14($t0)
    /* BD5A4 800CCDA4 22586D01 */  sub        $t3, $t3, $t5 /* handwritten instruction */
    /* BD5A8 800CCDA8 02006105 */  bgez       $t3, .L800CCDB4
    /* BD5AC 800CCDAC 22608E01 */   sub       $t4, $t4, $t6 /* handwritten instruction */
    /* BD5B0 800CCDB0 22580B00 */  neg        $t3, $t3 /* handwritten instruction */
  .L800CCDB4:
    /* BD5B4 800CCDB4 A2FE6721 */  addi       $a3, $t3, -0x15E /* handwritten instruction */
    /* BD5B8 800CCDB8 1200E01C */  bgtz       $a3, .L800CCE04
    /* BD5BC 800CCDBC 00000000 */   nop
    /* BD5C0 800CCDC0 02008105 */  bgez       $t4, .L800CCDCC
    /* BD5C4 800CCDC4 00000000 */   nop
    /* BD5C8 800CCDC8 22600C00 */  neg        $t4, $t4 /* handwritten instruction */
  .L800CCDCC:
    /* BD5CC 800CCDCC A2FE8721 */  addi       $a3, $t4, -0x15E /* handwritten instruction */
    /* BD5D0 800CCDD0 0C00E01C */  bgtz       $a3, .L800CCE04
    /* BD5D4 800CCDD4 00000000 */   nop
    /* BD5D8 800CCDD8 16000B95 */  lhu        $t3, 0x16($t0)
    /* BD5DC 800CCDDC 01003927 */  addiu      $t9, $t9, 0x1
    /* BD5E0 800CCDE0 C0500B00 */  sll        $t2, $t3, 3
    /* BD5E4 800CCDE4 F8004A31 */  andi       $t2, $t2, 0xF8
    /* BD5E8 800CCDE8 21B0CA02 */  addu       $s6, $s6, $t2
    /* BD5EC 800CCDEC 82500B00 */  srl        $t2, $t3, 2
    /* BD5F0 800CCDF0 F8004A31 */  andi       $t2, $t2, 0xF8
    /* BD5F4 800CCDF4 21B8EA02 */  addu       $s7, $s7, $t2
    /* BD5F8 800CCDF8 C2510B00 */  srl        $t2, $t3, 7
    /* BD5FC 800CCDFC F8004A31 */  andi       $t2, $t2, 0xF8
    /* BD600 800CCE00 21F0CA03 */  addu       $fp, $fp, $t2
  .L800CCE04:
    /* BD604 800CCE04 FFFF2921 */  addi       $t1, $t1, -0x1 /* handwritten instruction */
    /* BD608 800CCE08 B0FF2015 */  bnez       $t1, .L800CCCCC
    /* BD60C 800CCE0C 18000825 */   addiu     $t0, $t0, 0x18
    /* BD610 800CCE10 22330308 */  j          .L800CCC88
    /* BD614 800CCE14 00000000 */   nop
  .L800CCE18:
    /* BD618 800CCE18 1800A88C */  lw         $t0, 0x18($a1)
    /* BD61C 800CCE1C 1C00A98C */  lw         $t1, 0x1C($a1)
    /* BD620 800CCE20 2000AA8C */  lw         $t2, 0x20($a1)
    /* BD624 800CCE24 2400AB8C */  lw         $t3, 0x24($a1)
    /* BD628 800CCE28 21401901 */  addu       $t0, $t0, $t9
    /* BD62C 800CCE2C 21483601 */  addu       $t1, $t1, $s6
    /* BD630 800CCE30 21505701 */  addu       $t2, $t2, $s7
    /* BD634 800CCE34 21587E01 */  addu       $t3, $t3, $fp
    /* BD638 800CCE38 1800A8AC */  sw         $t0, 0x18($a1)
    /* BD63C 800CCE3C 1C00A9AC */  sw         $t1, 0x1C($a1)
    /* BD640 800CCE40 2000AAAC */  sw         $t2, 0x20($a1)
    /* BD644 800CCE44 2400ABAC */  sw         $t3, 0x24($a1)
    /* BD648 800CCE48 21100000 */  addu       $v0, $zero, $zero
    /* BD64C 800CCE4C 3C00BE8F */  lw         $fp, 0x3C($sp)
    /* BD650 800CCE50 3800BF8F */  lw         $ra, 0x38($sp)
    /* BD654 800CCE54 3400B08F */  lw         $s0, 0x34($sp)
    /* BD658 800CCE58 3000B78F */  lw         $s7, 0x30($sp)
    /* BD65C 800CCE5C 2C00B68F */  lw         $s6, 0x2C($sp)
    /* BD660 800CCE60 2800B58F */  lw         $s5, 0x28($sp)
    /* BD664 800CCE64 2400B48F */  lw         $s4, 0x24($sp)
    /* BD668 800CCE68 2000B38F */  lw         $s3, 0x20($sp)
    /* BD66C 800CCE6C 1C00B28F */  lw         $s2, 0x1C($sp)
    /* BD670 800CCE70 1800B18F */  lw         $s1, 0x18($sp)
    /* BD674 800CCE74 5000BD27 */  addiu      $sp, $sp, 0x50
    /* BD678 800CCE78 0800E003 */  jr         $ra
    /* BD67C 800CCE7C 00000000 */   nop
endlabel EGSDisplayPointColor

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
