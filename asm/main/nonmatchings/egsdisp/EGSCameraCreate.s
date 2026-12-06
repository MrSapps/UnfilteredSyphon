# split_parts
.if INC_PART == 1
.endif
.if INC_PART == 2
nonmatching EGSCameraCreate, 0x1D4

glabel EGSCameraCreate
    /* B6234 800C5A34 B8FFBD27 */  addiu      $sp, $sp, -0x48
    /* B6238 800C5A38 3C00B7AF */  sw         $s7, 0x3C($sp)
    /* B623C 800C5A3C 21B88000 */  addu       $s7, $a0, $zero
    /* B6240 800C5A40 4000BEAF */  sw         $fp, 0x40($sp)
    /* B6244 800C5A44 6400BE8F */  lw         $fp, 0x64($sp)
    /* B6248 800C5A48 3400B5AF */  sw         $s5, 0x34($sp)
    /* B624C 800C5A4C 5800B597 */  lhu        $s5, 0x58($sp)
    /* B6250 800C5A50 A8078397 */  lhu        $v1, %gp_rel(gCameraID)($gp)
    /* B6254 800C5A54 3800B6AF */  sw         $s6, 0x38($sp)
    /* B6258 800C5A58 5C00B693 */  lbu        $s6, 0x5C($sp)
    /* B625C 800C5A5C 2800B2AF */  sw         $s2, 0x28($sp)
    /* B6260 800C5A60 2190A000 */  addu       $s2, $a1, $zero
    /* B6264 800C5A64 3000B4AF */  sw         $s4, 0x30($sp)
    /* B6268 800C5A68 21A0E000 */  addu       $s4, $a3, $zero
    /* B626C 800C5A6C 2C00B3AF */  sw         $s3, 0x2C($sp)
    /* B6270 800C5A70 2198C000 */  addu       $s3, $a2, $zero
    /* B6274 800C5A74 4400BFAF */  sw         $ra, 0x44($sp)
    /* B6278 800C5A78 2400B1AF */  sw         $s1, 0x24($sp)
    /* B627C 800C5A7C 2000B0AF */  sw         $s0, 0x20($sp)
    /* B6280 800C5A80 01006224 */  addiu      $v0, $v1, 0x1
    /* B6284 800C5A84 21806000 */  addu       $s0, $v1, $zero
    /* B6288 800C5A88 A80782A7 */  sh         $v0, %gp_rel(gCameraID)($gp)
    /* B628C 800C5A8C 00141000 */  sll        $v0, $s0, 16
    /* B6290 800C5A90 032C0200 */  sra        $a1, $v0, 16
    /* B6294 800C5A94 00110500 */  sll        $v0, $a1, 4
    /* B6298 800C5A98 23104500 */  subu       $v0, $v0, $a1
    /* B629C 800C5A9C 80100200 */  sll        $v0, $v0, 2
    /* B62A0 800C5AA0 21104500 */  addu       $v0, $v0, $a1
    /* B62A4 800C5AA4 80100200 */  sll        $v0, $v0, 2
    /* B62A8 800C5AA8 1380033C */  lui        $v1, %hi(gCameraArray)
    /* B62AC 800C5AAC 40D86324 */  addiu      $v1, $v1, %lo(gCameraArray)
    /* B62B0 800C5AB0 21884300 */  addu       $s1, $v0, $v1
    /* B62B4 800C5AB4 5E54030C */  jal        EGSFrameCreate
    /* B62B8 800C5AB8 21202002 */   addu      $a0, $s1, $zero
    /* B62BC 800C5ABC 45004014 */  bnez       $v0, .L800C5BD4
    /* B62C0 800C5AC0 00000000 */   nop
    /* B62C4 800C5AC4 FFFF0224 */  addiu      $v0, $zero, -0x1
    /* B62C8 800C5AC8 140022AE */  sw         $v0, 0x14($s1)
    /* B62CC 800C5ACC 80000224 */  addiu      $v0, $zero, 0x80
    /* B62D0 800C5AD0 040033A6 */  sh         $s3, 0x4($s1)
    /* B62D4 800C5AD4 080035A2 */  sb         $s5, 0x8($s1)
    /* B62D8 800C5AD8 0C0034AE */  sw         $s4, 0xC($s1)
    /* B62DC 800C5ADC 090030A2 */  sb         $s0, 0x9($s1)
    /* B62E0 800C5AE0 0A0036A2 */  sb         $s6, 0xA($s1)
    /* B62E4 800C5AE4 060020A6 */  sh         $zero, 0x6($s1)
    /* B62E8 800C5AE8 8C0020AE */  sw         $zero, 0x8C($s1)
    /* B62EC 800C5AEC 900020AE */  sw         $zero, 0x90($s1)
    /* B62F0 800C5AF0 940020AE */  sw         $zero, 0x94($s1)
    /* B62F4 800C5AF4 980020AE */  sw         $zero, 0x98($s1)
    /* B62F8 800C5AF8 9C0020AE */  sw         $zero, 0x9C($s1)
    /* B62FC 800C5AFC 120020A2 */  sb         $zero, 0x12($s1)
    /* B6300 800C5B00 110020A2 */  sb         $zero, 0x11($s1)
    /* B6304 800C5B04 100020A2 */  sb         $zero, 0x10($s1)
    /* B6308 800C5B08 F00020A2 */  sb         $zero, 0xF0($s1)
    /* B630C 800C5B0C E00022A2 */  sb         $v0, 0xE0($s1)
    /* B6310 800C5B10 E10022A2 */  sb         $v0, 0xE1($s1)
    /* B6314 800C5B14 E20022A2 */  sb         $v0, 0xE2($s1)
    /* B6318 800C5B18 1380053C */  lui        $a1, %hi(GsIDMATRIX2)
    /* B631C 800C5B1C E014A524 */  addiu      $a1, $a1, %lo(GsIDMATRIX2)
    /* B6320 800C5B20 0000A28C */  lw         $v0, 0x0($a1)
    /* B6324 800C5B24 0400A38C */  lw         $v1, 0x4($a1)
    /* B6328 800C5B28 0800A48C */  lw         $a0, 0x8($a1)
    /* B632C 800C5B2C 680022AE */  sw         $v0, 0x68($s1)
    /* B6330 800C5B30 6C0023AE */  sw         $v1, 0x6C($s1)
    /* B6334 800C5B34 700024AE */  sw         $a0, 0x70($s1)
    /* B6338 800C5B38 0C00A28C */  lw         $v0, 0xC($a1)
    /* B633C 800C5B3C 1000A38C */  lw         $v1, 0x10($a1)
    /* B6340 800C5B40 1400A48C */  lw         $a0, 0x14($a1)
    /* B6344 800C5B44 740022AE */  sw         $v0, 0x74($s1)
    /* B6348 800C5B48 780023AE */  sw         $v1, 0x78($s1)
    /* B634C 800C5B4C 7C0024AE */  sw         $a0, 0x7C($s1)
    /* B6350 800C5B50 1800A28C */  lw         $v0, 0x18($a1)
    /* B6354 800C5B54 1C00A38C */  lw         $v1, 0x1C($a1)
    /* B6358 800C5B58 800022AE */  sw         $v0, 0x80($s1)
    /* B635C 800C5B5C 840023AE */  sw         $v1, 0x84($s1)
    /* B6360 800C5B60 21200000 */  addu       $a0, $zero, $zero
    /* B6364 800C5B64 18003026 */  addiu      $s0, $s1, 0x18
    /* B6368 800C5B68 498B030C */  jal        GsInitCoordinate2
    /* B636C 800C5B6C 21280002 */   addu      $a1, $s0, $zero
    /* B6370 800C5B70 2128E002 */  addu       $a1, $s7, $zero
    /* B6374 800C5B74 0000248E */  lw         $a0, 0x0($s1)
    /* B6378 800C5B78 1000A627 */  addiu      $a2, $sp, 0x10
    /* B637C 800C5B7C E858030C */  jal        EGSFrameGetPosition
    /* B6380 800C5B80 880030AE */   sw        $s0, 0x88($s1)
    /* B6384 800C5B84 1000A28F */  lw         $v0, 0x10($sp)
    /* B6388 800C5B88 0000438E */  lw         $v1, 0x0($s2)
    /* B638C 800C5B8C 00000000 */  nop
    /* B6390 800C5B90 21104300 */  addu       $v0, $v0, $v1
    /* B6394 800C5B94 1000A2AF */  sw         $v0, 0x10($sp)
    /* B6398 800C5B98 1400A28F */  lw         $v0, 0x14($sp)
    /* B639C 800C5B9C 0400438E */  lw         $v1, 0x4($s2)
    /* B63A0 800C5BA0 00000000 */  nop
    /* B63A4 800C5BA4 21104300 */  addu       $v0, $v0, $v1
    /* B63A8 800C5BA8 1400A2AF */  sw         $v0, 0x14($sp)
    /* B63AC 800C5BAC 1800A28F */  lw         $v0, 0x18($sp)
    /* B63B0 800C5BB0 0800438E */  lw         $v1, 0x8($s2)
    /* B63B4 800C5BB4 2128E002 */  addu       $a1, $s7, $zero
    /* B63B8 800C5BB8 21104300 */  addu       $v0, $v0, $v1
    /* B63BC 800C5BBC 1800A2AF */  sw         $v0, 0x18($sp)
    /* B63C0 800C5BC0 0000248E */  lw         $a0, 0x0($s1)
    /* B63C4 800C5BC4 3359030C */  jal        EGSFrameSetPosition
    /* B63C8 800C5BC8 1000A627 */   addiu     $a2, $sp, 0x10
    /* B63CC 800C5BCC 21100000 */  addu       $v0, $zero, $zero
    /* B63D0 800C5BD0 0000D1AF */  sw         $s1, 0x0($fp)
  .L800C5BD4:
    /* B63D4 800C5BD4 4400BF8F */  lw         $ra, 0x44($sp)
    /* B63D8 800C5BD8 4000BE8F */  lw         $fp, 0x40($sp)
    /* B63DC 800C5BDC 3C00B78F */  lw         $s7, 0x3C($sp)
    /* B63E0 800C5BE0 3800B68F */  lw         $s6, 0x38($sp)
    /* B63E4 800C5BE4 3400B58F */  lw         $s5, 0x34($sp)
    /* B63E8 800C5BE8 3000B48F */  lw         $s4, 0x30($sp)
    /* B63EC 800C5BEC 2C00B38F */  lw         $s3, 0x2C($sp)
    /* B63F0 800C5BF0 2800B28F */  lw         $s2, 0x28($sp)
    /* B63F4 800C5BF4 2400B18F */  lw         $s1, 0x24($sp)
    /* B63F8 800C5BF8 2000B08F */  lw         $s0, 0x20($sp)
    /* B63FC 800C5BFC 4800BD27 */  addiu      $sp, $sp, 0x48
    /* B6400 800C5C00 0800E003 */  jr         $ra
    /* B6404 800C5C04 00000000 */   nop
endlabel EGSCameraCreate
.endif
