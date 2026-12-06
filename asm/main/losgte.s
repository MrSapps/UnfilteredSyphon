/* losgte: hand-written GTE line-of-sight tests (LOSTestAnimFaceTriangle, LOSRotBoxV ...)
 * and the words they keep in .text. */
.include "macro.inc"

.set noat
.set noreorder

.section .text, "ax"

dlabel gLOSFace
    .word 0x00000000
enddlabel gLOSFace

/* Handwritten function */

glabel LOSTestAnimFaceTriangle
    /* 6729C 80076A9C E4FFBD27 */  addiu      $sp, $sp, -0x1C
    /* 672A0 80076AA0 1800BFAF */  sw         $ra, 0x18($sp)
    /* 672A4 80076AA4 801F083C */  lui        $t0, (0x1F80000C >> 16)
    /* 672A8 80076AA8 0C00088D */  lw         $t0, (0x1F80000C & 0xFFFF)($t0)
    /* 672AC 80076AAC 00000000 */  nop
    /* 672B0 80076AB0 0800001D */  bgtz       $t0, .L80076AD4
    /* 672B4 80076AB4 00000000 */   nop
    /* 672B8 80076AB8 00600248 */  mfc2       $v0, $12 /* handwritten instruction */
    /* 672BC 80076ABC 00700848 */  mfc2       $t0, $14 /* handwritten instruction */
    /* 672C0 80076AC0 00708248 */  mtc2       $v0, $14 /* handwritten instruction */
    /* 672C4 80076AC4 00608848 */  mtc2       $t0, $12 /* handwritten instruction */
    /* 672C8 80076AC8 21402002 */  addu       $t0, $s1, $zero
    /* 672CC 80076ACC 21886002 */  addu       $s1, $s3, $zero
    /* 672D0 80076AD0 21980001 */  addu       $s3, $t0, $zero
  .L80076AD4:
    /* 672D4 80076AD4 0600404B */  nclip
    /* 672D8 80076AD8 21100000 */  addu       $v0, $zero, $zero
    /* 672DC 80076ADC 00C00848 */  mfc2       $t0, $24 /* handwritten instruction */
    /* 672E0 80076AE0 00000000 */  nop
    /* 672E4 80076AE4 48000019 */  blez       $t0, .L80076C08
    /* 672E8 80076AE8 00000000 */   nop
    /* 672EC 80076AEC 00600848 */  mfc2       $t0, $12 /* handwritten instruction */
    /* 672F0 80076AF0 00680948 */  mfc2       $t1, $13 /* handwritten instruction */
    /* 672F4 80076AF4 00700A48 */  mfc2       $t2, $14 /* handwritten instruction */
    /* 672F8 80076AF8 26580901 */  xor        $t3, $t0, $t1
    /* 672FC 80076AFC 03006005 */  bltz       $t3, .L80076B0C
    /* 67300 80076B00 26580A01 */   xor       $t3, $t0, $t2
    /* 67304 80076B04 40006105 */  bgez       $t3, .L80076C08
    /* 67308 80076B08 00000000 */   nop
  .L80076B0C:
    /* 6730C 80076B0C 00440800 */  sll        $t0, $t0, 16
    /* 67310 80076B10 004C0900 */  sll        $t1, $t1, 16
    /* 67314 80076B14 00540A00 */  sll        $t2, $t2, 16
    /* 67318 80076B18 26580901 */  xor        $t3, $t0, $t1
    /* 6731C 80076B1C 03006005 */  bltz       $t3, .L80076B2C
    /* 67320 80076B20 26580A01 */   xor       $t3, $t0, $t2
    /* 67324 80076B24 38006105 */  bgez       $t3, .L80076C08
    /* 67328 80076B28 00000000 */   nop
  .L80076B2C:
    /* 6732C 80076B2C C0881100 */  sll        $s1, $s1, 3
    /* 67330 80076B30 20883402 */  add        $s1, $s1, $s4 /* handwritten instruction */
    /* 67334 80076B34 04002F8E */  lw         $t7, 0x4($s1)
    /* 67338 80076B38 0800388E */  lw         $t8, 0x8($s1)
    /* 6733C 80076B3C 30000FAE */  sw         $t7, 0x30($s0)
    /* 67340 80076B40 340018AE */  sw         $t8, 0x34($s0)
    /* 67344 80076B44 C0901200 */  sll        $s2, $s2, 3
    /* 67348 80076B48 20905402 */  add        $s2, $s2, $s4 /* handwritten instruction */
    /* 6734C 80076B4C 04004F8E */  lw         $t7, 0x4($s2)
    /* 67350 80076B50 0800588E */  lw         $t8, 0x8($s2)
    /* 67354 80076B54 38000FAE */  sw         $t7, 0x38($s0)
    /* 67358 80076B58 3C0018AE */  sw         $t8, 0x3C($s0)
    /* 6735C 80076B5C C0981300 */  sll        $s3, $s3, 3
    /* 67360 80076B60 20987402 */  add        $s3, $s3, $s4 /* handwritten instruction */
    /* 67364 80076B64 04006F8E */  lw         $t7, 0x4($s3)
    /* 67368 80076B68 0800788E */  lw         $t8, 0x8($s3)
    /* 6736C 80076B6C 40000FAE */  sw         $t7, 0x40($s0)
    /* 67370 80076B70 440018AE */  sw         $t8, 0x44($s0)
    /* 67374 80076B74 13800F3C */  lui        $t7, %hi(losAnimFace)
    /* 67378 80076B78 C889EF25 */  addiu      $t7, $t7, %lo(losAnimFace)
    /* 6737C 80076B7C 30001826 */  addiu      $t8, $s0, 0x30
    /* 67380 80076B80 1400F8AD */  sw         $t8, 0x14($t7)
    /* 67384 80076B84 08001827 */  addiu      $t8, $t8, 0x8
    /* 67388 80076B88 1800F8AD */  sw         $t8, 0x18($t7)
    /* 6738C 80076B8C 08001827 */  addiu      $t8, $t8, 0x8
    /* 67390 80076B90 1C00F8AD */  sw         $t8, 0x1C($t7)
    /* 67394 80076B94 07800F3C */  lui        $t7, %hi(gTestHit)
    /* 67398 80076B98 146CEF8D */  lw         $t7, %lo(gTestHit)($t7)
    /* 6739C 80076B9C 00000000 */  nop
    /* 673A0 80076BA0 4800F88D */  lw         $t8, 0x48($t7)
    /* 673A4 80076BA4 10800F3C */  lui        $t7, %hi(gEGSIdentityMatrix)
    /* 673A8 80076BA8 847BEF25 */  addiu      $t7, $t7, %lo(gEGSIdentityMatrix)
    /* 673AC 80076BAC 09000013 */  beqz       $t8, .L80076BD4
    /* 673B0 80076BB0 00000000 */   nop
    /* 673B4 80076BB4 0C00188F */  lw         $t8, 0xC($t8)
    /* 673B8 80076BB8 00000000 */  nop
    /* 673BC 80076BBC 0500F811 */  beq        $t7, $t8, .L80076BD4
    /* 673C0 80076BC0 00000000 */   nop
    /* 673C4 80076BC4 1380043C */  lui        $a0, %hi(losAnimFace)
    /* 673C8 80076BC8 C8898424 */  addiu      $a0, $a0, %lo(losAnimFace)
    /* 673CC 80076BCC 15E1010C */  jal        LosTransformFaceToWorld
    /* 673D0 80076BD0 21280003 */   addu      $a1, $t8, $zero
  .L80076BD4:
    /* 673D4 80076BD4 0780043C */  lui        $a0, %hi(gTestRay)
    /* 673D8 80076BD8 186C848C */  lw         $a0, %lo(gTestRay)($a0)
    /* 673DC 80076BDC 07800F3C */  lui        $t7, %hi(gTestHit)
    /* 673E0 80076BE0 146CEF8D */  lw         $t7, %lo(gTestHit)($t7)
    /* 673E4 80076BE4 1380053C */  lui        $a1, %hi(losAnimFace)
    /* 673E8 80076BE8 C889A524 */  addiu      $a1, $a1, %lo(losAnimFace)
    /* 673EC 80076BEC 2000E625 */  addiu      $a2, $t7, 0x20
    /* 673F0 80076BF0 1CE0010C */  jal        LOSGeometry_GetIntersectLine2AnimFacePlane
    /* 673F4 80076BF4 1000E725 */   addiu     $a3, $t7, 0x10
    /* 673F8 80076BF8 02004010 */  beqz       $v0, .L80076C04
    /* 673FC 80076BFC 01000224 */   addiu     $v0, $zero, 0x1
    /* 67400 80076C00 21100000 */  addu       $v0, $zero, $zero
  .L80076C04:
    /* 67404 80076C04 1800BF8F */  lw         $ra, 0x18($sp)
  .L80076C08:
    /* 67408 80076C08 1C00BD27 */  addiu      $sp, $sp, 0x1C
    /* 6740C 80076C0C 0800E003 */  jr         $ra
    /* 67410 80076C10 00000000 */   nop
endlabel LOSTestAnimFaceTriangle

dlabel gTestHit
    .word 0x00000000
enddlabel gTestHit

dlabel gTestRay
    .word 0x00000000
enddlabel gTestRay

/* Handwritten function */

