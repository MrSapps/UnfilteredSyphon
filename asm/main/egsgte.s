/* egsgte: hand-written GTE lighting/transform routines. */
.include "macro.inc"

.set noat
.set noreorder

.section .text, "ax"

/* Handwritten function */

glabel EGSDisplayRunAnimatedLights
    /* B1DE0 800C15E0 94FFBD27 */  addiu      $sp, $sp, -0x6C
    /* B1DE4 800C15E4 1800B1AF */  sw         $s1, 0x18($sp)
    /* B1DE8 800C15E8 1C00B2AF */  sw         $s2, 0x1C($sp)
    /* B1DEC 800C15EC 2000B3AF */  sw         $s3, 0x20($sp)
    /* B1DF0 800C15F0 2400B4AF */  sw         $s4, 0x24($sp)
    /* B1DF4 800C15F4 2800B5AF */  sw         $s5, 0x28($sp)
    /* B1DF8 800C15F8 2C00B6AF */  sw         $s6, 0x2C($sp)
    /* B1DFC 800C15FC 3000B7AF */  sw         $s7, 0x30($sp)
    /* B1E00 800C1600 3400B0AF */  sw         $s0, 0x34($sp)
    /* B1E04 800C1604 3800BFAF */  sw         $ra, 0x38($sp)
    /* B1E08 800C1608 3C00BEAF */  sw         $fp, 0x3C($sp)
    /* B1E0C 800C160C 8000888C */  lw         $t0, 0x80($a0)
    /* B1E10 800C1610 00000000 */  nop
    /* B1E14 800C1614 8F000011 */  beqz       $t0, .L800C1854
    /* B1E18 800C1618 10001824 */   addiu     $t8, $zero, 0x10
  .L800C161C:
    /* B1E1C 800C161C 8D000013 */  beqz       $t8, .L800C1854
    /* B1E20 800C1620 00000A95 */   lhu       $t2, 0x0($t0)
    /* B1E24 800C1624 00000000 */  nop
    /* B1E28 800C1628 FFFF0134 */  ori        $at, $zero, 0xFFFF
    /* B1E2C 800C162C 22584101 */  sub        $t3, $t2, $at /* handwritten instruction */
    /* B1E30 800C1630 88006011 */  beqz       $t3, .L800C1854
    /* B1E34 800C1634 04000825 */   addiu     $t0, $t0, 0x4
    /* B1E38 800C1638 00804B31 */  andi       $t3, $t2, 0x8000
    /* B1E3C 800C163C F7FF6011 */  beqz       $t3, .L800C161C
    /* B1E40 800C1640 FFFF1823 */   addi      $t8, $t8, -0x1 /* handwritten instruction */
    /* B1E44 800C1644 8000898C */  lw         $t1, 0x80($a0)
    /* B1E48 800C1648 FEFF1195 */  lhu        $s1, -0x2($t0)
    /* B1E4C 800C164C 00000000 */  nop
    /* B1E50 800C1650 21882902 */  addu       $s1, $s1, $t1
    /* B1E54 800C1654 0800298E */  lw         $t1, 0x8($s1)
    /* B1E58 800C1658 00000000 */  nop
    /* B1E5C 800C165C 0A002015 */  bnez       $t1, .L800C1688
    /* B1E60 800C1660 00000000 */   nop
    /* B1E64 800C1664 10002926 */  addiu      $t1, $s1, 0x10
    /* B1E68 800C1668 00FF0B3C */  lui        $t3, (0xFF00C001 >> 16)
    /* B1E6C 800C166C 01C06B35 */  ori        $t3, $t3, (0xFF00C001 & 0xFFFF)
  .L800C1670:
    /* B1E70 800C1670 00002A8D */  lw         $t2, 0x0($t1)
    /* B1E74 800C1674 00000000 */  nop
    /* B1E78 800C1678 FDFF4B15 */  bne        $t2, $t3, .L800C1670
    /* B1E7C 800C167C 04002925 */   addiu     $t1, $t1, 0x4
    /* B1E80 800C1680 FCFF2921 */  addi       $t1, $t1, -0x4 /* handwritten instruction */
    /* B1E84 800C1684 080029AE */  sw         $t1, 0x8($s1)
  .L800C1688:
    /* B1E88 800C1688 0C002F8E */  lw         $t7, 0xC($s1)
    /* B1E8C 800C168C 00002A8D */  lw         $t2, 0x0($t1)
    /* B1E90 800C1690 00000000 */  nop
    /* B1E94 800C1694 FF004A31 */  andi       $t2, $t2, 0xFF
    /* B1E98 800C1698 04002AAE */  sw         $t2, 0x4($s1)
    /* B1E9C 800C169C 04002925 */  addiu      $t1, $t1, 0x4
  .L800C16A0:
    /* B1EA0 800C16A0 00002A8D */  lw         $t2, 0x0($t1)
    /* B1EA4 800C16A4 00000000 */  nop
    /* B1EA8 800C16A8 32004005 */  bltz       $t2, .L800C1774
    /* B1EAC 800C16AC 026E0A00 */   srl       $t5, $t2, 24
    /* B1EB0 800C16B0 C0680D00 */  sll        $t5, $t5, 3
    /* B1EB4 800C16B4 2068B201 */  add        $t5, $t5, $s2 /* handwritten instruction */
    /* B1EB8 800C16B8 0600AE95 */  lhu        $t6, 0x6($t5)
    /* B1EBC 800C16BC 005A0A00 */  sll        $t3, $t2, 8
    /* B1EC0 800C16C0 035E0B00 */  sra        $t3, $t3, 24
    /* B1EC4 800C16C4 C2610E00 */  srl        $t4, $t6, 7
    /* B1EC8 800C16C8 F8008C31 */  andi       $t4, $t4, 0xF8
    /* B1ECC 800C16CC 0300E005 */  bltz       $t7, .L800C16DC
    /* B1ED0 800C16D0 00000000 */   nop
    /* B1ED4 800C16D4 B8050308 */  j          .L800C16E0
    /* B1ED8 800C16D8 20586C01 */   add       $t3, $t3, $t4 /* handwritten instruction */
  .L800C16DC:
    /* B1EDC 800C16DC 22588B01 */  sub        $t3, $t4, $t3 /* handwritten instruction */
  .L800C16E0:
    /* B1EE0 800C16E0 00017931 */  andi       $t9, $t3, 0x100
    /* B1EE4 800C16E4 4B002017 */  bnez       $t9, .L800C1814
    /* B1EE8 800C16E8 C2A00B00 */   srl       $s4, $t3, 3
    /* B1EEC 800C16EC 80A21400 */  sll        $s4, $s4, 10
    /* B1EF0 800C16F0 005C0A00 */  sll        $t3, $t2, 16
    /* B1EF4 800C16F4 035E0B00 */  sra        $t3, $t3, 24
    /* B1EF8 800C16F8 82600E00 */  srl        $t4, $t6, 2
    /* B1EFC 800C16FC F8008C31 */  andi       $t4, $t4, 0xF8
    /* B1F00 800C1700 0300E005 */  bltz       $t7, .L800C1710
    /* B1F04 800C1704 00000000 */   nop
    /* B1F08 800C1708 C5050308 */  j          .L800C1714
    /* B1F0C 800C170C 20586C01 */   add       $t3, $t3, $t4 /* handwritten instruction */
  .L800C1710:
    /* B1F10 800C1710 22588B01 */  sub        $t3, $t4, $t3 /* handwritten instruction */
  .L800C1714:
    /* B1F14 800C1714 00017931 */  andi       $t9, $t3, 0x100
    /* B1F18 800C1718 20A8AB02 */  add        $s5, $s5, $t3 /* handwritten instruction */
    /* B1F1C 800C171C 3D002017 */  bnez       $t9, .L800C1814
    /* B1F20 800C1720 00000000 */   nop
    /* B1F24 800C1724 C2080B00 */  srl        $at, $t3, 3
    /* B1F28 800C1728 40090100 */  sll        $at, $at, 5
    /* B1F2C 800C172C 25A08102 */  or         $s4, $s4, $at
    /* B1F30 800C1730 005E0A00 */  sll        $t3, $t2, 24
    /* B1F34 800C1734 035E0B00 */  sra        $t3, $t3, 24
    /* B1F38 800C1738 C0600E00 */  sll        $t4, $t6, 3
    /* B1F3C 800C173C F8008C31 */  andi       $t4, $t4, 0xF8
    /* B1F40 800C1740 0300E005 */  bltz       $t7, .L800C1750
    /* B1F44 800C1744 00000000 */   nop
    /* B1F48 800C1748 D5050308 */  j          .L800C1754
    /* B1F4C 800C174C 20586C01 */   add       $t3, $t3, $t4 /* handwritten instruction */
  .L800C1750:
    /* B1F50 800C1750 22588B01 */  sub        $t3, $t4, $t3 /* handwritten instruction */
  .L800C1754:
    /* B1F54 800C1754 00017931 */  andi       $t9, $t3, 0x100
    /* B1F58 800C1758 2E002017 */  bnez       $t9, .L800C1814
    /* B1F5C 800C175C 00000000 */   nop
    /* B1F60 800C1760 C2080B00 */  srl        $at, $t3, 3
    /* B1F64 800C1764 25A08102 */  or         $s4, $s4, $at
    /* B1F68 800C1768 0600B4A5 */  sh         $s4, 0x6($t5)
    /* B1F6C 800C176C A8050308 */  j          .L800C16A0
    /* B1F70 800C1770 04002925 */   addiu     $t1, $t1, 0x4
  .L800C1774:
    /* B1F74 800C1774 00FF4B31 */  andi       $t3, $t2, 0xFF00
    /* B1F78 800C1778 29006011 */  beqz       $t3, .L800C1820
    /* B1F7C 800C177C 00A84B31 */   andi      $t3, $t2, 0xA800
    /* B1F80 800C1780 26006011 */  beqz       $t3, .L800C181C
    /* B1F84 800C1784 00084B31 */   andi      $t3, $t2, 0x800
    /* B1F88 800C1788 04002C8E */  lw         $t4, 0x4($s1)
    /* B1F8C 800C178C 08006011 */  beqz       $t3, .L800C17B0
    /* B1F90 800C1790 FFFF8C21 */   addi      $t4, $t4, -0x1 /* handwritten instruction */
    /* B1F94 800C1794 0C002F8E */  lw         $t7, 0xC($s1)
    /* B1F98 800C1798 00000000 */  nop
    /* B1F9C 800C179C 0400E005 */  bltz       $t7, .L800C17B0
    /* B1FA0 800C17A0 00000000 */   nop
    /* B1FA4 800C17A4 22780F00 */  neg        $t7, $t7 /* handwritten instruction */
    /* B1FA8 800C17A8 0C002FAE */  sw         $t7, 0xC($s1)
    /* B1FAC 800C17AC 01008C25 */  addiu      $t4, $t4, 0x1
  .L800C17B0:
    /* B1FB0 800C17B0 0C002F8E */  lw         $t7, 0xC($s1)
    /* B1FB4 800C17B4 00000000 */  nop
    /* B1FB8 800C17B8 1000E01D */  bgtz       $t7, .L800C17FC
    /* B1FBC 800C17BC 00000000 */   nop
    /* B1FC0 800C17C0 10008011 */  beqz       $t4, .L800C1804
    /* B1FC4 800C17C4 00000000 */   nop
    /* B1FC8 800C17C8 FCFF2921 */  addi       $t1, $t1, -0x4 /* handwritten instruction */
    /* B1FCC 800C17CC 00C08C35 */  ori        $t4, $t4, 0xC000
  .L800C17D0:
    /* B1FD0 800C17D0 00FF0A3C */  lui        $t2, (0xFF000000 >> 16)
    /* B1FD4 800C17D4 25608A01 */  or         $t4, $t4, $t2
    /* B1FD8 800C17D8 00200B24 */  addiu      $t3, $zero, 0x2000
    /* B1FDC 800C17DC 27586001 */  not        $t3, $t3
  .L800C17E0:
    /* B1FE0 800C17E0 00002A8D */  lw         $t2, 0x0($t1)
    /* B1FE4 800C17E4 00000000 */  nop
    /* B1FE8 800C17E8 24504B01 */  and        $t2, $t2, $t3
    /* B1FEC 800C17EC 22504C01 */  sub        $t2, $t2, $t4 /* handwritten instruction */
    /* B1FF0 800C17F0 FBFF4015 */  bnez       $t2, .L800C17E0
    /* B1FF4 800C17F4 FCFF2921 */   addi      $t1, $t1, -0x4 /* handwritten instruction */
    /* B1FF8 800C17F8 04002921 */  addi       $t1, $t1, 0x4 /* handwritten instruction */
  .L800C17FC:
    /* B1FFC 800C17FC 87050308 */  j          .L800C161C
    /* B2000 800C1800 080029AE */   sw        $t1, 0x8($s1)
  .L800C1804:
    /* B2004 800C1804 01C00C34 */  ori        $t4, $zero, 0xC001
    /* B2008 800C1808 0C002CAE */  sw         $t4, 0xC($s1)
    /* B200C 800C180C F4050308 */  j          .L800C17D0
    /* B2010 800C1810 FCFF2921 */   addi      $t1, $t1, -0x4 /* handwritten instruction */
  .L800C1814:
    /* B2014 800C1814 A8050308 */  j          .L800C16A0
    /* B2018 800C1818 04002925 */   addiu     $t1, $t1, 0x4
  .L800C181C:
    /* B201C 800C181C 0D200000 */  break      0, 128
  .L800C1820:
    /* B2020 800C1820 FF004B31 */  andi       $t3, $t2, 0xFF
    /* B2024 800C1824 01FF6C21 */  addi       $t4, $t3, -0xFF /* handwritten instruction */
    /* B2028 800C1828 7CFF8011 */  beqz       $t4, .L800C161C
    /* B202C 800C182C 80580B00 */   sll       $t3, $t3, 2
    /* B2030 800C1830 04008C24 */  addiu      $t4, $a0, 0x4
    /* B2034 800C1834 20608B01 */  add        $t4, $t4, $t3 /* handwritten instruction */
    /* B2038 800C1838 00008C8D */  lw         $t4, 0x0($t4)
    /* B203C 800C183C 00000000 */  nop
    /* B2040 800C1840 2400928D */  lw         $s2, 0x24($t4)
    /* B2044 800C1844 00000000 */  nop
    /* B2048 800C1848 20904C02 */  add        $s2, $s2, $t4 /* handwritten instruction */
    /* B204C 800C184C A8050308 */  j          .L800C16A0
    /* B2050 800C1850 04002925 */   addiu     $t1, $t1, 0x4
  .L800C1854:
    /* B2054 800C1854 3C00BE8F */  lw         $fp, 0x3C($sp)
    /* B2058 800C1858 3800BF8F */  lw         $ra, 0x38($sp)
    /* B205C 800C185C 3400B08F */  lw         $s0, 0x34($sp)
    /* B2060 800C1860 3000B78F */  lw         $s7, 0x30($sp)
    /* B2064 800C1864 2C00B68F */  lw         $s6, 0x2C($sp)
    /* B2068 800C1868 2800B58F */  lw         $s5, 0x28($sp)
    /* B206C 800C186C 2400B48F */  lw         $s4, 0x24($sp)
    /* B2070 800C1870 2000B38F */  lw         $s3, 0x20($sp)
    /* B2074 800C1874 1C00B28F */  lw         $s2, 0x1C($sp)
    /* B2078 800C1878 1800B18F */  lw         $s1, 0x18($sp)
    /* B207C 800C187C 6C00BD27 */  addiu      $sp, $sp, 0x6C
    /* B2080 800C1880 0800E003 */  jr         $ra
    /* B2084 800C1884 00000000 */   nop
