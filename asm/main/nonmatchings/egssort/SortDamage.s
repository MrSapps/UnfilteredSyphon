# split_parts
.if INC_PART == 1
.endif
.if INC_PART == 2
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
.endif
