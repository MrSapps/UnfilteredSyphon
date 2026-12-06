# split_parts
.if INC_PART == 1
.endif
.if INC_PART == 2
nonmatching InterfaceModeNightvisionAnimate, 0xD60

glabel InterfaceModeNightvisionAnimate
    /* 335A4 80042DA4 B0FFBD27 */  addiu      $sp, $sp, -0x50
    /* 335A8 80042DA8 2C00B1AF */  sw         $s1, 0x2C($sp)
    /* 335AC 80042DAC 21888000 */  addu       $s1, $a0, $zero
    /* 335B0 80042DB0 2E000424 */  addiu      $a0, $zero, 0x2E
    /* 335B4 80042DB4 4C00BFAF */  sw         $ra, 0x4C($sp)
    /* 335B8 80042DB8 4800BEAF */  sw         $fp, 0x48($sp)
    /* 335BC 80042DBC 4400B7AF */  sw         $s7, 0x44($sp)
    /* 335C0 80042DC0 4000B6AF */  sw         $s6, 0x40($sp)
    /* 335C4 80042DC4 3C00B5AF */  sw         $s5, 0x3C($sp)
    /* 335C8 80042DC8 3800B4AF */  sw         $s4, 0x38($sp)
    /* 335CC 80042DCC 3400B3AF */  sw         $s3, 0x34($sp)
    /* 335D0 80042DD0 3000B2AF */  sw         $s2, 0x30($sp)
    /* 335D4 80042DD4 8EE9000C */  jal        SpriteGet
    /* 335D8 80042DD8 2800B0AF */   sw        $s0, 0x28($sp)
    /* 335DC 80042DDC 1080033C */  lui        $v1, %hi(mModeStep + 0xC)
    /* 335E0 80042DE0 385F638C */  lw         $v1, %lo(mModeStep + 0xC)($v1)
    /* 335E4 80042DE4 00000000 */  nop
    /* 335E8 80042DE8 22006104 */  bgez       $v1, .L80042E74
    /* 335EC 80042DEC 21A84000 */   addu      $s5, $v0, $zero
    /* 335F0 80042DF0 B402828F */  lw         $v0, %gp_rel(mKeepView)($gp)
    /* 335F4 80042DF4 00000000 */  nop
    /* 335F8 80042DF8 AE004014 */  bnez       $v0, .L800430B4
    /* 335FC 80042DFC 21800000 */   addu      $s0, $zero, $zero
    /* 33600 80042E00 1280033C */  lui        $v1, %hi(mScopeArrows)
    /* 33604 80042E04 6C896324 */  addiu      $v1, $v1, %lo(mScopeArrows)
  .L80042E08:
    /* 33608 80042E08 0000628C */  lw         $v0, 0x0($v1)
    /* 3360C 80042E0C 00000000 */  nop
    /* 33610 80042E10 A8004014 */  bnez       $v0, .L800430B4
    /* 33614 80042E14 01001026 */   addiu     $s0, $s0, 0x1
    /* 33618 80042E18 0200022A */  slti       $v0, $s0, 0x2
    /* 3361C 80042E1C FAFF4014 */  bnez       $v0, .L80042E08
    /* 33620 80042E20 1C006324 */   addiu     $v1, $v1, 0x1C
    /* 33624 80042E24 21800000 */  addu       $s0, $zero, $zero
    /* 33628 80042E28 1280033C */  lui        $v1, %hi(mCursorLines)
    /* 3362C 80042E2C 64826324 */  addiu      $v1, $v1, %lo(mCursorLines)
  .L80042E30:
    /* 33630 80042E30 0000628C */  lw         $v0, 0x0($v1)
    /* 33634 80042E34 00000000 */  nop
    /* 33638 80042E38 9E004014 */  bnez       $v0, .L800430B4
    /* 3363C 80042E3C 01001026 */   addiu     $s0, $s0, 0x1
    /* 33640 80042E40 1200022A */  slti       $v0, $s0, 0x12
    /* 33644 80042E44 FAFF4014 */  bnez       $v0, .L80042E30
    /* 33648 80042E48 18006324 */   addiu     $v1, $v1, 0x18
    /* 3364C 80042E4C 21800000 */  addu       $s0, $zero, $zero
    /* 33650 80042E50 1280033C */  lui        $v1, %hi(mScopePolys)
    /* 33654 80042E54 C4856324 */  addiu      $v1, $v1, %lo(mScopePolys)
  .L80042E58:
    /* 33658 80042E58 0000628C */  lw         $v0, 0x0($v1)
    /* 3365C 80042E5C 00000000 */  nop
    /* 33660 80042E60 94004014 */  bnez       $v0, .L800430B4
    /* 33664 80042E64 01001026 */   addiu     $s0, $s0, 0x1
    /* 33668 80042E68 1000022A */  slti       $v0, $s0, 0x10
    /* 3366C 80042E6C FAFF4014 */  bnez       $v0, .L80042E58
    /* 33670 80042E70 24006324 */   addiu     $v1, $v1, 0x24
  .L80042E74:
    /* 33674 80042E74 FF003032 */  andi       $s0, $s1, 0xFF
    /* 33678 80042E78 21200002 */  addu       $a0, $s0, $zero
    /* 3367C 80042E7C 1080113C */  lui        $s1, %hi(mModeStep + 0xC)
    /* 33680 80042E80 385F3126 */  addiu      $s1, $s1, %lo(mModeStep + 0xC)
    /* 33684 80042E84 C203010C */  jal        InterfaceModeStep
    /* 33688 80042E88 21282002 */   addu      $a1, $s1, $zero
    /* 3368C 80042E8C FF004230 */  andi       $v0, $v0, 0xFF
    /* 33690 80042E90 72004010 */  beqz       $v0, .L8004305C
    /* 33694 80042E94 00000000 */   nop
    /* 33698 80042E98 0000348E */  lw         $s4, 0x0($s1)
    /* 3369C 80042E9C 00000000 */  nop
    /* 336A0 80042EA0 70008106 */  bgez       $s4, .L80043064
    /* 336A4 80042EA4 00000000 */   nop
    /* 336A8 80042EA8 70000016 */  bnez       $s0, .L8004306C
    /* 336AC 80042EAC 21800000 */   addu      $s0, $zero, $zero
    /* 336B0 80042EB0 21880000 */  addu       $s1, $zero, $zero
  .L80042EB4:
    /* 336B4 80042EB4 01001026 */  addiu      $s0, $s0, 0x1
    /* 336B8 80042EB8 B802858F */  lw         $a1, %gp_rel(mDirectionSpritesV)($gp)
    /* 336BC 80042EBC DC0C848F */  lw         $a0, %gp_rel(gInterfaceWindow)($gp)
    /* 336C0 80042EC0 B10A030C */  jal        EGSDisplayDeleteSprite
    /* 336C4 80042EC4 2128B100 */   addu      $a1, $a1, $s1
    /* 336C8 80042EC8 0500022A */  slti       $v0, $s0, 0x5
    /* 336CC 80042ECC F9FF4014 */  bnez       $v0, .L80042EB4
    /* 336D0 80042ED0 2C003126 */   addiu     $s1, $s1, 0x2C
    /* 336D4 80042ED4 21800000 */  addu       $s0, $zero, $zero
    /* 336D8 80042ED8 21880000 */  addu       $s1, $zero, $zero
  .L80042EDC:
    /* 336DC 80042EDC 01001026 */  addiu      $s0, $s0, 0x1
    /* 336E0 80042EE0 BC02858F */  lw         $a1, %gp_rel(mDirectionSpritesH)($gp)
    /* 336E4 80042EE4 DC0C848F */  lw         $a0, %gp_rel(gInterfaceWindow)($gp)
    /* 336E8 80042EE8 B10A030C */  jal        EGSDisplayDeleteSprite
    /* 336EC 80042EEC 2128B100 */   addu      $a1, $a1, $s1
    /* 336F0 80042EF0 0800022A */  slti       $v0, $s0, 0x8
    /* 336F4 80042EF4 F9FF4014 */  bnez       $v0, .L80042EDC
    /* 336F8 80042EF8 2C003126 */   addiu     $s1, $s1, 0x2C
    /* 336FC 80042EFC B802848F */  lw         $a0, %gp_rel(mDirectionSpritesV)($gp)
    /* 33700 80042F00 1280113C */  lui        $s1, %hi(mScopeArrows)
    /* 33704 80042F04 6C893126 */  addiu      $s1, $s1, %lo(mScopeArrows)
    /* 33708 80042F08 20EA000C */  jal        SpriteDisposeTemporary
    /* 3370C 80042F0C 21800000 */   addu      $s0, $zero, $zero
    /* 33710 80042F10 B80280AF */  sw         $zero, %gp_rel(mDirectionSpritesV)($gp)
  .L80042F14:
    /* 33714 80042F14 DC0C848F */  lw         $a0, %gp_rel(gInterfaceWindow)($gp)
    /* 33718 80042F18 21282002 */  addu       $a1, $s1, $zero
    /* 3371C 80042F1C 1C003126 */  addiu      $s1, $s1, 0x1C
    /* 33720 80042F20 D50A030C */  jal        EGSDisplayDeletePoly
    /* 33724 80042F24 01001026 */   addiu     $s0, $s0, 0x1
    /* 33728 80042F28 0200022A */  slti       $v0, $s0, 0x2
    /* 3372C 80042F2C F9FF4014 */  bnez       $v0, .L80042F14
    /* 33730 80042F30 00000000 */   nop
    /* 33734 80042F34 21800000 */  addu       $s0, $zero, $zero
    /* 33738 80042F38 1280113C */  lui        $s1, %hi(mCursorLines)
    /* 3373C 80042F3C 64823126 */  addiu      $s1, $s1, %lo(mCursorLines)
  .L80042F40:
    /* 33740 80042F40 DC0C848F */  lw         $a0, %gp_rel(gInterfaceWindow)($gp)
    /* 33744 80042F44 21282002 */  addu       $a1, $s1, $zero
    /* 33748 80042F48 18003126 */  addiu      $s1, $s1, 0x18
    /* 3374C 80042F4C D50A030C */  jal        EGSDisplayDeletePoly
    /* 33750 80042F50 01001026 */   addiu     $s0, $s0, 0x1
    /* 33754 80042F54 1200022A */  slti       $v0, $s0, 0x12
    /* 33758 80042F58 F9FF4014 */  bnez       $v0, .L80042F40
    /* 3375C 80042F5C 00000000 */   nop
    /* 33760 80042F60 21800000 */  addu       $s0, $zero, $zero
    /* 33764 80042F64 1280113C */  lui        $s1, %hi(mScopePolys)
    /* 33768 80042F68 C4853126 */  addiu      $s1, $s1, %lo(mScopePolys)
  .L80042F6C:
    /* 3376C 80042F6C DC0C848F */  lw         $a0, %gp_rel(gInterfaceWindow)($gp)
    /* 33770 80042F70 21282002 */  addu       $a1, $s1, $zero
    /* 33774 80042F74 24003126 */  addiu      $s1, $s1, 0x24
    /* 33778 80042F78 D50A030C */  jal        EGSDisplayDeletePoly
    /* 3377C 80042F7C 01001026 */   addiu     $s0, $s0, 0x1
    /* 33780 80042F80 1000022A */  slti       $v0, $s0, 0x10
    /* 33784 80042F84 F9FF4014 */  bnez       $v0, .L80042F6C
    /* 33788 80042F88 00000000 */   nop
    /* 3378C 80042F8C 21800000 */  addu       $s0, $zero, $zero
    /* 33790 80042F90 2188A002 */  addu       $s1, $s5, $zero
  .L80042F94:
    /* 33794 80042F94 DC0C848F */  lw         $a0, %gp_rel(gInterfaceWindow)($gp)
    /* 33798 80042F98 21282002 */  addu       $a1, $s1, $zero
    /* 3379C 80042F9C 2C003126 */  addiu      $s1, $s1, 0x2C
    /* 337A0 80042FA0 B10A030C */  jal        EGSDisplayDeleteSprite
    /* 337A4 80042FA4 01001026 */   addiu     $s0, $s0, 0x1
    /* 337A8 80042FA8 0500022A */  slti       $v0, $s0, 0x5
    /* 337AC 80042FAC F9FF4014 */  bnez       $v0, .L80042F94
    /* 337B0 80042FB0 00000000 */   nop
    /* 337B4 80042FB4 1180023C */  lui        $v0, %hi(gCamera)
    /* 337B8 80042FB8 10F7428C */  lw         $v0, %lo(gCamera)($v0)
    /* 337BC 80042FBC 19001024 */  addiu      $s0, $zero, 0x19
    /* 337C0 80042FC0 0000448C */  lw         $a0, 0x0($v0)
    /* 337C4 80042FC4 0728030C */  jal        EGSDisplayInfraredOff
    /* 337C8 80042FC8 80001124 */   addiu     $s1, $zero, 0x80
    /* 337CC 80042FCC F256000C */  jal        SysStatePush
    /* 337D0 80042FD0 06000424 */   addiu     $a0, $zero, 0x6
    /* 337D4 80042FD4 5000043C */  lui        $a0, (0x503028 >> 16)
    /* 337D8 80042FD8 28308434 */  ori        $a0, $a0, (0x503028 & 0xFFFF)
    /* 337DC 80042FDC E700053C */  lui        $a1, (0xE77E6B >> 16)
    /* 337E0 80042FE0 6B7EA534 */  ori        $a1, $a1, (0xE77E6B & 0xFFFF)
    /* 337E4 80042FE4 D000063C */  lui        $a2, (0xD0D0D0 >> 16)
    /* 337E8 80042FE8 3AF4000C */  jal        InterfaceSetViewColors
    /* 337EC 80042FEC D0D0C634 */   ori       $a2, $a2, (0xD0D0D0 & 0xFFFF)
    /* 337F0 80042FF0 05000224 */  addiu      $v0, $zero, 0x5
    /* 337F4 80042FF4 940282AF */  sw         $v0, %gp_rel(mCountdownColorState)($gp)
  .L80042FF8:
    /* 337F8 80042FF8 8EE9000C */  jal        SpriteGet
    /* 337FC 80042FFC 21200002 */   addu      $a0, $s0, $zero
    /* 33800 80043000 01001026 */  addiu      $s0, $s0, 0x1
    /* 33804 80043004 160051A0 */  sb         $s1, 0x16($v0)
    /* 33808 80043008 150051A0 */  sb         $s1, 0x15($v0)
    /* 3380C 8004300C 140051A0 */  sb         $s1, 0x14($v0)
    /* 33810 80043010 1C00022A */  slti       $v0, $s0, 0x1C
    /* 33814 80043014 F8FF4014 */  bnez       $v0, .L80042FF8
    /* 33818 80043018 E740053C */   lui       $a1, (0x40E77E6B >> 16)
    /* 3381C 8004301C 21800000 */  addu       $s0, $zero, $zero
    /* 33820 80043020 6B7EA534 */  ori        $a1, $a1, (0x40E77E6B & 0xFFFF)
    /* 33824 80043024 1180033C */  lui        $v1, %hi(mMeterBrackets + 0x8)
    /* 33828 80043028 A8796324 */  addiu      $v1, $v1, %lo(mMeterBrackets + 0x8)
    /* 3382C 8004302C 21200000 */  addu       $a0, $zero, $zero
  .L80043030:
    /* 33830 80043030 1180013C */  lui        $at, %hi(mMeterBrackets + 0xC)
    /* 33834 80043034 21082400 */  addu       $at, $at, $a0
    /* 33838 80043038 AC7925AC */  sw         $a1, %lo(mMeterBrackets + 0xC)($at)
    /* 3383C 8004303C 18008424 */  addiu      $a0, $a0, 0x18
    /* 33840 80043040 07006290 */  lbu        $v0, 0x7($v1)
    /* 33844 80043044 01001026 */  addiu      $s0, $s0, 0x1
    /* 33848 80043048 02004234 */  ori        $v0, $v0, 0x2
    /* 3384C 8004304C 070062A0 */  sb         $v0, 0x7($v1)
    /* 33850 80043050 0400022A */  slti       $v0, $s0, 0x4
    /* 33854 80043054 F6FF4014 */  bnez       $v0, .L80043030
    /* 33858 80043058 18006324 */   addiu     $v1, $v1, 0x18
  .L8004305C:
    /* 3385C 8004305C B40E0108 */  j          .L80043AD0
    /* 33860 80043060 21100000 */   addu      $v0, $zero, $zero
  .L80043064:
    /* 33864 80043064 1A010012 */  beqz       $s0, .L800434D0
    /* 33868 80043068 AA2A043C */   lui       $a0, (0x2AAAAAAB >> 16)
  .L8004306C:
    /* 3386C 8004306C 18018016 */  bnez       $s4, .L800434D0
    /* 33870 80043070 AA2A043C */   lui       $a0, (0x2AAAAAAB >> 16)
    /* 33874 80043074 AC02838F */  lw         $v1, %gp_rel(mRequestedMode)($gp)
    /* 33878 80043078 02000224 */  addiu      $v0, $zero, 0x2
    /* 3387C 8004307C 05006210 */  beq        $v1, $v0, .L80043094
    /* 33880 80043080 03000224 */   addiu     $v0, $zero, 0x3
    /* 33884 80043084 10006210 */  beq        $v1, $v0, .L800430C8
    /* 33888 80043088 C4FF1324 */   addiu     $s3, $zero, -0x3C
    /* 3388C 8004308C C40C0108 */  j          .L80043310
    /* 33890 80043090 21800000 */   addu      $s0, $zero, $zero
  .L80043094:
    /* 33894 80043094 9E028287 */  lh         $v0, %gp_rel(mSniperViewTop)($gp)
    /* 33898 80043098 A2028387 */  lh         $v1, %gp_rel(mSniperViewHeight)($gp)
    /* 3389C 8004309C 00000000 */  nop
    /* 338A0 800430A0 21104300 */  addu       $v0, $v0, $v1
    /* 338A4 800430A4 9C028387 */  lh         $v1, %gp_rel(mSniperViewMax)($gp)
    /* 338A8 800430A8 19005324 */  addiu      $s3, $v0, 0x19
    /* 338AC 800430AC 330C0108 */  j          .L800430CC
    /* 338B0 800430B0 E5FF7224 */   addiu     $s2, $v1, -0x1B
  .L800430B4:
    /* 338B4 800430B4 AC02828F */  lw         $v0, %gp_rel(mRequestedMode)($gp)
    /* 338B8 800430B8 00000000 */  nop
    /* 338BC 800430BC 03004238 */  xori       $v0, $v0, 0x3
    /* 338C0 800430C0 B40E0108 */  j          .L80043AD0
    /* 338C4 800430C4 0100422C */   sltiu     $v0, $v0, 0x1
  .L800430C8:
    /* 338C8 800430C8 96001224 */  addiu      $s2, $zero, 0x96
  .L800430CC:
    /* 338CC 800430CC DAE9000C */  jal        SpriteGetTemporary
    /* 338D0 800430D0 05000424 */   addiu     $a0, $zero, 0x5
    /* 338D4 800430D4 B80282AF */  sw         $v0, %gp_rel(mDirectionSpritesV)($gp)
    /* 338D8 800430D8 8EE9000C */  jal        SpriteGet
    /* 338DC 800430DC 35000424 */   addiu     $a0, $zero, 0x35
    /* 338E0 800430E0 21384000 */  addu       $a3, $v0, $zero
    /* 338E4 800430E4 B802888F */  lw         $t0, %gp_rel(mDirectionSpritesV)($gp)
    /* 338E8 800430E8 2000E924 */  addiu      $t1, $a3, 0x20
    /* 338EC 800430EC 21500001 */  addu       $t2, $t0, $zero
    /* 338F0 800430F0 B0000625 */  addiu      $a2, $t0, 0xB0
  .L800430F4:
    /* 338F4 800430F4 0000E28C */  lw         $v0, 0x0($a3)
    /* 338F8 800430F8 0400E38C */  lw         $v1, 0x4($a3)
    /* 338FC 800430FC 0800E48C */  lw         $a0, 0x8($a3)
    /* 33900 80043100 0C00E58C */  lw         $a1, 0xC($a3)
    /* 33904 80043104 0000C2AC */  sw         $v0, 0x0($a2)
    /* 33908 80043108 0400C3AC */  sw         $v1, 0x4($a2)
    /* 3390C 8004310C 0800C4AC */  sw         $a0, 0x8($a2)
    /* 33910 80043110 0C00C5AC */  sw         $a1, 0xC($a2)
    /* 33914 80043114 1000E724 */  addiu      $a3, $a3, 0x10
    /* 33918 80043118 F6FFE914 */  bne        $a3, $t1, .L800430F4
    /* 3391C 8004311C 1000C624 */   addiu     $a2, $a2, 0x10
    /* 33920 80043120 0000E28C */  lw         $v0, 0x0($a3)
    /* 33924 80043124 0400E38C */  lw         $v1, 0x4($a3)
    /* 33928 80043128 0800E48C */  lw         $a0, 0x8($a3)
    /* 3392C 8004312C 0000C2AC */  sw         $v0, 0x0($a2)
    /* 33930 80043130 0400C3AC */  sw         $v1, 0x4($a2)
    /* 33934 80043134 0800C4AC */  sw         $a0, 0x8($a2)
    /* 33938 80043138 21384001 */  addu       $a3, $t2, $zero
    /* 3393C 8004313C B0000625 */  addiu      $a2, $t0, 0xB0
    /* 33940 80043140 D0000825 */  addiu      $t0, $t0, 0xD0
  .L80043144:
    /* 33944 80043144 0000C28C */  lw         $v0, 0x0($a2)
    /* 33948 80043148 0400C38C */  lw         $v1, 0x4($a2)
    /* 3394C 8004314C 0800C48C */  lw         $a0, 0x8($a2)
    /* 33950 80043150 0C00C58C */  lw         $a1, 0xC($a2)
    /* 33954 80043154 0000E2AC */  sw         $v0, 0x0($a3)
    /* 33958 80043158 0400E3AC */  sw         $v1, 0x4($a3)
    /* 3395C 8004315C 0800E4AC */  sw         $a0, 0x8($a3)
    /* 33960 80043160 0C00E5AC */  sw         $a1, 0xC($a3)
    /* 33964 80043164 1000C624 */  addiu      $a2, $a2, 0x10
    /* 33968 80043168 F6FFC814 */  bne        $a2, $t0, .L80043144
    /* 3396C 8004316C 1000E724 */   addiu     $a3, $a3, 0x10
    /* 33970 80043170 0000C28C */  lw         $v0, 0x0($a2)
    /* 33974 80043174 0400C38C */  lw         $v1, 0x4($a2)
    /* 33978 80043178 0800C48C */  lw         $a0, 0x8($a2)
    /* 3397C 8004317C 0000E2AC */  sw         $v0, 0x0($a3)
    /* 33980 80043180 0400E3AC */  sw         $v1, 0x4($a3)
    /* 33984 80043184 0800E4AC */  sw         $a0, 0x8($a3)
    /* 33988 80043188 8EE9000C */  jal        SpriteGet
    /* 3398C 8004318C 34000424 */   addiu     $a0, $zero, 0x34
    /* 33990 80043190 21384000 */  addu       $a3, $v0, $zero
    /* 33994 80043194 B802888F */  lw         $t0, %gp_rel(mDirectionSpritesV)($gp)
    /* 33998 80043198 2000E924 */  addiu      $t1, $a3, 0x20
    /* 3399C 8004319C 21500001 */  addu       $t2, $t0, $zero
    /* 339A0 800431A0 84000625 */  addiu      $a2, $t0, 0x84
  .L800431A4:
    /* 339A4 800431A4 0000E28C */  lw         $v0, 0x0($a3)
    /* 339A8 800431A8 0400E38C */  lw         $v1, 0x4($a3)
    /* 339AC 800431AC 0800E48C */  lw         $a0, 0x8($a3)
    /* 339B0 800431B0 0C00E58C */  lw         $a1, 0xC($a3)
    /* 339B4 800431B4 0000C2AC */  sw         $v0, 0x0($a2)
    /* 339B8 800431B8 0400C3AC */  sw         $v1, 0x4($a2)
    /* 339BC 800431BC 0800C4AC */  sw         $a0, 0x8($a2)
    /* 339C0 800431C0 0C00C5AC */  sw         $a1, 0xC($a2)
    /* 339C4 800431C4 1000E724 */  addiu      $a3, $a3, 0x10
    /* 339C8 800431C8 F6FFE914 */  bne        $a3, $t1, .L800431A4
    /* 339CC 800431CC 1000C624 */   addiu     $a2, $a2, 0x10
    /* 339D0 800431D0 0000E28C */  lw         $v0, 0x0($a3)
    /* 339D4 800431D4 0400E38C */  lw         $v1, 0x4($a3)
    /* 339D8 800431D8 0800E48C */  lw         $a0, 0x8($a3)
    /* 339DC 800431DC 0000C2AC */  sw         $v0, 0x0($a2)
    /* 339E0 800431E0 0400C3AC */  sw         $v1, 0x4($a2)
    /* 339E4 800431E4 0800C4AC */  sw         $a0, 0x8($a2)
    /* 339E8 800431E8 2C004725 */  addiu      $a3, $t2, 0x2C
    /* 339EC 800431EC 84000625 */  addiu      $a2, $t0, 0x84
    /* 339F0 800431F0 A4000825 */  addiu      $t0, $t0, 0xA4
  .L800431F4:
    /* 339F4 800431F4 0000C28C */  lw         $v0, 0x0($a2)
    /* 339F8 800431F8 0400C38C */  lw         $v1, 0x4($a2)
    /* 339FC 800431FC 0800C48C */  lw         $a0, 0x8($a2)
    /* 33A00 80043200 0C00C58C */  lw         $a1, 0xC($a2)
    /* 33A04 80043204 0000E2AC */  sw         $v0, 0x0($a3)
    /* 33A08 80043208 0400E3AC */  sw         $v1, 0x4($a3)
    /* 33A0C 8004320C 0800E4AC */  sw         $a0, 0x8($a3)
    /* 33A10 80043210 0C00E5AC */  sw         $a1, 0xC($a3)
    /* 33A14 80043214 1000C624 */  addiu      $a2, $a2, 0x10
    /* 33A18 80043218 F6FFC814 */  bne        $a2, $t0, .L800431F4
    /* 33A1C 8004321C 1000E724 */   addiu     $a3, $a3, 0x10
    /* 33A20 80043220 0000C28C */  lw         $v0, 0x0($a2)
    /* 33A24 80043224 0400C38C */  lw         $v1, 0x4($a2)
    /* 33A28 80043228 0800C48C */  lw         $a0, 0x8($a2)
    /* 33A2C 8004322C 0000E2AC */  sw         $v0, 0x0($a3)
    /* 33A30 80043230 0400E3AC */  sw         $v1, 0x4($a3)
    /* 33A34 80043234 0800E4AC */  sw         $a0, 0x8($a3)
    /* 33A38 80043238 8EE9000C */  jal        SpriteGet
    /* 33A3C 8004323C 33000424 */   addiu     $a0, $zero, 0x33
    /* 33A40 80043240 21384000 */  addu       $a3, $v0, $zero
    /* 33A44 80043244 B802828F */  lw         $v0, %gp_rel(mDirectionSpritesV)($gp)
    /* 33A48 80043248 2000E824 */  addiu      $t0, $a3, 0x20
    /* 33A4C 8004324C 58004624 */  addiu      $a2, $v0, 0x58
  .L80043250:
    /* 33A50 80043250 0000E28C */  lw         $v0, 0x0($a3)
    /* 33A54 80043254 0400E38C */  lw         $v1, 0x4($a3)
    /* 33A58 80043258 0800E48C */  lw         $a0, 0x8($a3)
    /* 33A5C 8004325C 0C00E58C */  lw         $a1, 0xC($a3)
    /* 33A60 80043260 0000C2AC */  sw         $v0, 0x0($a2)
    /* 33A64 80043264 0400C3AC */  sw         $v1, 0x4($a2)
    /* 33A68 80043268 0800C4AC */  sw         $a0, 0x8($a2)
    /* 33A6C 8004326C 0C00C5AC */  sw         $a1, 0xC($a2)
    /* 33A70 80043270 1000E724 */  addiu      $a3, $a3, 0x10
    /* 33A74 80043274 F6FFE814 */  bne        $a3, $t0, .L80043250
    /* 33A78 80043278 1000C624 */   addiu     $a2, $a2, 0x10
    /* 33A7C 8004327C 0000E28C */  lw         $v0, 0x0($a3)
    /* 33A80 80043280 0400E38C */  lw         $v1, 0x4($a3)
    /* 33A84 80043284 0800E48C */  lw         $a0, 0x8($a3)
    /* 33A88 80043288 0000C2AC */  sw         $v0, 0x0($a2)
    /* 33A8C 8004328C 0400C3AC */  sw         $v1, 0x4($a2)
    /* 33A90 80043290 0800C4AC */  sw         $a0, 0x8($a2)
    /* 33A94 80043294 21880000 */  addu       $s1, $zero, $zero
    /* 33A98 80043298 21800000 */  addu       $s0, $zero, $zero
  .L8004329C:
    /* 33A9C 8004329C DC0C848F */  lw         $a0, %gp_rel(gInterfaceWindow)($gp)
    /* 33AA0 800432A0 B802858F */  lw         $a1, %gp_rel(mDirectionSpritesV)($gp)
    /* 33AA4 800432A4 90008424 */  addiu      $a0, $a0, 0x90
    /* 33AA8 800432A8 8060030C */  jal        EGSListAdd
    /* 33AAC 800432AC 2128B000 */   addu      $a1, $a1, $s0
    /* 33AB0 800432B0 B802838F */  lw         $v1, %gp_rel(mDirectionSpritesV)($gp)
    /* 33AB4 800432B4 01003126 */  addiu      $s1, $s1, 0x1
    /* 33AB8 800432B8 21180302 */  addu       $v1, $s0, $v1
    /* 33ABC 800432BC 2C001026 */  addiu      $s0, $s0, 0x2C
    /* 33AC0 800432C0 280062AC */  sw         $v0, 0x28($v1)
    /* 33AC4 800432C4 0500222A */  slti       $v0, $s1, 0x5
    /* 33AC8 800432C8 F4FF4014 */  bnez       $v0, .L8004329C
    /* 33ACC 800432CC 040072A4 */   sh        $s2, 0x4($v1)
    /* 33AD0 800432D0 21880000 */  addu       $s1, $zero, $zero
    /* 33AD4 800432D4 21800000 */  addu       $s0, $zero, $zero
  .L800432D8:
    /* 33AD8 800432D8 DC0C848F */  lw         $a0, %gp_rel(gInterfaceWindow)($gp)
    /* 33ADC 800432DC BC02858F */  lw         $a1, %gp_rel(mDirectionSpritesH)($gp)
    /* 33AE0 800432E0 90008424 */  addiu      $a0, $a0, 0x90
    /* 33AE4 800432E4 8060030C */  jal        EGSListAdd
    /* 33AE8 800432E8 2128B000 */   addu      $a1, $a1, $s0
    /* 33AEC 800432EC BC02838F */  lw         $v1, %gp_rel(mDirectionSpritesH)($gp)
    /* 33AF0 800432F0 01003126 */  addiu      $s1, $s1, 0x1
    /* 33AF4 800432F4 21180302 */  addu       $v1, $s0, $v1
    /* 33AF8 800432F8 2C001026 */  addiu      $s0, $s0, 0x2C
    /* 33AFC 800432FC 280062AC */  sw         $v0, 0x28($v1)
    /* 33B00 80043300 0800222A */  slti       $v0, $s1, 0x8
    /* 33B04 80043304 F4FF4014 */  bnez       $v0, .L800432D8
    /* 33B08 80043308 060073A4 */   sh        $s3, 0x6($v1)
    /* 33B0C 8004330C 21800000 */  addu       $s0, $zero, $zero
  .L80043310:
    /* 33B10 80043310 20001224 */  addiu      $s2, $zero, 0x20
    /* 33B14 80043314 FFFF0224 */  addiu      $v0, $zero, -0x1
    /* 33B18 80043318 4400A2A6 */  sh         $v0, 0x44($s5)
    /* 33B1C 8004331C FFFF0234 */  ori        $v0, $zero, 0xFFFF
    /* 33B20 80043320 8C00A496 */  lhu        $a0, 0x8C($s5)
    /* 33B24 80043324 0800A396 */  lhu        $v1, 0x8($s5)
    /* 33B28 80043328 42200400 */  srl        $a0, $a0, 1
    /* 33B2C 8004332C 21208200 */  addu       $a0, $a0, $v0
    /* 33B30 80043330 6000A296 */  lhu        $v0, 0x60($s5)
    /* 33B34 80043334 2188A002 */  addu       $s1, $s5, $zero
    /* 33B38 80043338 1800A3A6 */  sh         $v1, 0x18($s5)
    /* 33B3C 8004333C 8C00A396 */  lhu        $v1, 0x8C($s5)
    /* 33B40 80043340 21104400 */  addu       $v0, $v0, $a0
    /* 33B44 80043344 42180300 */  srl        $v1, $v1, 1
    /* 33B48 80043348 8C00A496 */  lhu        $a0, 0x8C($s5)
    /* 33B4C 8004334C FFFF6324 */  addiu      $v1, $v1, -0x1
    /* 33B50 80043350 7000A2A6 */  sh         $v0, 0x70($s5)
    /* 33B54 80043354 01000224 */  addiu      $v0, $zero, 0x1
    /* 33B58 80043358 9C00A3A6 */  sh         $v1, 0x9C($s5)
    /* 33B5C 8004335C 42200400 */  srl        $a0, $a0, 1
    /* 33B60 80043360 23104400 */  subu       $v0, $v0, $a0
    /* 33B64 80043364 C800A2A6 */  sh         $v0, 0xC8($s5)
  .L80043368:
    /* 33B68 80043368 21282002 */  addu       $a1, $s1, $zero
    /* 33B6C 8004336C 160032A2 */  sb         $s2, 0x16($s1)
    /* 33B70 80043370 150032A2 */  sb         $s2, 0x15($s1)
    /* 33B74 80043374 140032A2 */  sb         $s2, 0x14($s1)
    /* 33B78 80043378 DC0C848F */  lw         $a0, %gp_rel(gInterfaceWindow)($gp)
    /* 33B7C 8004337C 01001026 */  addiu      $s0, $s0, 0x1
    /* 33B80 80043380 060020A6 */  sh         $zero, 0x6($s1)
    /* 33B84 80043384 040020A6 */  sh         $zero, 0x4($s1)
    /* 33B88 80043388 8060030C */  jal        EGSListAdd
    /* 33B8C 8004338C 90008424 */   addiu     $a0, $a0, 0x90
    /* 33B90 80043390 280022AE */  sw         $v0, 0x28($s1)
    /* 33B94 80043394 0500022A */  slti       $v0, $s0, 0x5
    /* 33B98 80043398 F3FF4014 */  bnez       $v0, .L80043368
    /* 33B9C 8004339C 2C003126 */   addiu     $s1, $s1, 0x2C
    /* 33BA0 800433A0 21800000 */  addu       $s0, $zero, $zero
    /* 33BA4 800433A4 1028163C */  lui        $s6, (0x28106010 >> 16)
    /* 33BA8 800433A8 1060D636 */  ori        $s6, $s6, (0x28106010 & 0xFFFF)
    /* 33BAC 800433AC 1280023C */  lui        $v0, %hi(mScopePolys + 0x8)
    /* 33BB0 800433B0 CC854224 */  addiu      $v0, $v0, %lo(mScopePolys + 0x8)
    /* 33BB4 800433B4 F8FF5324 */  addiu      $s3, $v0, -0x8
    /* 33BB8 800433B8 21884000 */  addu       $s1, $v0, $zero
    /* 33BBC 800433BC 21900000 */  addu       $s2, $zero, $zero
    /* 33BC0 800433C0 21286002 */  addu       $a1, $s3, $zero
  .L800433C4:
    /* 33BC4 800433C4 24007326 */  addiu      $s3, $s3, 0x24
    /* 33BC8 800433C8 1280013C */  lui        $at, %hi(mScopePolys + 0xC)
    /* 33BCC 800433CC 21083200 */  addu       $at, $at, $s2
    /* 33BD0 800433D0 D08536AC */  sw         $s6, %lo(mScopePolys + 0xC)($at)
    /* 33BD4 800433D4 24005226 */  addiu      $s2, $s2, 0x24
    /* 33BD8 800433D8 07002292 */  lbu        $v0, 0x7($s1)
    /* 33BDC 800433DC 01001026 */  addiu      $s0, $s0, 0x1
    /* 33BE0 800433E0 02004234 */  ori        $v0, $v0, 0x2
    /* 33BE4 800433E4 070022A2 */  sb         $v0, 0x7($s1)
    /* 33BE8 800433E8 DC0C848F */  lw         $a0, %gp_rel(gInterfaceWindow)($gp)
    /* 33BEC 800433EC C30A030C */  jal        EGSDisplayAddPoly
    /* 33BF0 800433F0 24003126 */   addiu     $s1, $s1, 0x24
    /* 33BF4 800433F4 1000022A */  slti       $v0, $s0, 0x10
    /* 33BF8 800433F8 F2FF4014 */  bnez       $v0, .L800433C4
    /* 33BFC 800433FC 21286002 */   addu      $a1, $s3, $zero
    /* 33C00 80043400 1280043C */  lui        $a0, %hi(mCursorLines)
    /* 33C04 80043404 64828424 */  addiu      $a0, $a0, %lo(mCursorLines)
    /* 33C08 80043408 12000524 */  addiu      $a1, $zero, 0x12
    /* 33C0C 8004340C 1000063C */  lui        $a2, (0x106010 >> 16)
    /* 33C10 80043410 1060C634 */  ori        $a2, $a2, (0x106010 & 0xFFFF)
    /* 33C14 80043414 DE04010C */  jal        InterfaceShowLines
    /* 33C18 80043418 01000724 */   addiu     $a3, $zero, 0x1
    /* 33C1C 8004341C 21800000 */  addu       $s0, $zero, $zero
    /* 33C20 80043420 1280023C */  lui        $v0, %hi(mScopeArrows + 0x8)
    /* 33C24 80043424 74894224 */  addiu      $v0, $v0, %lo(mScopeArrows + 0x8)
    /* 33C28 80043428 F8FF5224 */  addiu      $s2, $v0, -0x8
    /* 33C2C 8004342C 21884000 */  addu       $s1, $v0, $zero
    /* 33C30 80043430 21284002 */  addu       $a1, $s2, $zero
  .L80043434:
    /* 33C34 80043434 1C005226 */  addiu      $s2, $s2, 0x1C
    /* 33C38 80043438 07002292 */  lbu        $v0, 0x7($s1)
    /* 33C3C 8004343C 01001026 */  addiu      $s0, $s0, 0x1
    /* 33C40 80043440 02004234 */  ori        $v0, $v0, 0x2
    /* 33C44 80043444 070022A2 */  sb         $v0, 0x7($s1)
    /* 33C48 80043448 DC0C848F */  lw         $a0, %gp_rel(gInterfaceWindow)($gp)
    /* 33C4C 8004344C C30A030C */  jal        EGSDisplayAddPoly
    /* 33C50 80043450 1C003126 */   addiu     $s1, $s1, 0x1C
    /* 33C54 80043454 0200022A */  slti       $v0, $s0, 0x2
    /* 33C58 80043458 F6FF4014 */  bnez       $v0, .L80043434
    /* 33C5C 8004345C 21284002 */   addu      $a1, $s2, $zero
    /* 33C60 80043460 21280000 */  addu       $a1, $zero, $zero
    /* 33C64 80043464 19001024 */  addiu      $s0, $zero, 0x19
    /* 33C68 80043468 1180023C */  lui        $v0, %hi(gCamera)
    /* 33C6C 8004346C 10F7428C */  lw         $v0, %lo(gCamera)($v0)
    /* 33C70 80043470 20001124 */  addiu      $s1, $zero, 0x20
    /* 33C74 80043474 0000448C */  lw         $a0, 0x0($v0)
    /* 33C78 80043478 CD27030C */  jal        EGSDisplayInfraredOn
    /* 33C7C 8004347C A0001224 */   addiu     $s2, $zero, 0xA0
    /* 33C80 80043480 F256000C */  jal        SysStatePush
    /* 33C84 80043484 06000424 */   addiu     $a0, $zero, 0x6
    /* 33C88 80043488 2800043C */  lui        $a0, (0x285030 >> 16)
    /* 33C8C 8004348C 30508434 */  ori        $a0, $a0, (0x285030 & 0xFFFF)
    /* 33C90 80043490 4000053C */  lui        $a1, (0x40FF40 >> 16)
    /* 33C94 80043494 40FFA534 */  ori        $a1, $a1, (0x40FF40 & 0xFFFF)
    /* 33C98 80043498 2000063C */  lui        $a2, (0x20D020 >> 16)
    /* 33C9C 8004349C 3AF4000C */  jal        InterfaceSetViewColors
    /* 33CA0 800434A0 20D0C634 */   ori       $a2, $a2, (0x20D020 & 0xFFFF)
    /* 33CA4 800434A4 05000224 */  addiu      $v0, $zero, 0x5
    /* 33CA8 800434A8 940282AF */  sw         $v0, %gp_rel(mCountdownColorState)($gp)
  .L800434AC:
    /* 33CAC 800434AC 8EE9000C */  jal        SpriteGet
    /* 33CB0 800434B0 21200002 */   addu      $a0, $s0, $zero
    /* 33CB4 800434B4 01001026 */  addiu      $s0, $s0, 0x1
    /* 33CB8 800434B8 160051A0 */  sb         $s1, 0x16($v0)
    /* 33CBC 800434BC 140051A0 */  sb         $s1, 0x14($v0)
    /* 33CC0 800434C0 150052A0 */  sb         $s2, 0x15($v0)
    /* 33CC4 800434C4 1C00022A */  slti       $v0, $s0, 0x1C
    /* 33CC8 800434C8 F8FF4014 */  bnez       $v0, .L800434AC
    /* 33CCC 800434CC AA2A043C */   lui       $a0, (0x2AAAAAAB >> 16)
  .L800434D0:
    /* 33CD0 800434D0 ABAA8434 */  ori        $a0, $a0, (0x2AAAAAAB & 0xFFFF)
    /* 33CD4 800434D4 00331400 */  sll        $a2, $s4, 12
    /* 33CD8 800434D8 1800C400 */  mult       $a2, $a0
    /* 33CDC 800434DC 40101400 */  sll        $v0, $s4, 1
    /* 33CE0 800434E0 21105400 */  addu       $v0, $v0, $s4
    /* 33CE4 800434E4 C0100200 */  sll        $v0, $v0, 3
    /* 33CE8 800434E8 10580000 */  mfhi       $t3
    /* 33CEC 800434EC 21105400 */  addu       $v0, $v0, $s4
    /* 33CF0 800434F0 40100200 */  sll        $v0, $v0, 1
    /* 33CF4 800434F4 18004400 */  mult       $v0, $a0
    /* 33CF8 800434F8 10500000 */  mfhi       $t2
    /* 33CFC 800434FC 23380200 */  negu       $a3, $v0
    /* 33D00 80043500 00000000 */  nop
    /* 33D04 80043504 1800E400 */  mult       $a3, $a0
    /* 33D08 80043508 10480000 */  mfhi       $t1
    /* 33D0C 8004350C 40191400 */  sll        $v1, $s4, 5
    /* 33D10 80043510 23187400 */  subu       $v1, $v1, $s4
    /* 33D14 80043514 18006400 */  mult       $v1, $a0
    /* 33D18 80043518 21800000 */  addu       $s0, $zero, $zero
    /* 33D1C 8004351C 23280300 */  negu       $a1, $v1
    /* 33D20 80043520 C3B70200 */  sra        $s6, $v0, 31
    /* 33D24 80043524 C3F70300 */  sra        $fp, $v1, 31
    /* 33D28 80043528 21880000 */  addu       $s1, $zero, $zero
    /* 33D2C 8004352C C3370600 */  sra        $a2, $a2, 31
    /* 33D30 80043530 10400000 */  mfhi       $t0
    /* 33D34 80043534 43100B00 */  sra        $v0, $t3, 1
    /* 33D38 80043538 23104600 */  subu       $v0, $v0, $a2
    /* 33D3C 8004353C 1800A400 */  mult       $a1, $a0
    /* 33D40 80043540 C33F0700 */  sra        $a3, $a3, 31
    /* 33D44 80043544 43980A00 */  sra        $s3, $t2, 1
    /* 33D48 80043548 43900900 */  sra        $s2, $t1, 1
    /* 33D4C 8004354C C32F0500 */  sra        $a1, $a1, 31
    /* 33D50 80043550 43C80800 */  sra        $t9, $t0, 1
    /* 33D54 80043554 2000A5AF */  sw         $a1, 0x20($sp)
    /* 33D58 80043558 4800A2A6 */  sh         $v0, 0x48($s5)
    /* 33D5C 8004355C 1C00A2A6 */  sh         $v0, 0x1C($s5)
    /* 33D60 80043560 CE00A2A6 */  sh         $v0, 0xCE($s5)
    /* 33D64 80043564 A200A2A6 */  sh         $v0, 0xA2($s5)
    /* 33D68 80043568 7600A2A6 */  sh         $v0, 0x76($s5)
    /* 33D6C 8004356C 10600000 */  mfhi       $t4
    /* 33D70 80043570 43C00C00 */  sra        $t8, $t4, 1
  .L80043574:
    /* 33D74 80043574 02000016 */  bnez       $s0, .L80043580
    /* 33D78 80043578 23487602 */   subu      $t1, $s3, $s6
    /* 33D7C 8004357C 23484702 */  subu       $t1, $s2, $a3
  .L80043580:
    /* 33D80 80043580 02000016 */  bnez       $s0, .L8004358C
    /* 33D84 80043584 02002A25 */   addiu     $t2, $t1, 0x2
    /* 33D88 80043588 FEFF2A25 */  addiu      $t2, $t1, -0x2
  .L8004358C:
    /* 33D8C 8004358C 02000012 */  beqz       $s0, .L80043598
    /* 33D90 80043590 74FF0524 */   addiu     $a1, $zero, -0x8C
    /* 33D94 80043594 8C000524 */  addiu      $a1, $zero, 0x8C
  .L80043598:
    /* 33D98 80043598 02000012 */  beqz       $s0, .L800435A4
    /* 33D9C 8004359C 77FF0424 */   addiu     $a0, $zero, -0x89
    /* 33DA0 800435A0 89000424 */  addiu      $a0, $zero, 0x89
  .L800435A4:
    /* 33DA4 800435A4 02000012 */  beqz       $s0, .L800435B0
    /* 33DA8 800435A8 65FF0C24 */   addiu     $t4, $zero, -0x9B
    /* 33DAC 800435AC 9B000C24 */  addiu      $t4, $zero, 0x9B
  .L800435B0:
    /* 33DB0 800435B0 02000012 */  beqz       $s0, .L800435BC
    /* 33DB4 800435B4 01000F24 */   addiu     $t7, $zero, 0x1
    /* 33DB8 800435B8 FFFF0F24 */  addiu      $t7, $zero, -0x1
  .L800435BC:
    /* 33DBC 800435BC 04000012 */  beqz       $s0, .L800435D0
    /* 33DC0 800435C0 FEFF0D24 */   addiu     $t5, $zero, -0x2
    /* 33DC4 800435C4 02000D24 */  addiu      $t5, $zero, 0x2
    /* 33DC8 800435C8 770D0108 */  j          .L800435DC
    /* 33DCC 800435CC 23583E03 */   subu      $t3, $t9, $fp
  .L800435D0:
    /* 33DD0 800435D0 2000B78F */  lw         $s7, 0x20($sp)
    /* 33DD4 800435D4 00000000 */  nop
    /* 33DD8 800435D8 23581703 */  subu       $t3, $t8, $s7
  .L800435DC:
    /* 33DDC 800435DC 02000016 */  bnez       $s0, .L800435E8
    /* 33DE0 800435E0 23707602 */   subu      $t6, $s3, $s6
    /* 33DE4 800435E4 23704702 */  subu       $t6, $s2, $a3
  .L800435E8:
    /* 33DE8 800435E8 1280023C */  lui        $v0, %hi(mScopePolys)
    /* 33DEC 800435EC C4854224 */  addiu      $v0, $v0, %lo(mScopePolys)
    /* 33DF0 800435F0 21402202 */  addu       $t0, $s1, $v0
    /* 33DF4 800435F4 03000012 */  beqz       $s0, .L80043604
    /* 33DF8 800435F8 00140900 */   sll       $v0, $t1, 16
    /* 33DFC 800435FC 820D0108 */  j          .L80043608
    /* 33E00 80043600 FFFF4234 */   ori       $v0, $v0, 0xFFFF
  .L80043604:
    /* 33E04 80043604 01004234 */  ori        $v0, $v0, 0x1
  .L80043608:
    /* 33E08 80043608 100002AD */  sw         $v0, 0x10($t0)
    /* 33E0C 8004360C FFFFA330 */  andi       $v1, $a1, 0xFFFF
    /* 33E10 80043610 00140900 */  sll        $v0, $t1, 16
    /* 33E14 80043614 25186200 */  or         $v1, $v1, $v0
    /* 33E18 80043618 00140A00 */  sll        $v0, $t2, 16
    /* 33E1C 8004361C 400003AD */  sw         $v1, 0x40($t0)
    /* 33E20 80043620 03000012 */  beqz       $s0, .L80043630
    /* 33E24 80043624 140003AD */   sw        $v1, 0x14($t0)
    /* 33E28 80043628 8D0D0108 */  j          .L80043634
    /* 33E2C 8004362C FFFF4234 */   ori       $v0, $v0, 0xFFFF
  .L80043630:
    /* 33E30 80043630 01004234 */  ori        $v0, $v0, 0x1
  .L80043634:
    /* 33E34 80043634 180002AD */  sw         $v0, 0x18($t0)
    /* 33E38 80043638 90003126 */  addiu      $s1, $s1, 0x90
    /* 33E3C 8004363C 01001026 */  addiu      $s0, $s0, 0x1
    /* 33E40 80043640 FFFFA330 */  andi       $v1, $a1, 0xFFFF
    /* 33E44 80043644 00140A00 */  sll        $v0, $t2, 16
    /* 33E48 80043648 25106200 */  or         $v0, $v1, $v0
    /* 33E4C 8004364C FFFF8430 */  andi       $a0, $a0, 0xFFFF
    /* 33E50 80043650 23280900 */  negu       $a1, $t1
    /* 33E54 80043654 002C0500 */  sll        $a1, $a1, 16
    /* 33E58 80043658 25308500 */  or         $a2, $a0, $a1
    /* 33E5C 8004365C 25186500 */  or         $v1, $v1, $a1
    /* 33E60 80043660 1C0002AD */  sw         $v0, 0x1C($t0)
    /* 33E64 80043664 00140900 */  sll        $v0, $t1, 16
    /* 33E68 80043668 25108200 */  or         $v0, $a0, $v0
    /* 33E6C 8004366C 3C0002AD */  sw         $v0, 0x3C($t0)
    /* 33E70 80043670 23100A00 */  negu       $v0, $t2
    /* 33E74 80043674 00140200 */  sll        $v0, $v0, 16
    /* 33E78 80043678 25208200 */  or         $a0, $a0, $v0
    /* 33E7C 8004367C 380003AD */  sw         $v1, 0x38($t0)
    /* 33E80 80043680 FFFF8331 */  andi       $v1, $t4, 0xFFFF
    /* 33E84 80043684 25106200 */  or         $v0, $v1, $v0
    /* 33E88 80043688 25186500 */  or         $v1, $v1, $a1
    /* 33E8C 8004368C 580004AD */  sw         $a0, 0x58($t0)
    /* 33E90 80043690 FFFFA431 */  andi       $a0, $t5, 0xFFFF
    /* 33E94 80043694 640003AD */  sw         $v1, 0x64($t0)
    /* 33E98 80043698 001C0B00 */  sll        $v1, $t3, 16
    /* 33E9C 8004369C 5C0002AD */  sw         $v0, 0x5C($t0)
    /* 33EA0 800436A0 25108300 */  or         $v0, $a0, $v1
    /* 33EA4 800436A4 7C0002AD */  sw         $v0, 0x7C($t0)
    /* 33EA8 800436A8 FFFFE231 */  andi       $v0, $t7, 0xFFFF
    /* 33EAC 800436AC 25184300 */  or         $v1, $v0, $v1
    /* 33EB0 800436B0 800003AD */  sw         $v1, 0x80($t0)
    /* 33EB4 800436B4 001C0E00 */  sll        $v1, $t6, 16
    /* 33EB8 800436B8 25208300 */  or         $a0, $a0, $v1
    /* 33EBC 800436BC 25104300 */  or         $v0, $v0, $v1
    /* 33EC0 800436C0 880002AD */  sw         $v0, 0x88($t0)
    /* 33EC4 800436C4 0200022A */  slti       $v0, $s0, 0x2
    /* 33EC8 800436C8 340006AD */  sw         $a2, 0x34($t0)
    /* 33ECC 800436CC 600006AD */  sw         $a2, 0x60($t0)
    /* 33ED0 800436D0 A8FF4014 */  bnez       $v0, .L80043574
    /* 33ED4 800436D4 840004AD */   sw        $a0, 0x84($t0)
    /* 33ED8 800436D8 AA2A083C */  lui        $t0, (0x2AAAAAAB >> 16)
    /* 33EDC 800436DC ABAA0835 */  ori        $t0, $t0, (0x2AAAAAAB & 0xFFFF)
    /* 33EE0 800436E0 80181400 */  sll        $v1, $s4, 2
    /* 33EE4 800436E4 21187400 */  addu       $v1, $v1, $s4
    /* 33EE8 800436E8 18006800 */  mult       $v1, $t0
    /* 33EEC 800436EC 10500000 */  mfhi       $t2
    /* 33EF0 800436F0 C0201400 */  sll        $a0, $s4, 3
    /* 33EF4 800436F4 00000000 */  nop
    /* 33EF8 800436F8 18008800 */  mult       $a0, $t0
    /* 33EFC 800436FC 21800000 */  addu       $s0, $zero, $zero
    /* 33F00 80043700 40480300 */  sll        $t1, $v1, 1
    /* 33F04 80043704 FCFF0624 */  addiu      $a2, $zero, -0x4
    /* 33F08 80043708 21380000 */  addu       $a3, $zero, $zero
    /* 33F0C 8004370C C31F0300 */  sra        $v1, $v1, 31
    /* 33F10 80043710 43100A00 */  sra        $v0, $t2, 1
    /* 33F14 80043714 23104300 */  subu       $v0, $v0, $v1
    /* 33F18 80043718 8B000324 */  addiu      $v1, $zero, 0x8B
    /* 33F1C 8004371C 23106200 */  subu       $v0, $v1, $v0
    /* 33F20 80043720 FFFF4B30 */  andi       $t3, $v0, 0xFFFF
    /* 33F24 80043724 C3270400 */  sra        $a0, $a0, 31
    /* 33F28 80043728 10280000 */  mfhi       $a1
    /* 33F2C 8004372C 43100500 */  sra        $v0, $a1, 1
    /* 33F30 80043730 23104400 */  subu       $v0, $v0, $a0
    /* 33F34 80043734 23186200 */  subu       $v1, $v1, $v0
    /* 33F38 80043738 FFFF6A30 */  andi       $t2, $v1, 0xFFFF
  .L8004373C:
    /* 33F3C 8004373C 1800C900 */  mult       $a2, $t1
    /* 33F40 80043740 12180000 */  mflo       $v1
    /* 33F44 80043744 00000000 */  nop
    /* 33F48 80043748 00000000 */  nop
    /* 33F4C 8004374C 18006800 */  mult       $v1, $t0
    /* 33F50 80043750 1280023C */  lui        $v0, %hi(mCursorLines)
    /* 33F54 80043754 64824224 */  addiu      $v0, $v0, %lo(mCursorLines)
    /* 33F58 80043758 2128E200 */  addu       $a1, $a3, $v0
    /* 33F5C 8004375C C31F0300 */  sra        $v1, $v1, 31
    /* 33F60 80043760 10B80000 */  mfhi       $s7
    /* 33F64 80043764 43101700 */  sra        $v0, $s7, 1
    /* 33F68 80043768 23104300 */  subu       $v0, $v0, $v1
    /* 33F6C 8004376C 001C0200 */  sll        $v1, $v0, 16
    /* 33F70 80043770 01000232 */  andi       $v0, $s0, 0x1
    /* 33F74 80043774 02004014 */  bnez       $v0, .L80043780
    /* 33F78 80043778 25106301 */   or        $v0, $t3, $v1
    /* 33F7C 8004377C 25104301 */  or         $v0, $t2, $v1
  .L80043780:
    /* 33F80 80043780 1000A2AC */  sw         $v0, 0x10($a1)
    /* 33F84 80043784 1800C900 */  mult       $a2, $t1
    /* 33F88 80043788 12200000 */  mflo       $a0
    /* 33F8C 8004378C 5555023C */  lui        $v0, (0x55555556 >> 16)
    /* 33F90 80043790 56554234 */  ori        $v0, $v0, (0x55555556 & 0xFFFF)
    /* 33F94 80043794 18008202 */  mult       $s4, $v0
    /* 33F98 80043798 10600000 */  mfhi       $t4
    /* 33F9C 8004379C 00000000 */  nop
    /* 33FA0 800437A0 00000000 */  nop
    /* 33FA4 800437A4 18008800 */  mult       $a0, $t0
    /* 33FA8 800437A8 0100C624 */  addiu      $a2, $a2, 0x1
    /* 33FAC 800437AC 1800E724 */  addiu      $a3, $a3, 0x18
    /* 33FB0 800437B0 01001026 */  addiu      $s0, $s0, 0x1
    /* 33FB4 800437B4 C31F1400 */  sra        $v1, $s4, 31
    /* 33FB8 800437B8 23188301 */  subu       $v1, $t4, $v1
    /* 33FBC 800437BC 8B006324 */  addiu      $v1, $v1, 0x8B
    /* 33FC0 800437C0 FFFF6330 */  andi       $v1, $v1, 0xFFFF
    /* 33FC4 800437C4 C3270400 */  sra        $a0, $a0, 31
    /* 33FC8 800437C8 10100000 */  mfhi       $v0
    /* 33FCC 800437CC 43100200 */  sra        $v0, $v0, 1
    /* 33FD0 800437D0 23104400 */  subu       $v0, $v0, $a0
    /* 33FD4 800437D4 00140200 */  sll        $v0, $v0, 16
    /* 33FD8 800437D8 25186200 */  or         $v1, $v1, $v0
    /* 33FDC 800437DC 0900022A */  slti       $v0, $s0, 0x9
    /* 33FE0 800437E0 D6FF4014 */  bnez       $v0, .L8004373C
    /* 33FE4 800437E4 1400A3AC */   sw        $v1, 0x14($a1)
    /* 33FE8 800437E8 AA2A083C */  lui        $t0, (0x2AAAAAAB >> 16)
    /* 33FEC 800437EC ABAA0835 */  ori        $t0, $t0, (0x2AAAAAAB & 0xFFFF)
    /* 33FF0 800437F0 C0201400 */  sll        $a0, $s4, 3
    /* 33FF4 800437F4 23209400 */  subu       $a0, $a0, $s4
    /* 33FF8 800437F8 C0200400 */  sll        $a0, $a0, 3
    /* 33FFC 800437FC 23208402 */  subu       $a0, $s4, $a0
    /* 34000 80043800 18008800 */  mult       $a0, $t0
    /* 34004 80043804 40101400 */  sll        $v0, $s4, 1
    /* 34008 80043808 21105400 */  addu       $v0, $v0, $s4
    /* 3400C 8004380C C0180200 */  sll        $v1, $v0, 3
    /* 34010 80043810 23187400 */  subu       $v1, $v1, $s4
    /* 34014 80043814 10480000 */  mfhi       $t1
    /* 34018 80043818 40180300 */  sll        $v1, $v1, 1
    /* 3401C 8004381C 23180300 */  negu       $v1, $v1
    /* 34020 80043820 18006800 */  mult       $v1, $t0
    /* 34024 80043824 21800000 */  addu       $s0, $zero, $zero
    /* 34028 80043828 00110200 */  sll        $v0, $v0, 4
    /* 3402C 8004382C 23380200 */  negu       $a3, $v0
    /* 34030 80043830 C35F0700 */  sra        $t3, $a3, 31
    /* 34034 80043834 74FF0524 */  addiu      $a1, $zero, -0x8C
    /* 34038 80043838 21300000 */  addu       $a2, $zero, $zero
    /* 3403C 8004383C C3270400 */  sra        $a0, $a0, 31
    /* 34040 80043840 43100900 */  sra        $v0, $t1, 1
    /* 34044 80043844 23104400 */  subu       $v0, $v0, $a0
    /* 34048 80043848 00540200 */  sll        $t2, $v0, 16
    /* 3404C 8004384C C31F0300 */  sra        $v1, $v1, 31
    /* 34050 80043850 10600000 */  mfhi       $t4
    /* 34054 80043854 43100C00 */  sra        $v0, $t4, 1
    /* 34058 80043858 23104300 */  subu       $v0, $v0, $v1
    /* 3405C 8004385C 004C0200 */  sll        $t1, $v0, 16
  .L80043860:
    /* 34060 80043860 6666023C */  lui        $v0, (0x66666667 >> 16)
    /* 34064 80043864 67664234 */  ori        $v0, $v0, (0x66666667 & 0xFFFF)
    /* 34068 80043868 1800A200 */  mult       $a1, $v0
    /* 3406C 8004386C 1280023C */  lui        $v0, %hi(mCursorLines + 0xD8)
    /* 34070 80043870 3C834224 */  addiu      $v0, $v0, %lo(mCursorLines + 0xD8)
    /* 34074 80043874 2120C200 */  addu       $a0, $a2, $v0
    /* 34078 80043878 C31F0500 */  sra        $v1, $a1, 31
    /* 3407C 8004387C 10B80000 */  mfhi       $s7
    /* 34080 80043880 83101700 */  sra        $v0, $s7, 2
    /* 34084 80043884 23104300 */  subu       $v0, $v0, $v1
    /* 34088 80043888 FFFF4330 */  andi       $v1, $v0, 0xFFFF
    /* 3408C 8004388C 25106A00 */  or         $v0, $v1, $t2
    /* 34090 80043890 100082AC */  sw         $v0, 0x10($a0)
    /* 34094 80043894 01000232 */  andi       $v0, $s0, 0x1
    /* 34098 80043898 07004010 */  beqz       $v0, .L800438B8
    /* 3409C 8004389C 1800E800 */   mult      $a3, $t0
    /* 340A0 800438A0 10B80000 */  mfhi       $s7
    /* 340A4 800438A4 43101700 */  sra        $v0, $s7, 1
    /* 340A8 800438A8 23104B00 */  subu       $v0, $v0, $t3
    /* 340AC 800438AC 00140200 */  sll        $v0, $v0, 16
    /* 340B0 800438B0 2F0E0108 */  j          .L800438BC
    /* 340B4 800438B4 25106200 */   or        $v0, $v1, $v0
  .L800438B8:
    /* 340B8 800438B8 25106900 */  or         $v0, $v1, $t1
  .L800438BC:
    /* 340BC 800438BC 140082AC */  sw         $v0, 0x14($a0)
    /* 340C0 800438C0 74FFA524 */  addiu      $a1, $a1, -0x8C
    /* 340C4 800438C4 01001026 */  addiu      $s0, $s0, 0x1
    /* 340C8 800438C8 0900022A */  slti       $v0, $s0, 0x9
    /* 340CC 800438CC E4FF4014 */  bnez       $v0, .L80043860
    /* 340D0 800438D0 1800C624 */   addiu     $a2, $a2, 0x18
    /* 340D4 800438D4 34000624 */  addiu      $a2, $zero, 0x34
    /* 340D8 800438D8 21800000 */  addu       $s0, $zero, $zero
    /* 340DC 800438DC AA2A073C */  lui        $a3, (0x2AAAAAAB >> 16)
    /* 340E0 800438E0 ABAAE734 */  ori        $a3, $a3, (0x2AAAAAAB & 0xFFFF)
    /* 340E4 800438E4 1280053C */  lui        $a1, %hi(mScopePolys + 0x120)
    /* 340E8 800438E8 E486A524 */  addiu      $a1, $a1, %lo(mScopePolys + 0x120)
  .L800438EC:
    /* 340EC 800438EC 40101000 */  sll        $v0, $s0, 1
    /* 340F0 800438F0 04004324 */  addiu      $v1, $v0, 0x4
    /* 340F4 800438F4 18007400 */  mult       $v1, $s4
    /* 340F8 800438F8 12200000 */  mflo       $a0
    /* 340FC 800438FC 00000000 */  nop
    /* 34100 80043900 00000000 */  nop
    /* 34104 80043904 18008700 */  mult       $a0, $a3
    /* 34108 80043908 FEFFC224 */  addiu      $v0, $a2, -0x2
    /* 3410C 8004390C 23304300 */  subu       $a2, $v0, $v1
    /* 34110 80043910 01001026 */  addiu      $s0, $s0, 0x1
    /* 34114 80043914 001C0600 */  sll        $v1, $a2, 16
    /* 34118 80043918 6BFF6234 */  ori        $v0, $v1, 0xFF6B
    /* 3411C 8004391C 70FF6334 */  ori        $v1, $v1, 0xFF70
    /* 34120 80043920 1000A2AC */  sw         $v0, 0x10($a1)
    /* 34124 80043924 1400A3AC */  sw         $v1, 0x14($a1)
    /* 34128 80043928 C3270400 */  sra        $a0, $a0, 31
    /* 3412C 8004392C 10B80000 */  mfhi       $s7
    /* 34130 80043930 43101700 */  sra        $v0, $s7, 1
    /* 34134 80043934 23184400 */  subu       $v1, $v0, $a0
    /* 34138 80043938 2110C300 */  addu       $v0, $a2, $v1
    /* 3413C 8004393C 00140200 */  sll        $v0, $v0, 16
    /* 34140 80043940 6BFF4334 */  ori        $v1, $v0, 0xFF6B
    /* 34144 80043944 70FF4234 */  ori        $v0, $v0, 0xFF70
    /* 34148 80043948 1800A3AC */  sw         $v1, 0x18($a1)
    /* 3414C 8004394C 1C00A2AC */  sw         $v0, 0x1C($a1)
    /* 34150 80043950 0800022A */  slti       $v0, $s0, 0x8
    /* 34154 80043954 E5FF4014 */  bnez       $v0, .L800438EC
    /* 34158 80043958 2400A524 */   addiu     $a1, $a1, 0x24
    /* 3415C 8004395C 02008106 */  bgez       $s4, .L80043968
    /* 34160 80043960 21208002 */   addu      $a0, $s4, $zero
    /* 34164 80043964 03008426 */  addiu      $a0, $s4, 0x3
  .L80043968:
    /* 34168 80043968 AA2A063C */  lui        $a2, (0x2AAAAAAB >> 16)
    /* 3416C 8004396C ABAAC634 */  ori        $a2, $a2, (0x2AAAAAAB & 0xFFFF)
    /* 34170 80043970 00111400 */  sll        $v0, $s4, 4
    /* 34174 80043974 23105400 */  subu       $v0, $v0, $s4
    /* 34178 80043978 B4000324 */  addiu      $v1, $zero, 0xB4
    /* 3417C 8004397C 23986200 */  subu       $s3, $v1, $v0
    /* 34180 80043980 21900000 */  addu       $s2, $zero, $zero
    /* 34184 80043984 21880000 */  addu       $s1, $zero, $zero
    /* 34188 80043988 40181400 */  sll        $v1, $s4, 1
    /* 3418C 8004398C 21187400 */  addu       $v1, $v1, $s4
    /* 34190 80043990 C0280300 */  sll        $a1, $v1, 3
    /* 34194 80043994 2128B400 */  addu       $a1, $a1, $s4
    /* 34198 80043998 40280500 */  sll        $a1, $a1, 1
    /* 3419C 8004399C 23280500 */  negu       $a1, $a1
    /* 341A0 800439A0 1800A600 */  mult       $a1, $a2
    /* 341A4 800439A4 83100400 */  sra        $v0, $a0, 2
    /* 341A8 800439A8 8C000424 */  addiu      $a0, $zero, 0x8C
    /* 341AC 800439AC 23108200 */  subu       $v0, $a0, $v0
    /* 341B0 800439B0 FFFF4230 */  andi       $v0, $v0, 0xFFFF
    /* 341B4 800439B4 23209400 */  subu       $a0, $a0, $s4
    /* 341B8 800439B8 FFFF8430 */  andi       $a0, $a0, 0xFFFF
    /* 341BC 800439BC 1280013C */  lui        $at, %hi(mScopeArrows + 0x10)
    /* 341C0 800439C0 7C8922AC */  sw         $v0, %lo(mScopeArrows + 0x10)($at)
    /* 341C4 800439C4 0300023C */  lui        $v0, (0x30000 >> 16)
    /* 341C8 800439C8 80180300 */  sll        $v1, $v1, 2
    /* 341CC 800439CC 23187400 */  subu       $v1, $v1, $s4
    /* 341D0 800439D0 80180300 */  sll        $v1, $v1, 2
    /* 341D4 800439D4 10380000 */  mfhi       $a3
    /* 341D8 800439D8 23188302 */  subu       $v1, $s4, $v1
    /* 341DC 800439DC 25108200 */  or         $v0, $a0, $v0
    /* 341E0 800439E0 18006600 */  mult       $v1, $a2
    /* 341E4 800439E4 1280013C */  lui        $at, %hi(mScopeArrows + 0x14)
    /* 341E8 800439E8 808922AC */  sw         $v0, %lo(mScopeArrows + 0x14)($at)
    /* 341EC 800439EC FDFF023C */  lui        $v0, (0xFFFD0000 >> 16)
    /* 341F0 800439F0 25208200 */  or         $a0, $a0, $v0
    /* 341F4 800439F4 C32F0500 */  sra        $a1, $a1, 31
    /* 341F8 800439F8 1280013C */  lui        $at, %hi(mScopeArrows + 0x18)
    /* 341FC 800439FC 848924AC */  sw         $a0, %lo(mScopeArrows + 0x18)($at)
    /* 34200 80043A00 43100700 */  sra        $v0, $a3, 1
    /* 34204 80043A04 23104500 */  subu       $v0, $v0, $a1
    /* 34208 80043A08 00140200 */  sll        $v0, $v0, 16
    /* 3420C 80043A0C BAFF4234 */  ori        $v0, $v0, 0xFFBA
    /* 34210 80043A10 C31F0300 */  sra        $v1, $v1, 31
    /* 34214 80043A14 1280013C */  lui        $at, %hi(mScopeArrows + 0x2C)
    /* 34218 80043A18 988922AC */  sw         $v0, %lo(mScopeArrows + 0x2C)($at)
    /* 3421C 80043A1C 10400000 */  mfhi       $t0
    /* 34220 80043A20 43100800 */  sra        $v0, $t0, 1
    /* 34224 80043A24 23104300 */  subu       $v0, $v0, $v1
    /* 34228 80043A28 00140200 */  sll        $v0, $v0, 16
    /* 3422C 80043A2C BEFF4334 */  ori        $v1, $v0, 0xFFBE
    /* 34230 80043A30 B6FF4234 */  ori        $v0, $v0, 0xFFB6
    /* 34234 80043A34 1280013C */  lui        $at, %hi(mScopeArrows + 0x30)
    /* 34238 80043A38 9C8923AC */  sw         $v1, %lo(mScopeArrows + 0x30)($at)
    /* 3423C 80043A3C 1280013C */  lui        $at, %hi(mScopeArrows + 0x34)
    /* 34240 80043A40 A08922AC */  sw         $v0, %lo(mScopeArrows + 0x34)($at)
  .L80043A44:
    /* 34244 80043A44 B802828F */  lw         $v0, %gp_rel(mDirectionSpritesV)($gp)
    /* 34248 80043A48 01000524 */  addiu      $a1, $zero, 0x1
    /* 3424C 80043A4C 21805100 */  addu       $s0, $v0, $s1
    /* 34250 80043A50 CF5F030C */  jal        EGSTextureSetSpriteTransparency
    /* 34254 80043A54 21200002 */   addu      $a0, $s0, $zero
    /* 34258 80043A58 06000286 */  lh         $v0, 0x6($s0)
    /* 3425C 80043A5C 00000000 */  nop
    /* 34260 80043A60 21184000 */  addu       $v1, $v0, $zero
    /* 34264 80043A64 01FF4228 */  slti       $v0, $v0, -0xFF
    /* 34268 80043A68 02004014 */  bnez       $v0, .L80043A74
    /* 3426C 80043A6C 21107300 */   addu      $v0, $v1, $s3
    /* 34270 80043A70 060002A6 */  sh         $v0, 0x6($s0)
  .L80043A74:
    /* 34274 80043A74 01005226 */  addiu      $s2, $s2, 0x1
    /* 34278 80043A78 0500422A */  slti       $v0, $s2, 0x5
    /* 3427C 80043A7C F1FF4014 */  bnez       $v0, .L80043A44
    /* 34280 80043A80 2C003126 */   addiu     $s1, $s1, 0x2C
    /* 34284 80043A84 21900000 */  addu       $s2, $zero, $zero
    /* 34288 80043A88 21880000 */  addu       $s1, $zero, $zero
  .L80043A8C:
    /* 3428C 80043A8C BC02828F */  lw         $v0, %gp_rel(mDirectionSpritesH)($gp)
    /* 34290 80043A90 01000524 */  addiu      $a1, $zero, 0x1
    /* 34294 80043A94 21805100 */  addu       $s0, $v0, $s1
    /* 34298 80043A98 CF5F030C */  jal        EGSTextureSetSpriteTransparency
    /* 3429C 80043A9C 21200002 */   addu      $a0, $s0, $zero
    /* 342A0 80043AA0 04000286 */  lh         $v0, 0x4($s0)
    /* 342A4 80043AA4 00000000 */  nop
    /* 342A8 80043AA8 21184000 */  addu       $v1, $v0, $zero
    /* 342AC 80043AAC 01FF4228 */  slti       $v0, $v0, -0xFF
    /* 342B0 80043AB0 02004014 */  bnez       $v0, .L80043ABC
    /* 342B4 80043AB4 23107300 */   subu      $v0, $v1, $s3
    /* 342B8 80043AB8 040002A6 */  sh         $v0, 0x4($s0)
  .L80043ABC:
    /* 342BC 80043ABC 01005226 */  addiu      $s2, $s2, 0x1
    /* 342C0 80043AC0 0800422A */  slti       $v0, $s2, 0x8
    /* 342C4 80043AC4 F1FF4014 */  bnez       $v0, .L80043A8C
    /* 342C8 80043AC8 2C003126 */   addiu     $s1, $s1, 0x2C
    /* 342CC 80043ACC 01000224 */  addiu      $v0, $zero, 0x1
  .L80043AD0:
    /* 342D0 80043AD0 4C00BF8F */  lw         $ra, 0x4C($sp)
    /* 342D4 80043AD4 4800BE8F */  lw         $fp, 0x48($sp)
    /* 342D8 80043AD8 4400B78F */  lw         $s7, 0x44($sp)
    /* 342DC 80043ADC 4000B68F */  lw         $s6, 0x40($sp)
    /* 342E0 80043AE0 3C00B58F */  lw         $s5, 0x3C($sp)
    /* 342E4 80043AE4 3800B48F */  lw         $s4, 0x38($sp)
    /* 342E8 80043AE8 3400B38F */  lw         $s3, 0x34($sp)
    /* 342EC 80043AEC 3000B28F */  lw         $s2, 0x30($sp)
    /* 342F0 80043AF0 2C00B18F */  lw         $s1, 0x2C($sp)
    /* 342F4 80043AF4 2800B08F */  lw         $s0, 0x28($sp)
    /* 342F8 80043AF8 5000BD27 */  addiu      $sp, $sp, 0x50
    /* 342FC 80043AFC 0800E003 */  jr         $ra
    /* 34300 80043B00 00000000 */   nop
endlabel InterfaceModeNightvisionAnimate
.endif