endlabel EGSDisplayRunAnimatedLights

/* Handwritten function */

glabel EGSDisplayKillAnimatedLight
    /* B2088 800C1888 94FFBD27 */  addiu      $sp, $sp, -0x6C
    /* B208C 800C188C 1800B1AF */  sw         $s1, 0x18($sp)
    /* B2090 800C1890 1C00B2AF */  sw         $s2, 0x1C($sp)
    /* B2094 800C1894 2000B3AF */  sw         $s3, 0x20($sp)
    /* B2098 800C1898 2400B4AF */  sw         $s4, 0x24($sp)
    /* B209C 800C189C 2800B5AF */  sw         $s5, 0x28($sp)
    /* B20A0 800C18A0 2C00B6AF */  sw         $s6, 0x2C($sp)
    /* B20A4 800C18A4 3000B7AF */  sw         $s7, 0x30($sp)
    /* B20A8 800C18A8 3400B0AF */  sw         $s0, 0x34($sp)
    /* B20AC 800C18AC 3800BFAF */  sw         $ra, 0x38($sp)
    /* B20B0 800C18B0 3C00BEAF */  sw         $fp, 0x3C($sp)
    /* B20B4 800C18B4 8000888C */  lw         $t0, 0x80($a0)
    /* B20B8 800C18B8 00000000 */  nop
    /* B20BC 800C18BC 94000011 */  beqz       $t0, .L800C1B10
    /* B20C0 800C18C0 10001824 */   addiu     $t8, $zero, 0x10
  .L800C18C4:
    /* B20C4 800C18C4 92000013 */  beqz       $t8, .L800C1B10
    /* B20C8 800C18C8 00000A95 */   lhu       $t2, 0x0($t0)
    /* B20CC 800C18CC 00000000 */  nop
    /* B20D0 800C18D0 FFFF0134 */  ori        $at, $zero, 0xFFFF
    /* B20D4 800C18D4 22584101 */  sub        $t3, $t2, $at /* handwritten instruction */
    /* B20D8 800C18D8 8D006011 */  beqz       $t3, .L800C1B10
    /* B20DC 800C18DC 04000825 */   addiu     $t0, $t0, 0x4
    /* B20E0 800C18E0 FF0F4B31 */  andi       $t3, $t2, 0xFFF
    /* B20E4 800C18E4 03006511 */  beq        $t3, $a1, .L800C18F4
    /* B20E8 800C18E8 00000000 */   nop
    /* B20EC 800C18EC 31060308 */  j          .L800C18C4
    /* B20F0 800C18F0 FFFF1823 */   addi      $t8, $t8, -0x1 /* handwritten instruction */
  .L800C18F4:
    /* B20F4 800C18F4 00804B31 */  andi       $t3, $t2, 0x8000
    /* B20F8 800C18F8 F2FF6011 */  beqz       $t3, .L800C18C4
    /* B20FC 800C18FC FFFF1823 */   addi      $t8, $t8, -0x1 /* handwritten instruction */
    /* B2100 800C1900 FFFF0934 */  ori        $t1, $zero, 0xFFFF
    /* B2104 800C1904 FCFF09A5 */  sh         $t1, -0x4($t0)
  .L800C1908:
    /* B2108 800C1908 8000898C */  lw         $t1, 0x80($a0)
    /* B210C 800C190C FEFF1195 */  lhu        $s1, -0x2($t0)
    /* B2110 800C1910 00000000 */  nop
    /* B2114 800C1914 21882902 */  addu       $s1, $s1, $t1
    /* B2118 800C1918 0800298E */  lw         $t1, 0x8($s1)
    /* B211C 800C191C 00000000 */  nop
    /* B2120 800C1920 0A002015 */  bnez       $t1, .L800C194C
    /* B2124 800C1924 00000000 */   nop
    /* B2128 800C1928 10002926 */  addiu      $t1, $s1, 0x10
    /* B212C 800C192C 00FF0B3C */  lui        $t3, (0xFF00C001 >> 16)
    /* B2130 800C1930 01C06B35 */  ori        $t3, $t3, (0xFF00C001 & 0xFFFF)
  .L800C1934:
    /* B2134 800C1934 00002A8D */  lw         $t2, 0x0($t1)
    /* B2138 800C1938 00000000 */  nop
    /* B213C 800C193C FDFF4B15 */  bne        $t2, $t3, .L800C1934
    /* B2140 800C1940 04002925 */   addiu     $t1, $t1, 0x4
    /* B2144 800C1944 FCFF2921 */  addi       $t1, $t1, -0x4 /* handwritten instruction */
    /* B2148 800C1948 080029AE */  sw         $t1, 0x8($s1)
  .L800C194C:
    /* B214C 800C194C 0C002F8E */  lw         $t7, 0xC($s1)
    /* B2150 800C1950 00002A8D */  lw         $t2, 0x0($t1)
    /* B2154 800C1954 00000000 */  nop
    /* B2158 800C1958 FF004A31 */  andi       $t2, $t2, 0xFF
    /* B215C 800C195C 04002AAE */  sw         $t2, 0x4($s1)
    /* B2160 800C1960 04002925 */  addiu      $t1, $t1, 0x4
  .L800C1964:
    /* B2164 800C1964 00002A8D */  lw         $t2, 0x0($t1)
    /* B2168 800C1968 00000000 */  nop
    /* B216C 800C196C 32004005 */  bltz       $t2, .L800C1A38
    /* B2170 800C1970 026E0A00 */   srl       $t5, $t2, 24
    /* B2174 800C1974 C0680D00 */  sll        $t5, $t5, 3
    /* B2178 800C1978 2068B201 */  add        $t5, $t5, $s2 /* handwritten instruction */
    /* B217C 800C197C 0600AE95 */  lhu        $t6, 0x6($t5)
    /* B2180 800C1980 005A0A00 */  sll        $t3, $t2, 8
    /* B2184 800C1984 035E0B00 */  sra        $t3, $t3, 24
    /* B2188 800C1988 C2610E00 */  srl        $t4, $t6, 7
    /* B218C 800C198C F8008C31 */  andi       $t4, $t4, 0xF8
    /* B2190 800C1990 0300E005 */  bltz       $t7, .L800C19A0
    /* B2194 800C1994 00000000 */   nop
    /* B2198 800C1998 69060308 */  j          .L800C19A4
    /* B219C 800C199C 20586C01 */   add       $t3, $t3, $t4 /* handwritten instruction */
  .L800C19A0:
    /* B21A0 800C19A0 22588B01 */  sub        $t3, $t4, $t3 /* handwritten instruction */
  .L800C19A4:
    /* B21A4 800C19A4 00017931 */  andi       $t9, $t3, 0x100
    /* B21A8 800C19A8 49002017 */  bnez       $t9, .L800C1AD0
    /* B21AC 800C19AC C2A00B00 */   srl       $s4, $t3, 3
    /* B21B0 800C19B0 80A21400 */  sll        $s4, $s4, 10
    /* B21B4 800C19B4 005C0A00 */  sll        $t3, $t2, 16
    /* B21B8 800C19B8 035E0B00 */  sra        $t3, $t3, 24
    /* B21BC 800C19BC 82600E00 */  srl        $t4, $t6, 2
    /* B21C0 800C19C0 F8008C31 */  andi       $t4, $t4, 0xF8
    /* B21C4 800C19C4 0300E005 */  bltz       $t7, .L800C19D4
    /* B21C8 800C19C8 00000000 */   nop
    /* B21CC 800C19CC 76060308 */  j          .L800C19D8
    /* B21D0 800C19D0 20586C01 */   add       $t3, $t3, $t4 /* handwritten instruction */
  .L800C19D4:
    /* B21D4 800C19D4 22588B01 */  sub        $t3, $t4, $t3 /* handwritten instruction */
  .L800C19D8:
    /* B21D8 800C19D8 00017931 */  andi       $t9, $t3, 0x100
    /* B21DC 800C19DC 20A8AB02 */  add        $s5, $s5, $t3 /* handwritten instruction */
    /* B21E0 800C19E0 3B002017 */  bnez       $t9, .L800C1AD0
    /* B21E4 800C19E4 00000000 */   nop
    /* B21E8 800C19E8 C2080B00 */  srl        $at, $t3, 3
    /* B21EC 800C19EC 40090100 */  sll        $at, $at, 5
    /* B21F0 800C19F0 25A08102 */  or         $s4, $s4, $at
    /* B21F4 800C19F4 005E0A00 */  sll        $t3, $t2, 24
    /* B21F8 800C19F8 035E0B00 */  sra        $t3, $t3, 24
    /* B21FC 800C19FC C0600E00 */  sll        $t4, $t6, 3
    /* B2200 800C1A00 F8008C31 */  andi       $t4, $t4, 0xF8
    /* B2204 800C1A04 0300E005 */  bltz       $t7, .L800C1A14
    /* B2208 800C1A08 00000000 */   nop
    /* B220C 800C1A0C 86060308 */  j          .L800C1A18
    /* B2210 800C1A10 20586C01 */   add       $t3, $t3, $t4 /* handwritten instruction */
  .L800C1A14:
    /* B2214 800C1A14 22588B01 */  sub        $t3, $t4, $t3 /* handwritten instruction */
  .L800C1A18:
    /* B2218 800C1A18 00017931 */  andi       $t9, $t3, 0x100
    /* B221C 800C1A1C 2C002017 */  bnez       $t9, .L800C1AD0
    /* B2220 800C1A20 00000000 */   nop
    /* B2224 800C1A24 C2080B00 */  srl        $at, $t3, 3
    /* B2228 800C1A28 25A08102 */  or         $s4, $s4, $at
    /* B222C 800C1A2C 0600B4A5 */  sh         $s4, 0x6($t5)
    /* B2230 800C1A30 59060308 */  j          .L800C1964
    /* B2234 800C1A34 04002925 */   addiu     $t1, $t1, 0x4
  .L800C1A38:
    /* B2238 800C1A38 00FF4B31 */  andi       $t3, $t2, 0xFF00
    /* B223C 800C1A3C 27006011 */  beqz       $t3, .L800C1ADC
    /* B2240 800C1A40 00A84B31 */   andi      $t3, $t2, 0xA800
    /* B2244 800C1A44 24006011 */  beqz       $t3, .L800C1AD8
    /* B2248 800C1A48 00084B31 */   andi      $t3, $t2, 0x800
    /* B224C 800C1A4C 04002C8E */  lw         $t4, 0x4($s1)
    /* B2250 800C1A50 08006011 */  beqz       $t3, .L800C1A74
    /* B2254 800C1A54 FFFF8C21 */   addi      $t4, $t4, -0x1 /* handwritten instruction */
    /* B2258 800C1A58 0C002F8E */  lw         $t7, 0xC($s1)
    /* B225C 800C1A5C 00000000 */  nop
    /* B2260 800C1A60 0400E005 */  bltz       $t7, .L800C1A74
    /* B2264 800C1A64 00000000 */   nop
    /* B2268 800C1A68 22780F00 */  neg        $t7, $t7 /* handwritten instruction */
    /* B226C 800C1A6C 0C002FAE */  sw         $t7, 0xC($s1)
    /* B2270 800C1A70 01008C25 */  addiu      $t4, $t4, 0x1
  .L800C1A74:
    /* B2274 800C1A74 0C002F8E */  lw         $t7, 0xC($s1)
    /* B2278 800C1A78 00000000 */  nop
    /* B227C 800C1A7C 1000E01D */  bgtz       $t7, .L800C1AC0
    /* B2280 800C1A80 00000000 */   nop
    /* B2284 800C1A84 10008005 */  bltz       $t4, .L800C1AC8
    /* B2288 800C1A88 00000000 */   nop
    /* B228C 800C1A8C FCFF2921 */  addi       $t1, $t1, -0x4 /* handwritten instruction */
    /* B2290 800C1A90 00C08C35 */  ori        $t4, $t4, 0xC000
    /* B2294 800C1A94 00FF0A3C */  lui        $t2, (0xFF000000 >> 16)
    /* B2298 800C1A98 25608A01 */  or         $t4, $t4, $t2
    /* B229C 800C1A9C 00200B24 */  addiu      $t3, $zero, 0x2000
    /* B22A0 800C1AA0 27586001 */  not        $t3, $t3
  .L800C1AA4:
    /* B22A4 800C1AA4 00002A8D */  lw         $t2, 0x0($t1)
    /* B22A8 800C1AA8 00000000 */  nop
    /* B22AC 800C1AAC 24504B01 */  and        $t2, $t2, $t3
    /* B22B0 800C1AB0 22504C01 */  sub        $t2, $t2, $t4 /* handwritten instruction */
    /* B22B4 800C1AB4 FBFF4015 */  bnez       $t2, .L800C1AA4
    /* B22B8 800C1AB8 FCFF2921 */   addi      $t1, $t1, -0x4 /* handwritten instruction */
    /* B22BC 800C1ABC 04002921 */  addi       $t1, $t1, 0x4 /* handwritten instruction */
  .L800C1AC0:
    /* B22C0 800C1AC0 42060308 */  j          .L800C1908
    /* B22C4 800C1AC4 080029AE */   sw        $t1, 0x8($s1)
  .L800C1AC8:
    /* B22C8 800C1AC8 C4060308 */  j          .L800C1B10
    /* B22CC 800C1ACC 00000000 */   nop
  .L800C1AD0:
    /* B22D0 800C1AD0 59060308 */  j          .L800C1964
    /* B22D4 800C1AD4 04002925 */   addiu     $t1, $t1, 0x4
  .L800C1AD8:
    /* B22D8 800C1AD8 0D200000 */  break      0, 128
  .L800C1ADC:
    /* B22DC 800C1ADC FF004B31 */  andi       $t3, $t2, 0xFF
    /* B22E0 800C1AE0 01FF6C21 */  addi       $t4, $t3, -0xFF /* handwritten instruction */
    /* B22E4 800C1AE4 77FF8011 */  beqz       $t4, .L800C18C4
    /* B22E8 800C1AE8 80580B00 */   sll       $t3, $t3, 2
    /* B22EC 800C1AEC 04008C24 */  addiu      $t4, $a0, 0x4
    /* B22F0 800C1AF0 20608B01 */  add        $t4, $t4, $t3 /* handwritten instruction */
    /* B22F4 800C1AF4 00008C8D */  lw         $t4, 0x0($t4)
    /* B22F8 800C1AF8 00000000 */  nop
    /* B22FC 800C1AFC 2400928D */  lw         $s2, 0x24($t4)
    /* B2300 800C1B00 00000000 */  nop
    /* B2304 800C1B04 20904C02 */  add        $s2, $s2, $t4 /* handwritten instruction */
    /* B2308 800C1B08 59060308 */  j          .L800C1964
    /* B230C 800C1B0C 04002925 */   addiu     $t1, $t1, 0x4
  .L800C1B10:
    /* B2310 800C1B10 3C00BE8F */  lw         $fp, 0x3C($sp)
    /* B2314 800C1B14 3800BF8F */  lw         $ra, 0x38($sp)
    /* B2318 800C1B18 3400B08F */  lw         $s0, 0x34($sp)
    /* B231C 800C1B1C 3000B78F */  lw         $s7, 0x30($sp)
    /* B2320 800C1B20 2C00B68F */  lw         $s6, 0x2C($sp)
    /* B2324 800C1B24 2800B58F */  lw         $s5, 0x28($sp)
    /* B2328 800C1B28 2400B48F */  lw         $s4, 0x24($sp)
    /* B232C 800C1B2C 2000B38F */  lw         $s3, 0x20($sp)
    /* B2330 800C1B30 1C00B28F */  lw         $s2, 0x1C($sp)
    /* B2334 800C1B34 1800B18F */  lw         $s1, 0x18($sp)
    /* B2338 800C1B38 6C00BD27 */  addiu      $sp, $sp, 0x6C
    /* B233C 800C1B3C 0800E003 */  jr         $ra
    /* B2340 800C1B40 00000000 */   nop
