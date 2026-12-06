#ifndef PSYQ_H
#define PSYQ_H

/*
 * The Psy-Q library types and functions the game uses (libgte.h, libgpu.h, libgs.h,
 * libcd.h, ... layouts and names). The SDK headers themselves are not included: some of
 * their prototypes (u_short/u_char parameters, unprototyped string functions) would
 * change the code at call sites, so the prototypes below are the ones the game was
 * compiled against. Included from common.h.
 */

/* libgte */
typedef struct {
    s16 m[3][3];
    s32 t[3];
} MATRIX; /* size 0x20 */

typedef struct {
    s32 vx, vy, vz, pad;
} VECTOR;

typedef struct {
    s16 vx, vy, vz, pad;
} SVECTOR;

typedef struct {
    s16 vx, vy;
} DVECTOR;

typedef struct {
    u8 r, g, b, cd;
} CVECTOR;

/* libgpu */
typedef struct {
    s16 x, y, w, h;
} RECT;

/* Head of a GPU primitive */
typedef struct {
    u32 addr : 24;
    u32 len : 8;
    u8 r0, g0, b0, code;
} P_TAG;

#define setlen(p, _len) (((P_TAG *)(p))->len = (u8)(_len))
#define setcode(p, _code) (((P_TAG *)(p))->code = (u8)(_code))
#define getcode(p) (u8)(((P_TAG *)(p))->code)
#define setSemiTrans(p, abe) ((abe) ? setcode(p, getcode(p) | 0x02) : setcode(p, getcode(p) & ~0x02))

typedef struct {
    u32 tag;
    u8 r0, g0, b0, code;
    s16 x0, y0;
    s16 w, h;
} TILE;

/* Drawing environment primitives */
typedef struct {
    u32 tag;
    u32 code[2];
} DR_MODE;

typedef struct {
    u32 tag;
    u32 code[2];
} DR_AREA;

typedef struct {
    u32 tag;
    u32 code[1];
} DR_TPAGE;

/* libgs */
typedef struct _GsCOORDINATE2 {
    /* 0x00 */ u32 flg;
    /* 0x04 */ MATRIX coord;
    /* 0x24 */ MATRIX workm;
    /* 0x44 */ void *param; /* GsCOORD2PARAM */
    /* 0x48 */ struct _GsCOORDINATE2 *super;
    /* 0x4C */ struct _GsCOORDINATE2 *sub;
} GsCOORDINATE2; /* size 0x50 */

typedef struct {
    u32 length;
    void *org; /* GsOT_TAG */
    u32 offset;
    u32 point;
    void *tag;
} GsOT; /* size 0x14 */

typedef struct {
    /* 0x00 */ u32 pmode;
    /* 0x04 */ s16 px, py;
    /* 0x08 */ u16 pw, ph;
    /* 0x0C */ u32 *pixel;
    /* 0x10 */ s16 cx, cy;
    /* 0x14 */ u16 cw, ch;
    /* 0x18 */ u32 *clut;
} GsIMAGE; /* size 0x1C */

/* Filled rectangle (GsSortBoxFill) */
typedef struct {
    /* 0x00 */ u32 attribute;
    /* 0x04 */ s16 x, y;
    /* 0x08 */ u16 w, h;
    /* 0x0C */ u8 r, g, b;
} GsBOXF;

/* libgs: the libgs drawing offset (GsSetOffset), the screen centre */
typedef struct {
    s16 offx, offy;
} _GsPOSITION;
extern _GsPOSITION POSITION;

/* libsnd: VAB header, program and tone attributes */
typedef struct VabHdr {
    /* 0x00 */ s32 form;
    /* 0x04 */ u32 ver;
    /* 0x08 */ u32 id;
    /* 0x0C */ u32 fsize;
    /* 0x10 */ u16 reserved0;
    /* 0x12 */ u16 ps;
    /* 0x14 */ u16 ts;
    /* 0x16 */ u16 vs;
    /* 0x18 */ u8 mvol;
    /* 0x19 */ u8 pan;
    /* 0x1A */ u8 attr1;
    /* 0x1B */ u8 attr2;
    /* 0x1C */ u32 reserved1;
} VabHdr;