glabel LOSRotBoxV
    /* 6741C 80076C1C B8FFBD27 */  addiu      $sp, $sp, -0x48
    /* 67420 80076C20 1800B1AF */  sw         $s1, 0x18($sp)
    /* 67424 80076C24 1C00B2AF */  sw         $s2, 0x1C($sp)
    /* 67428 80076C28 2000B3AF */  sw         $s3, 0x20($sp)
    /* 6742C 80076C2C 2400B4AF */  sw         $s4, 0x24($sp)
    /* 67430 80076C30 2800B5AF */  sw         $s5, 0x28($sp)
    /* 67434 80076C34 2C00BFAF */  sw         $ra, 0x2C($sp)
    /* 67438 80076C38 4400B0AF */  sw         $s0, 0x44($sp)
    /* 6743C 80076C3C 801F013C */  lui        $at, (0x1F80000C >> 16)
    /* 67440 80076C40 0C0025AC */  sw         $a1, (0x1F80000C & 0xFFFF)($at)
    /* 67444 80076C44 0780013C */  lui        $at, %hi(gTestHit)
    /* 67448 80076C48 146C26AC */  sw         $a2, %lo(gTestHit)($at)
    /* 6744C 80076C4C 0780013C */  lui        $at, %hi(gTestRay)
    /* 67450 80076C50 186C27AC */  sw         $a3, %lo(gTestRay)($at)
    /* 67454 80076C54 21880000 */  addu       $s1, $zero, $zero
    /* 67458 80076C58 21900000 */  addu       $s2, $zero, $zero
    /* 6745C 80076C5C 801F153C */  lui        $s5, (0x1F800010 >> 16)
    /* 67460 80076C60 1000B536 */  ori        $s5, $s5, (0x1F800010 & 0xFFFF)
    /* 67464 80076C64 040080C8 */  lwc2       $0, 0x4($a0)
    /* 67468 80076C68 080081C8 */  lwc2       $1, 0x8($a0)
    /* 6746C 80076C6C 0C0082C8 */  lwc2       $2, 0xC($a0)
    /* 67470 80076C70 100083C8 */  lwc2       $3, 0x10($a0)
    /* 67474 80076C74 140084C8 */  lwc2       $4, 0x14($a0)
    /* 67478 80076C78 180085C8 */  lwc2       $5, 0x18($a0)
    /* 6747C 80076C7C 00000000 */  nop
    /* 67480 80076C80 00000000 */  nop
    /* 67484 80076C84 3000284A */  rtpt
    /* 67488 80076C88 00880E48 */  mfc2       $t6, $17 /* handwritten instruction */
    /* 6748C 80076C8C 0000ACEA */  swc2       $12, 0x0($s5)
    /* 67490 80076C90 00900F48 */  mfc2       $t7, $18 /* handwritten instruction */
    /* 67494 80076C94 0800ADEA */  swc2       $13, 0x8($s5)
    /* 67498 80076C98 00981848 */  mfc2       $t8, $19 /* handwritten instruction */
    /* 6749C 80076C9C 1000AEEA */  swc2       $14, 0x10($s5)
    /* 674A0 80076CA0 0600A004 */  bltz       $a1, .L80076CBC
    /* 674A4 80076CA4 02009994 */   lhu       $t9, 0x2($a0)
    /* 674A8 80076CA8 FFFF0134 */  ori        $at, $zero, 0xFFFF
    /* 674AC 80076CAC 03002117 */  bne        $t9, $at, .L80076CBC
    /* 674B0 80076CB0 00000000 */   nop
    /* 674B4 80076CB4 8C00C011 */  beqz       $t6, .L80076EE8
    /* 674B8 80076CB8 00000000 */   nop
  .L80076CBC:
    /* 674BC 80076CBC 1C0080C8 */  lwc2       $0, 0x1C($a0)
    /* 674C0 80076CC0 200081C8 */  lwc2       $1, 0x20($a0)
    /* 674C4 80076CC4 240082C8 */  lwc2       $2, 0x24($a0)
    /* 674C8 80076CC8 280083C8 */  lwc2       $3, 0x28($a0)
    /* 674CC 80076CCC 2C0084C8 */  lwc2       $4, 0x2C($a0)
    /* 674D0 80076CD0 300085C8 */  lwc2       $5, 0x30($a0)
    /* 674D4 80076CD4 00000000 */  nop
    /* 674D8 80076CD8 00000000 */  nop
    /* 674DC 80076CDC 3000284A */  rtpt
    /* 674E0 80076CE0 0200C011 */  beqz       $t6, .L80076CEC
    /* 674E4 80076CE4 0400AEAE */   sw        $t6, 0x4($s5)
    /* 674E8 80076CE8 01005222 */  addi       $s2, $s2, 0x1 /* handwritten instruction */
  .L80076CEC:
    /* 674EC 80076CEC 0200E011 */  beqz       $t7, .L80076CF8
    /* 674F0 80076CF0 0C00AFAE */   sw        $t7, 0xC($s5)
    /* 674F4 80076CF4 01005222 */  addi       $s2, $s2, 0x1 /* handwritten instruction */
  .L80076CF8:
    /* 674F8 80076CF8 02000013 */  beqz       $t8, .L80076D04
    /* 674FC 80076CFC 1400B8AE */   sw        $t8, 0x14($s5)
    /* 67500 80076D00 01005222 */  addi       $s2, $s2, 0x1 /* handwritten instruction */
  .L80076D04:
    /* 67504 80076D04 00880E48 */  mfc2       $t6, $17 /* handwritten instruction */
    /* 67508 80076D08 1800ACEA */  swc2       $12, 0x18($s5)
    /* 6750C 80076D0C 00900F48 */  mfc2       $t7, $18 /* handwritten instruction */
    /* 67510 80076D10 2000ADEA */  swc2       $13, 0x20($s5)
    /* 67514 80076D14 00981848 */  mfc2       $t8, $19 /* handwritten instruction */
    /* 67518 80076D18 2800AEEA */  swc2       $14, 0x28($s5)
    /* 6751C 80076D1C 340080C8 */  lwc2       $0, 0x34($a0)
    /* 67520 80076D20 380081C8 */  lwc2       $1, 0x38($a0)
    /* 67524 80076D24 3C0082C8 */  lwc2       $2, 0x3C($a0)
    /* 67528 80076D28 400083C8 */  lwc2       $3, 0x40($a0)
    /* 6752C 80076D2C 00000000 */  nop
    /* 67530 80076D30 00000000 */  nop
    /* 67534 80076D34 3000284A */  rtpt
    /* 67538 80076D38 0200C011 */  beqz       $t6, .L80076D44
    /* 6753C 80076D3C 1C00AEAE */   sw        $t6, 0x1C($s5)
    /* 67540 80076D40 01005222 */  addi       $s2, $s2, 0x1 /* handwritten instruction */
  .L80076D44:
    /* 67544 80076D44 0200E011 */  beqz       $t7, .L80076D50
    /* 67548 80076D48 2400AFAE */   sw        $t7, 0x24($s5)
    /* 6754C 80076D4C 01005222 */  addi       $s2, $s2, 0x1 /* handwritten instruction */
  .L80076D50:
    /* 67550 80076D50 02000013 */  beqz       $t8, .L80076D5C
    /* 67554 80076D54 2C00B8AE */   sw        $t8, 0x2C($s5)
    /* 67558 80076D58 01005222 */  addi       $s2, $s2, 0x1 /* handwritten instruction */
  .L80076D5C:
    /* 6755C 80076D5C 62004012 */  beqz       $s2, .L80076EE8
    /* 67560 80076D60 00000000 */   nop
    /* 67564 80076D64 00880E48 */  mfc2       $t6, $17 /* handwritten instruction */
    /* 67568 80076D68 3000ACEA */  swc2       $12, 0x30($s5)
    /* 6756C 80076D6C 00900F48 */  mfc2       $t7, $18 /* handwritten instruction */
    /* 67570 80076D70 3800ADEA */  swc2       $13, 0x38($s5)
    /* 67574 80076D74 0200C011 */  beqz       $t6, .L80076D80
    /* 67578 80076D78 3400AEAE */   sw        $t6, 0x34($s5)
    /* 6757C 80076D7C 01005222 */  addi       $s2, $s2, 0x1 /* handwritten instruction */
  .L80076D80:
    /* 67580 80076D80 0200E011 */  beqz       $t7, .L80076D8C
    /* 67584 80076D84 3C00AFAE */   sw        $t7, 0x3C($s5)
    /* 67588 80076D88 01005222 */  addi       $s2, $s2, 0x1 /* handwritten instruction */
  .L80076D8C:
    /* 6758C 80076D8C 0400A004 */  bltz       $a1, .L80076DA0
    /* 67590 80076D90 00000000 */   nop
    /* 67594 80076D94 0300412A */  slti       $at, $s2, 0x3
    /* 67598 80076D98 53002014 */  bnez       $at, .L80076EE8
    /* 6759C 80076D9C FFFF5326 */   addiu     $s3, $s2, -0x1
  .L80076DA0:
    /* 675A0 80076DA0 08000124 */  addiu      $at, $zero, 0x8
    /* 675A4 80076DA4 44004112 */  beq        $s2, $at, .L80076EB8
    /* 675A8 80076DA8 00000000 */   nop
    /* 675AC 80076DAC 00284848 */  cfc2       $t0, $5 /* handwritten instruction */
    /* 675B0 80076DB0 00304948 */  cfc2       $t1, $6 /* handwritten instruction */
    /* 675B4 80076DB4 00384A48 */  cfc2       $t2, $7 /* handwritten instruction */
    /* 675B8 80076DB8 3000A8AF */  sw         $t0, 0x30($sp)
    /* 675BC 80076DBC 3400A9AF */  sw         $t1, 0x34($sp)
    /* 675C0 80076DC0 3800AAAF */  sw         $t2, 0x38($sp)
    /* 675C4 80076DC4 00004848 */  cfc2       $t0, $0 /* handwritten instruction */
    /* 675C8 80076DC8 00084948 */  cfc2       $t1, $1 /* handwritten instruction */
    /* 675CC 80076DCC 00104A48 */  cfc2       $t2, $2 /* handwritten instruction */
    /* 675D0 80076DD0 00184B48 */  cfc2       $t3, $3 /* handwritten instruction */
    /* 675D4 80076DD4 00204C48 */  cfc2       $t4, $4 /* handwritten instruction */
    /* 675D8 80076DD8 11800D3C */  lui        $t5, %hi(losInvMatrix)
    /* 675DC 80076DDC 6003AD8D */  lw         $t5, %lo(losInvMatrix)($t5)
    /* 675E0 80076DE0 00000000 */  nop
    /* 675E4 80076DE4 0000AE8D */  lw         $t6, 0x0($t5)
    /* 675E8 80076DE8 0400AF8D */  lw         $t7, 0x4($t5)
    /* 675EC 80076DEC 0800B88D */  lw         $t8, 0x8($t5)
    /* 675F0 80076DF0 0000CE48 */  ctc2       $t6, $0 /* handwritten instruction */
    /* 675F4 80076DF4 0008CF48 */  ctc2       $t7, $1 /* handwritten instruction */
    /* 675F8 80076DF8 0010D848 */  ctc2       $t8, $2 /* handwritten instruction */
    /* 675FC 80076DFC 0C00AE8D */  lw         $t6, 0xC($t5)
    /* 67600 80076E00 1000AF8D */  lw         $t7, 0x10($t5)
    /* 67604 80076E04 0018CE48 */  ctc2       $t6, $3 /* handwritten instruction */
    /* 67608 80076E08 0020CF48 */  ctc2       $t7, $4 /* handwritten instruction */
    /* 6760C 80076E0C 1400AE8D */  lw         $t6, 0x14($t5)
    /* 67610 80076E10 1800AF8D */  lw         $t7, 0x18($t5)
    /* 67614 80076E14 1C00B88D */  lw         $t8, 0x1C($t5)
    /* 67618 80076E18 0028CE48 */  ctc2       $t6, $5 /* handwritten instruction */
    /* 6761C 80076E1C 0030CF48 */  ctc2       $t7, $6 /* handwritten instruction */
    /* 67620 80076E20 0038D848 */  ctc2       $t8, $7 /* handwritten instruction */
    /* 67624 80076E24 801F153C */  lui        $s5, (0x1F800010 >> 16)
    /* 67628 80076E28 1000B536 */  ori        $s5, $s5, (0x1F800010 & 0xFFFF)
    /* 6762C 80076E2C 21C8A002 */  addu       $t9, $s5, $zero
    /* 67630 80076E30 08000E24 */  addiu      $t6, $zero, 0x8
  .L80076E34:
    /* 67634 80076E34 0400AD8E */  lw         $t5, 0x4($s5)
    /* 67638 80076E38 FFFFCE21 */  addi       $t6, $t6, -0x1 /* handwritten instruction */
    /* 6763C 80076E3C 1000A015 */  bnez       $t5, .L80076E80
    /* 67640 80076E40 2278B902 */   sub       $t7, $s5, $t9 /* handwritten instruction */
    /* 67644 80076E44 2078E401 */  add        $t7, $t7, $a0 /* handwritten instruction */
    /* 67648 80076E48 0400E0C9 */  lwc2       $0, 0x4($t7)
    /* 6764C 80076E4C 0800E1C9 */  lwc2       $1, 0x8($t7)
    /* 67650 80076E50 00000000 */  nop
    /* 67654 80076E54 00000000 */  nop
    /* 67658 80076E58 0100184A */  rtps
    /* 6765C 80076E5C 00000000 */  nop
    /* 67660 80076E60 00980F48 */  mfc2       $t7, $19 /* handwritten instruction */
    /* 67664 80076E64 00000000 */  nop
    /* 67668 80076E68 0500E011 */  beqz       $t7, .L80076E80
    /* 6766C 80076E6C 00000000 */   nop
    /* 67670 80076E70 00700F48 */  mfc2       $t7, $14 /* handwritten instruction */
    /* 67674 80076E74 00000000 */  nop
    /* 67678 80076E78 FFFFEF39 */  xori       $t7, $t7, 0xFFFF
    /* 6767C 80076E7C 0000AFAE */  sw         $t7, 0x0($s5)
  .L80076E80:
    /* 67680 80076E80 0800B522 */  addi       $s5, $s5, 0x8 /* handwritten instruction */
    /* 67684 80076E84 EBFFC015 */  bnez       $t6, .L80076E34
    /* 67688 80076E88 00000000 */   nop
    /* 6768C 80076E8C 0000C848 */  ctc2       $t0, $0 /* handwritten instruction */
    /* 67690 80076E90 0008C948 */  ctc2       $t1, $1 /* handwritten instruction */
    /* 67694 80076E94 0010CA48 */  ctc2       $t2, $2 /* handwritten instruction */
    /* 67698 80076E98 0018CB48 */  ctc2       $t3, $3 /* handwritten instruction */
    /* 6769C 80076E9C 0020CC48 */  ctc2       $t4, $4 /* handwritten instruction */
    /* 676A0 80076EA0 3000A88F */  lw         $t0, 0x30($sp)
    /* 676A4 80076EA4 3400A98F */  lw         $t1, 0x34($sp)
    /* 676A8 80076EA8 3800AA8F */  lw         $t2, 0x38($sp)
    /* 676AC 80076EAC 0028C848 */  ctc2       $t0, $5 /* handwritten instruction */
    /* 676B0 80076EB0 0030C948 */  ctc2       $t1, $6 /* handwritten instruction */
    /* 676B4 80076EB4 0038CA48 */  ctc2       $t2, $7 /* handwritten instruction */
  .L80076EB8:
    /* 676B8 80076EB8 801F153C */  lui        $s5, (0x1F800010 >> 16)
    /* 676BC 80076EBC 1000B536 */  ori        $s5, $s5, (0x1F800010 & 0xFFFF)
    /* 676C0 80076EC0 0000A886 */  lh         $t0, 0x0($s5)
    /* 676C4 80076EC4 07001324 */  addiu      $s3, $zero, 0x7
    /* 676C8 80076EC8 0800B526 */  addiu      $s5, $s5, 0x8
  .L80076ECC:
    /* 676CC 80076ECC 0000A986 */  lh         $t1, 0x0($s5)
    /* 676D0 80076ED0 0800B526 */  addiu      $s5, $s5, 0x8
    /* 676D4 80076ED4 26482801 */  xor        $t1, $t1, $t0
    /* 676D8 80076ED8 05002005 */  bltz       $t1, .L80076EF0
    /* 676DC 80076EDC FFFF7326 */   addiu     $s3, $s3, -0x1
    /* 676E0 80076EE0 FAFF601E */  bgtz       $s3, .L80076ECC
    /* 676E4 80076EE4 00000000 */   nop
  .L80076EE8:
    /* 676E8 80076EE8 76DC0108 */  j          .L800771D8
    /* 676EC 80076EEC 21100000 */   addu      $v0, $zero, $zero
  .L80076EF0:
    /* 676F0 80076EF0 07001324 */  addiu      $s3, $zero, 0x7
    /* 676F4 80076EF4 801F153C */  lui        $s5, (0x1F800010 >> 16)
    /* 676F8 80076EF8 1000B536 */  ori        $s5, $s5, (0x1F800010 & 0xFFFF)
    /* 676FC 80076EFC 0000A88E */  lw         $t0, 0x0($s5)
    /* 67700 80076F00 0800B526 */  addiu      $s5, $s5, 0x8
  .L80076F04:
    /* 67704 80076F04 0000A98E */  lw         $t1, 0x0($s5)
    /* 67708 80076F08 0800B526 */  addiu      $s5, $s5, 0x8
    /* 6770C 80076F0C 26482801 */  xor        $t1, $t1, $t0
    /* 67710 80076F10 05002005 */  bltz       $t1, .L80076F28
    /* 67714 80076F14 FFFF7326 */   addiu     $s3, $s3, -0x1
    /* 67718 80076F18 FAFF601E */  bgtz       $s3, .L80076F04
    /* 6771C 80076F1C 00000000 */   nop
    /* 67720 80076F20 76DC0108 */  j          .L800771D8
    /* 67724 80076F24 21100000 */   addu      $v0, $zero, $zero
  .L80076F28:
    /* 67728 80076F28 08001324 */  addiu      $s3, $zero, 0x8
    /* 6772C 80076F2C 801F153C */  lui        $s5, (0x1F800010 >> 16)
    /* 67730 80076F30 1000B536 */  ori        $s5, $s5, (0x1F800010 & 0xFFFF)
    /* 67734 80076F34 21A00000 */  addu       $s4, $zero, $zero
  .L80076F38:
    /* 67738 80076F38 0400B98E */  lw         $t9, 0x4($s5)
    /* 6773C 80076F3C 0800B526 */  addiu      $s5, $s5, 0x8
    /* 67740 80076F40 22C82503 */  sub        $t9, $t9, $a1 /* handwritten instruction */
    /* 67744 80076F44 0300201F */  bgtz       $t9, .L80076F54
    /* 67748 80076F48 00000000 */   nop
    /* 6774C 80076F4C 20C02503 */  add        $t8, $t9, $a1 /* handwritten instruction */
    /* 67750 80076F50 01009426 */  addiu      $s4, $s4, 0x1
  .L80076F54:
    /* 67754 80076F54 FFFF7326 */  addiu      $s3, $s3, -0x1
    /* 67758 80076F58 F7FF601E */  bgtz       $s3, .L80076F38
    /* 6775C 80076F5C 00000000 */   nop
    /* 67760 80076F60 0300812A */  slti       $at, $s4, 0x3
    /* 67764 80076F64 02002010 */  beqz       $at, .L80076F70
    /* 67768 80076F68 01000224 */   addiu     $v0, $zero, 0x1
    /* 6776C 80076F6C 21100000 */  addu       $v0, $zero, $zero
  .L80076F70:
    /* 67770 80076F70 0400D8AC */  sw         $t8, 0x4($a2)
    /* 67774 80076F74 0000C2AC */  sw         $v0, 0x0($a2)
    /* 67778 80076F78 801F153C */  lui        $s5, (0x1F800010 >> 16)
    /* 6777C 80076F7C 1000B536 */  ori        $s5, $s5, (0x1F800010 & 0xFFFF)
    /* 67780 80076F80 21A08000 */  addu       $s4, $a0, $zero
    /* 67784 80076F84 2180C000 */  addu       $s0, $a2, $zero
    /* 67788 80076F88 00000824 */  addiu      $t0, $zero, 0x0
    /* 6778C 80076F8C 0780013C */  lui        $at, %hi(gLOSFace)
    /* 67790 80076F90 986A28AC */  sw         $t0, %lo(gLOSFace)($at)
    /* 67794 80076F94 2800ACCA */  lwc2       $12, 0x28($s5)
    /* 67798 80076F98 0800ADCA */  lwc2       $13, 0x8($s5)
    /* 6779C 80076F9C 0000AECA */  lwc2       $14, 0x0($s5)
    /* 677A0 80076FA0 05001124 */  addiu      $s1, $zero, 0x5
    /* 677A4 80076FA4 01001224 */  addiu      $s2, $zero, 0x1
    /* 677A8 80076FA8 A7DA010C */  jal        LOSTestAnimFaceTriangle
    /* 677AC 80076FAC 00001324 */   addiu     $s3, $zero, 0x0
    /* 677B0 80076FB0 88004014 */  bnez       $v0, .L800771D4
    /* 677B4 80076FB4 00000000 */   nop
    /* 677B8 80076FB8 01000824 */  addiu      $t0, $zero, 0x1
    /* 677BC 80076FBC 0780013C */  lui        $at, %hi(gLOSFace)
    /* 677C0 80076FC0 986A28AC */  sw         $t0, %lo(gLOSFace)($at)
    /* 677C4 80076FC4 3800ACCA */  lwc2       $12, 0x38($s5)
    /* 677C8 80076FC8 1800ADCA */  lwc2       $13, 0x18($s5)
    /* 677CC 80076FCC 0800AECA */  lwc2       $14, 0x8($s5)
    /* 677D0 80076FD0 07001124 */  addiu      $s1, $zero, 0x7
    /* 677D4 80076FD4 03001224 */  addiu      $s2, $zero, 0x3
    /* 677D8 80076FD8 A7DA010C */  jal        LOSTestAnimFaceTriangle
    /* 677DC 80076FDC 01001324 */   addiu     $s3, $zero, 0x1
    /* 677E0 80076FE0 7C004014 */  bnez       $v0, .L800771D4
    /* 677E4 80076FE4 00000000 */   nop
    /* 677E8 80076FE8 02000824 */  addiu      $t0, $zero, 0x2
    /* 677EC 80076FEC 0780013C */  lui        $at, %hi(gLOSFace)
    /* 677F0 80076FF0 986A28AC */  sw         $t0, %lo(gLOSFace)($at)
    /* 677F4 80076FF4 3800ACCA */  lwc2       $12, 0x38($s5)
    /* 677F8 80076FF8 2800ADCA */  lwc2       $13, 0x28($s5)
    /* 677FC 80076FFC 2000AECA */  lwc2       $14, 0x20($s5)
    /* 67800 80077000 07001124 */  addiu      $s1, $zero, 0x7
    /* 67804 80077004 05001224 */  addiu      $s2, $zero, 0x5
    /* 67808 80077008 A7DA010C */  jal        LOSTestAnimFaceTriangle
    /* 6780C 8007700C 04001324 */   addiu     $s3, $zero, 0x4
    /* 67810 80077010 70004014 */  bnez       $v0, .L800771D4
    /* 67814 80077014 00000000 */   nop
    /* 67818 80077018 03000824 */  addiu      $t0, $zero, 0x3
    /* 6781C 8007701C 0780013C */  lui        $at, %hi(gLOSFace)
    /* 67820 80077020 986A28AC */  sw         $t0, %lo(gLOSFace)($at)
    /* 67824 80077024 2000ACCA */  lwc2       $12, 0x20($s5)
    /* 67828 80077028 0000ADCA */  lwc2       $13, 0x0($s5)
    /* 6782C 8007702C 1000AECA */  lwc2       $14, 0x10($s5)
    /* 67830 80077030 04001124 */  addiu      $s1, $zero, 0x4
    /* 67834 80077034 00001224 */  addiu      $s2, $zero, 0x0
    /* 67838 80077038 A7DA010C */  jal        LOSTestAnimFaceTriangle
    /* 6783C 8007703C 02001324 */   addiu     $s3, $zero, 0x2
    /* 67840 80077040 64004014 */  bnez       $v0, .L800771D4
    /* 67844 80077044 00000000 */   nop
    /* 67848 80077048 04000824 */  addiu      $t0, $zero, 0x4
    /* 6784C 8007704C 0780013C */  lui        $at, %hi(gLOSFace)
    /* 67850 80077050 986A28AC */  sw         $t0, %lo(gLOSFace)($at)
    /* 67854 80077054 3000ACCA */  lwc2       $12, 0x30($s5)
    /* 67858 80077058 1000ADCA */  lwc2       $13, 0x10($s5)
    /* 6785C 8007705C 1800AECA */  lwc2       $14, 0x18($s5)
    /* 67860 80077060 06001124 */  addiu      $s1, $zero, 0x6
    /* 67864 80077064 02001224 */  addiu      $s2, $zero, 0x2
    /* 67868 80077068 A7DA010C */  jal        LOSTestAnimFaceTriangle
    /* 6786C 8007706C 03001324 */   addiu     $s3, $zero, 0x3
    /* 67870 80077070 58004014 */  bnez       $v0, .L800771D4
    /* 67874 80077074 00000000 */   nop
    /* 67878 80077078 05000824 */  addiu      $t0, $zero, 0x5
    /* 6787C 8007707C 0780013C */  lui        $at, %hi(gLOSFace)
    /* 67880 80077080 986A28AC */  sw         $t0, %lo(gLOSFace)($at)
    /* 67884 80077084 1800ACCA */  lwc2       $12, 0x18($s5)
    /* 67888 80077088 1000ADCA */  lwc2       $13, 0x10($s5)
    /* 6788C 8007708C 0000AECA */  lwc2       $14, 0x0($s5)
    /* 67890 80077090 03001124 */  addiu      $s1, $zero, 0x3
    /* 67894 80077094 02001224 */  addiu      $s2, $zero, 0x2
    /* 67898 80077098 A7DA010C */  jal        LOSTestAnimFaceTriangle
    /* 6789C 8007709C 00001324 */   addiu     $s3, $zero, 0x0
    /* 678A0 800770A0 4C004014 */  bnez       $v0, .L800771D4
    /* 678A4 800770A4 00000000 */   nop
    /* 678A8 800770A8 06000824 */  addiu      $t0, $zero, 0x6
    /* 678AC 800770AC 0780013C */  lui        $at, %hi(gLOSFace)
    /* 678B0 800770B0 986A28AC */  sw         $t0, %lo(gLOSFace)($at)
    /* 678B4 800770B4 0000ACCA */  lwc2       $12, 0x0($s5)
    /* 678B8 800770B8 2000ADCA */  lwc2       $13, 0x20($s5)
    /* 678BC 800770BC 2800AECA */  lwc2       $14, 0x28($s5)
    /* 678C0 800770C0 00001124 */  addiu      $s1, $zero, 0x0
    /* 678C4 800770C4 04001224 */  addiu      $s2, $zero, 0x4
    /* 678C8 800770C8 A7DA010C */  jal        LOSTestAnimFaceTriangle
    /* 678CC 800770CC 05001324 */   addiu     $s3, $zero, 0x5
    /* 678D0 800770D0 40004014 */  bnez       $v0, .L800771D4
    /* 678D4 800770D4 00000000 */   nop
    /* 678D8 800770D8 07000824 */  addiu      $t0, $zero, 0x7
    /* 678DC 800770DC 0780013C */  lui        $at, %hi(gLOSFace)
    /* 678E0 800770E0 986A28AC */  sw         $t0, %lo(gLOSFace)($at)
    /* 678E4 800770E4 0800ACCA */  lwc2       $12, 0x8($s5)
    /* 678E8 800770E8 2800ADCA */  lwc2       $13, 0x28($s5)
    /* 678EC 800770EC 3800AECA */  lwc2       $14, 0x38($s5)
    /* 678F0 800770F0 01001124 */  addiu      $s1, $zero, 0x1
    /* 678F4 800770F4 05001224 */  addiu      $s2, $zero, 0x5
    /* 678F8 800770F8 A7DA010C */  jal        LOSTestAnimFaceTriangle
    /* 678FC 800770FC 07001324 */   addiu     $s3, $zero, 0x7
    /* 67900 80077100 34004014 */  bnez       $v0, .L800771D4
    /* 67904 80077104 00000000 */   nop
    /* 67908 80077108 08000824 */  addiu      $t0, $zero, 0x8
    /* 6790C 8007710C 0780013C */  lui        $at, %hi(gLOSFace)
    /* 67910 80077110 986A28AC */  sw         $t0, %lo(gLOSFace)($at)
    /* 67914 80077114 2000ACCA */  lwc2       $12, 0x20($s5)
    /* 67918 80077118 3000ADCA */  lwc2       $13, 0x30($s5)
    /* 6791C 8007711C 3800AECA */  lwc2       $14, 0x38($s5)
    /* 67920 80077120 04001124 */  addiu      $s1, $zero, 0x4
    /* 67924 80077124 06001224 */  addiu      $s2, $zero, 0x6
    /* 67928 80077128 A7DA010C */  jal        LOSTestAnimFaceTriangle
    /* 6792C 8007712C 07001324 */   addiu     $s3, $zero, 0x7
    /* 67930 80077130 28004014 */  bnez       $v0, .L800771D4
    /* 67934 80077134 00000000 */   nop
    /* 67938 80077138 09000824 */  addiu      $t0, $zero, 0x9
    /* 6793C 8007713C 0780013C */  lui        $at, %hi(gLOSFace)
    /* 67940 80077140 986A28AC */  sw         $t0, %lo(gLOSFace)($at)
    /* 67944 80077144 1000ACCA */  lwc2       $12, 0x10($s5)
    /* 67948 80077148 3000ADCA */  lwc2       $13, 0x30($s5)
    /* 6794C 8007714C 2000AECA */  lwc2       $14, 0x20($s5)
    /* 67950 80077150 02001124 */  addiu      $s1, $zero, 0x2
    /* 67954 80077154 06001224 */  addiu      $s2, $zero, 0x6
    /* 67958 80077158 A7DA010C */  jal        LOSTestAnimFaceTriangle
    /* 6795C 8007715C 04001324 */   addiu     $s3, $zero, 0x4
    /* 67960 80077160 1C004014 */  bnez       $v0, .L800771D4
    /* 67964 80077164 00000000 */   nop
    /* 67968 80077168 0A000824 */  addiu      $t0, $zero, 0xA
    /* 6796C 8007716C 0780013C */  lui        $at, %hi(gLOSFace)
    /* 67970 80077170 986A28AC */  sw         $t0, %lo(gLOSFace)($at)
    /* 67974 80077174 1800ACCA */  lwc2       $12, 0x18($s5)
    /* 67978 80077178 3800ADCA */  lwc2       $13, 0x38($s5)
    /* 6797C 8007717C 3000AECA */  lwc2       $14, 0x30($s5)
    /* 67980 80077180 03001124 */  addiu      $s1, $zero, 0x3
    /* 67984 80077184 07001224 */  addiu      $s2, $zero, 0x7
    /* 67988 80077188 A7DA010C */  jal        LOSTestAnimFaceTriangle
    /* 6798C 8007718C 06001324 */   addiu     $s3, $zero, 0x6
    /* 67990 80077190 10004014 */  bnez       $v0, .L800771D4
    /* 67994 80077194 00000000 */   nop
    /* 67998 80077198 0B000824 */  addiu      $t0, $zero, 0xB
    /* 6799C 8007719C 0780013C */  lui        $at, %hi(gLOSFace)
    /* 679A0 800771A0 986A28AC */  sw         $t0, %lo(gLOSFace)($at)
    /* 679A4 800771A4 0000ACCA */  lwc2       $12, 0x0($s5)
    /* 679A8 800771A8 0800ADCA */  lwc2       $13, 0x8($s5)
    /* 679AC 800771AC 1800AECA */  lwc2       $14, 0x18($s5)
    /* 679B0 800771B0 00001124 */  addiu      $s1, $zero, 0x0
    /* 679B4 800771B4 01001224 */  addiu      $s2, $zero, 0x1
    /* 679B8 800771B8 A7DA010C */  jal        LOSTestAnimFaceTriangle
    /* 679BC 800771BC 03001324 */   addiu     $s3, $zero, 0x3
    /* 679C0 800771C0 04004014 */  bnez       $v0, .L800771D4
    /* 679C4 800771C4 00000000 */   nop
    /* 679C8 800771C8 00000000 */  nop
    /* 679CC 800771CC BADB0108 */  j          .L80076EE8
    /* 679D0 800771D0 00000000 */   nop
  .L800771D4:
    /* 679D4 800771D4 01000224 */  addiu      $v0, $zero, 0x1
  .L800771D8:
    /* 679D8 800771D8 1800B18F */  lw         $s1, 0x18($sp)
    /* 679DC 800771DC 1C00B28F */  lw         $s2, 0x1C($sp)
    /* 679E0 800771E0 2000B38F */  lw         $s3, 0x20($sp)
    /* 679E4 800771E4 2400B48F */  lw         $s4, 0x24($sp)
    /* 679E8 800771E8 2800B58F */  lw         $s5, 0x28($sp)
    /* 679EC 800771EC 2C00BF8F */  lw         $ra, 0x2C($sp)
    /* 679F0 800771F0 4400B08F */  lw         $s0, 0x44($sp)
    /* 679F4 800771F4 4800BD27 */  addiu      $sp, $sp, 0x48
    /* 679F8 800771F8 0800E003 */  jr         $ra
    /* 679FC 800771FC 00000000 */   nop