endlabel EGSDisplayKillAnimatedLight


glabel EGSDisplayGetSectorLightArray
    /* B2344 800C1B44 FFFF0824 */  addiu      $t0, $zero, -0x1
    /* B2348 800C1B48 05000411 */  beq        $t0, $a0, .L800C1B60
    /* B234C 800C1B4C 00000000 */   nop
    /* B2350 800C1B50 8000888C */  lw         $t0, 0x80($a0)
    /* B2354 800C1B54 00000000 */  nop
    /* B2358 800C1B58 03000015 */  bnez       $t0, .L800C1B68
    /* B235C 800C1B5C 00000000 */   nop
  .L800C1B60:
    /* B2360 800C1B60 0800E003 */  jr         $ra
    /* B2364 800C1B64 21100000 */   addu      $v0, $zero, $zero
  .L800C1B68:
    /* B2368 800C1B68 0800E003 */  jr         $ra
    /* B236C 800C1B6C 21100001 */   addu      $v0, $t0, $zero
endlabel EGSDisplayGetSectorLightArray

/* Handwritten function */

glabel EGSDisplaySectorLight
    /* B2370 800C1B70 94FFBD27 */  addiu      $sp, $sp, -0x6C
    /* B2374 800C1B74 1800B1AF */  sw         $s1, 0x18($sp)
    /* B2378 800C1B78 1C00B2AF */  sw         $s2, 0x1C($sp)
    /* B237C 800C1B7C 2000B3AF */  sw         $s3, 0x20($sp)
    /* B2380 800C1B80 2400B4AF */  sw         $s4, 0x24($sp)
    /* B2384 800C1B84 2800B5AF */  sw         $s5, 0x28($sp)
    /* B2388 800C1B88 2C00B6AF */  sw         $s6, 0x2C($sp)
    /* B238C 800C1B8C 3000B7AF */  sw         $s7, 0x30($sp)
    /* B2390 800C1B90 3400B0AF */  sw         $s0, 0x34($sp)
    /* B2394 800C1B94 3800BFAF */  sw         $ra, 0x38($sp)
    /* B2398 800C1B98 3C00BEAF */  sw         $fp, 0x3C($sp)
    /* B239C 800C1B9C 6C00A018 */  blez       $a1, .L800C1D50
    /* B23A0 800C1BA0 FFFF0824 */   addiu     $t0, $zero, -0x1
    /* B23A4 800C1BA4 6A000411 */  beq        $t0, $a0, .L800C1D50
    /* B23A8 800C1BA8 00000000 */   nop
    /* B23AC 800C1BAC FF000F3C */  lui        $t7, (0xFFFFFF >> 16)
    /* B23B0 800C1BB0 FFFFEF35 */  ori        $t7, $t7, (0xFFFFFF & 0xFFFF)
    /* B23B4 800C1BB4 8000888C */  lw         $t0, 0x80($a0)
    /* B23B8 800C1BB8 00000000 */  nop
    /* B23BC 800C1BBC 21480001 */  addu       $t1, $t0, $zero
    /* B23C0 800C1BC0 21382001 */  addu       $a3, $t1, $zero
    /* B23C4 800C1BC4 10000A24 */  addiu      $t2, $zero, 0x10
  .L800C1BC8:
    /* B23C8 800C1BC8 61004011 */  beqz       $t2, .L800C1D50
    /* B23CC 800C1BCC 00000000 */   nop
    /* B23D0 800C1BD0 00002B85 */  lh         $t3, 0x0($t1)
    /* B23D4 800C1BD4 00000000 */  nop
    /* B23D8 800C1BD8 22586501 */  sub        $t3, $t3, $a1 /* handwritten instruction */
    /* B23DC 800C1BDC 03006011 */  beqz       $t3, .L800C1BEC
    /* B23E0 800C1BE0 04002925 */   addiu     $t1, $t1, 0x4
    /* B23E4 800C1BE4 F2060308 */  j          .L800C1BC8
    /* B23E8 800C1BE8 FFFF4A21 */   addi      $t2, $t2, -0x1 /* handwritten instruction */
  .L800C1BEC:
    /* B23EC 800C1BEC FEFF2995 */  lhu        $t1, -0x2($t1)
    /* B23F0 800C1BF0 00000000 */  nop
    /* B23F4 800C1BF4 2048E900 */  add        $t1, $a3, $t1 /* handwritten instruction */
  .L800C1BF8:
    /* B23F8 800C1BF8 00002A8D */  lw         $t2, 0x0($t1)
    /* B23FC 800C1BFC 00000000 */  nop
    /* B2400 800C1C00 46004005 */  bltz       $t2, .L800C1D1C
    /* B2404 800C1C04 00000000 */   nop
    /* B2408 800C1C08 026E0A00 */  srl        $t5, $t2, 24
    /* B240C 800C1C0C C0680D00 */  sll        $t5, $t5, 3
    /* B2410 800C1C10 2068B201 */  add        $t5, $t5, $s2 /* handwritten instruction */
    /* B2414 800C1C14 0600AE95 */  lhu        $t6, 0x6($t5)
    /* B2418 800C1C18 24504F01 */  and        $t2, $t2, $t7
    /* B241C 800C1C1C C2F10E00 */  srl        $fp, $t6, 7
    /* B2420 800C1C20 F800DE33 */  andi       $fp, $fp, 0xF8
    /* B2424 800C1C24 02BC0A00 */  srl        $s7, $t2, 16
    /* B2428 800C1C28 FF00F732 */  andi       $s7, $s7, 0xFF
    /* B242C 800C1C2C 2100C010 */  beqz       $a2, .L800C1CB4
    /* B2430 800C1C30 00000000 */   nop
    /* B2434 800C1C34 20F0D703 */  add        $fp, $fp, $s7 /* handwritten instruction */
    /* B2438 800C1C38 0001C12B */  slti       $at, $fp, 0x100
    /* B243C 800C1C3C 02002014 */  bnez       $at, .L800C1C48
    /* B2440 800C1C40 00000000 */   nop
    /* B2444 800C1C44 FF001E24 */  addiu      $fp, $zero, 0xFF
  .L800C1C48:
    /* B2448 800C1C48 C2C81E00 */  srl        $t9, $fp, 3
    /* B244C 800C1C4C 80CA1900 */  sll        $t9, $t9, 10
    /* B2450 800C1C50 C2F10E00 */  srl        $fp, $t6, 7
    /* B2454 800C1C54 F800DE33 */  andi       $fp, $fp, 0xF8
    /* B2458 800C1C58 02BA0A00 */  srl        $s7, $t2, 8
    /* B245C 800C1C5C FF00F732 */  andi       $s7, $s7, 0xFF
    /* B2460 800C1C60 20F0D703 */  add        $fp, $fp, $s7 /* handwritten instruction */
    /* B2464 800C1C64 0001C12B */  slti       $at, $fp, 0x100
    /* B2468 800C1C68 02002014 */  bnez       $at, .L800C1C74
    /* B246C 800C1C6C 00000000 */   nop
    /* B2470 800C1C70 FF001E24 */  addiu      $fp, $zero, 0xFF
  .L800C1C74:
    /* B2474 800C1C74 C2081E00 */  srl        $at, $fp, 3
    /* B2478 800C1C78 40090100 */  sll        $at, $at, 5
    /* B247C 800C1C7C 25C82103 */  or         $t9, $t9, $at
    /* B2480 800C1C80 C0F00E00 */  sll        $fp, $t6, 3
    /* B2484 800C1C84 F800DE33 */  andi       $fp, $fp, 0xF8
    /* B2488 800C1C88 FF005731 */  andi       $s7, $t2, 0xFF
    /* B248C 800C1C8C 20F0D703 */  add        $fp, $fp, $s7 /* handwritten instruction */
    /* B2490 800C1C90 0001C12B */  slti       $at, $fp, 0x100
    /* B2494 800C1C94 02002014 */  bnez       $at, .L800C1CA0
    /* B2498 800C1C98 00000000 */   nop
    /* B249C 800C1C9C FF001E24 */  addiu      $fp, $zero, 0xFF
  .L800C1CA0:
    /* B24A0 800C1CA0 C2081E00 */  srl        $at, $fp, 3
    /* B24A4 800C1CA4 25C82103 */  or         $t9, $t9, $at
    /* B24A8 800C1CA8 0600B9A5 */  sh         $t9, 0x6($t5)
    /* B24AC 800C1CAC FE060308 */  j          .L800C1BF8
    /* B24B0 800C1CB0 04002925 */   addiu     $t1, $t1, 0x4
  .L800C1CB4:
    /* B24B4 800C1CB4 22F0D703 */  sub        $fp, $fp, $s7 /* handwritten instruction */
    /* B24B8 800C1CB8 0200C107 */  bgez       $fp, .L800C1CC4
    /* B24BC 800C1CBC 00000000 */   nop
    /* B24C0 800C1CC0 21F00000 */  addu       $fp, $zero, $zero
  .L800C1CC4:
    /* B24C4 800C1CC4 C2C81E00 */  srl        $t9, $fp, 3
    /* B24C8 800C1CC8 80CA1900 */  sll        $t9, $t9, 10
    /* B24CC 800C1CCC C2F10E00 */  srl        $fp, $t6, 7
    /* B24D0 800C1CD0 F800DE33 */  andi       $fp, $fp, 0xF8
    /* B24D4 800C1CD4 02BA0A00 */  srl        $s7, $t2, 8
    /* B24D8 800C1CD8 FF00F732 */  andi       $s7, $s7, 0xFF
    /* B24DC 800C1CDC 22F0D703 */  sub        $fp, $fp, $s7 /* handwritten instruction */
    /* B24E0 800C1CE0 0200C107 */  bgez       $fp, .L800C1CEC
    /* B24E4 800C1CE4 00000000 */   nop
    /* B24E8 800C1CE8 21F00000 */  addu       $fp, $zero, $zero
  .L800C1CEC:
    /* B24EC 800C1CEC C2081E00 */  srl        $at, $fp, 3
    /* B24F0 800C1CF0 40090100 */  sll        $at, $at, 5
    /* B24F4 800C1CF4 25C82103 */  or         $t9, $t9, $at
    /* B24F8 800C1CF8 C0F00E00 */  sll        $fp, $t6, 3
    /* B24FC 800C1CFC F800DE33 */  andi       $fp, $fp, 0xF8
    /* B2500 800C1D00 FF005731 */  andi       $s7, $t2, 0xFF
    /* B2504 800C1D04 22F0D703 */  sub        $fp, $fp, $s7 /* handwritten instruction */
    /* B2508 800C1D08 0200C107 */  bgez       $fp, .L800C1D14
    /* B250C 800C1D0C 00000000 */   nop
    /* B2510 800C1D10 21F00000 */  addu       $fp, $zero, $zero
  .L800C1D14:
    /* B2514 800C1D14 28070308 */  j          .L800C1CA0
    /* B2518 800C1D18 00000000 */   nop
  .L800C1D1C:
    /* B251C 800C1D1C FF004B31 */  andi       $t3, $t2, 0xFF
    /* B2520 800C1D20 01FF7821 */  addi       $t8, $t3, -0xFF /* handwritten instruction */
    /* B2524 800C1D24 0D000013 */  beqz       $t8, .L800C1D5C
    /* B2528 800C1D28 80580B00 */   sll       $t3, $t3, 2
    /* B252C 800C1D2C 04008C24 */  addiu      $t4, $a0, 0x4
    /* B2530 800C1D30 20608B01 */  add        $t4, $t4, $t3 /* handwritten instruction */
    /* B2534 800C1D34 00008C8D */  lw         $t4, 0x0($t4)
    /* B2538 800C1D38 00000000 */  nop
    /* B253C 800C1D3C 2400928D */  lw         $s2, 0x24($t4)
    /* B2540 800C1D40 00000000 */  nop
    /* B2544 800C1D44 20904C02 */  add        $s2, $s2, $t4 /* handwritten instruction */
    /* B2548 800C1D48 FE060308 */  j          .L800C1BF8
    /* B254C 800C1D4C 04002925 */   addiu     $t1, $t1, 0x4
  .L800C1D50:
    /* B2550 800C1D50 01000224 */  addiu      $v0, $zero, 0x1
    /* B2554 800C1D54 58070308 */  j          .L800C1D60
    /* B2558 800C1D58 00000000 */   nop
  .L800C1D5C:
    /* B255C 800C1D5C 21100000 */  addu       $v0, $zero, $zero
  .L800C1D60:
    /* B2560 800C1D60 3C00BE8F */  lw         $fp, 0x3C($sp)
    /* B2564 800C1D64 3800BF8F */  lw         $ra, 0x38($sp)
    /* B2568 800C1D68 3400B08F */  lw         $s0, 0x34($sp)
    /* B256C 800C1D6C 3000B78F */  lw         $s7, 0x30($sp)
    /* B2570 800C1D70 2C00B68F */  lw         $s6, 0x2C($sp)
    /* B2574 800C1D74 2800B58F */  lw         $s5, 0x28($sp)
    /* B2578 800C1D78 2400B48F */  lw         $s4, 0x24($sp)
    /* B257C 800C1D7C 2000B38F */  lw         $s3, 0x20($sp)
    /* B2580 800C1D80 1C00B28F */  lw         $s2, 0x1C($sp)
    /* B2584 800C1D84 1800B18F */  lw         $s1, 0x18($sp)
    /* B2588 800C1D88 6C00BD27 */  addiu      $sp, $sp, 0x6C
    /* B258C 800C1D8C 0800E003 */  jr         $ra
    /* B2590 800C1D90 00000000 */   nop