typedef struct ProgAtr {
    /* 0x00 */ u8 tones;
    /* 0x01 */ u8 mvol;
    /* 0x02 */ u8 prior;
    /* 0x03 */ u8 mode;
    /* 0x04 */ u8 mpan;
    /* 0x05 */ s8 reserved0;
    /* 0x06 */ s16 attr;
    /* 0x08 */ u32 reserved1; /* index of the program's tone block */
    /* 0x0C */ u32 reserved2;
} ProgAtr;

typedef struct VagAtr {
    /* 0x00 */ u8 prior;
    /* 0x01 */ u8 mode;
    /* 0x02 */ u8 vol;
    /* 0x03 */ u8 pan;
    /* 0x04 */ u8 center;
    /* 0x05 */ u8 shift;
    /* 0x06 */ u8 min;
    /* 0x07 */ u8 max;
    /* 0x08 */ u8 vibW;
    /* 0x09 */ u8 vibT;
    /* 0x0A */ u8 porW;
    /* 0x0B */ u8 porT;
    /* 0x0C */ u8 pbmin;
    /* 0x0D */ u8 pbmax;
    /* 0x0E */ u8 reserved1;
    /* 0x0F */ u8 reserved2;
    /* 0x10 */ u16 adsr1;
    /* 0x12 */ u16 adsr2;
    /* 0x14 */ s16 prog;
    /* 0x16 */ s16 vag;
    /* 0x18 */ s16 reserved[4];
} VagAtr; /* size 0x20 */

/* libcd */
typedef struct {
    u8 minute; /* BCD */
    u8 second;
    u8 sector;
    u8 track;
} CdlLOC;

typedef struct {
    /* 0x00 */ CdlLOC pos;
    /* 0x04 */ u32 size;
    /* 0x08 */ char name[16];
} CdlFILE; /* size 0x18 */


/* libgpu */
typedef struct {
    RECT disp;   /* display area */
    RECT screen; /* display start point */
    u8 isinter;  /* interlace */
    u8 isrgb24;  /* RGB24 bit mode */
    u8 pad0, pad1;
} DISPENV;

typedef struct {
    u32 tag;
    u32 code[15];
} DR_ENV;

typedef struct {
    RECT clip;   /* clip area */
    s16 ofs[2];  /* drawing offset */
    RECT tw;     /* texture window */
    u16 tpage;   /* texture page */
    u8 dtd;      /* dither flag */
    u8 dfe;      /* draw on display area flag */
    u8 isbg;     /* enable to auto-clear */
    u8 r0, g0, b0; /* initial background colour */
    DR_ENV dr_env; /* reserved */
} DRAWENV; /* size 0x5C */

/* libgs */
typedef struct {
    u32 attribute;
    s16 x, y;
    u16 w, h;
    u16 tpage;
    u8 u, v;
    s16 cx, cy;
    u8 r, g, b;
    s16 mx, my;
    s16 scalex, scaley;
    s32 rotate;
} GsSPRITE; /* size 0x24 */

/* libcd streaming: STR sector header */
typedef struct StHeader {
    /* 0x00 */ u16 status;
    /* 0x02 */ u16 type;    /* ST_TYPE_VIDEO */
    /* 0x04 */ u16 sector;  /* sector index within the frame */
    /* 0x06 */ u16 sectors; /* sectors per frame */
    /* 0x08 */ u32 frame;
    /* 0x0C */ u32 frameSize;
    /* 0x10 */ u16 width;
    /* 0x12 */ u16 height;
} StHeader;

/*
 * Psy-Q library functions the game calls (prototypes as in the 4.3 SDK headers, with the
 * game's types; where the SDK leaves a function unprototyped or the game was built against
 * a different declaration, the one every call site matches).
 */
/* libapi */
s32 EnterCriticalSection(void);
void ExitCriticalSection(void);

/* libc */
void *memcpy(void *dst, void *src, s32 n);
void *memset(void *dst, s32 c, u32 n);
s32 printf(const char *fmt, ...);
s32 rand(void);
s32 sprintf(char *buf, const char *fmt, ...);
char *strcat(char *dst, const char *src);
char *strchr(const char *s, s32 c);
s32 strcmp(const char *a, const char *b);
char *strcpy(char *dst, const char *src);
s32 strlen(const char *s);
char *strrchr(const char *s, s32 c);

