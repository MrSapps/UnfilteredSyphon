# split_parts
.if INC_PART == 1
.endif
.if INC_PART == 2
nonmatching InterfaceMetersUpdate, 0x758

glabel InterfaceMetersUpdate
    /* 2E93C 8003E13C AC02828F */  lw         $v0, %gp_rel(mRequestedMode)($gp)
    /* 2E940 8003E140 C0FFBD27 */  addiu      $sp, $sp, -0x40
    /* 2E944 8003E144 0180013C */  lui        $at, %hi(mModeKeepsCursor)
    /* 2E948 8003E148 21082200 */  addu       $at, $at, $v0
    /* 2E94C 8003E14C 101C2290 */  lbu        $v0, %lo(mModeKeepsCursor)($at)
    /* 2E950 8003E150 21280000 */  addu       $a1, $zero, $zero
    /* 2E954 8003E154 3C00BFAF */  sw         $ra, 0x3C($sp)
    /* 2E958 8003E158 3800B4AF */  sw         $s4, 0x38($sp)
    /* 2E95C 8003E15C 3400B3AF */  sw         $s3, 0x34($sp)
    /* 2E960 8003E160 3000B2AF */  sw         $s2, 0x30($sp)
    /* 2E964 8003E164 2C00B1AF */  sw         $s1, 0x2C($sp)
    /* 2E968 8003E168 52004014 */  bnez       $v0, .L8003E2B4
    /* 2E96C 8003E16C 2800B0AF */   sw        $s0, 0x28($sp)
    /* 2E970 8003E170 1180023C */  lui        $v0, %hi(gObjPlayer)
    /* 2E974 8003E174 9404428C */  lw         $v0, %lo(gObjPlayer)($v0)
    /* 2E978 8003E178 00000000 */  nop
    /* 2E97C 8003E17C 1800468C */  lw         $a2, 0x18($v0)
    /* 2E980 8003E180 AA2A033C */  lui        $v1, (0x2AAAAAAB >> 16)
    /* 2E984 8003E184 0600C494 */  lhu        $a0, 0x6($a2)
    /* 2E988 8003E188 ABAA6334 */  ori        $v1, $v1, (0x2AAAAAAB & 0xFFFF)
    /* 2E98C 8003E18C 00240400 */  sll        $a0, $a0, 16
    /* 2E990 8003E190 03140400 */  sra        $v0, $a0, 16
    /* 2E994 8003E194 18004300 */  mult       $v0, $v1
    /* 2E998 8003E198 5555053C */  lui        $a1, (0x55555556 >> 16)
    /* 2E99C 8003E19C 5655A534 */  ori        $a1, $a1, (0x55555556 & 0xFFFF)
    /* 2E9A0 8003E1A0 0800C394 */  lhu        $v1, 0x8($a2)
    /* 2E9A4 8003E1A4 10380000 */  mfhi       $a3
    /* 2E9A8 8003E1A8 001C0300 */  sll        $v1, $v1, 16
    /* 2E9AC 8003E1AC 03140300 */  sra        $v0, $v1, 16
    /* 2E9B0 8003E1B0 18004500 */  mult       $v0, $a1
    /* 2E9B4 8003E1B4 C3270400 */  sra        $a0, $a0, 31
    /* 2E9B8 8003E1B8 C31F0300 */  sra        $v1, $v1, 31
    /* 2E9BC 8003E1BC 43100700 */  sra        $v0, $a3, 1
    /* 2E9C0 8003E1C0 23904400 */  subu       $s2, $v0, $a0
    /* 2E9C4 8003E1C4 10400000 */  mfhi       $t0
    /* 2E9C8 8003E1C8 2B004016 */  bnez       $s2, .L8003E278
    /* 2E9CC 8003E1CC 23880301 */   subu      $s1, $t0, $v1
    /* 2E9D0 8003E1D0 1180043C */  lui        $a0, %hi(gSystemTick)
    /* 2E9D4 8003E1D4 E402848C */  lw         $a0, %lo(gSystemTick)($a0)
    /* 2E9D8 8003E1D8 FF000224 */  addiu      $v0, $zero, 0xFF
    /* 2E9DC 8003E1DC 1000A2AF */  sw         $v0, 0x10($sp)
    /* 2E9E0 8003E1E0 1400A0AF */  sw         $zero, 0x14($sp)
    /* 2E9E4 8003E1E4 3190030C */  jal        rcos
    /* 2E9E8 8003E1E8 00220400 */   sll       $a0, $a0, 8
    /* 2E9EC 8003E1EC 00104224 */  addiu      $v0, $v0, 0x1000
    /* 2E9F0 8003E1F0 43390200 */  sra        $a3, $v0, 5
    /* 2E9F4 8003E1F4 00010224 */  addiu      $v0, $zero, 0x100
    /* 2E9F8 8003E1F8 23484700 */  subu       $t1, $v0, $a3
    /* 2E9FC 8003E1FC 2000A227 */  addiu      $v0, $sp, 0x20
    /* 2EA00 8003E200 21184000 */  addu       $v1, $v0, $zero
    /* 2EA04 8003E204 1400A627 */  addiu      $a2, $sp, 0x14
    /* 2EA08 8003E208 1000A527 */  addiu      $a1, $sp, 0x10
    /* 2EA0C 8003E20C 2300A827 */  addiu      $t0, $sp, 0x23
    /* 2EA10 8003E210 2300A0A3 */  sb         $zero, 0x23($sp)
  .L8003E214:
    /* 2EA14 8003E214 0000A290 */  lbu        $v0, 0x0($a1)
    /* 2EA18 8003E218 00000000 */  nop
    /* 2EA1C 8003E21C 1800E200 */  mult       $a3, $v0
    /* 2EA20 8003E220 12200000 */  mflo       $a0
    /* 2EA24 8003E224 0000C290 */  lbu        $v0, 0x0($a2)
    /* 2EA28 8003E228 00000000 */  nop
    /* 2EA2C 8003E22C 18002201 */  mult       $t1, $v0
    /* 2EA30 8003E230 0100A524 */  addiu      $a1, $a1, 0x1
    /* 2EA34 8003E234 12580000 */  mflo       $t3
    /* 2EA38 8003E238 21108B00 */  addu       $v0, $a0, $t3
    /* 2EA3C 8003E23C 03120200 */  sra        $v0, $v0, 8
    /* 2EA40 8003E240 000062A0 */  sb         $v0, 0x0($v1)
    /* 2EA44 8003E244 01006324 */  addiu      $v1, $v1, 0x1
    /* 2EA48 8003E248 2A106800 */  slt        $v0, $v1, $t0
    /* 2EA4C 8003E24C F1FF4014 */  bnez       $v0, .L8003E214
    /* 2EA50 8003E250 0100C624 */   addiu     $a2, $a2, 0x1
    /* 2EA54 8003E254 0028033C */  lui        $v1, (0x28000000 >> 16)
    /* 2EA58 8003E258 2000A28F */  lw         $v0, 0x20($sp)
    /* 2EA5C 8003E25C 1180053C */  lui        $a1, %hi(gHealthMsg)
    /* 2EA60 8003E260 D0FBA58C */  lw         $a1, %lo(gHealthMsg)($a1)
    /* 2EA64 8003E264 25104300 */  or         $v0, $v0, $v1
    /* 2EA68 8003E268 1180013C */  lui        $at, %hi(mMeters + 0x30)
    /* 2EA6C 8003E26C FC7522AC */  sw         $v0, %lo(mMeters + 0x30)($at)
    /* 2EA70 8003E270 AFF80008 */  j          .L8003E2BC
    /* 2EA74 8003E274 00000000 */   nop
  .L8003E278:
    /* 2EA78 8003E278 0180023C */  lui        $v0, %hi(mMeterColors + 0x4)
    /* 2EA7C 8003E27C D41B428C */  lw         $v0, %lo(mMeterColors + 0x4)($v0)
    /* 2EA80 8003E280 0028033C */  lui        $v1, (0x28000000 >> 16)
    /* 2EA84 8003E284 25104300 */  or         $v0, $v0, $v1
    /* 2EA88 8003E288 1180013C */  lui        $at, %hi(mMeters + 0x30)
    /* 2EA8C 8003E28C FC7522AC */  sw         $v0, %lo(mMeters + 0x30)($at)
    /* 2EA90 8003E290 1180023C */  lui        $v0, %hi(mMeters + 0x33)
    /* 2EA94 8003E294 FF754290 */  lbu        $v0, %lo(mMeters + 0x33)($v0)
    /* 2EA98 8003E298 1180053C */  lui        $a1, %hi(gArmorMsg)
    /* 2EA9C 8003E29C DCFBA58C */  lw         $a1, %lo(gArmorMsg)($a1)
    /* 2EAA0 8003E2A0 02004234 */  ori        $v0, $v0, 0x2
    /* 2EAA4 8003E2A4 1180013C */  lui        $at, %hi(mMeters + 0x33)
    /* 2EAA8 8003E2A8 FF7522A0 */  sb         $v0, %lo(mMeters + 0x33)($at)
    /* 2EAAC 8003E2AC AFF80008 */  j          .L8003E2BC
    /* 2EAB0 8003E2B0 00000000 */   nop
  .L8003E2B4:
    /* 2EAB4 8003E2B4 21880000 */  addu       $s1, $zero, $zero
    /* 2EAB8 8003E2B8 21900000 */  addu       $s2, $zero, $zero
  .L8003E2BC:
    /* 2EABC 8003E2BC 1180023C */  lui        $v0, %hi(mMeters + 0x14)
    /* 2EAC0 8003E2C0 E0754284 */  lh         $v0, %lo(mMeters + 0x14)($v0)
    /* 2EAC4 8003E2C4 1180033C */  lui        $v1, %hi(mMeters + 0x10)
    /* 2EAC8 8003E2C8 DC756384 */  lh         $v1, %lo(mMeters + 0x10)($v1)
    /* 2EACC 8003E2CC 1180043C */  lui        $a0, %hi(mMeters + 0x38)
    /* 2EAD0 8003E2D0 04768484 */  lh         $a0, %lo(mMeters + 0x38)($a0)
    /* 2EAD4 8003E2D4 23984300 */  subu       $s3, $v0, $v1
    /* 2EAD8 8003E2D8 2800A010 */  beqz       $a1, .L8003E37C
    /* 2EADC 8003E2DC 23A08300 */   subu      $s4, $a0, $v1
    /* 2EAE0 8003E2E0 80029097 */  lhu        $s0, %gp_rel(mHealthString)($gp)
    /* 2EAE4 8003E2E4 FFFF0234 */  ori        $v0, $zero, 0xFFFF
    /* 2EAE8 8003E2E8 12000212 */  beq        $s0, $v0, .L8003E334
    /* 2EAEC 8003E2EC 00000000 */   nop
    /* 2EAF0 8003E2F0 0700601A */  blez       $s3, .L8003E310
    /* 2EAF4 8003E2F4 00000000 */   nop
    /* 2EAF8 8003E2F8 05004016 */  bnez       $s2, .L8003E310
    /* 2EAFC 8003E2FC 00000000 */   nop
    /* 2EB00 8003E300 0617020C */  jal        TextReplaceString
    /* 2EB04 8003E304 21200002 */   addu      $a0, $s0, $zero
    /* 2EB08 8003E308 E6F80008 */  j          .L8003E398
    /* 2EB0C 8003E30C 00000000 */   nop
  .L8003E310:
    /* 2EB10 8003E310 23006016 */  bnez       $s3, .L8003E3A0
    /* 2EB14 8003E314 21200000 */   addu      $a0, $zero, $zero
    /* 2EB18 8003E318 2100401A */  blez       $s2, .L8003E3A0
    /* 2EB1C 8003E31C 00000000 */   nop
    /* 2EB20 8003E320 80028497 */  lhu        $a0, %gp_rel(mHealthString)($gp)
    /* 2EB24 8003E324 0617020C */  jal        TextReplaceString
    /* 2EB28 8003E328 00000000 */   nop
    /* 2EB2C 8003E32C E6F80008 */  j          .L8003E398
    /* 2EB30 8003E330 00000000 */   nop
  .L8003E334:
    /* 2EB34 8003E334 1900201A */  blez       $s1, .L8003E39C
    /* 2EB38 8003E338 2120A000 */   addu      $a0, $a1, $zero
    /* 2EB3C 8003E33C 1180053C */  lui        $a1, %hi(mMeterTextSprites)
    /* 2EB40 8003E340 5C76A524 */  addiu      $a1, $a1, %lo(mMeterTextSprites)
    /* 2EB44 8003E344 54FF0624 */  addiu      $a2, $zero, -0xAC
    /* 2EB48 8003E348 5313020C */  jal        TextAddPersistentString
    /* 2EB4C 8003E34C 9AFF0724 */   addiu     $a3, $zero, -0x66
    /* 2EB50 8003E350 800282A7 */  sh         $v0, %gp_rel(mHealthString)($gp)
    /* 2EB54 8003E354 FFFF4430 */  andi       $a0, $v0, 0xFFFF
    /* 2EB58 8003E358 10009010 */  beq        $a0, $s0, .L8003E39C
    /* 2EB5C 8003E35C 00000000 */   nop
    /* 2EB60 8003E360 B0028593 */  lbu        $a1, %gp_rel(mTextColorR)($gp)
    /* 2EB64 8003E364 B1028693 */  lbu        $a2, %gp_rel(mTextColorG)($gp)
    /* 2EB68 8003E368 B2028793 */  lbu        $a3, %gp_rel(mTextColorB)($gp)
    /* 2EB6C 8003E36C EF16020C */  jal        TextSetStringIntensity
    /* 2EB70 8003E370 00000000 */   nop
    /* 2EB74 8003E374 E8F80008 */  j          .L8003E3A0
    /* 2EB78 8003E378 21200000 */   addu      $a0, $zero, $zero
  .L8003E37C:
    /* 2EB7C 8003E37C 80028497 */  lhu        $a0, %gp_rel(mHealthString)($gp)
    /* 2EB80 8003E380 FFFF0234 */  ori        $v0, $zero, 0xFFFF
    /* 2EB84 8003E384 05008210 */  beq        $a0, $v0, .L8003E39C
    /* 2EB88 8003E388 00000000 */   nop
    /* 2EB8C 8003E38C F413020C */  jal        TextRemoveString
    /* 2EB90 8003E390 00000000 */   nop
    /* 2EB94 8003E394 FFFF0234 */  ori        $v0, $zero, 0xFFFF
  .L8003E398:
    /* 2EB98 8003E398 800282A7 */  sh         $v0, %gp_rel(mHealthString)($gp)
  .L8003E39C:
    /* 2EB9C 8003E39C 21200000 */  addu       $a0, $zero, $zero
  .L8003E3A0:
    /* 2EBA0 8003E3A0 DDF7000C */  jal        InterfaceMeterBracketResize
    /* 2EBA4 8003E3A4 2A281100 */   slt       $a1, $zero, $s1
    /* 2EBA8 8003E3A8 1C005312 */  beq        $s2, $s3, .L8003E41C
    /* 2EBAC 8003E3AC FBFF6226 */   addiu     $v0, $s3, -0x5
    /* 2EBB0 8003E3B0 21184000 */  addu       $v1, $v0, $zero
    /* 2EBB4 8003E3B4 2A104302 */  slt        $v0, $s2, $v1
    /* 2EBB8 8003E3B8 02004014 */  bnez       $v0, .L8003E3C4
    /* 2EBBC 8003E3BC 05006426 */   addiu     $a0, $s3, 0x5
    /* 2EBC0 8003E3C0 21184002 */  addu       $v1, $s2, $zero
  .L8003E3C4:
    /* 2EBC4 8003E3C4 2A108300 */  slt        $v0, $a0, $v1
    /* 2EBC8 8003E3C8 02004010 */  beqz       $v0, .L8003E3D4
    /* 2EBCC 8003E3CC 00000000 */   nop
    /* 2EBD0 8003E3D0 21188000 */  addu       $v1, $a0, $zero
  .L8003E3D4:
    /* 2EBD4 8003E3D4 1180053C */  lui        $a1, %hi(mMeters + 0x10)
    /* 2EBD8 8003E3D8 DC75A524 */  addiu      $a1, $a1, %lo(mMeters + 0x10)
    /* 2EBDC 8003E3DC 0400A624 */  addiu      $a2, $a1, 0x4
    /* 2EBE0 8003E3E0 2400A424 */  addiu      $a0, $a1, 0x24
    /* 2EBE4 8003E3E4 21386000 */  addu       $a3, $v1, $zero
    /* 2EBE8 8003E3E8 0000A294 */  lhu        $v0, 0x0($a1)
    /* 2EBEC 8003E3EC 0800A394 */  lhu        $v1, 0x8($a1)
    /* 2EBF0 8003E3F0 21104700 */  addu       $v0, $v0, $a3
    /* 2EBF4 8003E3F4 21186700 */  addu       $v1, $v1, $a3
    /* 2EBF8 8003E3F8 2400A2A4 */  sh         $v0, 0x24($a1)
    /* 2EBFC 8003E3FC 0400A2A4 */  sh         $v0, 0x4($a1)
    /* 2EC00 8003E400 2A102702 */  slt        $v0, $s1, $a3
    /* 2EC04 8003E404 080083A4 */  sh         $v1, 0x8($a0)
    /* 2EC08 8003E408 02004014 */  bnez       $v0, .L8003E414
    /* 2EC0C 8003E40C 0800C3A4 */   sh        $v1, 0x8($a2)
    /* 2EC10 8003E410 21382002 */  addu       $a3, $s1, $zero
  .L8003E414:
    /* 2EC14 8003E414 0DF90008 */  j          .L8003E434
    /* 2EC18 8003E418 2188E000 */   addu      $s1, $a3, $zero
  .L8003E41C:
    /* 2EC1C 8003E41C 21184002 */  addu       $v1, $s2, $zero
    /* 2EC20 8003E420 2A102302 */  slt        $v0, $s1, $v1
    /* 2EC24 8003E424 02004014 */  bnez       $v0, .L8003E430
    /* 2EC28 8003E428 00000000 */   nop
    /* 2EC2C 8003E42C 21182002 */  addu       $v1, $s1, $zero
  .L8003E430:
    /* 2EC30 8003E430 21886000 */  addu       $s1, $v1, $zero
  .L8003E434:
    /* 2EC34 8003E434 15003412 */  beq        $s1, $s4, .L8003E48C
    /* 2EC38 8003E438 FBFF8226 */   addiu     $v0, $s4, -0x5
    /* 2EC3C 8003E43C 21184000 */  addu       $v1, $v0, $zero
    /* 2EC40 8003E440 2A102302 */  slt        $v0, $s1, $v1
    /* 2EC44 8003E444 02004014 */  bnez       $v0, .L8003E450
    /* 2EC48 8003E448 00000000 */   nop
    /* 2EC4C 8003E44C 21182002 */  addu       $v1, $s1, $zero
  .L8003E450:
    /* 2EC50 8003E450 21886000 */  addu       $s1, $v1, $zero
    /* 2EC54 8003E454 05008426 */  addiu      $a0, $s4, 0x5
    /* 2EC58 8003E458 2A109100 */  slt        $v0, $a0, $s1
    /* 2EC5C 8003E45C 02004010 */  beqz       $v0, .L8003E468
    /* 2EC60 8003E460 00000000 */   nop
    /* 2EC64 8003E464 21888000 */  addu       $s1, $a0, $zero
  .L8003E468:
    /* 2EC68 8003E468 1180053C */  lui        $a1, %hi(mMeters + 0x10)
    /* 2EC6C 8003E46C DC75A524 */  addiu      $a1, $a1, %lo(mMeters + 0x10)
    /* 2EC70 8003E470 2800A624 */  addiu      $a2, $a1, 0x28
    /* 2EC74 8003E474 0000A294 */  lhu        $v0, 0x0($a1)
    /* 2EC78 8003E478 0800A394 */  lhu        $v1, 0x8($a1)
    /* 2EC7C 8003E47C 21105100 */  addu       $v0, $v0, $s1
    /* 2EC80 8003E480 21187100 */  addu       $v1, $v1, $s1
    /* 2EC84 8003E484 2800A2A4 */  sh         $v0, 0x28($a1)
    /* 2EC88 8003E488 0800C3A4 */  sh         $v1, 0x8($a2)
  .L8003E48C:
    /* 2EC8C 8003E48C AC02828F */  lw         $v0, %gp_rel(mRequestedMode)($gp)
    /* 2EC90 8003E490 0180013C */  lui        $at, %hi(mModeKeepsCursor)
    /* 2EC94 8003E494 21082200 */  addu       $at, $at, $v0
    /* 2EC98 8003E498 101C2290 */  lbu        $v0, %lo(mModeKeepsCursor)($at)
    /* 2EC9C 8003E49C 00000000 */  nop
    /* 2ECA0 8003E4A0 18004014 */  bnez       $v0, .L8003E504
    /* 2ECA4 8003E4A4 FFFF1024 */   addiu     $s0, $zero, -0x1
    /* 2ECA8 8003E4A8 1180023C */  lui        $v0, %hi(gObjPlayer)
    /* 2ECAC 8003E4AC 9404428C */  lw         $v0, %lo(gObjPlayer)($v0)
    /* 2ECB0 8003E4B0 00000000 */  nop
    /* 2ECB4 8003E4B4 1400458C */  lw         $a1, 0x14($v0)
    /* 2ECB8 8003E4B8 00000000 */  nop
    /* 2ECBC 8003E4BC 0000A284 */  lh         $v0, 0x0($a1)
    /* 2ECC0 8003E4C0 00000000 */  nop
    /* 2ECC4 8003E4C4 10004004 */  bltz       $v0, .L8003E508
    /* 2ECC8 8003E4C8 0028033C */   lui       $v1, (0x28000000 >> 16)
    /* 2ECCC 8003E4CC 1180023C */  lui        $v0, %hi(gTargetModeFlag)
    /* 2ECD0 8003E4D0 84044290 */  lbu        $v0, %lo(gTargetModeFlag)($v0)
    /* 2ECD4 8003E4D4 00000000 */  nop
    /* 2ECD8 8003E4D8 0B004010 */  beqz       $v0, .L8003E508
    /* 2ECDC 8003E4DC 00000000 */   nop
    /* 2ECE0 8003E4E0 5800B084 */  lh         $s0, 0x58($a1)
    /* 2ECE4 8003E4E4 00000000 */  nop
    /* 2ECE8 8003E4E8 6500022A */  slti       $v0, $s0, 0x65
    /* 2ECEC 8003E4EC 03004014 */  bnez       $v0, .L8003E4FC
    /* 2ECF0 8003E4F0 C2171000 */   srl       $v0, $s0, 31
    /* 2ECF4 8003E4F4 64001024 */  addiu      $s0, $zero, 0x64
    /* 2ECF8 8003E4F8 C2171000 */  srl        $v0, $s0, 31
  .L8003E4FC:
    /* 2ECFC 8003E4FC 21100202 */  addu       $v0, $s0, $v0
    /* 2ED00 8003E500 43800200 */  sra        $s0, $v0, 1
  .L8003E504:
    /* 2ED04 8003E504 0028033C */  lui        $v1, (0x28000000 >> 16)
  .L8003E508:
    /* 2ED08 8003E508 0180023C */  lui        $v0, %hi(mMeterColors + 0x8)
    /* 2ED0C 8003E50C D81B428C */  lw         $v0, %lo(mMeterColors + 0x8)($v0)
    /* 2ED10 8003E510 1180043C */  lui        $a0, %hi(mMeters + 0x5C)
    /* 2ED14 8003E514 28768484 */  lh         $a0, %lo(mMeters + 0x5C)($a0)
    /* 2ED18 8003E518 82029197 */  lhu        $s1, %gp_rel(mTargetString)($gp)
    /* 2ED1C 8003E51C 25104300 */  or         $v0, $v0, $v1
    /* 2ED20 8003E520 1180013C */  lui        $at, %hi(mMeters + 0x54)
    /* 2ED24 8003E524 207622AC */  sw         $v0, %lo(mMeters + 0x54)($at)
    /* 2ED28 8003E528 1180023C */  lui        $v0, %hi(mMeters + 0x57)
    /* 2ED2C 8003E52C 23764290 */  lbu        $v0, %lo(mMeters + 0x57)($v0)
    /* 2ED30 8003E530 1180033C */  lui        $v1, %hi(mMeters + 0x58)
    /* 2ED34 8003E534 24766384 */  lh         $v1, %lo(mMeters + 0x58)($v1)
    /* 2ED38 8003E538 02004234 */  ori        $v0, $v0, 0x2
    /* 2ED3C 8003E53C 1180013C */  lui        $at, %hi(mMeters + 0x57)
    /* 2ED40 8003E540 237622A0 */  sb         $v0, %lo(mMeters + 0x57)($at)
    /* 2ED44 8003E544 FFFF0234 */  ori        $v0, $zero, 0xFFFF
    /* 2ED48 8003E548 14002216 */  bne        $s1, $v0, .L8003E59C
    /* 2ED4C 8003E54C 23908300 */   subu      $s2, $a0, $v1
    /* 2ED50 8003E550 18000006 */  bltz       $s0, .L8003E5B4
    /* 2ED54 8003E554 54FF0624 */   addiu     $a2, $zero, -0xAC
    /* 2ED58 8003E558 1180053C */  lui        $a1, %hi(mMeterTextSprites + 0x108)
    /* 2ED5C 8003E55C 6477A524 */  addiu      $a1, $a1, %lo(mMeterTextSprites + 0x108)
    /* 2ED60 8003E560 1180043C */  lui        $a0, %hi(gTargetMsg)
    /* 2ED64 8003E564 E8FB848C */  lw         $a0, %lo(gTargetMsg)($a0)
    /* 2ED68 8003E568 5313020C */  jal        TextAddPersistentString
    /* 2ED6C 8003E56C B8FF0724 */   addiu     $a3, $zero, -0x48
    /* 2ED70 8003E570 FFFF4430 */  andi       $a0, $v0, 0xFFFF
    /* 2ED74 8003E574 820282A7 */  sh         $v0, %gp_rel(mTargetString)($gp)
    /* 2ED78 8003E578 0E009110 */  beq        $a0, $s1, .L8003E5B4
    /* 2ED7C 8003E57C 00000000 */   nop
    /* 2ED80 8003E580 B0028593 */  lbu        $a1, %gp_rel(mTextColorR)($gp)
    /* 2ED84 8003E584 B1028693 */  lbu        $a2, %gp_rel(mTextColorG)($gp)
    /* 2ED88 8003E588 B2028793 */  lbu        $a3, %gp_rel(mTextColorB)($gp)
    /* 2ED8C 8003E58C EF16020C */  jal        TextSetStringIntensity
    /* 2ED90 8003E590 00000000 */   nop
    /* 2ED94 8003E594 6EF90008 */  j          .L8003E5B8
    /* 2ED98 8003E598 01000424 */   addiu     $a0, $zero, 0x1
  .L8003E59C:
    /* 2ED9C 8003E59C 06000106 */  bgez       $s0, .L8003E5B8
    /* 2EDA0 8003E5A0 01000424 */   addiu     $a0, $zero, 0x1
    /* 2EDA4 8003E5A4 F413020C */  jal        TextRemoveString
    /* 2EDA8 8003E5A8 21202002 */   addu      $a0, $s1, $zero
    /* 2EDAC 8003E5AC FFFF0234 */  ori        $v0, $zero, 0xFFFF
    /* 2EDB0 8003E5B0 820282A7 */  sh         $v0, %gp_rel(mTargetString)($gp)
  .L8003E5B4:
    /* 2EDB4 8003E5B4 01000424 */  addiu      $a0, $zero, 0x1
  .L8003E5B8:
    /* 2EDB8 8003E5B8 27281000 */  nor        $a1, $zero, $s0
    /* 2EDBC 8003E5BC DDF7000C */  jal        InterfaceMeterBracketResize
    /* 2EDC0 8003E5C0 2B280500 */   sltu      $a1, $zero, $a1
    /* 2EDC4 8003E5C4 02000106 */  bgez       $s0, .L8003E5D0
    /* 2EDC8 8003E5C8 00000000 */   nop
    /* 2EDCC 8003E5CC 21800000 */  addu       $s0, $zero, $zero
  .L8003E5D0:
    /* 2EDD0 8003E5D0 15001212 */  beq        $s0, $s2, .L8003E628
    /* 2EDD4 8003E5D4 FBFF4226 */   addiu     $v0, $s2, -0x5
    /* 2EDD8 8003E5D8 21184000 */  addu       $v1, $v0, $zero
    /* 2EDDC 8003E5DC 2A100302 */  slt        $v0, $s0, $v1
    /* 2EDE0 8003E5E0 02004014 */  bnez       $v0, .L8003E5EC
    /* 2EDE4 8003E5E4 00000000 */   nop
    /* 2EDE8 8003E5E8 21180002 */  addu       $v1, $s0, $zero
  .L8003E5EC:
    /* 2EDEC 8003E5EC 21806000 */  addu       $s0, $v1, $zero
    /* 2EDF0 8003E5F0 05004426 */  addiu      $a0, $s2, 0x5
    /* 2EDF4 8003E5F4 2A109000 */  slt        $v0, $a0, $s0
    /* 2EDF8 8003E5F8 02004010 */  beqz       $v0, .L8003E604
    /* 2EDFC 8003E5FC 00000000 */   nop
    /* 2EE00 8003E600 21808000 */  addu       $s0, $a0, $zero
  .L8003E604:
    /* 2EE04 8003E604 1180053C */  lui        $a1, %hi(mMeters + 0x58)
    /* 2EE08 8003E608 2476A524 */  addiu      $a1, $a1, %lo(mMeters + 0x58)
    /* 2EE0C 8003E60C 0400A624 */  addiu      $a2, $a1, 0x4
    /* 2EE10 8003E610 0000A294 */  lhu        $v0, 0x0($a1)
    /* 2EE14 8003E614 0800A394 */  lhu        $v1, 0x8($a1)
    /* 2EE18 8003E618 21105000 */  addu       $v0, $v0, $s0
    /* 2EE1C 8003E61C 21187000 */  addu       $v1, $v1, $s0
    /* 2EE20 8003E620 0400A2A4 */  sh         $v0, 0x4($a1)
    /* 2EE24 8003E624 0800C3A4 */  sh         $v1, 0x8($a2)
  .L8003E628:
    /* 2EE28 8003E628 AC02828F */  lw         $v0, %gp_rel(mRequestedMode)($gp)
    /* 2EE2C 8003E62C 0180013C */  lui        $at, %hi(mModeKeepsCursor)
    /* 2EE30 8003E630 21082200 */  addu       $at, $at, $v0
    /* 2EE34 8003E634 101C2290 */  lbu        $v0, %lo(mModeKeepsCursor)($at)
    /* 2EE38 8003E638 00000000 */  nop
    /* 2EE3C 8003E63C 18004014 */  bnez       $v0, .L8003E6A0
    /* 2EE40 8003E640 21800000 */   addu      $s0, $zero, $zero
    /* 2EE44 8003E644 040A838F */  lw         $v1, %gp_rel(mDanger)($gp)
    /* 2EE48 8003E648 00000000 */  nop
    /* 2EE4C 8003E64C 40100300 */  sll        $v0, $v1, 1
    /* 2EE50 8003E650 21104300 */  addu       $v0, $v0, $v1
    /* 2EE54 8003E654 C0100200 */  sll        $v0, $v0, 3
    /* 2EE58 8003E658 21104300 */  addu       $v0, $v0, $v1
    /* 2EE5C 8003E65C 40100200 */  sll        $v0, $v0, 1
    /* 2EE60 8003E660 04004004 */  bltz       $v0, .L8003E674
    /* 2EE64 8003E664 031B0200 */   sra       $v1, $v0, 12
    /* 2EE68 8003E668 32000224 */  addiu      $v0, $zero, 0x32
    /* 2EE6C 8003E66C A0F90008 */  j          .L8003E680
    /* 2EE70 8003E670 23804300 */   subu      $s0, $v0, $v1
  .L8003E674:
    /* 2EE74 8003E674 23100200 */  negu       $v0, $v0
    /* 2EE78 8003E678 03130200 */  sra        $v0, $v0, 12
    /* 2EE7C 8003E67C 32005024 */  addiu      $s0, $v0, 0x32
  .L8003E680:
    /* 2EE80 8003E680 0300022A */  slti       $v0, $s0, 0x3
    /* 2EE84 8003E684 05004014 */  bnez       $v0, .L8003E69C
    /* 2EE88 8003E688 3300022A */   slti      $v0, $s0, 0x33
    /* 2EE8C 8003E68C 05004014 */  bnez       $v0, .L8003E6A4
    /* 2EE90 8003E690 3100022A */   slti      $v0, $s0, 0x31
    /* 2EE94 8003E694 A8F90008 */  j          .L8003E6A0
    /* 2EE98 8003E698 32001024 */   addiu     $s0, $zero, 0x32
  .L8003E69C:
    /* 2EE9C 8003E69C 21800000 */  addu       $s0, $zero, $zero
  .L8003E6A0:
    /* 2EEA0 8003E6A0 3100022A */  slti       $v0, $s0, 0x31
  .L8003E6A4:
    /* 2EEA4 8003E6A4 29004014 */  bnez       $v0, .L8003E74C
    /* 2EEA8 8003E6A8 0028033C */   lui       $v1, (0x28000000 >> 16)
    /* 2EEAC 8003E6AC 1180043C */  lui        $a0, %hi(gSystemTick)
    /* 2EEB0 8003E6B0 E402848C */  lw         $a0, %lo(gSystemTick)($a0)
    /* 2EEB4 8003E6B4 FF000224 */  addiu      $v0, $zero, 0xFF
    /* 2EEB8 8003E6B8 1000A0AF */  sw         $zero, 0x10($sp)
    /* 2EEBC 8003E6BC 1400A2AF */  sw         $v0, 0x14($sp)
    /* 2EEC0 8003E6C0 3190030C */  jal        rcos
    /* 2EEC4 8003E6C4 00220400 */   sll       $a0, $a0, 8
    /* 2EEC8 8003E6C8 00104224 */  addiu      $v0, $v0, 0x1000
    /* 2EECC 8003E6CC 43390200 */  sra        $a3, $v0, 5
    /* 2EED0 8003E6D0 00010224 */  addiu      $v0, $zero, 0x100
    /* 2EED4 8003E6D4 23484700 */  subu       $t1, $v0, $a3
    /* 2EED8 8003E6D8 2000A227 */  addiu      $v0, $sp, 0x20
    /* 2EEDC 8003E6DC 21184000 */  addu       $v1, $v0, $zero
    /* 2EEE0 8003E6E0 1400A627 */  addiu      $a2, $sp, 0x14
    /* 2EEE4 8003E6E4 1000A527 */  addiu      $a1, $sp, 0x10
    /* 2EEE8 8003E6E8 2300A827 */  addiu      $t0, $sp, 0x23
    /* 2EEEC 8003E6EC 2300A0A3 */  sb         $zero, 0x23($sp)
  .L8003E6F0:
    /* 2EEF0 8003E6F0 0000A290 */  lbu        $v0, 0x0($a1)
    /* 2EEF4 8003E6F4 00000000 */  nop
    /* 2EEF8 8003E6F8 1800E200 */  mult       $a3, $v0
    /* 2EEFC 8003E6FC 12200000 */  mflo       $a0
    /* 2EF00 8003E700 0000C290 */  lbu        $v0, 0x0($a2)
    /* 2EF04 8003E704 00000000 */  nop
    /* 2EF08 8003E708 18002201 */  mult       $t1, $v0
    /* 2EF0C 8003E70C 0100A524 */  addiu      $a1, $a1, 0x1
    /* 2EF10 8003E710 12580000 */  mflo       $t3
    /* 2EF14 8003E714 21108B00 */  addu       $v0, $a0, $t3
    /* 2EF18 8003E718 03120200 */  sra        $v0, $v0, 8
    /* 2EF1C 8003E71C 000062A0 */  sb         $v0, 0x0($v1)
    /* 2EF20 8003E720 01006324 */  addiu      $v1, $v1, 0x1
    /* 2EF24 8003E724 2A106800 */  slt        $v0, $v1, $t0
    /* 2EF28 8003E728 F1FF4014 */  bnez       $v0, .L8003E6F0
    /* 2EF2C 8003E72C 0100C624 */   addiu     $a2, $a2, 0x1
    /* 2EF30 8003E730 2000A28F */  lw         $v0, 0x20($sp)
    /* 2EF34 8003E734 0028033C */  lui        $v1, (0x28000000 >> 16)
    /* 2EF38 8003E738 25104300 */  or         $v0, $v0, $v1
    /* 2EF3C 8003E73C 1180013C */  lui        $at, %hi(mMeters + 0x78)
    /* 2EF40 8003E740 447622AC */  sw         $v0, %lo(mMeters + 0x78)($at)
    /* 2EF44 8003E744 DFF90008 */  j          .L8003E77C
    /* 2EF48 8003E748 00000000 */   nop
  .L8003E74C:
    /* 2EF4C 8003E74C 0180023C */  lui        $v0, %hi(mMeterColors + 0xC)
    /* 2EF50 8003E750 DC1B428C */  lw         $v0, %lo(mMeterColors + 0xC)($v0)
    /* 2EF54 8003E754 00000000 */  nop
    /* 2EF58 8003E758 25104300 */  or         $v0, $v0, $v1
    /* 2EF5C 8003E75C 1180013C */  lui        $at, %hi(mMeters + 0x78)
    /* 2EF60 8003E760 447622AC */  sw         $v0, %lo(mMeters + 0x78)($at)
    /* 2EF64 8003E764 1180023C */  lui        $v0, %hi(mMeters + 0x7B)
    /* 2EF68 8003E768 47764290 */  lbu        $v0, %lo(mMeters + 0x7B)($v0)
    /* 2EF6C 8003E76C 00000000 */  nop
    /* 2EF70 8003E770 02004234 */  ori        $v0, $v0, 0x2
    /* 2EF74 8003E774 1180013C */  lui        $at, %hi(mMeters + 0x7B)
    /* 2EF78 8003E778 477622A0 */  sb         $v0, %lo(mMeters + 0x7B)($at)
  .L8003E77C:
    /* 2EF7C 8003E77C 1180023C */  lui        $v0, %hi(mMeters + 0x80)
    /* 2EF80 8003E780 4C764284 */  lh         $v0, %lo(mMeters + 0x80)($v0)
    /* 2EF84 8003E784 1180033C */  lui        $v1, %hi(mMeters + 0x7C)
    /* 2EF88 8003E788 48766384 */  lh         $v1, %lo(mMeters + 0x7C)($v1)
    /* 2EF8C 8003E78C 84029197 */  lhu        $s1, %gp_rel(mDangerString)($gp)
    /* 2EF90 8003E790 23904300 */  subu       $s2, $v0, $v1
    /* 2EF94 8003E794 FFFF0234 */  ori        $v0, $zero, 0xFFFF
    /* 2EF98 8003E798 14002216 */  bne        $s1, $v0, .L8003E7EC
    /* 2EF9C 8003E79C 00000000 */   nop
    /* 2EFA0 8003E7A0 1800001A */  blez       $s0, .L8003E804
    /* 2EFA4 8003E7A4 54FF0624 */   addiu     $a2, $zero, -0xAC
    /* 2EFA8 8003E7A8 1180053C */  lui        $a1, %hi(mMeterTextSprites + 0x210)
    /* 2EFAC 8003E7AC 6C78A524 */  addiu      $a1, $a1, %lo(mMeterTextSprites + 0x210)
    /* 2EFB0 8003E7B0 1180043C */  lui        $a0, %hi(gDangerMsg)
    /* 2EFB4 8003E7B4 F4FB848C */  lw         $a0, %lo(gDangerMsg)($a0)
    /* 2EFB8 8003E7B8 5313020C */  jal        TextAddPersistentString
    /* 2EFBC 8003E7BC A9FF0724 */   addiu     $a3, $zero, -0x57
    /* 2EFC0 8003E7C0 FFFF4430 */  andi       $a0, $v0, 0xFFFF
    /* 2EFC4 8003E7C4 840282A7 */  sh         $v0, %gp_rel(mDangerString)($gp)
    /* 2EFC8 8003E7C8 0E009110 */  beq        $a0, $s1, .L8003E804
    /* 2EFCC 8003E7CC 00000000 */   nop
    /* 2EFD0 8003E7D0 B0028593 */  lbu        $a1, %gp_rel(mTextColorR)($gp)
    /* 2EFD4 8003E7D4 B1028693 */  lbu        $a2, %gp_rel(mTextColorG)($gp)
    /* 2EFD8 8003E7D8 B2028793 */  lbu        $a3, %gp_rel(mTextColorB)($gp)
    /* 2EFDC 8003E7DC EF16020C */  jal        TextSetStringIntensity
    /* 2EFE0 8003E7E0 00000000 */   nop
    /* 2EFE4 8003E7E4 02FA0008 */  j          .L8003E808
    /* 2EFE8 8003E7E8 02000424 */   addiu     $a0, $zero, 0x2
  .L8003E7EC:
    /* 2EFEC 8003E7EC 06000016 */  bnez       $s0, .L8003E808
    /* 2EFF0 8003E7F0 02000424 */   addiu     $a0, $zero, 0x2
    /* 2EFF4 8003E7F4 F413020C */  jal        TextRemoveString
    /* 2EFF8 8003E7F8 21202002 */   addu      $a0, $s1, $zero
    /* 2EFFC 8003E7FC FFFF0234 */  ori        $v0, $zero, 0xFFFF
    /* 2F000 8003E800 840282A7 */  sh         $v0, %gp_rel(mDangerString)($gp)
  .L8003E804:
    /* 2F004 8003E804 02000424 */  addiu      $a0, $zero, 0x2
  .L8003E808:
    /* 2F008 8003E808 DDF7000C */  jal        InterfaceMeterBracketResize
    /* 2F00C 8003E80C FF000532 */   andi      $a1, $s0, 0xFF
    /* 2F010 8003E810 15001212 */  beq        $s0, $s2, .L8003E868
    /* 2F014 8003E814 FBFF4226 */   addiu     $v0, $s2, -0x5
    /* 2F018 8003E818 21184000 */  addu       $v1, $v0, $zero
    /* 2F01C 8003E81C 2A100302 */  slt        $v0, $s0, $v1
    /* 2F020 8003E820 02004014 */  bnez       $v0, .L8003E82C
    /* 2F024 8003E824 00000000 */   nop
    /* 2F028 8003E828 21180002 */  addu       $v1, $s0, $zero
  .L8003E82C:
    /* 2F02C 8003E82C 21806000 */  addu       $s0, $v1, $zero
    /* 2F030 8003E830 05004326 */  addiu      $v1, $s2, 0x5
    /* 2F034 8003E834 2A107000 */  slt        $v0, $v1, $s0
    /* 2F038 8003E838 02004010 */  beqz       $v0, .L8003E844
    /* 2F03C 8003E83C 00000000 */   nop
    /* 2F040 8003E840 21806000 */  addu       $s0, $v1, $zero
  .L8003E844:
    /* 2F044 8003E844 1180053C */  lui        $a1, %hi(mMeters + 0x7C)
    /* 2F048 8003E848 4876A524 */  addiu      $a1, $a1, %lo(mMeters + 0x7C)
    /* 2F04C 8003E84C 0400A624 */  addiu      $a2, $a1, 0x4
    /* 2F050 8003E850 0000A294 */  lhu        $v0, 0x0($a1)
    /* 2F054 8003E854 0800A394 */  lhu        $v1, 0x8($a1)
    /* 2F058 8003E858 21105000 */  addu       $v0, $v0, $s0
    /* 2F05C 8003E85C 21187000 */  addu       $v1, $v1, $s0
    /* 2F060 8003E860 0400A2A4 */  sh         $v0, 0x4($a1)
    /* 2F064 8003E864 0800C3A4 */  sh         $v1, 0x8($a2)
  .L8003E868:
    /* 2F068 8003E868 00100224 */  addiu      $v0, $zero, 0x1000
    /* 2F06C 8003E86C 040A82AF */  sw         $v0, %gp_rel(mDanger)($gp)
    /* 2F070 8003E870 3C00BF8F */  lw         $ra, 0x3C($sp)
    /* 2F074 8003E874 3800B48F */  lw         $s4, 0x38($sp)
    /* 2F078 8003E878 3400B38F */  lw         $s3, 0x34($sp)
    /* 2F07C 8003E87C 3000B28F */  lw         $s2, 0x30($sp)
    /* 2F080 8003E880 2C00B18F */  lw         $s1, 0x2C($sp)
    /* 2F084 8003E884 2800B08F */  lw         $s0, 0x28($sp)
    /* 2F088 8003E888 4000BD27 */  addiu      $sp, $sp, 0x40
    /* 2F08C 8003E88C 0800E003 */  jr         $ra
    /* 2F090 8003E890 00000000 */   nop
endlabel InterfaceMetersUpdate
.endif