endlabel LOSRotBoxV


glabel LOSMathFIX_VectorDotProduct
    /* 67A00 80077200 21500000 */  addu       $t2, $zero, $zero
    /* 67A04 80077204 0000888C */  lw         $t0, 0x0($a0)
    /* 67A08 80077208 0000A98C */  lw         $t1, 0x0($a1)
    /* 67A0C 8007720C 00000000 */  nop
    /* 67A10 80077210 18000901 */  mult       $t0, $t1
    /* 67A14 80077214 10400000 */  mfhi       $t0
    /* 67A18 80077218 12480000 */  mflo       $t1
    /* 67A1C 8007721C 00450800 */  sll        $t0, $t0, 20
    /* 67A20 80077220 024B0900 */  srl        $t1, $t1, 12
    /* 67A24 80077224 21400901 */  addu       $t0, $t0, $t1
    /* 67A28 80077228 21504801 */  addu       $t2, $t2, $t0
    /* 67A2C 8007722C 0400888C */  lw         $t0, 0x4($a0)
    /* 67A30 80077230 0400A98C */  lw         $t1, 0x4($a1)
    /* 67A34 80077234 00000000 */  nop
    /* 67A38 80077238 18000901 */  mult       $t0, $t1
    /* 67A3C 8007723C 10400000 */  mfhi       $t0
    /* 67A40 80077240 12480000 */  mflo       $t1
    /* 67A44 80077244 00450800 */  sll        $t0, $t0, 20
    /* 67A48 80077248 024B0900 */  srl        $t1, $t1, 12
    /* 67A4C 8007724C 21400901 */  addu       $t0, $t0, $t1
    /* 67A50 80077250 21504801 */  addu       $t2, $t2, $t0
    /* 67A54 80077254 0800888C */  lw         $t0, 0x8($a0)
    /* 67A58 80077258 0800A98C */  lw         $t1, 0x8($a1)
    /* 67A5C 8007725C 00000000 */  nop
    /* 67A60 80077260 18000901 */  mult       $t0, $t1
    /* 67A64 80077264 10400000 */  mfhi       $t0
    /* 67A68 80077268 12480000 */  mflo       $t1
    /* 67A6C 8007726C 00450800 */  sll        $t0, $t0, 20
    /* 67A70 80077270 024B0900 */  srl        $t1, $t1, 12
    /* 67A74 80077274 21400901 */  addu       $t0, $t0, $t1
    /* 67A78 80077278 21504801 */  addu       $t2, $t2, $t0
    /* 67A7C 8007727C 0000CAAC */  sw         $t2, 0x0($a2)
    /* 67A80 80077280 0800E003 */  jr         $ra
    /* 67A84 80077284 21100000 */   addu      $v0, $zero, $zero