endlabel EGSDisplaySectorLight

/* Handwritten function */

glabel EGSMath_VectorSubtract
    /* B2594 800C1D94 0000888C */  lw         $t0, 0x0($a0)
    /* B2598 800C1D98 0000A98C */  lw         $t1, 0x0($a1)
    /* B259C 800C1D9C 04008A8C */  lw         $t2, 0x4($a0)
    /* B25A0 800C1DA0 0400AB8C */  lw         $t3, 0x4($a1)
    /* B25A4 800C1DA4 08008C8C */  lw         $t4, 0x8($a0)
    /* B25A8 800C1DA8 0800AD8C */  lw         $t5, 0x8($a1)
    /* B25AC 800C1DAC 22700901 */  sub        $t6, $t0, $t1 /* handwritten instruction */
    /* B25B0 800C1DB0 0000CEAC */  sw         $t6, 0x0($a2)
    /* B25B4 800C1DB4 22704B01 */  sub        $t6, $t2, $t3 /* handwritten instruction */
    /* B25B8 800C1DB8 0400CEAC */  sw         $t6, 0x4($a2)
    /* B25BC 800C1DBC 22708D01 */  sub        $t6, $t4, $t5 /* handwritten instruction */
    /* B25C0 800C1DC0 0800CEAC */  sw         $t6, 0x8($a2)
    /* B25C4 800C1DC4 0800E003 */  jr         $ra
    /* B25C8 800C1DC8 21100000 */   addu      $v0, $zero, $zero
endlabel EGSMath_VectorSubtract


glabel EGSMath_VectorAdd
    /* B25CC 800C1DCC 0000888C */  lw         $t0, 0x0($a0)
    /* B25D0 800C1DD0 0000A98C */  lw         $t1, 0x0($a1)
    /* B25D4 800C1DD4 00000000 */  nop
    /* B25D8 800C1DD8 21400901 */  addu       $t0, $t0, $t1
    /* B25DC 800C1DDC 0000C8AC */  sw         $t0, 0x0($a2)
    /* B25E0 800C1DE0 0400888C */  lw         $t0, 0x4($a0)
    /* B25E4 800C1DE4 0400A98C */  lw         $t1, 0x4($a1)
    /* B25E8 800C1DE8 00000000 */  nop
    /* B25EC 800C1DEC 21400901 */  addu       $t0, $t0, $t1
    /* B25F0 800C1DF0 0400C8AC */  sw         $t0, 0x4($a2)
    /* B25F4 800C1DF4 0800888C */  lw         $t0, 0x8($a0)
    /* B25F8 800C1DF8 0800A98C */  lw         $t1, 0x8($a1)
    /* B25FC 800C1DFC 00000000 */  nop
    /* B2600 800C1E00 21400901 */  addu       $t0, $t0, $t1
    /* B2604 800C1E04 0800C8AC */  sw         $t0, 0x8($a2)
    /* B2608 800C1E08 0800E003 */  jr         $ra
    /* B260C 800C1E0C 21100000 */   addu      $v0, $zero, $zero
endlabel EGSMath_VectorAdd

/* Handwritten function */

glabel EGSMathFIXMul
    /* B2610 800C1E10 18008500 */  mult       $a0, $a1
    /* B2614 800C1E14 10400000 */  mfhi       $t0
    /* B2618 800C1E18 05000005 */  bltz       $t0, .L800C1E30
    /* B261C 800C1E1C 12480000 */   mflo      $t1
    /* B2620 800C1E20 00450800 */  sll        $t0, $t0, 20
    /* B2624 800C1E24 024B0900 */  srl        $t1, $t1, 12
    /* B2628 800C1E28 0800E003 */  jr         $ra
    /* B262C 800C1E2C 21100901 */   addu      $v0, $t0, $t1
  .L800C1E30:
    /* B2630 800C1E30 23480900 */  negu       $t1, $t1
    /* B2634 800C1E34 02002015 */  bnez       $t1, .L800C1E40
    /* B2638 800C1E38 27400001 */   not       $t0, $t0
    /* B263C 800C1E3C 01000825 */  addiu      $t0, $t0, 0x1
  .L800C1E40:
    /* B2640 800C1E40 00450800 */  sll        $t0, $t0, 20
    /* B2644 800C1E44 024B0900 */  srl        $t1, $t1, 12
    /* B2648 800C1E48 21100901 */  addu       $v0, $t0, $t1
    /* B264C 800C1E4C 0800E003 */  jr         $ra
    /* B2650 800C1E50 22100200 */   neg       $v0, $v0 /* handwritten instruction */
endlabel EGSMathFIXMul

/* Handwritten function */

glabel EGSMathFIXDiv
    /* B2654 800C1E54 0500A014 */  bnez       $a1, .L800C1E6C
    /* B2658 800C1E58 26408500 */   xor       $t0, $a0, $a1
    /* B265C 800C1E5C FF7F023C */  lui        $v0, (0x7FFFFFFF >> 16)
    /* B2660 800C1E60 FFFF4234 */  ori        $v0, $v0, (0x7FFFFFFF & 0xFFFF)
    /* B2664 800C1E64 1B000104 */  bgez       $zero, .L800C1ED4
    /* B2668 800C1E68 00000000 */   nop
  .L800C1E6C:
    /* B266C 800C1E6C 02008104 */  bgez       $a0, .L800C1E78
    /* B2670 800C1E70 00000000 */   nop
    /* B2674 800C1E74 22200400 */  neg        $a0, $a0 /* handwritten instruction */
  .L800C1E78:
    /* B2678 800C1E78 0200A104 */  bgez       $a1, .L800C1E84
    /* B267C 800C1E7C 004B0400 */   sll       $t1, $a0, 12
    /* B2680 800C1E80 22280500 */  neg        $a1, $a1 /* handwritten instruction */
  .L800C1E84:
    /* B2684 800C1E84 1B002501 */  divu       $zero, $t1, $a1
    /* B2688 800C1E88 0200A014 */  bnez       $a1, .L800C1E94
    /* B268C 800C1E8C 00000000 */   nop
    /* B2690 800C1E90 0D000700 */  break      7
  .L800C1E94:
    /* B2694 800C1E94 12000000 */  mflo       $zero
    /* B2698 800C1E98 12100000 */  mflo       $v0
    /* B269C 800C1E9C 02550400 */  srl        $t2, $a0, 20
    /* B26A0 800C1EA0 0C004011 */  beqz       $t2, .L800C1ED4
    /* B26A4 800C1EA4 00800B3C */   lui       $t3, (0x80000000 >> 16)
    /* B26A8 800C1EA8 1B006501 */  divu       $zero, $t3, $a1
    /* B26AC 800C1EAC 0200A014 */  bnez       $a1, .L800C1EB8
    /* B26B0 800C1EB0 00000000 */   nop
    /* B26B4 800C1EB4 0D000700 */  break      7
  .L800C1EB8:
    /* B26B8 800C1EB8 12000000 */  mflo       $zero
    /* B26BC 800C1EBC 12600000 */  mflo       $t4
    /* B26C0 800C1EC0 40500A00 */  sll        $t2, $t2, 1
    /* B26C4 800C1EC4 00000000 */  nop
    /* B26C8 800C1EC8 19004C01 */  multu      $t2, $t4
    /* B26CC 800C1ECC 12580000 */  mflo       $t3
    /* B26D0 800C1ED0 21104B00 */  addu       $v0, $v0, $t3
  .L800C1ED4:
    /* B26D4 800C1ED4 02000105 */  bgez       $t0, .L800C1EE0
    /* B26D8 800C1ED8 00000000 */   nop
    /* B26DC 800C1EDC 22100200 */  neg        $v0, $v0 /* handwritten instruction */
  .L800C1EE0:
    /* B26E0 800C1EE0 0800E003 */  jr         $ra
    /* B26E4 800C1EE4 00000000 */   nop
endlabel EGSMathFIXDiv


glabel func_800C1EE8
    /* B26E8 800C1EE8 80480600 */  sll        $t1, $a2, 2
    /* B26EC 800C1EEC 21402501 */  addu       $t0, $t1, $a1
  .L800C1EF0:
    /* B26F0 800C1EF0 0000A98C */  lw         $t1, 0x0($a1)
    /* B26F4 800C1EF4 0400A524 */  addiu      $a1, $a1, 0x4
    /* B26F8 800C1EF8 000089AC */  sw         $t1, 0x0($a0)
    /* B26FC 800C1EFC FCFF0515 */  bne        $t0, $a1, .L800C1EF0
    /* B2700 800C1F00 04008424 */   addiu     $a0, $a0, 0x4
    /* B2704 800C1F04 0800E003 */  jr         $ra
    /* B2708 800C1F08 21100000 */   addu      $v0, $zero, $zero
endlabel func_800C1EE8

/* Handwritten function */

