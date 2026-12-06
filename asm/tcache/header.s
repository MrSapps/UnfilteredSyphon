/* tcache.ovl: the overlay id word, then 0x97F8 bytes of bss at +8 (textureCache,
 * siphon.map).  The 4 bytes in between are uninitialised psylink padding in the
 * original (0xEFEFEFE4; tcache.rdata is empty in siphon.map), which a link here
 * can't reproduce, so they are given as data in tcache.rdata. */
.section "$tcache", "a"
    .word 0x5

.section tcache.rdata, "a"
    .word 0xEFEFEFE4

.section tcache.bss, "aw", @nobits
    .space 0x97F8