endlabel LOSMathFIX_VectorDotProduct


glabel LOSMathFIX_VectorCrossProduct
    /* 67A88 80077288 0400888C */  lw         $t0, 0x4($a0)
    /* 67A8C 8007728C 0800A98C */  lw         $t1, 0x8($a1)
    /* 67A90 80077290 00000000 */  nop
    /* 67A94 80077294 18000901 */  mult       $t0, $t1
    /* 67A98 80077298 10400000 */  mfhi       $t0
    /* 67A9C 8007729C 12480000 */  mflo       $t1
    /* 67AA0 800772A0 00450800 */  sll        $t0, $t0, 20
    /* 67AA4 800772A4 024B0900 */  srl        $t1, $t1, 12
    /* 67AA8 800772A8 21400901 */  addu       $t0, $t0, $t1
    /* 67AAC 800772AC 08008A8C */  lw         $t2, 0x8($a0)
    /* 67AB0 800772B0 0400A98C */  lw         $t1, 0x4($a1)
    /* 67AB4 800772B4 00000000 */  nop
    /* 67AB8 800772B8 18004901 */  mult       $t2, $t1
    /* 67ABC 800772BC 10500000 */  mfhi       $t2
    /* 67AC0 800772C0 12480000 */  mflo       $t1
    /* 67AC4 800772C4 00550A00 */  sll        $t2, $t2, 20
    /* 67AC8 800772C8 024B0900 */  srl        $t1, $t1, 12
    /* 67ACC 800772CC 21504901 */  addu       $t2, $t2, $t1
    /* 67AD0 800772D0 23400A01 */  subu       $t0, $t0, $t2
    /* 67AD4 800772D4 0000C8AC */  sw         $t0, 0x0($a2)
    /* 67AD8 800772D8 0800888C */  lw         $t0, 0x8($a0)
    /* 67ADC 800772DC 0000A98C */  lw         $t1, 0x0($a1)
    /* 67AE0 800772E0 00000000 */  nop
    /* 67AE4 800772E4 18000901 */  mult       $t0, $t1
    /* 67AE8 800772E8 10400000 */  mfhi       $t0
    /* 67AEC 800772EC 12480000 */  mflo       $t1
    /* 67AF0 800772F0 00450800 */  sll        $t0, $t0, 20
    /* 67AF4 800772F4 024B0900 */  srl        $t1, $t1, 12
    /* 67AF8 800772F8 21400901 */  addu       $t0, $t0, $t1
    /* 67AFC 800772FC 00008A8C */  lw         $t2, 0x0($a0)
    /* 67B00 80077300 0800A98C */  lw         $t1, 0x8($a1)
    /* 67B04 80077304 00000000 */  nop
    /* 67B08 80077308 18004901 */  mult       $t2, $t1
    /* 67B0C 8007730C 10500000 */  mfhi       $t2
    /* 67B10 80077310 12480000 */  mflo       $t1
    /* 67B14 80077314 00550A00 */  sll        $t2, $t2, 20
    /* 67B18 80077318 024B0900 */  srl        $t1, $t1, 12
    /* 67B1C 8007731C 21504901 */  addu       $t2, $t2, $t1
    /* 67B20 80077320 23400A01 */  subu       $t0, $t0, $t2
    /* 67B24 80077324 0400C8AC */  sw         $t0, 0x4($a2)
    /* 67B28 80077328 0000888C */  lw         $t0, 0x0($a0)
    /* 67B2C 8007732C 0400A98C */  lw         $t1, 0x4($a1)
    /* 67B30 80077330 00000000 */  nop
    /* 67B34 80077334 18000901 */  mult       $t0, $t1
    /* 67B38 80077338 10400000 */  mfhi       $t0
    /* 67B3C 8007733C 12480000 */  mflo       $t1
    /* 67B40 80077340 00450800 */  sll        $t0, $t0, 20
    /* 67B44 80077344 024B0900 */  srl        $t1, $t1, 12
    /* 67B48 80077348 21400901 */  addu       $t0, $t0, $t1
    /* 67B4C 8007734C 04008A8C */  lw         $t2, 0x4($a0)
    /* 67B50 80077350 0000A98C */  lw         $t1, 0x0($a1)
    /* 67B54 80077354 00000000 */  nop
    /* 67B58 80077358 18004901 */  mult       $t2, $t1
    /* 67B5C 8007735C 10500000 */  mfhi       $t2
    /* 67B60 80077360 12480000 */  mflo       $t1
    /* 67B64 80077364 00550A00 */  sll        $t2, $t2, 20
    /* 67B68 80077368 024B0900 */  srl        $t1, $t1, 12
    /* 67B6C 8007736C 21504901 */  addu       $t2, $t2, $t1
    /* 67B70 80077370 23400A01 */  subu       $t0, $t0, $t2
    /* 67B74 80077374 0800C8AC */  sw         $t0, 0x8($a2)
    /* 67B78 80077378 0800E003 */  jr         $ra
    /* 67B7C 8007737C 21100000 */   addu      $v0, $zero, $zero