/* libcd */
s32 CdControl(u8 com, u8 *param, u8 *result);
s32 CdControlB(u8 com, u8 *param, u8 *result);
s32 CdControlF(u8 com, u8 *param);
s32 CdGetSector(void *madr, s32 size);
void CdInit(void);
CdlLOC *CdIntToPos(s32 i, CdlLOC *p);
s32 CdPosToInt(CdlLOC *p);
s32 CdRead(s32 sectors, void *buf, s32 mode);
s32 CdRead2(s32 mode);
s32 CdReadSync(s32 mode, u8 *result);
s32 CdReadyCallback(s32 func); /* CdlCB in the SDK */
s32 CdReset(s32 mode);
CdlFILE *CdSearchFile(CdlFILE *fp, char *name);
s32 CdSync(s32 mode, u8 *result);
void StCdInterrupt(void);
void StClearRing(void);
s32 StFreeRing(u32 *base);
s32 StGetNext(u32 **addr, StHeader **header);
void StSetMask(s32 mask, s32 start, s32 end);
void StSetRing(u32 *ring, s32 sectors);
void StSetStream(s32 trueColor, s32 start, s32 end, void *func1, void *func2);
void StUnSetRing(void);

/* libetc */
s32 GetVideoMode(void);
void ResetCallback(void);
void SetVideoMode(s16 mode);
s32 VSync(s32 mode);
void VSyncCallback(void (*fn)(void));

/* libgpu */
void AddPrim(void *ot, void *p);
void ClearImage(RECT *rect, u8 r, u8 g, u8 b);
void DrawPrim(void *p);
s32 DrawSync(s32 mode);
void DrawSyncCallback(void (*func)());
u16 GetClut(s32 x, s32 y);
void GetDispEnv(DISPENV *env);
u16 GetTPage(s32 tp, s32 abr, s32 x, s32 y);
s32 LoadImage(RECT *rect, u32 *p);
s32 MoveImage(RECT *rect, s32 x, s32 y);
s32 ResetGraph(s32 mode);
void SetDrawArea(DR_AREA *p, RECT *r);
void SetDrawMode(DR_MODE *p, s32 dfe, s32 dtd, s32 tpage, RECT *tw);
void SetDrawMove(void *p, RECT *rect, s32 x, s32 y);
void SetDrawTPage(DR_TPAGE *p, s32 dfe, s32 dtd, u16 tpage);
void SetSprt(void *p);
void StoreImage(RECT *rect, u32 *p);

/* libgs */
void GsDefDispBuff(s32 x0, s32 y0, s32 x1, s32 y1);
void GsGetTimInfo(u32 *im, GsIMAGE *tim);
void GsInit3D(void);
void GsInitCoordinate2(GsCOORDINATE2 *super, GsCOORDINATE2 *base);
void GsInitGraph(u16 w, u16 h, s32 mode, s32 dither, s32 vram);
void GsInitGraph2(u16 w, u16 h, s32 mode, s32 dither, s32 vram);
void GsSetProjection(s32 h);
void GsSetView2(void *view);
void GsSortBoxFill(GsBOXF *box, GsOT *ot, u16 pri);
void GsSortFastSprite(GsSPRITE *sp, GsOT *ot, u16 pri);
void GsSortGLine(void *line, GsOT *ot, u16 pri);
void GsSortSprite(GsSPRITE *sp, GsOT *ot, u16 pri);
void GsSwapDispBuff(void);

/* libgte */
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
void ApplyRotMatrix(SVECTOR *in, VECTOR *out);
MATRIX *MatrixNormal_0(MATRIX *m0, MATRIX *m1);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
void OuterProduct0(VECTOR *a, VECTOR *b, VECTOR *out);
MATRIX *ScaleMatrix(MATRIX *m, VECTOR *v);
void SetRotMatrix(MATRIX *m);
void SetTransMatrix(MATRIX *m);
s32 SquareRoot0(s32 a);
MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);
s32 ratan2(s32 y, s32 x);
s32 rcos(s32 a);
s32 rsin(s32 a);

/* libpad */
s32 PadGetState(s32 port);
s32 PadInfoMode(s32 port, s32 term, s32 offs);
void PadInitDirect(u8 *a, u8 *b);
void PadSetAct(s32 port, u8 *table, s32 len);
s32 PadSetActAlign(s32 port, u8 *table);
void PadStartCom(void);
void PadStopCom(void);

/* libsn */
s32 PClseek(s32 fd, s32 offset, s32 whence);

