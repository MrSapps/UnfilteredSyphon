/* movie.ovl's Psy-Q library code and data: libpress (DecDCT*), libmcrd (MemCard*),
 * libcard.  Sony code, so it is not committed: tools/extract.py copies the bytes out
 * of orig/bin/movie.ovl into build/assets/movie/ (config/blobs.txt).  The overlay is
 * loaded at a fixed address and these bytes refer only to fixed addresses, so they
 * need no relocation; only the entry points the game calls are defined here.
 *
 * Linked right after movie.c, so each piece follows movie.c's part of its section:
 * .rodata at 0x801377F0, .text at 0x80138B70, .data at 0x8013BBD4, .bss at 0x8013CBBC
 * (before the overlay's commons). */

.section .rodata, "a"
.incbin "build/assets/movie/libs.rodata.bin"

.section .text, "ax"
movie_libs_text:
.incbin "build/assets/movie/libs.text.bin"

.section .data, "wa"
.incbin "build/assets/movie/libs.data.bin"

.section .bss, "wa", @nobits
.space 0x120

/* name, address (orig/siphon.map) */
.macro entry name, addr
    .globl \name
    .type \name, @function
    .set \name, movie_libs_text + (\addr - 0x80138B70)
.endm

entry DecDCTReset,        0x80138B70
entry DecDCTGetEnv,       0x80138BA4
entry DecDCTPutEnv,       0x80138C30
entry DecDCTBufSize,      0x80138CC8
entry DecDCTin,           0x80138CD4
entry DecDCTout,          0x80138D50
entry DecDCTinSync,       0x80138D70
entry DecDCToutSync,      0x80138DAC
entry DecDCTinCallback,   0x80138DE8
entry DecDCToutCallback,  0x80138E0C
entry DecDCTvlcBuild,     0x80139200
entry DecDCTvlcSize2,     0x801392F0
entry DecDCTvlc2,         0x80139320
entry MemCardInit,        0x80139680
entry MemCardEnd,         0x801396AC
entry MemCardStart,       0x801396CC
entry MemCardStop,        0x8013971C
entry MemCardExist,       0x8013975C
entry MemCardAccept,      0x80139998
entry MemCardOpen,        0x80139C34
entry MemCardClose,       0x80139DBC
entry MemCardReadData,    0x80139E00
entry MemCardWriteData,   0x80139FF4
entry MemCardReadFile,    0x8013A1E8
entry MemCardWriteFile,   0x8013A408
entry MemCardGetDirentry, 0x8013A628
entry MemCardCallback,    0x8013A888
entry MemCardSync,        0x8013A89C
entry MemCardCreateFile,  0x8013A9B8
entry MemCardDeleteFile,  0x8013ABC0
entry MemCardFormat,      0x8013AD7C
entry MemCardUnformat,    0x8013AE08