endlabel LOSMathFIX_VectorCrossProduct


glabel LOSMathFIX_ValueMultiply
    /* 67B80 80077380 18008500 */  mult       $a0, $a1
    /* 67B84 80077384 10200000 */  mfhi       $a0
    /* 67B88 80077388 00150400 */  sll        $v0, $a0, 20
    /* 67B8C 8007738C 12280000 */  mflo       $a1
    /* 67B90 80077390 021B0500 */  srl        $v1, $a1, 12
    /* 67B94 80077394 21104300 */  addu       $v0, $v0, $v1
    /* 67B98 80077398 0000C2AC */  sw         $v0, 0x0($a2)
    /* 67B9C 8007739C 0800E003 */  jr         $ra
    /* 67BA0 800773A0 21100000 */   addu      $v0, $zero, $zero
endlabel LOSMathFIX_ValueMultiply

/* Handwritten function */

glabel LOSVectorNormal
    /* 67BA4 800773A4 0000888C */  lw         $t0, 0x0($a0)
    /* 67BA8 800773A8 0400898C */  lw         $t1, 0x4($a0)
    /* 67BAC 800773AC 08008A8C */  lw         $t2, 0x8($a0)
    /* 67BB0 800773B0 02000105 */  bgez       $t0, .L800773BC
    /* 67BB4 800773B4 21580001 */   addu      $t3, $t0, $zero
    /* 67BB8 800773B8 22580800 */  neg        $t3, $t0 /* handwritten instruction */
  .L800773BC:
    /* 67BBC 800773BC 02002105 */  bgez       $t1, .L800773C8
    /* 67BC0 800773C0 21602001 */   addu      $t4, $t1, $zero
    /* 67BC4 800773C4 22600900 */  neg        $t4, $t1 /* handwritten instruction */
  .L800773C8:
    /* 67BC8 800773C8 02004105 */  bgez       $t2, .L800773D4
    /* 67BCC 800773CC 21684001 */   addu      $t5, $t2, $zero
    /* 67BD0 800773D0 22680A00 */  neg        $t5, $t2 /* handwritten instruction */
  .L800773D4:
    /* 67BD4 800773D4 25586C01 */  or         $t3, $t3, $t4
    /* 67BD8 800773D8 25586D01 */  or         $t3, $t3, $t5
    /* 67BDC 800773DC 00F08B48 */  mtc2       $t3, $30 /* handwritten instruction */
    /* 67BE0 800773E0 00000000 */  nop
    /* 67BE4 800773E4 00000000 */  nop
    /* 67BE8 800773E8 00F80B48 */  mfc2       $t3, $31 /* handwritten instruction */
    /* 67BEC 800773EC 12000C24 */  addiu      $t4, $zero, 0x12
    /* 67BF0 800773F0 22608B01 */  sub        $t4, $t4, $t3 /* handwritten instruction */
    /* 67BF4 800773F4 04008019 */  blez       $t4, .L80077408
    /* 67BF8 800773F8 00000000 */   nop
    /* 67BFC 800773FC 07408801 */  srav       $t0, $t0, $t4
    /* 67C00 80077400 07488901 */  srav       $t1, $t1, $t4
    /* 67C04 80077404 07508A01 */  srav       $t2, $t2, $t4
  .L80077408:
    /* 67C08 80077408 00488848 */  mtc2       $t0, $9 /* handwritten instruction */
    /* 67C0C 8007740C 00508948 */  mtc2       $t1, $10 /* handwritten instruction */
    /* 67C10 80077410 00588A48 */  mtc2       $t2, $11 /* handwritten instruction */
    /* 67C14 80077414 00000000 */  nop
    /* 67C18 80077418 00000000 */  nop
    /* 67C1C 8007741C 2804A04A */  sqr        0
    /* 67C20 80077420 00C80B48 */  mfc2       $t3, $25 /* handwritten instruction */
    /* 67C24 80077424 00D00C48 */  mfc2       $t4, $26 /* handwritten instruction */
    /* 67C28 80077428 00D80D48 */  mfc2       $t5, $27 /* handwritten instruction */
    /* 67C2C 8007742C 20586C01 */  add        $t3, $t3, $t4 /* handwritten instruction */
    /* 67C30 80077430 20106D01 */  add        $v0, $t3, $t5 /* handwritten instruction */
    /* 67C34 80077434 00F08248 */  mtc2       $v0, $30 /* handwritten instruction */
    /* 67C38 80077438 00000000 */  nop
    /* 67C3C 8007743C 00000000 */  nop
    /* 67C40 80077440 00F80348 */  mfc2       $v1, $31 /* handwritten instruction */
    /* 67C44 80077444 FEFF0124 */  addiu      $at, $zero, -0x2
    /* 67C48 80077448 24186100 */  and        $v1, $v1, $at
    /* 67C4C 8007744C 1F000E24 */  addiu      $t6, $zero, 0x1F
    /* 67C50 80077450 2270C301 */  sub        $t6, $t6, $v1 /* handwritten instruction */
    /* 67C54 80077454 43700E00 */  sra        $t6, $t6, 1
    /* 67C58 80077458 E8FF6B20 */  addi       $t3, $v1, -0x18 /* handwritten instruction */
    /* 67C5C 8007745C 03006005 */  bltz       $t3, .L8007746C
    /* 67C60 80077460 00000000 */   nop
    /* 67C64 80077464 1EDD0108 */  j          .L80077478
    /* 67C68 80077468 04606201 */   sllv      $t4, $v0, $t3
  .L8007746C:
    /* 67C6C 8007746C 18000B24 */  addiu      $t3, $zero, 0x18
    /* 67C70 80077470 22586301 */  sub        $t3, $t3, $v1 /* handwritten instruction */
    /* 67C74 80077474 07606201 */  srav       $t4, $v0, $t3
  .L80077478:
    /* 67C78 80077478 C0FF8C21 */  addi       $t4, $t4, -0x40 /* handwritten instruction */
    /* 67C7C 8007747C 40600C00 */  sll        $t4, $t4, 1
    /* 67C80 80077480 1180013C */  lui        $at, %hi(SQRT + 0x1A4)
    /* 67C84 80077484 21082C00 */  addu       $at, $at, $t4
    /* 67C88 80077488 F4982D84 */  lh         $t5, %lo(SQRT + 0x1A4)($at)
    /* 67C8C 8007748C 00000000 */  nop
    /* 67C90 80077490 00408D48 */  mtc2       $t5, $8 /* handwritten instruction */
    /* 67C94 80077494 00488848 */  mtc2       $t0, $9 /* handwritten instruction */
    /* 67C98 80077498 00508948 */  mtc2       $t1, $10 /* handwritten instruction */
    /* 67C9C 8007749C 00588A48 */  mtc2       $t2, $11 /* handwritten instruction */
    /* 67CA0 800774A0 00000000 */  nop
    /* 67CA4 800774A4 00000000 */  nop
    /* 67CA8 800774A8 3D00904B */  gpf        0
    /* 67CAC 800774AC 00C80848 */  mfc2       $t0, $25 /* handwritten instruction */
    /* 67CB0 800774B0 00D00948 */  mfc2       $t1, $26 /* handwritten instruction */
    /* 67CB4 800774B4 00D80A48 */  mfc2       $t2, $27 /* handwritten instruction */
    /* 67CB8 800774B8 0740C801 */  srav       $t0, $t0, $t6
    /* 67CBC 800774BC 0748C901 */  srav       $t1, $t1, $t6
    /* 67CC0 800774C0 0750CA01 */  srav       $t2, $t2, $t6
    /* 67CC4 800774C4 0000A8AC */  sw         $t0, 0x0($a1)
    /* 67CC8 800774C8 0400A9AC */  sw         $t1, 0x4($a1)
    /* 67CCC 800774CC 0800E003 */  jr         $ra
    /* 67CD0 800774D0 0800AAAC */   sw        $t2, 0x8($a1)