glabel EGSMiscMemcpy
    /* B270C 800C1F0C FCFFC620 */  addi       $a2, $a2, -0x4 /* handwritten instruction */
    /* B2710 800C1F10 0E00C004 */  bltz       $a2, .L800C1F4C
    /* B2714 800C1F14 00000000 */   nop
    /* B2718 800C1F18 0000A98C */  lw         $t1, 0x0($a1)
    /* B271C 800C1F1C 0400AA8C */  lw         $t2, 0x4($a1)
    /* B2720 800C1F20 0800AB8C */  lw         $t3, 0x8($a1)
    /* B2724 800C1F24 0C00AC8C */  lw         $t4, 0xC($a1)
    /* B2728 800C1F28 000089AC */  sw         $t1, 0x0($a0)
    /* B272C 800C1F2C 04008AAC */  sw         $t2, 0x4($a0)
    /* B2730 800C1F30 08008BAC */  sw         $t3, 0x8($a0)
    /* B2734 800C1F34 0C008CAC */  sw         $t4, 0xC($a0)
    /* B2738 800C1F38 10008424 */  addiu      $a0, $a0, 0x10
    /* B273C 800C1F3C F3FFC014 */  bnez       $a2, EGSMiscMemcpy
    /* B2740 800C1F40 1000A524 */   addiu     $a1, $a1, 0x10
    /* B2744 800C1F44 0800E003 */  jr         $ra
    /* B2748 800C1F48 21100000 */   addu      $v0, $zero, $zero
  .L800C1F4C:
    /* B274C 800C1F4C 0400C620 */  addi       $a2, $a2, 0x4 /* handwritten instruction */
  .L800C1F50:
    /* B2750 800C1F50 0000A98C */  lw         $t1, 0x0($a1)
    /* B2754 800C1F54 0400A524 */  addiu      $a1, $a1, 0x4
    /* B2758 800C1F58 000089AC */  sw         $t1, 0x0($a0)
    /* B275C 800C1F5C FFFFC620 */  addi       $a2, $a2, -0x1 /* handwritten instruction */
    /* B2760 800C1F60 FBFFC014 */  bnez       $a2, .L800C1F50
    /* B2764 800C1F64 04008424 */   addiu     $a0, $a0, 0x4
    /* B2768 800C1F68 0800E003 */  jr         $ra
    /* B276C 800C1F6C 21100000 */   addu      $v0, $zero, $zero
endlabel EGSMiscMemcpy

/* Handwritten function */

glabel EGSDisplayTransformWorldToScreen
    /* B2770 800C1F70 0400868C */  lw         $a2, 0x4($a0)
    /* B2774 800C1F74 0000878C */  lw         $a3, 0x0($a0)
    /* B2778 800C1F78 22300600 */  neg        $a2, $a2 /* handwritten instruction */
    /* B277C 800C1F7C 00340600 */  sll        $a2, $a2, 16
    /* B2780 800C1F80 FFFFE730 */  andi       $a3, $a3, 0xFFFF
    /* B2784 800C1F84 2538E600 */  or         $a3, $a3, $a2
    /* B2788 800C1F88 00008748 */  mtc2       $a3, $0 /* handwritten instruction */
    /* B278C 800C1F8C 080081C8 */  lwc2       $1, 0x8($a0)
    /* B2790 800C1F90 00000000 */  nop
    /* B2794 800C1F94 00000000 */  nop
    /* B2798 800C1F98 0100184A */  rtps
    /* B279C 800C1F9C 00000000 */  nop
    /* B27A0 800C1FA0 00700748 */  mfc2       $a3, $14 /* handwritten instruction */
    /* B27A4 800C1FA4 00980648 */  mfc2       $a2, $19 /* handwritten instruction */
    /* B27A8 800C1FA8 00000000 */  nop
    /* B27AC 800C1FAC 0800A6AC */  sw         $a2, 0x8($a1)
    /* B27B0 800C1FB0 03340700 */  sra        $a2, $a3, 16
    /* B27B4 800C1FB4 22300600 */  neg        $a2, $a2 /* handwritten instruction */
    /* B27B8 800C1FB8 0400A6AC */  sw         $a2, 0x4($a1)
    /* B27BC 800C1FBC 003C0700 */  sll        $a3, $a3, 16
    /* B27C0 800C1FC0 033C0700 */  sra        $a3, $a3, 16
    /* B27C4 800C1FC4 0800E003 */  jr         $ra
    /* B27C8 800C1FC8 0000A7AC */   sw        $a3, 0x0($a1)
endlabel EGSDisplayTransformWorldToScreen

/* Handwritten function */

glabel EGSFastCalculateZ
    /* B27CC 800C1FCC 2140A000 */  addu       $t0, $a1, $zero
    /* B27D0 800C1FD0 22400800 */  neg        $t0, $t0 /* handwritten instruction */
    /* B27D4 800C1FD4 00440800 */  sll        $t0, $t0, 16
    /* B27D8 800C1FD8 FFFF8430 */  andi       $a0, $a0, 0xFFFF
    /* B27DC 800C1FDC 25400401 */  or         $t0, $t0, $a0
    /* B27E0 800C1FE0 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* B27E4 800C1FE4 00088648 */  mtc2       $a2, $1 /* handwritten instruction */
    /* B27E8 800C1FE8 00000000 */  nop
    /* B27EC 800C1FEC 00000000 */  nop
    /* B27F0 800C1FF0 0100184A */  rtps
    /* B27F4 800C1FF4 00000000 */  nop
    /* B27F8 800C1FF8 00980848 */  mfc2       $t0, $19 /* handwritten instruction */
    /* B27FC 800C1FFC 00000000 */  nop
    /* B2800 800C2000 0800E003 */  jr         $ra
    /* B2804 800C2004 21100001 */   addu      $v0, $t0, $zero
endlabel EGSFastCalculateZ

/* Handwritten function */

glabel EGSDisplaySetupGTE
    /* B2808 800C2008 DCFFBD27 */  addiu      $sp, $sp, -0x24
    /* B280C 800C200C 0000B0AF */  sw         $s0, 0x0($sp)
    /* B2810 800C2010 0400B1AF */  sw         $s1, 0x4($sp)
    /* B2814 800C2014 0800B2AF */  sw         $s2, 0x8($sp)
    /* B2818 800C2018 0C00B3AF */  sw         $s3, 0xC($sp)
    /* B281C 800C201C 1000B4AF */  sw         $s4, 0x10($sp)
    /* B2820 800C2020 1400B5AF */  sw         $s5, 0x14($sp)
    /* B2824 800C2024 1800B6AF */  sw         $s6, 0x18($sp)
    /* B2828 800C2028 1C00B7AF */  sw         $s7, 0x1C($sp)
    /* B282C 800C202C 2000BEAF */  sw         $fp, 0x20($sp)
    /* B2830 800C2030 13801E3C */  lui        $fp, %hi(GsLIGHTWSMATRIX)
    /* B2834 800C2034 40DDDE27 */  addiu      $fp, $fp, %lo(GsLIGHTWSMATRIX)
    /* B2838 800C2038 0000C88F */  lw         $t0, 0x0($fp)
    /* B283C 800C203C 0400C98F */  lw         $t1, 0x4($fp)
    /* B2840 800C2040 0800CA8F */  lw         $t2, 0x8($fp)
    /* B2844 800C2044 0C00CB8F */  lw         $t3, 0xC($fp)
    /* B2848 800C2048 1000CC8F */  lw         $t4, 0x10($fp)
    /* B284C 800C204C 0000C848 */  ctc2       $t0, $0 /* handwritten instruction */
    /* B2850 800C2050 0008C948 */  ctc2       $t1, $1 /* handwritten instruction */
    /* B2854 800C2054 0010CA48 */  ctc2       $t2, $2 /* handwritten instruction */
    /* B2858 800C2058 0018CB48 */  ctc2       $t3, $3 /* handwritten instruction */
    /* B285C 800C205C 0020CC48 */  ctc2       $t4, $4 /* handwritten instruction */
    /* B2860 800C2060 00008894 */  lhu        $t0, 0x0($a0)
    /* B2864 800C2064 0400898C */  lw         $t1, 0x4($a0)
    /* B2868 800C2068 0C008A8C */  lw         $t2, 0xC($a0)
    /* B286C 800C206C FFFF183C */  lui        $t8, (0xFFFF0000 >> 16)
    /* B2870 800C2070 24483801 */  and        $t1, $t1, $t8
    /* B2874 800C2074 25400901 */  or         $t0, $t0, $t1
    /* B2878 800C2078 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* B287C 800C207C 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* B2880 800C2080 00000000 */  nop
    /* B2884 800C2084 00000000 */  nop
    /* B2888 800C2088 1260484A */  mvmva      1, 0, 0, 3, 0
    /* B288C 800C208C 02008894 */  lhu        $t0, 0x2($a0)
    /* B2890 800C2090 0800898C */  lw         $t1, 0x8($a0)
    /* B2894 800C2094 0E008A84 */  lh         $t2, 0xE($a0)
    /* B2898 800C2098 004C0900 */  sll        $t1, $t1, 16
    /* B289C 800C209C 25400901 */  or         $t0, $t0, $t1
    /* B28A0 800C20A0 00480B48 */  mfc2       $t3, $9 /* handwritten instruction */
    /* B28A4 800C20A4 00500C48 */  mfc2       $t4, $10 /* handwritten instruction */
    /* B28A8 800C20A8 00580D48 */  mfc2       $t5, $11 /* handwritten instruction */
    /* B28AC 800C20AC 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* B28B0 800C20B0 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* B28B4 800C20B4 00000000 */  nop
    /* B28B8 800C20B8 00000000 */  nop
    /* B28BC 800C20BC 1260484A */  mvmva      1, 0, 0, 3, 0
    /* B28C0 800C20C0 04008894 */  lhu        $t0, 0x4($a0)
    /* B28C4 800C20C4 0800898C */  lw         $t1, 0x8($a0)
    /* B28C8 800C20C8 10008A8C */  lw         $t2, 0x10($a0)
    /* B28CC 800C20CC 24483801 */  and        $t1, $t1, $t8
    /* B28D0 800C20D0 25400901 */  or         $t0, $t0, $t1
    /* B28D4 800C20D4 00480E48 */  mfc2       $t6, $9 /* handwritten instruction */
    /* B28D8 800C20D8 00500F48 */  mfc2       $t7, $10 /* handwritten instruction */
    /* B28DC 800C20DC 00581848 */  mfc2       $t8, $11 /* handwritten instruction */
    /* B28E0 800C20E0 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* B28E4 800C20E4 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* B28E8 800C20E8 00000000 */  nop
    /* B28EC 800C20EC 00000000 */  nop
    /* B28F0 800C20F0 1260484A */  mvmva      1, 0, 0, 3, 0
    /* B28F4 800C20F4 FFFF6B31 */  andi       $t3, $t3, 0xFFFF
    /* B28F8 800C20F8 00740E00 */  sll        $t6, $t6, 16
    /* B28FC 800C20FC 2580CB01 */  or         $s0, $t6, $t3
    /* B2900 800C2100 FFFFAD31 */  andi       $t5, $t5, 0xFFFF
    /* B2904 800C2104 00C41800 */  sll        $t8, $t8, 16
    /* B2908 800C2108 2598B801 */  or         $s3, $t5, $t8
    /* B290C 800C210C 00480848 */  mfc2       $t0, $9 /* handwritten instruction */
    /* B2910 800C2110 00500948 */  mfc2       $t1, $10 /* handwritten instruction */
    /* B2914 800C2114 FFFF0831 */  andi       $t0, $t0, 0xFFFF
    /* B2918 800C2118 00640C00 */  sll        $t4, $t4, 16
    /* B291C 800C211C 25880C01 */  or         $s1, $t0, $t4
    /* B2920 800C2120 FFFFEF31 */  andi       $t7, $t7, 0xFFFF
    /* B2924 800C2124 004C0900 */  sll        $t1, $t1, 16
    /* B2928 800C2128 25902F01 */  or         $s2, $t1, $t7
    /* B292C 800C212C 00581448 */  mfc2       $s4, $11 /* handwritten instruction */
    /* B2930 800C2130 0040D048 */  ctc2       $s0, $8 /* handwritten instruction */
    /* B2934 800C2134 0048D148 */  ctc2       $s1, $9 /* handwritten instruction */
    /* B2938 800C2138 0050D248 */  ctc2       $s2, $10 /* handwritten instruction */
    /* B293C 800C213C 0058D348 */  ctc2       $s3, $11 /* handwritten instruction */
    /* B2940 800C2140 0060D448 */  ctc2       $s4, $12 /* handwritten instruction */
    /* B2944 800C2144 13801E3C */  lui        $fp, %hi(GsWSMATRIX)
    /* B2948 800C2148 D812DE27 */  addiu      $fp, $fp, %lo(GsWSMATRIX)
    /* B294C 800C214C 0000C88F */  lw         $t0, 0x0($fp)
    /* B2950 800C2150 0400C98F */  lw         $t1, 0x4($fp)
    /* B2954 800C2154 0800CA8F */  lw         $t2, 0x8($fp)
    /* B2958 800C2158 0C00CB8F */  lw         $t3, 0xC($fp)
    /* B295C 800C215C 1000CC8F */  lw         $t4, 0x10($fp)
    /* B2960 800C2160 0000C848 */  ctc2       $t0, $0 /* handwritten instruction */
    /* B2964 800C2164 0008C948 */  ctc2       $t1, $1 /* handwritten instruction */
    /* B2968 800C2168 0010CA48 */  ctc2       $t2, $2 /* handwritten instruction */
    /* B296C 800C216C 0018CB48 */  ctc2       $t3, $3 /* handwritten instruction */
    /* B2970 800C2170 0020CC48 */  ctc2       $t4, $4 /* handwritten instruction */
    /* B2974 800C2174 140089C8 */  lwc2       $9, 0x14($a0)
    /* B2978 800C2178 18008AC8 */  lwc2       $10, 0x18($a0)
    /* B297C 800C217C 1C008BC8 */  lwc2       $11, 0x1C($a0)
    /* B2980 800C2180 00000000 */  nop
    /* B2984 800C2184 00000000 */  nop
    /* B2988 800C2188 12E0494A */  mvmva      1, 0, 3, 3, 0
    /* B298C 800C218C 00C81548 */  mfc2       $s5, $25 /* handwritten instruction */
    /* B2990 800C2190 00D01648 */  mfc2       $s6, $26 /* handwritten instruction */
    /* B2994 800C2194 00D81748 */  mfc2       $s7, $27 /* handwritten instruction */
    /* B2998 800C2198 00008894 */  lhu        $t0, 0x0($a0)
    /* B299C 800C219C 0400898C */  lw         $t1, 0x4($a0)
    /* B29A0 800C21A0 0C008A8C */  lw         $t2, 0xC($a0)
    /* B29A4 800C21A4 FFFF183C */  lui        $t8, (0xFFFF0000 >> 16)
    /* B29A8 800C21A8 24483801 */  and        $t1, $t1, $t8
    /* B29AC 800C21AC 25400901 */  or         $t0, $t0, $t1
    /* B29B0 800C21B0 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* B29B4 800C21B4 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* B29B8 800C21B8 00000000 */  nop
    /* B29BC 800C21BC 00000000 */  nop
    /* B29C0 800C21C0 1260484A */  mvmva      1, 0, 0, 3, 0
    /* B29C4 800C21C4 02008894 */  lhu        $t0, 0x2($a0)
    /* B29C8 800C21C8 0800898C */  lw         $t1, 0x8($a0)
    /* B29CC 800C21CC 0E008A84 */  lh         $t2, 0xE($a0)
    /* B29D0 800C21D0 004C0900 */  sll        $t1, $t1, 16
    /* B29D4 800C21D4 25400901 */  or         $t0, $t0, $t1
    /* B29D8 800C21D8 00480B48 */  mfc2       $t3, $9 /* handwritten instruction */
    /* B29DC 800C21DC 00500C48 */  mfc2       $t4, $10 /* handwritten instruction */
    /* B29E0 800C21E0 00580D48 */  mfc2       $t5, $11 /* handwritten instruction */
    /* B29E4 800C21E4 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* B29E8 800C21E8 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* B29EC 800C21EC 00000000 */  nop
    /* B29F0 800C21F0 00000000 */  nop
    /* B29F4 800C21F4 1260484A */  mvmva      1, 0, 0, 3, 0
    /* B29F8 800C21F8 04008894 */  lhu        $t0, 0x4($a0)
    /* B29FC 800C21FC 0800898C */  lw         $t1, 0x8($a0)
    /* B2A00 800C2200 10008A8C */  lw         $t2, 0x10($a0)
    /* B2A04 800C2204 24483801 */  and        $t1, $t1, $t8
    /* B2A08 800C2208 25400901 */  or         $t0, $t0, $t1
    /* B2A0C 800C220C 00480E48 */  mfc2       $t6, $9 /* handwritten instruction */
    /* B2A10 800C2210 00500F48 */  mfc2       $t7, $10 /* handwritten instruction */
    /* B2A14 800C2214 00581848 */  mfc2       $t8, $11 /* handwritten instruction */
    /* B2A18 800C2218 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* B2A1C 800C221C 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* B2A20 800C2220 00000000 */  nop
    /* B2A24 800C2224 00000000 */  nop
    /* B2A28 800C2228 1260484A */  mvmva      1, 0, 0, 3, 0
    /* B2A2C 800C222C FFFF6B31 */  andi       $t3, $t3, 0xFFFF
    /* B2A30 800C2230 00740E00 */  sll        $t6, $t6, 16
    /* B2A34 800C2234 2580CB01 */  or         $s0, $t6, $t3
    /* B2A38 800C2238 FFFFAD31 */  andi       $t5, $t5, 0xFFFF
    /* B2A3C 800C223C 00C41800 */  sll        $t8, $t8, 16
    /* B2A40 800C2240 2598B801 */  or         $s3, $t5, $t8
    /* B2A44 800C2244 00480848 */  mfc2       $t0, $9 /* handwritten instruction */
    /* B2A48 800C2248 00500948 */  mfc2       $t1, $10 /* handwritten instruction */
    /* B2A4C 800C224C FFFF0831 */  andi       $t0, $t0, 0xFFFF
    /* B2A50 800C2250 00640C00 */  sll        $t4, $t4, 16
    /* B2A54 800C2254 25880C01 */  or         $s1, $t0, $t4
    /* B2A58 800C2258 FFFFEF31 */  andi       $t7, $t7, 0xFFFF
    /* B2A5C 800C225C 004C0900 */  sll        $t1, $t1, 16
    /* B2A60 800C2260 25902F01 */  or         $s2, $t1, $t7
    /* B2A64 800C2264 00581448 */  mfc2       $s4, $11 /* handwritten instruction */
    /* B2A68 800C2268 1400C88F */  lw         $t0, 0x14($fp)
    /* B2A6C 800C226C 1800C98F */  lw         $t1, 0x18($fp)
    /* B2A70 800C2270 1C00CA8F */  lw         $t2, 0x1C($fp)
    /* B2A74 800C2274 20A8A802 */  add        $s5, $s5, $t0 /* handwritten instruction */
    /* B2A78 800C2278 20B0C902 */  add        $s6, $s6, $t1 /* handwritten instruction */
    /* B2A7C 800C227C 20B8EA02 */  add        $s7, $s7, $t2 /* handwritten instruction */
    /* B2A80 800C2280 0000D048 */  ctc2       $s0, $0 /* handwritten instruction */
    /* B2A84 800C2284 0008D148 */  ctc2       $s1, $1 /* handwritten instruction */
    /* B2A88 800C2288 0010D248 */  ctc2       $s2, $2 /* handwritten instruction */
    /* B2A8C 800C228C 0018D348 */  ctc2       $s3, $3 /* handwritten instruction */
    /* B2A90 800C2290 0020D448 */  ctc2       $s4, $4 /* handwritten instruction */
    /* B2A94 800C2294 0028D548 */  ctc2       $s5, $5 /* handwritten instruction */
    /* B2A98 800C2298 0030D648 */  ctc2       $s6, $6 /* handwritten instruction */
    /* B2A9C 800C229C 0038D748 */  ctc2       $s7, $7 /* handwritten instruction */
    /* B2AA0 800C22A0 2000BE8F */  lw         $fp, 0x20($sp)
    /* B2AA4 800C22A4 1C00B78F */  lw         $s7, 0x1C($sp)
    /* B2AA8 800C22A8 1800B68F */  lw         $s6, 0x18($sp)
    /* B2AAC 800C22AC 1400B58F */  lw         $s5, 0x14($sp)
    /* B2AB0 800C22B0 1000B48F */  lw         $s4, 0x10($sp)
    /* B2AB4 800C22B4 0C00B38F */  lw         $s3, 0xC($sp)
    /* B2AB8 800C22B8 0800B28F */  lw         $s2, 0x8($sp)
    /* B2ABC 800C22BC 0400B18F */  lw         $s1, 0x4($sp)
    /* B2AC0 800C22C0 0000B08F */  lw         $s0, 0x0($sp)
    /* B2AC4 800C22C4 2400BD27 */  addiu      $sp, $sp, 0x24
    /* B2AC8 800C22C8 0800E003 */  jr         $ra
    /* B2ACC 800C22CC 00000000 */   nop
