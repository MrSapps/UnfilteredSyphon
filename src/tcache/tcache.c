#include "common.h"

/* TCACHE.OVL: no code, just the overlay id word and the texture cache area that
 * stream.c uses through _tcache_org (gTextureCache), the same region menu.ovl and
 * movie.ovl overlay. */

/* The overlay id word at the start of tcache.ovl (psylink section $tcache). */
static const s32 mOverlayId __attribute__((section("$tcache"))) = 5;

/* Psylink left 4 uninitialised bytes after the id word in the 1998 link (tcache.rdata
 * is empty in siphon.map); a link here can't reproduce them, so they are data. */
static const s32 mLinkGarbage = 0xEFEFEFE4;

static u8 mTextureCacheArea[0x97F8];