endlabel LOSVectorNormal

/* Handwritten function */

glabel LOSCalculateZ
    /* 67CD4 800774D4 2140A000 */  addu       $t0, $a1, $zero
    /* 67CD8 800774D8 22400800 */  neg        $t0, $t0 /* handwritten instruction */
    /* 67CDC 800774DC 00440800 */  sll        $t0, $t0, 16
    /* 67CE0 800774E0 FFFF8430 */  andi       $a0, $a0, 0xFFFF
    /* 67CE4 800774E4 25400401 */  or         $t0, $t0, $a0
    /* 67CE8 800774E8 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* 67CEC 800774EC 00088648 */  mtc2       $a2, $1 /* handwritten instruction */
    /* 67CF0 800774F0 00000000 */  nop
    /* 67CF4 800774F4 00000000 */  nop
    /* 67CF8 800774F8 0100184A */  rtps
    /* 67CFC 800774FC 00000000 */  nop
    /* 67D00 80077500 00980848 */  mfc2       $t0, $19 /* handwritten instruction */
    /* 67D04 80077504 00000000 */  nop
    /* 67D08 80077508 0800E003 */  jr         $ra
    /* 67D0C 8007750C 21100001 */   addu      $v0, $t0, $zero
endlabel LOSCalculateZ

/* Handwritten function */

glabel LOSOnScreen
    /* 67D10 80077510 00008048 */  mtc2       $zero, $0 /* handwritten instruction */
    /* 67D14 80077514 00088048 */  mtc2       $zero, $1 /* handwritten instruction */
    /* 67D18 80077518 00000000 */  nop
    /* 67D1C 8007751C 00000000 */  nop
    /* 67D20 80077520 0100184A */  rtps
    /* 67D24 80077524 00000000 */  nop
    /* 67D28 80077528 00980948 */  mfc2       $t1, $19 /* handwritten instruction */
    /* 67D2C 8007752C 00000000 */  nop
    /* 67D30 80077530 21582001 */  addu       $t3, $t1, $zero
    /* 67D34 80077534 12002019 */  blez       $t1, .L80077580
    /* 67D38 80077538 21100000 */   addu      $v0, $zero, $zero
    /* 67D3C 8007753C 22482401 */  sub        $t1, $t1, $a0 /* handwritten instruction */
    /* 67D40 80077540 0F00201D */  bgtz       $t1, .L80077580
    /* 67D44 80077544 21100000 */   addu      $v0, $zero, $zero
    /* 67D48 80077548 00700948 */  mfc2       $t1, $14 /* handwritten instruction */
    /* 67D4C 8007754C 00000000 */  nop
    /* 67D50 80077550 FFFF2A31 */  andi       $t2, $t1, 0xFFFF
    /* 67D54 80077554 00540A00 */  sll        $t2, $t2, 16
    /* 67D58 80077558 03540A00 */  sra        $t2, $t2, 16
    /* 67D5C 8007755C 02004105 */  bgez       $t2, .L80077568
    /* 67D60 80077560 00000000 */   nop
    /* 67D64 80077564 22500A00 */  neg        $t2, $t2 /* handwritten instruction */
  .L80077568:
    /* 67D68 80077568 22504501 */  sub        $t2, $t2, $a1 /* handwritten instruction */
    /* 67D6C 8007756C 04004105 */  bgez       $t2, .L80077580
    /* 67D70 80077570 21100000 */   addu      $v0, $zero, $zero
    /* 67D74 80077574 20106B01 */  add        $v0, $t3, $t3 /* handwritten instruction */
    /* 67D78 80077578 20104B00 */  add        $v0, $v0, $t3 /* handwritten instruction */
    /* 67D7C 8007757C 82100200 */  srl        $v0, $v0, 2
  .L80077580:
    /* 67D80 80077580 0800E003 */  jr         $ra
    /* 67D84 80077584 00000000 */   nop