endlabel EGSDisplaySetupGTE

/* Handwritten function */

glabel GTEMath_VectorNormal
    /* B2AD0 800C22D0 0000888C */  lw         $t0, 0x0($a0)
    /* B2AD4 800C22D4 0400898C */  lw         $t1, 0x4($a0)
    /* B2AD8 800C22D8 08008A8C */  lw         $t2, 0x8($a0)
    /* B2ADC 800C22DC 02000105 */  bgez       $t0, .L800C22E8
    /* B2AE0 800C22E0 21580001 */   addu      $t3, $t0, $zero
    /* B2AE4 800C22E4 22580800 */  neg        $t3, $t0 /* handwritten instruction */
  .L800C22E8:
    /* B2AE8 800C22E8 02002105 */  bgez       $t1, .L800C22F4
    /* B2AEC 800C22EC 21602001 */   addu      $t4, $t1, $zero
    /* B2AF0 800C22F0 22600900 */  neg        $t4, $t1 /* handwritten instruction */
  .L800C22F4:
    /* B2AF4 800C22F4 02004105 */  bgez       $t2, .L800C2300
    /* B2AF8 800C22F8 21684001 */   addu      $t5, $t2, $zero
    /* B2AFC 800C22FC 22680A00 */  neg        $t5, $t2 /* handwritten instruction */
  .L800C2300:
    /* B2B00 800C2300 25586C01 */  or         $t3, $t3, $t4
    /* B2B04 800C2304 25586D01 */  or         $t3, $t3, $t5
    /* B2B08 800C2308 00F08B48 */  mtc2       $t3, $30 /* handwritten instruction */
    /* B2B0C 800C230C 00000000 */  nop
    /* B2B10 800C2310 00000000 */  nop
    /* B2B14 800C2314 00F80B48 */  mfc2       $t3, $31 /* handwritten instruction */
    /* B2B18 800C2318 12000C24 */  addiu      $t4, $zero, 0x12
    /* B2B1C 800C231C 22608B01 */  sub        $t4, $t4, $t3 /* handwritten instruction */
    /* B2B20 800C2320 04008019 */  blez       $t4, .L800C2334
    /* B2B24 800C2324 00000000 */   nop
    /* B2B28 800C2328 07408801 */  srav       $t0, $t0, $t4
    /* B2B2C 800C232C 07488901 */  srav       $t1, $t1, $t4
    /* B2B30 800C2330 07508A01 */  srav       $t2, $t2, $t4
  .L800C2334:
    /* B2B34 800C2334 00488848 */  mtc2       $t0, $9 /* handwritten instruction */
    /* B2B38 800C2338 00508948 */  mtc2       $t1, $10 /* handwritten instruction */
    /* B2B3C 800C233C 00588A48 */  mtc2       $t2, $11 /* handwritten instruction */
    /* B2B40 800C2340 00000000 */  nop
    /* B2B44 800C2344 00000000 */  nop
    /* B2B48 800C2348 2804A04A */  sqr        0
    /* B2B4C 800C234C 00C80B48 */  mfc2       $t3, $25 /* handwritten instruction */
    /* B2B50 800C2350 00D00C48 */  mfc2       $t4, $26 /* handwritten instruction */
    /* B2B54 800C2354 00D80D48 */  mfc2       $t5, $27 /* handwritten instruction */
    /* B2B58 800C2358 20586C01 */  add        $t3, $t3, $t4 /* handwritten instruction */
    /* B2B5C 800C235C 20106D01 */  add        $v0, $t3, $t5 /* handwritten instruction */
    /* B2B60 800C2360 00F08248 */  mtc2       $v0, $30 /* handwritten instruction */
    /* B2B64 800C2364 00000000 */  nop
    /* B2B68 800C2368 00000000 */  nop
    /* B2B6C 800C236C 00F80348 */  mfc2       $v1, $31 /* handwritten instruction */
    /* B2B70 800C2370 FEFF0124 */  addiu      $at, $zero, -0x2
    /* B2B74 800C2374 24186100 */  and        $v1, $v1, $at
    /* B2B78 800C2378 1F000E24 */  addiu      $t6, $zero, 0x1F
    /* B2B7C 800C237C 2270C301 */  sub        $t6, $t6, $v1 /* handwritten instruction */
    /* B2B80 800C2380 43700E00 */  sra        $t6, $t6, 1
    /* B2B84 800C2384 E8FF6B20 */  addi       $t3, $v1, -0x18 /* handwritten instruction */
    /* B2B88 800C2388 03006005 */  bltz       $t3, .L800C2398
    /* B2B8C 800C238C 00000000 */   nop
    /* B2B90 800C2390 E9080308 */  j          .L800C23A4
    /* B2B94 800C2394 04606201 */   sllv      $t4, $v0, $t3
  .L800C2398:
    /* B2B98 800C2398 18000B24 */  addiu      $t3, $zero, 0x18
    /* B2B9C 800C239C 22586301 */  sub        $t3, $t3, $v1 /* handwritten instruction */
    /* B2BA0 800C23A0 07606201 */  srav       $t4, $v0, $t3
  .L800C23A4:
    /* B2BA4 800C23A4 C0FF8C21 */  addi       $t4, $t4, -0x40 /* handwritten instruction */
    /* B2BA8 800C23A8 40600C00 */  sll        $t4, $t4, 1
    /* B2BAC 800C23AC 1180013C */  lui        $at, %hi(SQRT + 0x1A4)
    /* B2BB0 800C23B0 21082C00 */  addu       $at, $at, $t4
    /* B2BB4 800C23B4 F4982D84 */  lh         $t5, %lo(SQRT + 0x1A4)($at)
    /* B2BB8 800C23B8 00000000 */  nop
    /* B2BBC 800C23BC 00408D48 */  mtc2       $t5, $8 /* handwritten instruction */
    /* B2BC0 800C23C0 00488848 */  mtc2       $t0, $9 /* handwritten instruction */
    /* B2BC4 800C23C4 00508948 */  mtc2       $t1, $10 /* handwritten instruction */
    /* B2BC8 800C23C8 00588A48 */  mtc2       $t2, $11 /* handwritten instruction */
    /* B2BCC 800C23CC 00000000 */  nop
    /* B2BD0 800C23D0 00000000 */  nop
    /* B2BD4 800C23D4 3D00904B */  gpf        0
    /* B2BD8 800C23D8 00C80848 */  mfc2       $t0, $25 /* handwritten instruction */
    /* B2BDC 800C23DC 00D00948 */  mfc2       $t1, $26 /* handwritten instruction */
    /* B2BE0 800C23E0 00D80A48 */  mfc2       $t2, $27 /* handwritten instruction */
    /* B2BE4 800C23E4 0740C801 */  srav       $t0, $t0, $t6
    /* B2BE8 800C23E8 0748C901 */  srav       $t1, $t1, $t6
    /* B2BEC 800C23EC 0750CA01 */  srav       $t2, $t2, $t6
    /* B2BF0 800C23F0 0000A8AC */  sw         $t0, 0x0($a1)
    /* B2BF4 800C23F4 0400A9AC */  sw         $t1, 0x4($a1)
    /* B2BF8 800C23F8 0800E003 */  jr         $ra
    /* B2BFC 800C23FC 0800AAAC */   sw        $t2, 0x8($a1)
