/* The two hogs psylink puts in the `load` group at 0x80150000, each in its own
 * section (init.c finds them through _INTRFACEHog_org/_SPFXHog_org).  Game data,
 * not committed: tools/extract.py copies them out of orig/scus_942.40. */
.section INTRFACEHog, "aw"
.incbin "build/assets/main/INTRFACEHog.bin"

.section SPFXHog, "aw"
.incbin "build/assets/main/SPFXHog.bin"