/* libsnd */
void SsEnd(void);
void SsInit(void);
s16 SsIsEos(s16 access_num, s16 seq_num);
void SsQuit(void);
void SsSepClose(s16 access_num);
s16 SsSepOpen(u8 *addr, s16 vab, s16 seq_num);
void SsSepPause(s16 access_num, s16 seq_num);
void SsSepPlay(s16 access_num, s16 seq_num, s8 play_mode, s16 l_count);
void SsSepReplay(s16 access_num, s16 seq_num);
void SsSepSetCrescendo(s16 access_num, s16 seq_num, s16 vol, s32 v_time);
void SsSepSetVol(s16 access_num, s16 seq_num, s16 voll, s16 volr);
void SsSepStop(s16 access_num, s16 seq_num);
void SsSeqClose(s16 access_num);
s16 SsSeqOpen(u8 *addr, s16 vab);
void SsSeqPlay(s16 access_num, s8 play_mode, s16 l_count);
void SsSeqSetCrescendo(s16 access_num, s16 vol, s32 v_time);
void SsSeqSetVol(s16 access_num, s16 voll, s16 volr);
void SsSeqStop(s16 access_num);
void SsSetMVol(s16 left, s16 right);
void SsSetMarkCallback(s16 access_num, s16 seq_num, void (*func)());
void SsSetMono(void);
void SsSetSerialAttr(s8 s_num, s8 attr, s8 mode);
void SsSetSerialVol(s8 s_num, s16 left, s16 right);
void SsSetStereo(void);
void SsSetTableSize(void *table, s16 s_max, s16 t_max);
void SsSetTickMode(s32 mode);
void SsStart(void);
void SsUtAllKeyOff(s16 mode);
void SsUtChangeADSR(s16 vc, s16 vab, s16 prog, s16 old_note, u16 adsr1, u16 adsr2);
void SsUtChangePitch(s16 voice, s16 vab, s16 prog, s16 old_note, s16 old_fine, s16 new_note, s16 new_fine);
void SsUtKeyOffV(s16 voice);
void SsUtReverbOff(void);
void SsUtReverbOn(void);
void SsUtSetDetVVol(s16 vc, s16 voll, s16 volr);
void SsUtSetReverbDepth(s16 ldepth, s16 rdepth);
s16 SsUtSetReverbType(s16 type);
void SsVabClose(s16 vab);
s16 SsVabOpenHeadSticky(u8 *addr, s16 vab, u32 sbaddr);
s16 SsVabTransBody(u8 *addr, s16 vab);
s16 SsVabTransBodyPartly(u8 *addr, u32 bufsize, s16 vab);
s16 SsVabTransCompleted(s16 mode);
void SsVoKeyOff(s32 vab_pro, s32 pitch);
s32 SsVoKeyOn(s32 vab_pro, s32 pitch, u16 volL, u16 volR);
s16 SsVoiceCheck(s32 voice, s32 vab_pro, s16 note);

/* libspu */
void SpuClearReverbWorkArea(s32 mode);

/* libpress (linked into movie.ovl) */
s32 DecDCTBufSize(u32 *bs);
void DecDCTReset(s32 mode);
void DecDCTin(u32 *buf, s32 mode);
void DecDCTout(u32 *buf, s32 size);
void DecDCToutCallback(void (*func)(void));
void DecDCTvlc2(u32 *bs, u32 *buf, u32 *table);
void DecDCTvlcBuild(u32 *table);

/* libmcrd (linked into movie.ovl) */
typedef struct DIRENTRY {
    /* 0x00 */ char name[20];
    /* 0x14 */ s32 attr;
    /* 0x18 */ s32 size;
    /* 0x1C */ struct DIRENTRY *next;
    /* 0x20 */ s32 head;
    /* 0x24 */ char system[4];
} DIRENTRY; /* size 0x28 */

s32 MemCardAccept(s32 chan);
s32 MemCardCreateFile(s32 chan, char *file, s32 blocks);
s32 MemCardExist(s32 chan);
s32 MemCardFormat(s32 chan);
s32 MemCardGetDirentry(s32 chan, char *name, DIRENTRY *dir, s32 *files, s32 ofs, s32 max);
void MemCardInit(s32 shared);
s32 MemCardReadFile(s32 chan, char *file, void *adrs, s32 ofs, s32 bytes);
void MemCardStart(void);
void MemCardStop(void);
s32 MemCardSync(s32 mode, s32 *cmds, s32 *rslt);
s32 MemCardWriteFile(s32 chan, char *file, void *adrs, s32 ofs, s32 bytes);

#endif /* PSYQ_H */