endlabel GTEMath_VectorNormal

/* Handwritten function */

glabel EGSCompMatrixLV
    /* B2C00 800C2400 0000888C */  lw         $t0, 0x0($a0)
    /* B2C04 800C2404 0400898C */  lw         $t1, 0x4($a0)
    /* B2C08 800C2408 08008A8C */  lw         $t2, 0x8($a0)
    /* B2C0C 800C240C 0C008B8C */  lw         $t3, 0xC($a0)
    /* B2C10 800C2410 10008C8C */  lw         $t4, 0x10($a0)
    /* B2C14 800C2414 FCFF0D3C */  lui        $t5, (0xFFFCFFFC >> 16)
    /* B2C18 800C2418 FCFFAD35 */  ori        $t5, $t5, (0xFFFCFFFC & 0xFFFF)
    /* B2C1C 800C241C 80400800 */  sll        $t0, $t0, 2
    /* B2C20 800C2420 24400D01 */  and        $t0, $t0, $t5
    /* B2C24 800C2424 80480900 */  sll        $t1, $t1, 2
    /* B2C28 800C2428 24482D01 */  and        $t1, $t1, $t5
    /* B2C2C 800C242C 80500A00 */  sll        $t2, $t2, 2
    /* B2C30 800C2430 24504D01 */  and        $t2, $t2, $t5
    /* B2C34 800C2434 80580B00 */  sll        $t3, $t3, 2
    /* B2C38 800C2438 24586D01 */  and        $t3, $t3, $t5
    /* B2C3C 800C243C 80600C00 */  sll        $t4, $t4, 2
    /* B2C40 800C2440 24608D01 */  and        $t4, $t4, $t5
    /* B2C44 800C2444 0000C848 */  ctc2       $t0, $0 /* handwritten instruction */
    /* B2C48 800C2448 0008C948 */  ctc2       $t1, $1 /* handwritten instruction */
    /* B2C4C 800C244C 0010CA48 */  ctc2       $t2, $2 /* handwritten instruction */
    /* B2C50 800C2450 0018CB48 */  ctc2       $t3, $3 /* handwritten instruction */
    /* B2C54 800C2454 0020CC48 */  ctc2       $t4, $4 /* handwritten instruction */
    /* B2C58 800C2458 0000A894 */  lhu        $t0, 0x0($a1)
    /* B2C5C 800C245C 0400A98C */  lw         $t1, 0x4($a1)
    /* B2C60 800C2460 0C00AA8C */  lw         $t2, 0xC($a1)
    /* B2C64 800C2464 FFFF013C */  lui        $at, (0xFFFF0000 >> 16)
    /* B2C68 800C2468 24482101 */  and        $t1, $t1, $at
    /* B2C6C 800C246C 25400901 */  or         $t0, $t0, $t1
    /* B2C70 800C2470 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* B2C74 800C2474 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* B2C78 800C2478 00000000 */  nop
    /* B2C7C 800C247C 00000000 */  nop
    /* B2C80 800C2480 1260484A */  mvmva      1, 0, 0, 3, 0
    /* B2C84 800C2484 0200A894 */  lhu        $t0, 0x2($a1)
    /* B2C88 800C2488 0800A98C */  lw         $t1, 0x8($a1)
    /* B2C8C 800C248C 0E00AA84 */  lh         $t2, 0xE($a1)
    /* B2C90 800C2490 004C0900 */  sll        $t1, $t1, 16
    /* B2C94 800C2494 25400901 */  or         $t0, $t0, $t1
    /* B2C98 800C2498 00480B48 */  mfc2       $t3, $9 /* handwritten instruction */
    /* B2C9C 800C249C 00500C48 */  mfc2       $t4, $10 /* handwritten instruction */
    /* B2CA0 800C24A0 00580D48 */  mfc2       $t5, $11 /* handwritten instruction */
    /* B2CA4 800C24A4 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* B2CA8 800C24A8 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* B2CAC 800C24AC 00000000 */  nop
    /* B2CB0 800C24B0 00000000 */  nop
    /* B2CB4 800C24B4 1260484A */  mvmva      1, 0, 0, 3, 0
    /* B2CB8 800C24B8 0400A894 */  lhu        $t0, 0x4($a1)
    /* B2CBC 800C24BC 0800A98C */  lw         $t1, 0x8($a1)
    /* B2CC0 800C24C0 1000AA8C */  lw         $t2, 0x10($a1)
    /* B2CC4 800C24C4 FFFF013C */  lui        $at, (0xFFFF0000 >> 16)
    /* B2CC8 800C24C8 24482101 */  and        $t1, $t1, $at
    /* B2CCC 800C24CC 25400901 */  or         $t0, $t0, $t1
    /* B2CD0 800C24D0 00480E48 */  mfc2       $t6, $9 /* handwritten instruction */
    /* B2CD4 800C24D4 00500F48 */  mfc2       $t7, $10 /* handwritten instruction */
    /* B2CD8 800C24D8 00581848 */  mfc2       $t8, $11 /* handwritten instruction */
    /* B2CDC 800C24DC 00008848 */  mtc2       $t0, $0 /* handwritten instruction */
    /* B2CE0 800C24E0 00088A48 */  mtc2       $t2, $1 /* handwritten instruction */
    /* B2CE4 800C24E4 00000000 */  nop
    /* B2CE8 800C24E8 00000000 */  nop
    /* B2CEC 800C24EC 1260484A */  mvmva      1, 0, 0, 3, 0
    /* B2CF0 800C24F0 FFFF193C */  lui        $t9, (0xFFFF0000 >> 16)
    /* B2CF4 800C24F4 83580B00 */  sra        $t3, $t3, 2
    /* B2CF8 800C24F8 FFFF6B31 */  andi       $t3, $t3, 0xFFFF
    /* B2CFC 800C24FC 00740E00 */  sll        $t6, $t6, 16
    /* B2D00 800C2500 83700E00 */  sra        $t6, $t6, 2
    /* B2D04 800C2504 2470D901 */  and        $t6, $t6, $t9
    /* B2D08 800C2508 2570CB01 */  or         $t6, $t6, $t3
    /* B2D0C 800C250C 0000CEAC */  sw         $t6, 0x0($a2)
    /* B2D10 800C2510 83680D00 */  sra        $t5, $t5, 2
    /* B2D14 800C2514 FFFFAD31 */  andi       $t5, $t5, 0xFFFF
    /* B2D18 800C2518 00C41800 */  sll        $t8, $t8, 16
    /* B2D1C 800C251C 83C01800 */  sra        $t8, $t8, 2
    /* B2D20 800C2520 24C01903 */  and        $t8, $t8, $t9
    /* B2D24 800C2524 25C00D03 */  or         $t8, $t8, $t5
    /* B2D28 800C2528 0C00D8AC */  sw         $t8, 0xC($a2)
    /* B2D2C 800C252C 00480848 */  mfc2       $t0, $9 /* handwritten instruction */
    /* B2D30 800C2530 00500948 */  mfc2       $t1, $10 /* handwritten instruction */
    /* B2D34 800C2534 00581948 */  mfc2       $t9, $11 /* handwritten instruction */
    /* B2D38 800C2538 00000000 */  nop
    /* B2D3C 800C253C 83C81900 */  sra        $t9, $t9, 2
    /* B2D40 800C2540 1000D9AC */  sw         $t9, 0x10($a2)
    /* B2D44 800C2544 FFFF193C */  lui        $t9, (0xFFFF0000 >> 16)
    /* B2D48 800C2548 00640C00 */  sll        $t4, $t4, 16
    /* B2D4C 800C254C 83600C00 */  sra        $t4, $t4, 2
    /* B2D50 800C2550 24609901 */  and        $t4, $t4, $t9
    /* B2D54 800C2554 83400800 */  sra        $t0, $t0, 2
    /* B2D58 800C2558 FFFF0831 */  andi       $t0, $t0, 0xFFFF
    /* B2D5C 800C255C 25400C01 */  or         $t0, $t0, $t4
    /* B2D60 800C2560 0400C8AC */  sw         $t0, 0x4($a2)
    /* B2D64 800C2564 83780F00 */  sra        $t7, $t7, 2
    /* B2D68 800C2568 FFFFEF31 */  andi       $t7, $t7, 0xFFFF
    /* B2D6C 800C256C 004C0900 */  sll        $t1, $t1, 16
    /* B2D70 800C2570 83480900 */  sra        $t1, $t1, 2
    /* B2D74 800C2574 24483901 */  and        $t1, $t1, $t9
    /* B2D78 800C2578 25482F01 */  or         $t1, $t1, $t7
    /* B2D7C 800C257C 0800C9AC */  sw         $t1, 0x8($a2)
    /* B2D80 800C2580 1400A88C */  lw         $t0, 0x14($a1)
    /* B2D84 800C2584 1800A98C */  lw         $t1, 0x18($a1)
    /* B2D88 800C2588 1C00AA8C */  lw         $t2, 0x1C($a1)
    /* B2D8C 800C258C 07000105 */  bgez       $t0, .L800C25AC
    /* B2D90 800C2590 00000000 */   nop
    /* B2D94 800C2594 23400800 */  negu       $t0, $t0
    /* B2D98 800C2598 C35B0800 */  sra        $t3, $t0, 15
    /* B2D9C 800C259C 23580B00 */  negu       $t3, $t3
    /* B2DA0 800C25A0 FF7F0831 */  andi       $t0, $t0, 0x7FFF
    /* B2DA4 800C25A4 6D090308 */  j          .L800C25B4
    /* B2DA8 800C25A8 23400800 */   negu      $t0, $t0
  .L800C25AC:
    /* B2DAC 800C25AC C35B0800 */  sra        $t3, $t0, 15
    /* B2DB0 800C25B0 FF7F0831 */  andi       $t0, $t0, 0x7FFF
  .L800C25B4:
    /* B2DB4 800C25B4 07002105 */  bgez       $t1, .L800C25D4
    /* B2DB8 800C25B8 00000000 */   nop
    /* B2DBC 800C25BC 23480900 */  negu       $t1, $t1
    /* B2DC0 800C25C0 C3630900 */  sra        $t4, $t1, 15
    /* B2DC4 800C25C4 23600C00 */  negu       $t4, $t4
    /* B2DC8 800C25C8 FF7F2931 */  andi       $t1, $t1, 0x7FFF
    /* B2DCC 800C25CC 77090308 */  j          .L800C25DC
    /* B2DD0 800C25D0 23480900 */   negu      $t1, $t1
  .L800C25D4:
    /* B2DD4 800C25D4 C3630900 */  sra        $t4, $t1, 15
    /* B2DD8 800C25D8 FF7F2931 */  andi       $t1, $t1, 0x7FFF
  .L800C25DC:
    /* B2DDC 800C25DC 07004105 */  bgez       $t2, .L800C25FC
    /* B2DE0 800C25E0 00000000 */   nop
    /* B2DE4 800C25E4 23500A00 */  negu       $t2, $t2
    /* B2DE8 800C25E8 C36B0A00 */  sra        $t5, $t2, 15
    /* B2DEC 800C25EC 23680D00 */  negu       $t5, $t5
    /* B2DF0 800C25F0 FF7F4A31 */  andi       $t2, $t2, 0x7FFF
    /* B2DF4 800C25F4 81090308 */  j          .L800C2604
    /* B2DF8 800C25F8 23500A00 */   negu      $t2, $t2
  .L800C25FC:
    /* B2DFC 800C25FC C36B0A00 */  sra        $t5, $t2, 15
    /* B2E00 800C2600 FF7F4A31 */  andi       $t2, $t2, 0x7FFF
  .L800C2604:
    /* B2E04 800C2604 00488B48 */  mtc2       $t3, $9 /* handwritten instruction */
    /* B2E08 800C2608 00508C48 */  mtc2       $t4, $10 /* handwritten instruction */
    /* B2E0C 800C260C 00588D48 */  mtc2       $t5, $11 /* handwritten instruction */
    /* B2E10 800C2610 00000000 */  nop
    /* B2E14 800C2614 00000000 */  nop
    /* B2E18 800C2618 12E0414A */  mvmva      0, 0, 3, 3, 0
    /* B2E1C 800C261C 00C80B48 */  mfc2       $t3, $25 /* handwritten instruction */
    /* B2E20 800C2620 00D00C48 */  mfc2       $t4, $26 /* handwritten instruction */
    /* B2E24 800C2624 00D80D48 */  mfc2       $t5, $27 /* handwritten instruction */
    /* B2E28 800C2628 00488848 */  mtc2       $t0, $9 /* handwritten instruction */
    /* B2E2C 800C262C 00508948 */  mtc2       $t1, $10 /* handwritten instruction */
    /* B2E30 800C2630 00588A48 */  mtc2       $t2, $11 /* handwritten instruction */
    /* B2E34 800C2634 00000000 */  nop
    /* B2E38 800C2638 00000000 */  nop
    /* B2E3C 800C263C 12E0494A */  mvmva      1, 0, 3, 3, 0
    /* B2E40 800C2640 05006105 */  bgez       $t3, .L800C2658
    /* B2E44 800C2644 00000000 */   nop
    /* B2E48 800C2648 23580B00 */  negu       $t3, $t3
    /* B2E4C 800C264C C0580B00 */  sll        $t3, $t3, 3
    /* B2E50 800C2650 97090308 */  j          .L800C265C
    /* B2E54 800C2654 23580B00 */   negu      $t3, $t3
  .L800C2658:
    /* B2E58 800C2658 C0580B00 */  sll        $t3, $t3, 3
  .L800C265C:
    /* B2E5C 800C265C 05008105 */  bgez       $t4, .L800C2674
    /* B2E60 800C2660 00000000 */   nop
    /* B2E64 800C2664 23600C00 */  negu       $t4, $t4
    /* B2E68 800C2668 C0600C00 */  sll        $t4, $t4, 3
    /* B2E6C 800C266C 9E090308 */  j          .L800C2678
    /* B2E70 800C2670 23600C00 */   negu      $t4, $t4
  .L800C2674:
    /* B2E74 800C2674 C0600C00 */  sll        $t4, $t4, 3
  .L800C2678:
    /* B2E78 800C2678 0500A105 */  bgez       $t5, .L800C2690
    /* B2E7C 800C267C 00000000 */   nop
    /* B2E80 800C2680 23680D00 */  negu       $t5, $t5
    /* B2E84 800C2684 C0680D00 */  sll        $t5, $t5, 3
    /* B2E88 800C2688 A5090308 */  j          .L800C2694
    /* B2E8C 800C268C 23680D00 */   negu      $t5, $t5
  .L800C2690:
    /* B2E90 800C2690 C0680D00 */  sll        $t5, $t5, 3
  .L800C2694:
    /* B2E94 800C2694 00C80848 */  mfc2       $t0, $25 /* handwritten instruction */
    /* B2E98 800C2698 00D00948 */  mfc2       $t1, $26 /* handwritten instruction */
    /* B2E9C 800C269C 00D80A48 */  mfc2       $t2, $27 /* handwritten instruction */
    /* B2EA0 800C26A0 21400B01 */  addu       $t0, $t0, $t3
    /* B2EA4 800C26A4 21482C01 */  addu       $t1, $t1, $t4
    /* B2EA8 800C26A8 21504D01 */  addu       $t2, $t2, $t5
    /* B2EAC 800C26AC 14008B8C */  lw         $t3, 0x14($a0)
    /* B2EB0 800C26B0 18008C8C */  lw         $t4, 0x18($a0)
    /* B2EB4 800C26B4 1C008D8C */  lw         $t5, 0x1C($a0)
    /* B2EB8 800C26B8 80580B00 */  sll        $t3, $t3, 2
    /* B2EBC 800C26BC 80600C00 */  sll        $t4, $t4, 2
    /* B2EC0 800C26C0 80680D00 */  sll        $t5, $t5, 2
    /* B2EC4 800C26C4 21400B01 */  addu       $t0, $t0, $t3
    /* B2EC8 800C26C8 21482C01 */  addu       $t1, $t1, $t4
    /* B2ECC 800C26CC 21504D01 */  addu       $t2, $t2, $t5
    /* B2ED0 800C26D0 83400800 */  sra        $t0, $t0, 2
    /* B2ED4 800C26D4 83480900 */  sra        $t1, $t1, 2
    /* B2ED8 800C26D8 83500A00 */  sra        $t2, $t2, 2
    /* B2EDC 800C26DC 1400C8AC */  sw         $t0, 0x14($a2)
    /* B2EE0 800C26E0 1800C9AC */  sw         $t1, 0x18($a2)
    /* B2EE4 800C26E4 0800E003 */  jr         $ra
    /* B2EE8 800C26E8 1C00CAAC */   sw        $t2, 0x1C($a2)
