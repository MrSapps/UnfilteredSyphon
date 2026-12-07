# split_parts
.if INC_PART == 1
.endif
.if INC_PART == 2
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
.endif