endlabel LOSOnScreen

/* Handwritten function */

glabel LOSSetupGTE
    /* 67D88 80077588 DCFFBD27 */  addiu      $sp, $sp, -0x24
    /* 67D8C 8007758C 0000B0AF */  sw         $s0, 0x0($sp)
    /* 67D90 80077590 0400B1AF */  sw         $s1, 0x4($sp)
    /* 67D94 80077594 0800B2AF */  sw         $s2, 0x8($sp)
    /* 67D98 80077598 0C00B3AF */  sw         $s3, 0xC($sp)
    /* 67D9C 8007759C 1000B4AF */  sw         $s4, 0x10($sp)
    /* 67DA0 800775A0 1400B5AF */  sw         $s5, 0x14($sp)
    /* 67DA4 800775A4 1800B6AF */  sw         $s6, 0x18($sp)
    /* 67DA8 800775A8 1C00B7AF */  sw         $s7, 0x1C($sp)
    /* 67DAC 800775AC 2000BEAF */  sw         $fp, 0x20($sp)
    /* 67DB0 800775B0 13801E3C */  lui        $fp, %hi(GsWSMATRIX)
    /* 67DB4 800775B4 D812DE27 */  addiu      $fp, $fp, %lo(GsWSMATRIX)
    /* 67DB8 800775B8 0000C88F */  lw         $t0, 0x0($fp)
    /* 67DBC 800775BC 0400C98F */  lw         $t1, 0x4($fp)
    /* 67DC0 800775C0 0800CA8F */  lw         $t2, 0x8($fp)
    /* 67DC4 800775C4 0C00CB8F */  lw         $t3, 0xC($fp)
    /* 67DC8 800775C8 1000CC8F */  lw         $t4, 0x10($fp)
    /* 67DCC 800775CC 0000C848 */  ctc2       $t0, $0 /* handwritten instruction */
    /* 67DD0 800775D0 0008C948 */  ctc2       $t1, $1 /* handwritten instruction */
    /* 67DD4 800775D4 0010CA48 */  ctc2       $t2, $2 /* handwritten instruction */
    /* 67DD8 800775D8 0018CB48 */  ctc2       $t3, $3 /* handwritten instruction */
    /* 67DDC 800775DC 0020CC48 */  ctc2       $t4, $4 /* handwritten instruction */
    /* 67DE0 800775E0 140089C8 */  lwc2       $9, 0x14($a0)
    /* 67DE4 800775E4 18008AC8 */  lwc2       $10, 0x18($a0)
    /* 67DE8 800775E8 1C008BC8 */  lwc2       $11, 0x1C($a0)
    /* 67DEC 800775EC 00000000 */  nop
    /* 67DF0 800775F0 00000000 */  nop
    /* 67DF4 800775F4 12E0494A */  mvmva      1, 0, 3, 3, 0
    /* 67DF8 800775F8 00C81548 */  mfc2       $s5, $25 /* handwritten instruction */
    /* 67DFC 800775FC 00D01648 */  mfc2       $s6, $26 /* handwritten instruction */
    /* 67E00 80077600 00D81748 */  mfc2       $s7, $27 /* handwritten instruction */
    /* 67E04 80077604 00008894 */  lhu        $t0, 0x0($a0)
    /* 67E08 80077608 0400898C */  lw         $t1, 0x4($a0)
    /* 67E0C 8007760C 0C008A8C */  lw         $t2, 0xC($a0)
    /* 67E10 80077610 FFFF183C */  lui        $t8, (0xFFFF0000 >> 16)
    /* 67E14 80077614 24483801 */  and        $t1, $t1, $t8
    /* 67E18 80077618 25400901 */  or         $t0, $t0, $t1
    /* 67E1C 8007761C 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* 67E20 80077620 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* 67E24 80077624 00000000 */  nop
    /* 67E28 80077628 00000000 */  nop
    /* 67E2C 8007762C 1260484A */  mvmva      1, 0, 0, 3, 0
    /* 67E30 80077630 02008894 */  lhu        $t0, 0x2($a0)
    /* 67E34 80077634 0800898C */  lw         $t1, 0x8($a0)
    /* 67E38 80077638 0E008A84 */  lh         $t2, 0xE($a0)
    /* 67E3C 8007763C 004C0900 */  sll        $t1, $t1, 16
    /* 67E40 80077640 25400901 */  or         $t0, $t0, $t1
    /* 67E44 80077644 00480B48 */  mfc2       $t3, $9 /* handwritten instruction */
    /* 67E48 80077648 00500C48 */  mfc2       $t4, $10 /* handwritten instruction */
    /* 67E4C 8007764C 00580D48 */  mfc2       $t5, $11 /* handwritten instruction */
    /* 67E50 80077650 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* 67E54 80077654 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* 67E58 80077658 00000000 */  nop
    /* 67E5C 8007765C 00000000 */  nop
    /* 67E60 80077660 1260484A */  mvmva      1, 0, 0, 3, 0
    /* 67E64 80077664 04008894 */  lhu        $t0, 0x4($a0)
    /* 67E68 80077668 0800898C */  lw         $t1, 0x8($a0)
    /* 67E6C 8007766C 10008A8C */  lw         $t2, 0x10($a0)
    /* 67E70 80077670 24483801 */  and        $t1, $t1, $t8
    /* 67E74 80077674 25400901 */  or         $t0, $t0, $t1
    /* 67E78 80077678 00480E48 */  mfc2       $t6, $9 /* handwritten instruction */
    /* 67E7C 8007767C 00500F48 */  mfc2       $t7, $10 /* handwritten instruction */
    /* 67E80 80077680 00581848 */  mfc2       $t8, $11 /* handwritten instruction */
    /* 67E84 80077684 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* 67E88 80077688 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* 67E8C 8007768C 00000000 */  nop
    /* 67E90 80077690 00000000 */  nop
    /* 67E94 80077694 1260484A */  mvmva      1, 0, 0, 3, 0
    /* 67E98 80077698 FFFF6B31 */  andi       $t3, $t3, 0xFFFF
    /* 67E9C 8007769C 00740E00 */  sll        $t6, $t6, 16
    /* 67EA0 800776A0 2580CB01 */  or         $s0, $t6, $t3
    /* 67EA4 800776A4 FFFFAD31 */  andi       $t5, $t5, 0xFFFF
    /* 67EA8 800776A8 00C41800 */  sll        $t8, $t8, 16
    /* 67EAC 800776AC 2598B801 */  or         $s3, $t5, $t8
    /* 67EB0 800776B0 00480848 */  mfc2       $t0, $9 /* handwritten instruction */
    /* 67EB4 800776B4 00500948 */  mfc2       $t1, $10 /* handwritten instruction */
    /* 67EB8 800776B8 FFFF0831 */  andi       $t0, $t0, 0xFFFF
    /* 67EBC 800776BC 00640C00 */  sll        $t4, $t4, 16
    /* 67EC0 800776C0 25880C01 */  or         $s1, $t0, $t4
    /* 67EC4 800776C4 FFFFEF31 */  andi       $t7, $t7, 0xFFFF
    /* 67EC8 800776C8 004C0900 */  sll        $t1, $t1, 16
    /* 67ECC 800776CC 25902F01 */  or         $s2, $t1, $t7
    /* 67ED0 800776D0 00581448 */  mfc2       $s4, $11 /* handwritten instruction */
    /* 67ED4 800776D4 1400C88F */  lw         $t0, 0x14($fp)
    /* 67ED8 800776D8 1800C98F */  lw         $t1, 0x18($fp)
    /* 67EDC 800776DC 1C00CA8F */  lw         $t2, 0x1C($fp)
    /* 67EE0 800776E0 20A8A802 */  add        $s5, $s5, $t0 /* handwritten instruction */
    /* 67EE4 800776E4 20B0C902 */  add        $s6, $s6, $t1 /* handwritten instruction */
    /* 67EE8 800776E8 20B8EA02 */  add        $s7, $s7, $t2 /* handwritten instruction */
    /* 67EEC 800776EC 0000D048 */  ctc2       $s0, $0 /* handwritten instruction */
    /* 67EF0 800776F0 0008D148 */  ctc2       $s1, $1 /* handwritten instruction */
    /* 67EF4 800776F4 0010D248 */  ctc2       $s2, $2 /* handwritten instruction */
    /* 67EF8 800776F8 0018D348 */  ctc2       $s3, $3 /* handwritten instruction */
    /* 67EFC 800776FC 0020D448 */  ctc2       $s4, $4 /* handwritten instruction */
    /* 67F00 80077700 0028D548 */  ctc2       $s5, $5 /* handwritten instruction */
    /* 67F04 80077704 0030D648 */  ctc2       $s6, $6 /* handwritten instruction */
    /* 67F08 80077708 0038D748 */  ctc2       $s7, $7 /* handwritten instruction */
    /* 67F0C 8007770C 2000BE8F */  lw         $fp, 0x20($sp)
    /* 67F10 80077710 1C00B78F */  lw         $s7, 0x1C($sp)
    /* 67F14 80077714 1800B68F */  lw         $s6, 0x18($sp)
    /* 67F18 80077718 1400B58F */  lw         $s5, 0x14($sp)
    /* 67F1C 8007771C 1000B48F */  lw         $s4, 0x10($sp)
    /* 67F20 80077720 0C00B38F */  lw         $s3, 0xC($sp)
    /* 67F24 80077724 0800B28F */  lw         $s2, 0x8($sp)
    /* 67F28 80077728 0400B18F */  lw         $s1, 0x4($sp)
    /* 67F2C 8007772C 0000B08F */  lw         $s0, 0x0($sp)
    /* 67F30 80077730 2400BD27 */  addiu      $sp, $sp, 0x24
    /* 67F34 80077734 0800E003 */  jr         $ra
    /* 67F38 80077738 00000000 */   nop
endlabel LOSSetupGTE

/* Handwritten function */

