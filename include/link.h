#ifndef LINK_H
#define LINK_H

#include "common.h"

/* psylink group addresses (siphon.lnk): where the overlays load */
extern u8 _tcache_org[];  /* TCACHE/MENU/MOVIE.OVL */
extern u8 _levspec_org[]; /* the level overlays and TITLE.OVL */
extern u8 _init_org[];    /* INIT.OVL; also the static chunk and the movie buffers */
extern u8 _init_objend[]; /* end of INIT.OVL: the initial packet area */

#endif /* LINK_H */
