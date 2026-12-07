# split_parts
.if INC_PART == 1
.endif
.if INC_PART == 2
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
.endif