endlabel EGSCompMatrixLV

/* Handwritten function */

glabel EGSFrameUpdateHierarchyDown
    /* B2EEC 800C26EC D4FFBD23 */  addi       $sp, $sp, -0x2C /* handwritten instruction */
    /* B2EF0 800C26F0 0400B0AF */  sw         $s0, 0x4($sp)
    /* B2EF4 800C26F4 0800B1AF */  sw         $s1, 0x8($sp)
    /* B2EF8 800C26F8 0C00B2AF */  sw         $s2, 0xC($sp)
    /* B2EFC 800C26FC 1000B3AF */  sw         $s3, 0x10($sp)
    /* B2F00 800C2700 1400B4AF */  sw         $s4, 0x14($sp)
    /* B2F04 800C2704 1800B5AF */  sw         $s5, 0x18($sp)
    /* B2F08 800C2708 1C00A4AF */  sw         $a0, 0x1C($sp)
    /* B2F0C 800C270C 2000A5AF */  sw         $a1, 0x20($sp)
    /* B2F10 800C2710 2400A6AF */  sw         $a2, 0x24($sp)
    /* B2F14 800C2714 2800BFAF */  sw         $ra, 0x28($sp)
    /* B2F18 800C2718 47008010 */  beqz       $a0, .L800C2838
    /* B2F1C 800C271C 00000000 */   nop
    /* B2F20 800C2720 2000948C */  lw         $s4, 0x20($a0)
    /* B2F24 800C2724 00000000 */  nop
    /* B2F28 800C2728 43008012 */  beqz       $s4, .L800C2838
    /* B2F2C 800C272C 00000000 */   nop
    /* B2F30 800C2730 2400928E */  lw         $s2, 0x24($s4)
    /* B2F34 800C2734 2800908E */  lw         $s0, 0x28($s4)
    /* B2F38 800C2738 2C00938E */  lw         $s3, 0x2C($s4)
    /* B2F3C 800C273C 05004012 */  beqz       $s2, .L800C2754
    /* B2F40 800C2740 00000000 */   nop
    /* B2F44 800C2744 21308000 */  addu       $a2, $a0, $zero
    /* B2F48 800C2748 BB09030C */  jal        EGSFrameUpdateHierarchyDown
    /* B2F4C 800C274C 21204002 */   addu      $a0, $s2, $zero
    /* B2F50 800C2750 2120C000 */  addu       $a0, $a2, $zero
  .L800C2754:
    /* B2F54 800C2754 25986502 */  or         $s3, $s3, $a1
    /* B2F58 800C2758 0C006012 */  beqz       $s3, .L800C278C
    /* B2F5C 800C275C 2000918E */   lw        $s1, 0x20($s4)
    /* B2F60 800C2760 00000000 */  nop
    /* B2F64 800C2764 0F002012 */  beqz       $s1, .L800C27A4
    /* B2F68 800C2768 00000000 */   nop
    /* B2F6C 800C276C 00008526 */  addiu      $a1, $s4, 0x0
    /* B2F70 800C2770 21308000 */  addu       $a2, $a0, $zero
    /* B2F74 800C2774 0009030C */  jal        EGSCompMatrixLV
    /* B2F78 800C2778 21202002 */   addu      $a0, $s1, $zero
    /* B2F7C 800C277C 20000012 */  beqz       $s0, .L800C2800
    /* B2F80 800C2780 00000000 */   nop
    /* B2F84 800C2784 FB090308 */  j          .L800C27EC
    /* B2F88 800C2788 2120C000 */   addu      $a0, $a2, $zero
  .L800C278C:
    /* B2F8C 800C278C 03000012 */  beqz       $s0, .L800C279C
    /* B2F90 800C2790 00000000 */   nop
    /* B2F94 800C2794 FB090308 */  j          .L800C27EC
    /* B2F98 800C2798 21308000 */   addu      $a2, $a0, $zero
  .L800C279C:
    /* B2F9C 800C279C 18002016 */  bnez       $s1, .L800C2800
    /* B2FA0 800C27A0 00000000 */   nop
  .L800C27A4:
    /* B2FA4 800C27A4 00008626 */  addiu      $a2, $s4, 0x0
    /* B2FA8 800C27A8 21388000 */  addu       $a3, $a0, $zero
    /* B2FAC 800C27AC 0000C88C */  lw         $t0, 0x0($a2)
    /* B2FB0 800C27B0 0400C98C */  lw         $t1, 0x4($a2)
    /* B2FB4 800C27B4 0800CA8C */  lw         $t2, 0x8($a2)
    /* B2FB8 800C27B8 0C00CB8C */  lw         $t3, 0xC($a2)
    /* B2FBC 800C27BC 1000CC8C */  lw         $t4, 0x10($a2)
    /* B2FC0 800C27C0 1400CD8C */  lw         $t5, 0x14($a2)
    /* B2FC4 800C27C4 1800CE8C */  lw         $t6, 0x18($a2)
    /* B2FC8 800C27C8 1C00CF8C */  lw         $t7, 0x1C($a2)
    /* B2FCC 800C27CC 0000E8AC */  sw         $t0, 0x0($a3)
    /* B2FD0 800C27D0 0400E9AC */  sw         $t1, 0x4($a3)
    /* B2FD4 800C27D4 0800EAAC */  sw         $t2, 0x8($a3)
    /* B2FD8 800C27D8 0C00EBAC */  sw         $t3, 0xC($a3)
    /* B2FDC 800C27DC 1000ECAC */  sw         $t4, 0x10($a3)
    /* B2FE0 800C27E0 1400EDAC */  sw         $t5, 0x14($a3)
    /* B2FE4 800C27E4 1800EEAC */  sw         $t6, 0x18($a3)
    /* B2FE8 800C27E8 1C00EFAC */  sw         $t7, 0x1C($a3)
  .L800C27EC:
    /* B2FEC 800C27EC 21308000 */  addu       $a2, $a0, $zero
    /* B2FF0 800C27F0 03000012 */  beqz       $s0, .L800C2800
    /* B2FF4 800C27F4 21200002 */   addu      $a0, $s0, $zero
    /* B2FF8 800C27F8 BB09030C */  jal        EGSFrameUpdateHierarchyDown
    /* B2FFC 800C27FC 21286002 */   addu      $a1, $s3, $zero
  .L800C2800:
    /* B3000 800C2800 2C0080AE */  sw         $zero, 0x2C($s4)
    /* B3004 800C2804 21100000 */  addu       $v0, $zero, $zero
  .L800C2808:
    /* B3008 800C2808 2800BF8F */  lw         $ra, 0x28($sp)
    /* B300C 800C280C 2400A68F */  lw         $a2, 0x24($sp)
    /* B3010 800C2810 2000A58F */  lw         $a1, 0x20($sp)
    /* B3014 800C2814 1C00A48F */  lw         $a0, 0x1C($sp)
    /* B3018 800C2818 1800B58F */  lw         $s5, 0x18($sp)
    /* B301C 800C281C 1400B48F */  lw         $s4, 0x14($sp)
    /* B3020 800C2820 1000B38F */  lw         $s3, 0x10($sp)
    /* B3024 800C2824 0C00B28F */  lw         $s2, 0xC($sp)
    /* B3028 800C2828 0800B18F */  lw         $s1, 0x8($sp)
    /* B302C 800C282C 0400B08F */  lw         $s0, 0x4($sp)
    /* B3030 800C2830 0800E003 */  jr         $ra
    /* B3034 800C2834 2C00BD23 */   addi      $sp, $sp, 0x2C /* handwritten instruction */
  .L800C2838:
    /* B3038 800C2838 020A0308 */  j          .L800C2808
    /* B303C 800C283C 2B000224 */   addiu     $v0, $zero, 0x2B
endlabel EGSFrameUpdateHierarchyDown

/* Handwritten function */

glabel EGSFrameUpdateHierarchy
    /* B3040 800C2840 E4FFBD23 */  addi       $sp, $sp, -0x1C /* handwritten instruction */
    /* B3044 800C2844 1800BFAF */  sw         $ra, 0x18($sp)
    /* B3048 800C2848 12008010 */  beqz       $a0, .L800C2894
    /* B304C 800C284C 21408000 */   addu      $t0, $a0, $zero
  .L800C2850:
    /* B3050 800C2850 2000098D */  lw         $t1, 0x20($t0)
    /* B3054 800C2854 00000000 */  nop
    /* B3058 800C2858 0A002011 */  beqz       $t1, .L800C2884
    /* B305C 800C285C 2B000224 */   addiu     $v0, $zero, 0x2B
    /* B3060 800C2860 20002A8D */  lw         $t2, 0x20($t1)
    /* B3064 800C2864 00000000 */  nop
    /* B3068 800C2868 03004011 */  beqz       $t2, .L800C2878
    /* B306C 800C286C 00000000 */   nop
    /* B3070 800C2870 140A0308 */  j          .L800C2850
    /* B3074 800C2874 21404001 */   addu      $t0, $t2, $zero
  .L800C2878:
    /* B3078 800C2878 21200001 */  addu       $a0, $t0, $zero
    /* B307C 800C287C BB09030C */  jal        EGSFrameUpdateHierarchyDown
    /* B3080 800C2880 21280000 */   addu      $a1, $zero, $zero
  .L800C2884:
    /* B3084 800C2884 1800BF8F */  lw         $ra, 0x18($sp)
    /* B3088 800C2888 00000000 */  nop
    /* B308C 800C288C 0800E003 */  jr         $ra
    /* B3090 800C2890 1C00BD23 */   addi      $sp, $sp, 0x1C /* handwritten instruction */
  .L800C2894:
    /* B3094 800C2894 210A0308 */  j          .L800C2884
    /* B3098 800C2898 21100000 */   addu      $v0, $zero, $zero
endlabel EGSFrameUpdateHierarchy