glabel LOSSetupGTEBoth
    /* 67F3C 8007773C DCFFBD27 */  addiu      $sp, $sp, -0x24
    /* 67F40 80077740 0000B0AF */  sw         $s0, 0x0($sp)
    /* 67F44 80077744 0400B1AF */  sw         $s1, 0x4($sp)
    /* 67F48 80077748 0800B2AF */  sw         $s2, 0x8($sp)
    /* 67F4C 8007774C 0C00B3AF */  sw         $s3, 0xC($sp)
    /* 67F50 80077750 1000B4AF */  sw         $s4, 0x10($sp)
    /* 67F54 80077754 1400B5AF */  sw         $s5, 0x14($sp)
    /* 67F58 80077758 1800B6AF */  sw         $s6, 0x18($sp)
    /* 67F5C 8007775C 1C00B7AF */  sw         $s7, 0x1C($sp)
    /* 67F60 80077760 2000BEAF */  sw         $fp, 0x20($sp)
    /* 67F64 80077764 21C80000 */  addu       $t9, $zero, $zero
    /* 67F68 80077768 13801E3C */  lui        $fp, %hi(gInvWSMatrix)
    /* 67F6C 8007776C 08DDDE27 */  addiu      $fp, $fp, %lo(gInvWSMatrix)
  .L80077770:
    /* 67F70 80077770 0000C88F */  lw         $t0, 0x0($fp)
    /* 67F74 80077774 0400C98F */  lw         $t1, 0x4($fp)
    /* 67F78 80077778 0800CA8F */  lw         $t2, 0x8($fp)
    /* 67F7C 8007777C 0C00CB8F */  lw         $t3, 0xC($fp)
    /* 67F80 80077780 1000CC8F */  lw         $t4, 0x10($fp)
    /* 67F84 80077784 0000C848 */  ctc2       $t0, $0 /* handwritten instruction */
    /* 67F88 80077788 0008C948 */  ctc2       $t1, $1 /* handwritten instruction */
    /* 67F8C 8007778C 0010CA48 */  ctc2       $t2, $2 /* handwritten instruction */
    /* 67F90 80077790 0018CB48 */  ctc2       $t3, $3 /* handwritten instruction */
    /* 67F94 80077794 0020CC48 */  ctc2       $t4, $4 /* handwritten instruction */
    /* 67F98 80077798 140089C8 */  lwc2       $9, 0x14($a0)
    /* 67F9C 8007779C 18008AC8 */  lwc2       $10, 0x18($a0)
    /* 67FA0 800777A0 1C008BC8 */  lwc2       $11, 0x1C($a0)
    /* 67FA4 800777A4 00000000 */  nop
    /* 67FA8 800777A8 00000000 */  nop
    /* 67FAC 800777AC 12E0494A */  mvmva      1, 0, 3, 3, 0
    /* 67FB0 800777B0 00C81548 */  mfc2       $s5, $25 /* handwritten instruction */
    /* 67FB4 800777B4 00D01648 */  mfc2       $s6, $26 /* handwritten instruction */
    /* 67FB8 800777B8 00D81748 */  mfc2       $s7, $27 /* handwritten instruction */
    /* 67FBC 800777BC 00008894 */  lhu        $t0, 0x0($a0)
    /* 67FC0 800777C0 0400898C */  lw         $t1, 0x4($a0)
    /* 67FC4 800777C4 0C008A8C */  lw         $t2, 0xC($a0)
    /* 67FC8 800777C8 FFFF183C */  lui        $t8, (0xFFFF0000 >> 16)
    /* 67FCC 800777CC 24483801 */  and        $t1, $t1, $t8
    /* 67FD0 800777D0 25400901 */  or         $t0, $t0, $t1
    /* 67FD4 800777D4 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* 67FD8 800777D8 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* 67FDC 800777DC 00000000 */  nop
    /* 67FE0 800777E0 00000000 */  nop
    /* 67FE4 800777E4 1260484A */  mvmva      1, 0, 0, 3, 0
    /* 67FE8 800777E8 02008894 */  lhu        $t0, 0x2($a0)
    /* 67FEC 800777EC 0800898C */  lw         $t1, 0x8($a0)
    /* 67FF0 800777F0 0E008A84 */  lh         $t2, 0xE($a0)
    /* 67FF4 800777F4 004C0900 */  sll        $t1, $t1, 16
    /* 67FF8 800777F8 25400901 */  or         $t0, $t0, $t1
    /* 67FFC 800777FC 00480B48 */  mfc2       $t3, $9 /* handwritten instruction */
    /* 68000 80077800 00500C48 */  mfc2       $t4, $10 /* handwritten instruction */
    /* 68004 80077804 00580D48 */  mfc2       $t5, $11 /* handwritten instruction */
    /* 68008 80077808 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* 6800C 8007780C 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* 68010 80077810 00000000 */  nop
    /* 68014 80077814 00000000 */  nop
    /* 68018 80077818 1260484A */  mvmva      1, 0, 0, 3, 0
    /* 6801C 8007781C 04008894 */  lhu        $t0, 0x4($a0)
    /* 68020 80077820 0800898C */  lw         $t1, 0x8($a0)
    /* 68024 80077824 10008A8C */  lw         $t2, 0x10($a0)
    /* 68028 80077828 24483801 */  and        $t1, $t1, $t8
    /* 6802C 8007782C 25400901 */  or         $t0, $t0, $t1
    /* 68030 80077830 00480E48 */  mfc2       $t6, $9 /* handwritten instruction */
    /* 68034 80077834 00500F48 */  mfc2       $t7, $10 /* handwritten instruction */
    /* 68038 80077838 00581848 */  mfc2       $t8, $11 /* handwritten instruction */
    /* 6803C 8007783C 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* 68040 80077840 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* 68044 80077844 00000000 */  nop
    /* 68048 80077848 00000000 */  nop
    /* 6804C 8007784C 1260484A */  mvmva      1, 0, 0, 3, 0
    /* 68050 80077850 FFFF6B31 */  andi       $t3, $t3, 0xFFFF
    /* 68054 80077854 00740E00 */  sll        $t6, $t6, 16
    /* 68058 80077858 2580CB01 */  or         $s0, $t6, $t3
    /* 6805C 8007785C FFFFAD31 */  andi       $t5, $t5, 0xFFFF
    /* 68060 80077860 00C41800 */  sll        $t8, $t8, 16
    /* 68064 80077864 2598B801 */  or         $s3, $t5, $t8
    /* 68068 80077868 00480848 */  mfc2       $t0, $9 /* handwritten instruction */
    /* 6806C 8007786C 00500948 */  mfc2       $t1, $10 /* handwritten instruction */
    /* 68070 80077870 FFFF0831 */  andi       $t0, $t0, 0xFFFF
    /* 68074 80077874 00640C00 */  sll        $t4, $t4, 16
    /* 68078 80077878 25880C01 */  or         $s1, $t0, $t4
    /* 6807C 8007787C FFFFEF31 */  andi       $t7, $t7, 0xFFFF
    /* 68080 80077880 004C0900 */  sll        $t1, $t1, 16
    /* 68084 80077884 25902F01 */  or         $s2, $t1, $t7
    /* 68088 80077888 00581448 */  mfc2       $s4, $11 /* handwritten instruction */
    /* 6808C 8007788C 1400C88F */  lw         $t0, 0x14($fp)
    /* 68090 80077890 1800C98F */  lw         $t1, 0x18($fp)
    /* 68094 80077894 1C00CA8F */  lw         $t2, 0x1C($fp)
    /* 68098 80077898 20A8A802 */  add        $s5, $s5, $t0 /* handwritten instruction */
    /* 6809C 8007789C 20B0C902 */  add        $s6, $s6, $t1 /* handwritten instruction */
    /* 680A0 800778A0 20B8EA02 */  add        $s7, $s7, $t2 /* handwritten instruction */
    /* 680A4 800778A4 0D002017 */  bnez       $t9, .L800778DC
    /* 680A8 800778A8 00000000 */   nop
    /* 680AC 800778AC 0000B0AC */  sw         $s0, 0x0($a1)
    /* 680B0 800778B0 0400B1AC */  sw         $s1, 0x4($a1)
    /* 680B4 800778B4 0800B2AC */  sw         $s2, 0x8($a1)
    /* 680B8 800778B8 0C00B3AC */  sw         $s3, 0xC($a1)
    /* 680BC 800778BC 1000B4AC */  sw         $s4, 0x10($a1)
    /* 680C0 800778C0 1400B5AC */  sw         $s5, 0x14($a1)
    /* 680C4 800778C4 1800B6AC */  sw         $s6, 0x18($a1)
    /* 680C8 800778C8 1C00B7AC */  sw         $s7, 0x1C($a1)
    /* 680CC 800778CC 13801E3C */  lui        $fp, %hi(GsWSMATRIX)
    /* 680D0 800778D0 D812DE27 */  addiu      $fp, $fp, %lo(GsWSMATRIX)
    /* 680D4 800778D4 DCDD0108 */  j          .L80077770
    /* 680D8 800778D8 01001924 */   addiu     $t9, $zero, 0x1
  .L800778DC:
    /* 680DC 800778DC 0000D048 */  ctc2       $s0, $0 /* handwritten instruction */
    /* 680E0 800778E0 0008D148 */  ctc2       $s1, $1 /* handwritten instruction */
    /* 680E4 800778E4 0010D248 */  ctc2       $s2, $2 /* handwritten instruction */
    /* 680E8 800778E8 0018D348 */  ctc2       $s3, $3 /* handwritten instruction */
    /* 680EC 800778EC 0020D448 */  ctc2       $s4, $4 /* handwritten instruction */
    /* 680F0 800778F0 0028D548 */  ctc2       $s5, $5 /* handwritten instruction */
    /* 680F4 800778F4 0030D648 */  ctc2       $s6, $6 /* handwritten instruction */
    /* 680F8 800778F8 0038D748 */  ctc2       $s7, $7 /* handwritten instruction */
    /* 680FC 800778FC 2000BE8F */  lw         $fp, 0x20($sp)
    /* 68100 80077900 1C00B78F */  lw         $s7, 0x1C($sp)
    /* 68104 80077904 1800B68F */  lw         $s6, 0x18($sp)
    /* 68108 80077908 1400B58F */  lw         $s5, 0x14($sp)
    /* 6810C 8007790C 1000B48F */  lw         $s4, 0x10($sp)
    /* 68110 80077910 0C00B38F */  lw         $s3, 0xC($sp)
    /* 68114 80077914 0800B28F */  lw         $s2, 0x8($sp)
    /* 68118 80077918 0400B18F */  lw         $s1, 0x4($sp)
    /* 6811C 8007791C 0000B08F */  lw         $s0, 0x0($sp)
    /* 68120 80077920 2400BD27 */  addiu      $sp, $sp, 0x24
    /* 68124 80077924 0800E003 */  jr         $ra
    /* 68128 80077928 00000000 */   nop
endlabel LOSSetupGTEBoth
