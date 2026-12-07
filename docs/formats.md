# Syphon Filter Level & Asset Format Reference

Nov-11-1998 prototype (SCUS-94240). Derived from the matching decompilation in this
repository; every reference names the function, type or table that reads the field.

## Scope and conventions

This is the data-format reference for the Syphon Filter Nov-11-1998 prototype, derived from the decompiled source in `src/`, `include/` and the hand-written assembly in `asm/main/`. Every layout below is what the shipped code actually reads; references name the reader (function, struct or table, with its file) so an editor author can verify or extend a field. Line numbers are avoided because they move. Fields the code never reads are marked `unused` (the source names them `unusedNN`/`padNN`) and should be round-tripped untouched.

- **Endianness / alignment:** all little-endian; structs are natural-aligned MIPS layouts (4-byte words). CD data is in 0x800-byte sectors and every container keeps blocks sector-aligned.
- **Units:** positions are 32-bit integers in world units; rotations are PsyQ 3×3 `s16` matrices with 4096 = 1.0 (`MATRIX`: `GameObjectInfo.matrix`, `EGSFrame.matrix`), angles are 0..4095 = 0..360°. **Y grows downward** (`include/egsframe.h`: column 2 of a frame's rotation is the facing direction).
- **Offsets inside files** are stored as byte offsets relative to the start of the containing file/block and are turned into pointers in place at load time ("fixup"). An editor that rewrites a block must re-emit the raw offsets, never pointers.
- **Names** are 8.3 uppercase; block names inside a HOG keep their extension (`FOO.HMD`) and some loaders strip the extension in place (`SetupTerrain`, terrain.c).
- **Status markers:** *verified* = decompiled C reads the field; *partial* = size known, meaning inferred; *gap* = still hand-written asm or `INCLUDE_ASM`, see the Editor guide at the end.

## Disc layout and level loading

A level is a directory `\<LEVEL>\` on the CD (names from `gLevelNames[20]`, level.c: SUBWAY, SUBWAY2, SUBWAY3, PARK, PARK2, MUSEUM, MUSEUM2, BASEEXT, BUNKER, CHOPPER, BASEEXT2, CHURCH, CHURCH2, CATACOMB, WHOUSE, INWHOUSE, CAVE, CAVE2, SILO, TRANSTUN) plus a code overlay `\BIN\<ovl>.OVL` (several levels share one overlay: `mLevelOverlayNames`, init.c). Everything an editor authors lives in the files below; the overlay holds level-specific logic only.

| File | Container | Contents | Loader |
| --- | --- | --- | --- |
| `\FOG\<LEVEL>.FOG` | FOG | Directory of up to 16 files packed contiguously; once opened, every `EGSFileOpen` name is resolved against it first | `EGSFileOpenFog`, `EGSFileSearchCD` (egsfile.c) |
| `\<LEVEL>\DLF.RFF` | offset bundle | PERM.HOG + level HAN hog + terrain cache image + `<LEVEL>.BIN` + `<LEVEL>.DAT` + MENU.HOG, behind a `LevelLoadHeader` | `ENTEROverlay` (init.c) |
| `\<LEVEL>\<LEVEL>.BIN` | raw | World table: object placements, model table, NPC generators, per-sector activation lists (section *Entities*) | `LevelLoadWorld` (init.c) |
| `\<LEVEL>\<LEVEL>.DAT` | raw, 0x800 bytes | `LevelData`: fog, terrain block size, collide extents, start sector, sector neighbour table | `LevelLoadDataAndOverlay`, `ENTEROverlay` (init.c) |
| `\<LEVEL>\WLDEMD.HOG` | HOG | One block per terrain sector, streamed on demand (section *Geometry*) | `SetupTerrain` (terrain.c) |
| `\<LEVEL>\VRAM.HOG`, `VRAM1.HOG` | HOG (raw sectors) | 16-sector (0x8000-byte) VRAM texture pages, streamed into the texture cache | `InitStreaming`, `VramSwap` (terrain.c) |
| `\<LEVEL>\VLF.RFF` | HOG | Resident VRAM image: `u32` page mask, then one 64×256×16-bit page per set bit, then a 256×32 CLUT block at VRAM (0x300,0x1E0) | `ENTEROverlay` (init.c) |
| `\<LEVEL>\SLF.RFF` | sound bank | Level sound effects | `ENTEROverlay` (init.c) |
| `\<LEVEL>\MENU.HOG`, `BOSS.HOG` | HOG | Pause-menu assets; PARK2 boss assets | `mHogPathFormat` (menu.c), park2.c (`mBossHog`) |
| `\SOL\<LEVEL>`, `\EOL\<LEVEL>` | STR | Start/end-of-level movies | `LevelPlaySOLMovie`, `LevelDoEOLMovie` (level.c) |
| `\COMMON\*` | raw | Fallback search path of `SysLoadData` | `SysLoadData` (system.c) |

### FOG archive (`FogHeader`, egsfile.c)

```c
struct FogEntry  { char name[16]; s32 sector; s32 sectors; };          // 0x18
struct FogHeader { s32 magic; s32 sectors; s32 sector; s32 unused0C;
                   FogEntry entries[16]; };                             // 0x190
```

`magic` is 0x80000001 and never checked; `sectors` (end of the last entry) is never read; `unused0C` is 0 in the files. `sector` is patched at open time with the FOG file's own LBA (`EGSFileOpenFog`); entry sectors are relative to it. `sectors == 0` means "not present". Lookup strips the path and `;1` and compares the bare name (`EGSFileSearchCD`).

### HOG archive (`HogHeader`, `include/egshog.h`)

```c
struct HogHeader {
  s32 timestamp;     // build time (time_t, Nov 1998 on the disc), never read
  s32 numBlocks;
  s32 offsetTable;   // -> s32 blockOffset[numBlocks], relative to dataStart
  s32 names;         // -> packed NUL-terminated names, in block order
  s32 dataStart;     // size of the directory, asserted == 0x800 when streamed
  u8  directory[0x7F8-0x14];  // the offset table and the names
  s32 sector; s32 fileSize;   // runtime-only, filled by EGSFileReadHogDirectory
};                            // 0x800
```

Block `i` starts at `dataStart + blockOffset[i]`; its size is the next offset minus its own (last block: `fileSize - offset - 0x800`, `EGSHogGetBlockInfoFromHeader`). Blocks are fetched by name with `strcmp` (`EGSHogGetBlockByName`, egshog.c) or by index (`EGSHogGetBlock`). A HOG may be fully resident (`EGSHogOpen`) or directory-only with blocks streamed by LBA (`EGSHogOpenDirectoryOnly`, `StreamHogBlock` in stream.c), so **every block must start on a 0x800 boundary** in a streamed HOG.

### DLF.RFF bundle (`LevelLoadHeader`, `include/level.h`)

DLF.RFF is loaded whole (`EGSHogOpen` in `ENTEROverlay`) and starts with a 0xB8-byte `LevelLoadHeader`. Its words are offsets from the file start:

| Word | Offset | Field | Meaning |
| --- | --- | --- | --- |
| [0] | 0x00 | permHog | PERM.HOG (`gPermHogFile`, the level's model/texture HOG); everything from here on is freed on restart |
| [1] | 0x04 | hanHog | level HAN hog (animations); equal to `cacheOffset` when absent |
| [2] | 0x08 | cacheOffset | terrain cache image (`SetupTerrain`) |
| [3] | 0x0C | worldOffset | `<LEVEL>.BIN` (`LevelLoadWorld`) |
| [4] | 0x10 | levData | `<LEVEL>.DAT`, copied (0x800 bytes) |
| [5..10] | 0x14..0x2B | unused14, unused18, unused1C[4] | never read (0xB8, the size of the block up to levData, small counts) |
| [11] | 0x2C | headerCopy | where the header is copied once loaded |
| [12] | 0x30 | base | runtime: address of the file |
| [13] | 0x34 | preloadCount | preloaded terrain cache blocks |
| — | 0x38 | u8 preload[0x30] | sector of each preloaded cache block |
| [26] | 0x68 | menuHogOffset | MENU.HOG |
| — | 0x6C | pad6C[0x4C] | 0xCD fill |

Memory from `permHog` on is freed after load and becomes the restart heap (`gLevelRestartHeap`), so PERM.HOG must be the first payload.

### Load order (`ENTEROverlay`, init.c)

1. Open FOG, load overlay, `InitStreaming` (VRAM.HOG LBAs).
2. `SLF.RFF` sound bank; `VLF.RFF` resident textures.
3. `DLF.RFF`: copy the header and `.DAT`, `LevelLoadWorld` fixes up the `.BIN` tables.
4. `SetupTerrain` reads the WLDEMD.HOG directory, builds the sector map and stream cache.
5. Subsystems (`NPCInitData`, `PickupInitData`, `LevelSetupLights`, `CollisionInit`), then `LevelSpecificInit` in the overlay.

### LevelData (`<LEVEL>.DAT`, `LevelData` in `include/level.h`, 0x800 bytes)

| Offset | Type | Field | Use |
| --- | --- | --- | --- |
| 0x00 | u8 | fogOn | camera fog (`LevelSetupLights`) |
| 0x01 | u8 | terrainFogShift | fog falloff shift, `EGSDisplaySetTerrainFog` |
| 0x02 | s16 | terrainFogStart | 0 → 0x7FF (fog off) |
| 0x04 | u8[4] | fogColor | fog / background RGB (`LevelSetupLights`) |
| 0x08 | u8[3] | flashlightColor | flashlight RGB (`PlayerCreate`) |
| 0x0B | u8 | terrain | CD sectors per stream cache block, `SetupTerrain` |
| 0x0C | s32[4][4] | zoomPoints | x, y, z, sector (`LevelZoom`) |
| 0x4C | s16 | engageStep | target score step of the NPC profile (`TargetInit`, `TargetScoreEngage`) |
| 0x4E | s16 | collideX | `gCollideXZ` (default 0x130, `EGSDisplaySetCollideXZ`) |
| 0x50 | s16 | collideZ | `gFineCollideXZ` (default 0xA5) |
| 0x52 | s16 | maxActiveNPCs | npc.c (NPC activation) |
| 0x54 | s16[2] | scrimSrcX, scrimSrcY | VRAM of the scrim texture, 0 = no scrolling (`GameCameraScrimInit`) |
| 0x58 | s16[2] | scrimDstX, scrimDstY | VRAM scratch column for the scroll |
| 0x5C | u8[0x10] | pad5C | 0 in the files |
| 0x6C | u8[0xC] | sectors.pad00 | 0xFF in the files |
| 0x78 | s32 | sectors.count | sector count |
| 0x7C | s32 | sectors.gabeSector | player's start sector (then saved by continue points) |
| 0x80 | u8[128][15] | sectors.links | per-sector adjacency, `0xFF` end, `0xFE` separates far neighbours (`SetupTerrain`, `TerrainUpdateActivation`) |

## Level geometry: WLDEMD.HOG sectors (EMD)

A level is a set of **sectors**; block *i* of `WLDEMD.HOG` is sector *i* and holds one EMD image: a 0xA0-byte header, up to 30 **subsectors** (each a vertex table plus a polygon list), an optional sector-light array and an optional rotated-box list. Sectors are streamed from CD into a cache of `LevelData.terrain × 0x800`-byte blocks, so a sector may land in up to 4 non-contiguous blocks (`TerrainStreamCallback`, terrain.c). Geometry is stored in **display space: +y down, x/z = world**; gameplay code negates y on the way in (`FriendlyGobjNegateFaceListYs`, friendly.c; `TerrainUpdateActivation`).

### Block naming rules (`SetupTerrain`, terrain.c)

- Name is `SECTOR.ext`; the extension is cut at '.' in memory. The first character is a flag: `'O'` = big/outdoor sector (`EGS_MASTER_SECTOR_O` 0x20000, changes the camera's sector offset), `'8'` = `EGS_MASTER_SECTOR_8` 0x100000 (meaning unknown), `'9'` = `EGS_MASTER_SECTOR_9` 0x200000 **fog off** for that sector.
- `TerrainReplaceSector(s, TerrainGetOriginalId(s) + 1)` (called from object.c) swaps a sector for the **next block in the HOG**, so a destroyed/alternate variant must be stored immediately after its original.
- Sector id `0xF0` in the header is a backdrop/sky sector: excluded from point-in-sector tests (`EGSDisplayGetPointSector`, egsdisp.c) and pushed to the far end of the ordering table (asm `SortEMDs`).

### EMD header, 0xA0 bytes (`EMDHeader` in `include/terrain.h`; `EGSSectorModel` in `include/egsdisp.h`)

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| 0x00 | u8 | bank | VRAM bank in the high nibble: 0 → VRAM.HOG, 1 → VRAM1.HOG (`SectorActivated`) |
| 0x01 | u8 | unused01 | never read |
| 0x02 | s16 | fixed / id | `EMDHeader.fixed`: -1 once the offsets are pointers; `EGSSectorModel.id`: the sector, 0xF0 = backdrop |
| 0x04 | s32[33] | offsets | from EMD start, fixed to pointers in place. `[0..n-1]` subsectors terminated by -1 (max 30); `[31]` (+0x80) light array or 0; `[32]` (+0x84, `EGSSectorModel.rotBoxes`) rotated-box list or 0 |
| 0x88 | u32 | pages | bit i = texture page i of `bank` needed; missing pages are streamed on activation |
| 0x8C | ptr[4] | segments | runtime: cache block per streamed part |
| 0x9C | s32 | unused9C | fixed up like the others, never read |

Fixup (`TerrainStreamCallback`): `ptr = segments[off / B] + off % B` with `B = terrain << 11`; `-1` is skipped and `0` stays 0. Object EMDs (static props using the same format) encode `seg = off >> 14`, `ptr = base + seg*0x10000 + (off & 0x3FFF)` (`FixupEMDGameObject`, terrain.c).

### Subsector block (asm: `EGSDisplaySortSector`, `EGSDisplayGetSectorBox`)

No C struct names this block yet.

| Offset | Type | Field |
| --- | --- | --- |
| 0x00 | 4 | unk |
| 0x04 | s16 | numPolys |
| 0x06 | s16 | numVerts (transformed 3 at a time, max 85) |
| 0x08 / 0x0A | s16 | box minX / minZ |
| 0x0C / 0x0E | s16 | box maxX / maxZ |
| 0x10 / 0x12 | s16 | box minY / maxY (display y) |
| 0x14 | 0x10 | unk |
| 0x24 | s32 | vertsOffset, relative to the **subsector** start |
| 0x28 | 4 | unk |
| 0x2C | Poly[numPolys] | 16-byte polygons |

The sector's culling box is the union of its subsector boxes (`EGSDisplayGetSectorBox`); only x/z are used for activation.

### Vertex, 8 bytes

`s16 x, y, z; u16 color` — 5:5:5 (bits 0-4 R, 5-9 G, 10-14 B, each ×8). **Vertex colour is the baked lighting**; there are no vertex normals. Bit 15 is a runtime "burn-in" mark — write 0.

### Polygon, 16 bytes (asm `EGSDisplaySortSector` in `asm/main/egsemda.s`; `LOSTerrFace` in `include/cobj.h`)

Vertex indices are stored **pre-multiplied by 3** (ordinal = byte / 3).

```
w0 +0x00  bits 0-7 u0 | 8-15 v0 | 16-21 surface damage fx (quad with bits 16-30 == 0: collision-only, not drawn)
          bits 22-26 CLUT row n -> VRAM (768, 480+n)
          bit 27 no ledge-grab | 28 never subdivide | 29 force subdivide
          bit 30 see-through for LOS ("window" pass only) | bit 31 QUAD (else triangle)
          (w0 & 0x7FFFFFFF) == 0 -> null poly
w1 +0x04  byte0: tri u1 / quad per-edge flags | byte1 v1
          byte2 GPU tpage (x bits0-3 *64, y bit4 *256, abr bits5-6, bit7 colour depth; 16-bit never used)
          byte3 index0*3
w2 +0x08  byte0: quad index3*3 / tri u2
          byte1: tri v2 / quad: bit0 tex height 32 (else 64), bit1 mirror U, bit3 tex width 16 (else 32)
          byte2 index1*3 | byte3 index2*3
w3 +0x0C  s8 nx, ny, nz face normal (64 = 1.0) | byte3: tri per-edge flags
          w3 == 0 -> poly has NO collision
```

- Quads are strip order: corners (v0, v1, v3, v2). Quad UVs are generated from (u0, v0) and the width/height bits: `uv1 = (u0+w, v0)`, `uv2 = (u0, v0+h)`, `uv3 = (u0+w, v0+h)` with `w = 31|15`, `h = 63|31`; mirror swaps u0 and u0+w. Triangles use the three stored UV pairs.
- Every poly renders as textured Gouraud (GT3/GT4) with the vertex colours; backfaces (`nclip <= 0`) are culled; depth = mean sz.
- Per-edge flag byte: 2 bits per edge i (vert i → i+1), nonzero = grabbable ledge (`iFriendlyGobjCollectEdges`, friendly.c); the exact 1/2/3 semantics are unconfirmed.
- `ny` is the slope used by all collision: `>= 0x800` floor, `>= 0xB50` steep, `|ny| < 0x800` wall (`CollisionDetectorCollideFaces`, collision.c). **The engine never recomputes terrain normals** — an editor must write them.
- Bits 16-21 of w0 (`LOSTerrFace.hdr.half.material & 0x3F`) are the surface damage effect a shot that hits the poly uses; 0 = the level default `gDefaultLevelDmgFX` (`SniperCheckLOS`/`SniperShoot` in sniper.c, chopper.c).

### Sector lights (`EMD+0x80`, asm `EGSDisplayGetSectorLightArray`, `EGSDisplaySectorLight`, `EGSDisplayRunAnimatedLights`; consumer `ObjectSetLightState`, object.c)

Up to 16 `{u16 id; u16 offset}` entries, `id == 0xFFFF` terminates; `id & 0x8000` = animated. `offset` is relative to the array. Data is a list of u32 words: negative → low byte selects the subsector whose vertex table follows (0xFF ends); non-negative → `vertex << 24 | B << 16 | G << 8 | R`, a delta added (light on) or subtracted (off) to that vertex's colour. Light game objects (type LIGHT, refId = light id) toggle these. Animated lights have a 0x10-byte state record followed by a script of such words plus control words (`0xFF00C001` loop) — only partly decoded.

### Texture pages and CLUTs (`VramSwap`, terrain.c; `ENTEROverlay`, init.c)

- `VRAM.HOG` / `VRAM1.HOG`: one directory CD sector, then 33 pages of 16 CD sectors (0x8000 bytes = a raw 64×256×16-bit VRAM column). No names are used; page p is uploaded at `x = (p & 0xF) << 6` after bumping p by +6 when `(p & 0xF) < 6`, `y = p >= 16 ? 256 : 0`; pages ≥ 0x1C are 224 rows high.
- Hence tpages 0-5 and 16-21 are framebuffers, 6-15 and 22-31 are textures, and the bottom 32 rows of x 768..1023 hold the 32 CLUT rows `(768, 480+n)` that polygon bits 22-26 select. `VLF.RFF` seeds the resident pages the same way.

### Rendering walk (for a previewer)

1. For each sector anim with `flags & EGS_MASTER_NO_BOX` (0x1000000), test its box on screen (`EGSDisplaySectorOnScreen`).
2. Per subsector: box vs camera/player within `±gCollideXZ`, fog cut-off at `z <= gFogEnd * 1.625`.
3. Transform all vertices; add flashlight cone and up to 3 point lights; fog = `((sz*3/4 - fogStart) << shift)` clamped to 0x1500.
4. Emit polys; optional screen-space subdivision for large near polys (max 0x40 per frame, bit 28 opts out).
5. If a point source is near the subsector, build the collision face list (next section) — **collision is a by-product of rendering**.

Objects are lit by averaging terrain vertex colours within ±0x15E x/z of them (`EGSDisplayCalculateHMDTerrainLighting`, egshmd.c, and asm `EGSDisplayPointColor`; default 450).

## Collision, line of sight and sector activation

There is no separate collision mesh. Collision faces are gathered from the **rendered terrain polygons** near each point source (player, camera) every frame; LOS rays test the same polygons in the GTE. What an editor must get right is therefore in the polygon record itself: a correct unit normal, `w3 != 0` for solid polys, bit 30 for see-through glass, and the per-edge ledge flags.

### Gathered face (`CollisionFaceNode`, 0x2C, pool `gFaceList[EGS_FACE_POOL_SIZE = 150]`; `include/egsanim.h`)

| Offset | Field | Meaning |
| --- | --- | --- |
| 0x00 | prev | list link |
| 0x04 | next | list link on `EGSAnim.faceList` (+0x28) |
| 0x08 | face.count | 3 or 4 |
| 0x0C | u8* face.edgeFlags | → poly +0x0F (tri) or +0x04 (quad) |
| 0x10 | SVECTOR* face.normal | → `normalBuf` |
| 0x14 | SVECTOR face.normalBuf | nx, ny, nz from w3 bytes × 64 (ny = slope: 0x1000 flat floor, 0 wall, < 0 ceiling) |
| 0x1A | u16 normalBuf.pad | `COLL_FACE_*` bits: 0x1 `IGNORE` (skipped by the probes), 0x2 `NEAR`, 0x4 `HIGH`, 0x8 `LOW`; bits 4-13 owner object index + 1 for box faces |
| 0x1C | SVECTOR* face.verts[4] | pointers into the EMD vertex table, still display-space y |

Probe (`CollisionProbeTestPoly`, `CollisionProbeTestPlane`, `CollPolyContainsPoint` in collision.c): box reject, sphere-vs-plane with `normal` and `verts[0]`, then point-in-polygon on the dominant axis. Ledge logic (`iFriendlyGobjCollectEdges`, friendly.c) walks the edge flags; the camera uses the same list (`FriendlyPreparePlayerAndCameraFaceListsBeforeUse`). Per sector the number of gathered triangles is counted into `mFaceCollisionSectors[]`, which is how the game decides **which sector the player is in** (`TerrainUpdateActivation`, terrain.c): the sector with the most faces near him, tie-broken by sector box.

### Collection radii (`LevelData`)

`collideX` → `gCollideXZ` (default 0x130): subsectors whose box is within this distance of a point source are transformed and considered. `collideZ` → `gFineCollideXZ` (default 0xA5): faces with a vertex within this distance on all axes are solid for the probe; the others get `COLL_FACE_IGNORE`. Keep subsectors small enough that this stays cheap: at most 150 faces per frame are kept.

### Sector activation and streaming

- Active set = player's sector + the neighbours listed in `LevelData.sectors.links[sector]` up to the `0xFE` separator; entries after `0xFE` are *far* neighbours (kept in cache, drawn only while the player is inside them, `TerrainUpdateActivation`). `0xFF` terminates; at most 14 ids per sector.
- Cache size = max over sectors of (blocks of the sector + blocks of all its neighbours); a sector may occupy at most 4 cache blocks (`ASSERT(seg < 4)` in `TerrainStreamCallback`). Overflow is a hard `break` (`AllocateFromTerrainCache`, terrain.c).
- Objects and generators are activated with their sector via the `.BIN` activation lists (`MSG_ACTIVATE` 6) and deactivated with it (`MSG_DEACTIVATE` 5); every object must be listed in exactly one sector.
- `LevelLoadHeader.cacheOffset` (cache image) and `preloadCount`/`preload[]` (sector ids) let DLF.RFF ship an already-filled cache so the first sectors need no CD seek (`SetupTerrain`).

### Rotated boxes (`CobjBxv`, `include/egsmath.h`; `InitBxv2`, cobj.c)

Each sector and each model gets a runtime `CobjBxv` (0x48 bytes: `mode` 0x80, 8 corner `SVECTOR`s of the min/max box with the radius in `verts[0].pad` = half the largest dimension + 0xA0, `state`). It is derived from the stored boxes, so nothing extra is authored. The hotbox list (section *Entities*) is walked by `CobjLoop` (cobj.c) for the query sector and its neighbours; the `MATRIX` in each box is the **inverse** box frame (`CobjHotBoxGetOrigin` uses `-mtx.t`) and the box spans `0..size` in box space.

### Line of sight (los.c, `GTELOSLoop`/`GTELOSFinish` in cobj.c, asm `EGSDisplayLOSSectorPolys`)

A `LOSRequest` (`include/los.h`) builds a `CobjQuery` (0x124, `include/cobj.h`; `_LOSPoint2Point`): start sector `gGabeSector`, from/delta/mid, radius = half length + 0xF00 (`CobjFilter.u.los`). The ray becomes the GTE viewpoint; candidate sectors are the current one plus neighbours whose model is loaded and whose x/z box contains an endpoint (or whose `CobjBxv` is hit). Per subsector the box is projected, and every polygon whose projected vertices straddle the ray origin is recorded (max 26 hits, `LOS_HIT_MAX`); bit-30 polys only in the "windows" pass. `GTELOSFinish` intersects the ray with each face plane (tolerance 4) and sorts hits by z. `LOSHit` (0x50): `+0 unused, +4 z, +8 type (LOS_HIT_TERRAIN 0, LOS_HIT_GOBJ 1, LOS_HIT_WINDOW 2), +0xC box, +0x10 normal, +0x20 point, +0x30 faceVerts[3], +0x48 owner, +0x4C face (LOSTerrFace*) / node`. Window objects come from `CobjAddWindowGobj`, not terrain.

### Surface types

The only per-polygon material is the 6-bit surface damage effect in w0 bits 16-21 (see *Polygon*), read when a shot hits terrain. Footstep sounds do not come from terrain data. The other per-poly gameplay data are the normal (slope class), collision enable (`w3 != 0`), see-through (bit 30), no-ledge (bit 27) and the edge-flag byte. Bullet-hole texture kind comes from the **object's** health block (`GameObjectHealth.material`, `GameObjectInfo+0x3A`, `BulletTextureGet`).

## Model formats: HMD, GMD, EMD props

Three model formats share the PERM hog, chosen by extension when the model table is resolved (`LevelFindModels`, init.c: try `.GMD`, then `.HMD`, then `.EMD`). **Despite the name, `.HMD` is not PsyQ HMD** — it is Eidetic's own boned mesh; `.GMD` is a rigid mesh (weapons, pickups, small props); `.EMD` props use the terrain sector format of the previous section with a different offset encoding. Each distinct model file gets one `EGSMasterAnim` (0x78) at runtime, keyed by file pointer (`EGSAnimCreateMasterAnim`, egsanim.c, max 200 `mMaxMasterAnims`).

### HMD — boned character model (`EGSHMDModel` and `HMDBlock` in `include/egshmd.h`; `EGSDisplayRegisterHMD`, egsdisp.c; asm `EGSDisplaySortHMD`)

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| 0x00 | u32 | flags | bit 0 = "small" model (flat shaded, FT3, scratchpad path, `EGSDisplaySortSmallHMD`) |
| 0x04 | s32 | numBlocks | bone count; humanoids are 15, hard limit 16 (u16 bone mask), light tables assume ≤ 15 |
| 0x08 | s32 | primOffset | in **words** from +0x24 → first bone block |
| 0x0C | s32 | unused0C | 0 in the files, never read |
| 0x10 | ptr | cache | runtime `HMDCacheList*` (write 0) |
| 0x14 | s32 | coordOffset | byte offset to the bone coordinates; patched only for 15-bone models (`+0x1A4/0x1B4/0x1C4/0x1D4` set to -0x33/-0xA/-0x14/0x14, `EGSDisplayRegisterHMD`); otherwise unread |
| 0x18 | s32 | unused18 | 0 in the files, never read |
| 0x1C | char[8] | name | `"gabe"`, `"hans"`, ... (never read) |
| 0x24 | Poly[] | polygons | 16 bytes each; total count comes from the **last** bone block's `numFaces` |
| +0x24 + primOffset×4 | HMDBlock[] | bone blocks | variable size, chained by `size` |

**Polygon (16 bytes), triangles only:**

```
+0x00 u32  u0 | v0<<8 | clut<<16            (copied verbatim into the GT3 clut word)
+0x04 u32  u1 | v1<<8 | tpage<<16           (GPU tpage id; no +6 remap, unlike GMD)
+0x08 u32  lo16 = u2 | v2<<8 ; hi16 = vertex0 OFFSET
+0x0C u32  lo16 = vertex1 OFFSET ; hi16 = vertex2 OFFSET
```

Vertex offsets are **pre-multiplied**: index × 12 for normal HMDs (transformed-vertex record = sxy, sz, rgb), index × 8 when header bit 0 is set. Indices are global across all bones in block order. Backfaces are culled; the player's model (only) becomes semi-transparent when it is closer than z 70 to the camera (`SortHMDs`, egshmd.c).

**Bone block (`HMDBlock`, + asm):**

| Offset | Type | Field |
| --- | --- | --- |
| 0x00 | s32 | size (bytes, header + verts + normals); next block = this + size |
| 0x04 | s32 | numFaces — the whole model's polygon count, the same in every block; only the last block's is read |
| 0x08 | s32 | numVerts (vertex triplets, RTPT batches) |
| 0x0C | s32 | normalTriplets (NCDT batches) |
| 0x10 | s16[9] | m: bind-pose rotation, **column-major**, 4096 = 1.0 |
| 0x22 | s16[3] | t: bind-pose translation relative to parent |
| 0x28 | char[12] | name (`"Head"`, `"LeftFoot"`, ...; never read) |
| 0x34 | s16 | vertCount (= normals): sort buffer stride, normal loop count |
| 0x36 | s16 | normalCount, equal to vertCount, never read |
| 0x38 | s16 | parent block index, -1 = root |
| 0x3A | s16 | pad3A, garbage in the files |
| 0x3C | ptr | frame: runtime `EGSFrame*` (write 0) |
| 0x40 | s32 | offset of the normals from the model start (unused) |
| 0x44 | SVECTOR[] | vertices `{s16 x,y,z,pad}` in bone space, then normals 1:1 (12-bit, 4096 = 1.0) |

Per bone the renderer composes `EGSFrame.matrix` with the camera, transforms vertices with `rtpt` and lights normals with `ncdt`; the per-bone light-colour matrix comes from a DLA table of 15 × 12 bytes (`gDLA_*`, egshmd.c). Damage decals are stored as **normal addresses** (`EGSDisplayRegisterHMDDamage`, up to 10 per instance in `HMDCacheEntry.damage`) whose vertex colour gets `& 0xFF0000FF` (blood). Default bounds for HMD anims are `{-48,-100,-32}..{48,100,128}` (`hmdMin`/`hmdMax`, egsanim.c). Skeleton instancing: `EGSAnimHMDCreate(..., copies=5)` builds a shared cache of 5 frame sets per HMD (`EGSAnimHMDLink`), so at most 5 NPCs of one model are posed at once.

### GMD — rigid model (`GMDHeader`/`GMDPrim` in `include/egsanim.h`; asm `EGSDisplaySortGMD`; box `EGSAnimInitBox`)

| Offset | Type | Field |
| --- | --- | --- |
| 0x00 | u32 | version: 0x7B in the files, never checked |
| 0x04 | u16 | nPrims |
| 0x06 | u16 | vertOffset (bytes from file start) |
| 0x08 | u16 | normalOffset |
| 0x0A | s16[3] | min: box min (x,y,z) → `EGSMasterAnim.box` when `EGS_MASTER_MODEL_BOX` |
| 0x10 | s16[3] | max: box max |
| 0x16 | u16 | pad16 |
| 0x18 | GMDPrim[nPrims] | 16 bytes each |

```
+0x00 u32  tex0:    u0 | v0<<8 | tpage<<16 (8 bits) | clutRow<<24 (7 bits) | semitrans<<31
+0x04 u32  tex1:    u1 | v1<<8 | u2<<16 | v2<<24
+0x08 u32  verts:   v0 | v1<<8 | v2<<16 | type<<24 (7 bits) | packedVerts<<31 (read from prim 0 only)
+0x0C u32  normals: n0 | n1<<8 | n2<<16
```

- Indices are bytes (≤ 256 vertices/normals). Vertices at `vertOffset`: packed `u32` (x bits 0-9, y 10-19, z 20-31, signed) when prim 0 has bit 31, else `SVECTOR` (8 bytes). Normals at `normalOffset`: `s8 nx, ny, nz, pad` (× 64), stride 4 (packed) or 8.
- `tpage` low nibble < 6 is remapped +6 at draw time (same rule as VLF pages); CLUT = row `clutRow` of the 32-row block at VRAM (768, 480) — **GMD palettes must live there**.
- `type` (lighting type): 0 = muzzle-flash poly (drawn unlit only while firing), 1 = hidden while the object is attached to an owner (holstered), other = normal. Output is lit Gouraud GT3.
- `X<name>.GMD` is the alternate-state model (weapon drop model, broken/destroyed state, keycard X-ray) stored at `EGSMasterAnim.detail` (+0x24) and shown when `flags2 & 4`.

### EMD props

Same layout as a terrain sector (header 0xA0, subsectors, polygons) but offsets encode `segment:offset` as `seg = off >> 14`, `off & 0x3FFF`, with 64 KB segments (`FixupEMDGameObject`, terrain.c). `SCRIM.EMD` is a special full-screen prop (`GameCameraScrimInit`, gamecam.c).

### Binding a model to an object (`LevelCreateGOBJ`, init.c)

- **HMD**: with no shared animation set, fetch `<name>.HAN` from the PERM hog and `EGSAnimHMDCreate(model, han, 0, 0, &anim, 0)` (unshaded); humanoids get the shared animation table, `EGSAnimHMDCreate(model, hmd, 0, 1, &anim, 5)`.
- **EMD**: `EGSAnimSimpleCreate(model, &info.matrix, 0x01100000)` + `FixupEMDGameObject`.
- **GMD**: `EGSAnimSimpleCreate(model, &info.matrix, 0x04000000)`; the object's placement `MATRIX` in the .BIN **is used in place as the render frame**, which is why the flags word (+0x24) is zeroed for GMD objects.
- `EGSMasterAnim.flags` (`EGS_MASTER_*`, `include/egsanim.h`): 0x8000 `BXV_WIDE`, 0x10000 `ATTACHED` (weapon models drawn with their holder), 0x20000/0x100000/0x200000 `SECTOR_O/8/9` (sector name prefixes; EMD props also set 0x100000), 0x400000 `HMD`, 0x1000000 `NO_BOX` (sectors and EMD props), 0x2000000 `HMD_NOSHADE` (only drawn in the sniffer view; else by `SortGs`), 0x4000000 `MODEL_BOX` (box from the model header), 0x10000000 `BILLBOARD` (texture-animated billboard, `EGSDisplayInitBillboardAnimation`).

### Unknowns

Whether unpacked GMD vertices ever occur. The bit layouts above were read from hand-written GTE assembly and deserve a second check against real files.

## Textures, palettes and VRAM

Textures reach VRAM by three routes, and all three are **authored placements**, not allocated at runtime: level texture pages are raw 64×256×16-bit VRAM columns with a fixed page → position rule, GMD/terrain palettes live in one fixed 32-row CLUT block, and interface/effect TIMs carry their own VRAM coordinates in the TIM header.

### VRAM map (1024×512)

| Region | Contents | Source |
| --- | --- | --- |
| x 0-383, y 0-239 and 256-495 | two 384×240 framebuffers (tpage columns 0-5 and 16-21) | `SysInit` (system.c), `EGSDisplayDraw` (egsdisp.c) |
| columns 6-15 and 22-31 (x 384-1023) | level texture pages; pages ≥ 0x1C are 224 rows high | `VramSwap` (terrain.c), `ENTEROverlay` (init.c) |
| (768, 480) 256×32 | 32 CLUT rows: terrain poly bits 22-26, GMD `clutRow`, font row 3, particle rows 6/8 | `ENTEROverlay`, `TextSpriteInitialize` (text.c) |
| (0x340, 0) 8-bit | font, CLUT (0x300, 0x1E3) | `TextSpriteInitialize`, `ServiceCallbacks` (egsdev.c) |
| (0x300, 0xA0) 16×32 | shadow blob | `iShadowBuildPoly` (shadow.c) |
| wherever the TIM says | INTRFACE and SPFX hogs, title/menu TIMs | `LoadCommonHog` (init.c), `TitleLoadMenuSprites` (title.c) |

### Page numbering rule

A level page id `p` (0..31, bit in `EMD.pages` / `VLF.RFF` mask) maps to VRAM as: if `(p & 0xF) < 6` then `p += 6`; `x = (p & 0xF) * 64`, `y = p >= 16 ? 256 : 0`. So ids 0-5 alias 6-11 and the texture-page byte written in GMD polys (low nibble < 6 is bumped +6 at draw time) and in terrain polys (stored as the final GPU tpage) must agree with this. `gTexturePageMap[2][32]` tracks residency per bank; loading a page evicts the aliased `p ± 6` slot in both banks (`VramSwap`).

### Streamed pages: `VRAM.HOG` / `VRAM1.HOG` (`InitStreaming`, `SectorActivated`, `StreamVramPage`, terrain.c)

Bank 0 is required, bank 1 optional. Layout: one 0x800-byte directory sector, then 33 pages of 16 CD sectors (0x8000 bytes) each — page *i* at `hogSector + 1 + 16 i` (`gVRAMMap[2][33]`). Block names in the directory are unused. A sector's EMD header gives `bank` (byte 0 high nibble) and `pages` (u32 mask at 0x88); missing pages are streamed into the texture cache (`gTextureCache`, the 0x9800 bytes of tcache.ovl's area) and uploaded with `LoadImage` on activation.

### Resident pages: `VLF.RFF` (`ENTEROverlay`, init.c)

A HOG whose block 0 is `u32 pageMask` followed by one 64×256×16-bit page (0x8000 bytes) per set bit in ascending order, then a 256×32×16-bit block uploaded to (0x300, 0x1E0) — the CLUT block. Pages loaded here are marked resident and never streamed over.

### TIM textures (`EGSTexture`, `include/egstex.h`; egstex.c)

`EGSTexture` (0x2C): `+0 u32* tim`, `+4 VramSlot* slot`, `+8 animated`, `+9 loaded`, `+0xC GsIMAGE image` (pmode, px, py, pw, ph, pixel*, cx, cy, cw, ch, clut*), `+0x28 unused`. `EGSTextureCreate` requires a standard PsyQ TIM (`tim[0] == 0x10`); `EGSTextureLoad` uploads pixels at the TIM's own (px, py, pw, ph) and the CLUT at (cx, cy) when `pmode & 8`. Sprites are built from it as `tpage = GetTPage(pmode & 3, 0, px, py)`, `u = (px - (tpage & 15) * 64) << (2 - mode)`, `v = py`, `clut = cy << 6 | (cx >> 4)` (`EGSDisplayBuildPoly4FT`/`GT`, egsdisp.c). Animated textures use a pool of 50 `VramSlot`s (`VRAM_SLOT_MAX`) and `MoveImage` (`EGSTextureMove`); `EGSDisplayInitTextureAnimation` sets up an `EGSTexAnim` that copies a `w×h` rect from frame positions to a destination every *delay* ticks (`EGSDisplayRunTextureAnimations`).

### Name lookup

Textures are found **only by HOG block name at load**, then addressed by table index:

- Interface: `mInterfaceTextureNames[64]` TIM names (sprite.c) → `SpriteGet(i)`; index 0 is the health meter.
- Effects (`gMultiTextures[5]`, sprite.c): bullet holes `BHOLE CBHOLE DBHOLE WBHOLE3 GBHOLE2`, `FIRE0000-0015`, `EXPL000-011`, `BRETH00-15`, `VAPOR000-007`. `BulletTextureGet(type)` maps bullet type 0-25 to a hole texture (`mBulletTypeTexture`).
- The INTRFACE and SPFX hogs are **embedded in the EXE** (sections `INTRFACEHog`/`SPFXHog` in the `load` group at 0x80150000, file offsets 0x140800 and 0x1689C0 of `scus_942.40`, `config/blobs.txt`); `LoadCommonHog` loads every texture in them.
- Foot prints `SNOPRTR.TIM`, `SNOPRTL.TIM` (`mFootFxTextureNames`); menu `MAP%d.TIM`, `GLOKSIL.TIM`; title `\COMMON\NEWB.TIM`, `LOADB.TIM`.
- Terrain and model polys never reference textures by name; they carry GPU tpage/clut ids directly, so an editor must own the VRAM page layout of a level.

### Colour depth

Terrain and HMD tpage bytes allow 4- and 8-bit pages only (bit 7 of the tpage byte, 16-bit is never used); the 15-bit vertex colours and the `ncdt` lighting modulate the texel. Semi-transparency on terrain comes only from infrared mode; GMD polys may set bit 31 of `tex0`.

## Animation: HAN / UPR / LWR streams and CAS

Animations are delta-compressed Euler keyframe streams, one keyframe per rendered frame, with no interpolation in normal play. A humanoid has 15 bones addressed by a 16-bit mask; the extension names the **layer**: `.HAN` full body (type 0), `.UPR` upper body (type 0x8000, bones `{0,2,3,5,8,9,11,13}` = mask 0x2B2D), `.LWR` lower body (type 0x4000, bones `{1,4,6,7,10,12,14}` = mask 0x54D2; masks in `EGSDisplayHAnimate`).

### Where streams live

| Set | Container | Ids |
| --- | --- | --- |
| Gabe and every humanoid NPC (155 blocks, `gGabeAnimFiles[156]`, NULL-terminated, player.c) | HOG image **embedded in the EXE** at `gPCHan` (0x80092BEC, file offset 0x833EC of `scus_942.40`, `asm/main/pchan_hog.s`) | `iAnimationArray[0..0x9A]` |
| Per-level extras (up to 8, `gAddlLevelAnimFiles[level]`, `LoadPlayerAnimations`, player.c) | DLF.RFF `hanHog` | `0x9B..0xA2` |
| Non-humanoid HMD objects | PERM hog, `<MODEL>.HAN` next to `<MODEL>.HMD` | own set (`LevelCreateGOBJ`) |
| Hans boss | `gHansAnimFiles`, park2.c | |

Name convention: prefix = posture/motion (ST stand, WK walk, RN run, KN kneel, CW crouch-walk, JP jump, PUL pull-up, SHIM shimmy, DETH death), digit = weapon hold (0 none, 1 one-hand, 2 two-hand), suffix AIM/RLD/DRW/RHL/LOB/PSG/FIRE.

### Block layout

```
[optional hip-motion prefix, only if byte0 == 0xEA]
  +0x00 u8  0xEA
  +0x01 u16 N = prefix size = offset of the keyframe stream
  +0x03 u8  0
  +0x04 {s8 x, y, z, pad}[frames]   root offset per keyframe (entry = frame-1; CASHipMotion)
  N-4   u8 0xEF 0xEF
  N-2   u16 big-endian N
[keyframe stream]
  repeat: u8 marker (high nibble 0xF, 0xFA in data)
          u8 code     1..n frame number, sequential; 0xFC = end of stream
          u16 big-endian boneMask (bit i = bone i)
          per set bit, ascending: rotation record (2/3/4/6 bytes)
                                  then if code == 1 or bone == 0: s8 tx, s8 ty (negated on use), s8 tz
  end:    0xF?, 0xFC ; block padded to 4
```

Rotation records (`EGSDisplayHAnimate`, egshmd.c), YXZ Euler in 1/4096 turn in the y-down frame, deltas accumulated into a persistent per-bone `SVECTOR rot[i]` (`EGSAnim.rot`):

| First byte | Size | Payload |
| --- | --- | --- |
| `0xxxxxxx` | 2 | three 5-bit signed deltas: `0 xxxxx yy | yyy zzzzz` |
| `100xxxxx` | 3 | three 7-bit signed deltas |
| `11xxxxxx` | 4 | three 10-bit signed deltas |
| `101sxxxx` | 6 | **absolute**: x = sign-extended 13-bit, y and z = big-endian s16; replaces `rot[i]` |

Frame 1 must contain an absolute record for every bone of the layer mask (all 155 shipped blocks do). Frame-1 translations set the bone's rest offset from its parent; on later frames only bone 0's 3 bytes are present and they are skipped (`EGSDisplayHAnimate`). Root motion is **not** taken from the stream: `CASGetHipMotion` (cas.c) reads the 0xEA prefix array for ledge/climb moves; models without one get a synthetic 14-frame cosine table.

### Playback (`EGSDisplayHAnimate`, egshmd.c; `HAnimation` pool `gHAnimationArray[HANIM_MAX = 14]` × 0xAC, `include/egsdisp.h`)

- `EGSDisplayHAStart3(anim, id, loops, type, speed)` (egsdisp.c): `loops` 0 = once, n = n passes, -1 = forever; starting a type-0 anim stops all layers, starting a layer anim stops a type-0 one. `speed` is stored but never read.
- Layers apply in order 0, 0x4000, 0x8000 — later writes win per bone; there is no weighted blend between layers. `EGSDisplayHAInterpolate` (blend-in over *n* steps) exists but has no caller.
- Events are keyed by **frame number**: when the decoded frame's code equals `callbackFlags & 0xFF` the callback fires before the frame is applied; one event is armed at a time and CAS re-arms the next.
- After the stream, `animate.c` procedurally overrides spine (13), head (0), gun arm (11, 9, 8) and off-hand wrist (3) for aiming, recoil and hits.

### Humanoid bone map (inferred from masks and `animate.c`)

| Bone | Layer | Role |
| --- | --- | --- |
| 0 | upper | head |
| 1 | lower | thigh A |
| 2 | upper | off hand |
| 3 | upper | off forearm/wrist |
| 4 | lower | shin A |
| 5 | upper | off upper arm |
| 6 | lower | foot A |
| 7 | lower | thigh B |
| 8 | upper | gun hand (flashlight parent) |
| 9 | upper | gun forearm |
| 10 | lower | shin B |
| 11 | upper | gun upper arm |
| 12 | lower | foot B |
| 13 | upper | spine/torso |
| 14 | lower | pelvis/root |

### CAS: how gameplay picks animations (`include/cas.h`, cas.c, playcas.c)

CAS is table-driven code, not level data, but an editor adding animations must extend it.

- **Action table** `gActionInfo[99]` (`CASAnimSet`, 0x2C each, playcas.c): `0x00 stateMask` (must contain `1 << cas->active`, 0 = any), `0x04 id`, `0x08 require` / `0x0C forbid` flag bits (forbid -1: flags must equal require), `0x10 setFlags`, `0x14 clearFlags`, `0x18 CASSequence* sequences`, `0x1C onDone`, `0x20 doneMsg`, `0x24 EGSBox* box` (copied over the model's box while the set runs: stand/kneel/crouch/roll), `0x2A numSequences` (counted by `CASInit`). `CASRequestAction(id, n)` indexes this table.
- **Sequence rows** (`CASSequence`, 0x18, terminated by `action <= 0`): `0x00 s16 action`, `0x02 s16 sub` (0 = any), `0x04 needFlags2` / `0x05 blockFlags2`, `0x06 u8 actions[3]` = animation ids per layer (0xFF none), `0x09 s8 startFrame[3]` (-1 forever, 0 once, -2 keep the running one, -3 restart at 0), `0x0C prio` (lower wins), `0x0D newActive`, `0x0E newMode`, `0x0F nextAction`, `0x10 onStart`, `0x14 startMsg`.
- **Per-animation table** `gCASAnimInfo[]` (`CASAction`, 0x20 each, filled by `CASAnimInit`, init.c): `hasEvents`, flags set/cleared while running (`setFlags`, `clearFlags`, `setFlags2`, `clearFlags2`), `done.event`, and a `CASEvent {u8 valid; s32 code; fn}` list in **ascending frame order** (-1 = on end). This is where footsteps (WK0.LWR frames 0xB/0x17, RN0.LWR 7/0xE), weapon fire (*AIM.UPR frame 1), reload sounds, grenade release and ledge-grab probes are wired.

### Adding an animation

1. Author the block (optional prefix, absolute frame 1 for the layer's bones, sequential codes, `FA FC` end, 4-byte pad).
2. Put it in the HOG the object loads from and append its name to `gGabeAnimFiles` or a free per-level slot (ids must stay < 0xA3 or the two tables must grow).
3. If it needs events or flags, fill `gCASAnimInfo[id]`.
4. Reference the id from a sequence row of the right action, with a `stateMask/require/forbid` that admits the state.

### Caveats

The layer names in the source are inverted: `iCASStartAnimSet`'s comment (cas.c) and `CASSequence.actions` (cas.h) call 0x4000 upper and 0x8000 lower, but `EGSDisplayHAnimate` gives type 0x8000 the upper-body mask 0x2B2D, and the data agrees (0x8000 = `.UPR`). Single-`.HAN` non-humanoid objects are loaded (`LevelCreateGOBJ`) but no decompiled code starts their playback — treat as unimplemented in this build.

## Entities, paths, triggers and scripting

All placed objects live in `<LEVEL>.BIN` (the "WorldBin" image inside DLF.RFF, `LevelLoadWorld` in init.c); trigger volumes live in the terrain sector blocks; mission logic is overlay code that binds to objects by *type* and *refId*. There is no bytecode script format.

### WorldBin header (`WorldBin`, init.c)

| Offset | Field | Points to |
| --- | --- | --- |
| 0x00 | version | 0x00980512 in every level (a 98-05-12 date), never checked |
| 0x04 | numSectors | must equal the WLDEMD.HOG block count |
| 0x08 | objCount | `GameObjectInfo[objCount]` at `objInfo` |
| 0x0C | uniqueObjCount | `GameObjectModelInfo[uniqueObjCount]` at `modelInfo` |
| 0x10 | modelInfo | model table |
| 0x14 | objInfo | object table |
| 0x18 | objActivation | `ActivationList {s32 count; s32 infosOff}[numSectors]`, infos = object indices; drives `MSG_ACTIVATE`/`MSG_DEACTIVATE` as sectors stream in/out (`TerrainUpdateActivation`) |
| 0x1C | playerOffset | index of the type-0 player object |
| 0x20/0x24 | generatorCount / generators | `NPCGenerator[count]` |
| 0x28 | generatorActivation | `NPCGenActivation {s32 count; s32 off}[numSectors]`, off → `u8 generatorIndex[]` |

All offsets are from the start of the .BIN image and are converted to pointers in place (`LevelLoadWorld`).

### GameObjectInfo, 0x4C bytes (`include/gameobj.h`)

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| 0x00 | s32 | modelIndex | into the model table |
| 0x04 | s16[3][3] + pad | matrix.m | orientation, 4096 = 1.0; column 2 = facing (`ObjectTeleportPlayer`, object.c) |
| 0x18 | s32[3] | matrix.t | start position; **y-sign caveat:** `NPCGobjInit` (npc.c) and `KeyDroppedByNPC` (pickup.c) write `t[1] = -y`, `LevelCreateGOBJ` passes it straight to `EGSFrameSetPosition` (via `LevelGetGameObjectStartPosition`) — verify against real data |
| 0x24 | u16 | flags24 | per type (below); also read as a word with `flags26` (`GOBJ_INFO_WORD`) |
| 0x26 | u16 | flags26 | cleared with `flags24` at level init (`LevelCreateRuntimes`) |
| 0x28 | s32 | pathStart | overloaded scalar: path velocity per tick (doors, lifts, lasers, lights, cameras); NPC role (0/1 special, 3/4 → `gLevelSpecificNpcID/2`; generated NPCs: `NPCCreateGenerator`); quip 0x5D = XA track (+100 = play immediately, `ObjectDoQuip`); 0x68/0x69 song id+1 (`SPECIALObjDispatch`); 0x6B/0x6F flicker period; 0x75 scrim rate |
| 0x2C | s32 | path | file offset → path record, 0 = none |
| 0x30 | s32 | refId | parent/target object index, -1 none |
| 0x34 | ptr | runtime | zero on disc |
| 0x38 | `GameObjectHealth` | health | 0x38 unused00[2], 0x3A s16 material (bullet-hole kind), 0x3C lastAttacker, 0x3E armor, 0x40 health (0x7FFF invulnerable, -1 dead), 0x42 lastAttackerBy, 0x44 damage (of the last hit), 0x46 damageType (damage.c). Many inits overwrite health with 0x7FFF |
| 0x48 | u8[4] | unused48 | never read |

**flags24 (0x24) by type** (`GOBJ_INFO_*`, `include/gameobj.h`). NPC: bits 0-7 weapon id (0 = default, `GOBJ_INFO_WEAPON`), bits 8-9 starting awareness + 1 (`GOBJ_INFO_ALERT_LEVEL`), bits 12-13 grenade kind (`GOBJ_INFO_GRENADES` 0x1000, `GOBJ_INFO_GAS_GRENADES` 0x2000), bit 14 flak jacket (`GOBJ_INFO_FLAK_JACKET`: armor 600 / 2400 for type 2), bit 15 start disabled (`GOBJ_INFO_DISABLED`) (`NPCGobjInit`, npc.c). Pickup 0x4F/0x50 and target 0x2C: low byte = `armor<<7 | weaponId` (`INFO_PICKUP`, pickup.c). Special triggers: bit 5 = already fired (`GOBJ_INFO_USED`, runtime, saved). The word is zeroed at load for invisible classes and GMD models (`LevelCreateRuntimes`, `LevelCreateGOBJ`, `PICKUPObjInit`).

### GameObjectModelInfo, 0x14 bytes (`include/gameobj.h`, `LevelLoadWorld`)

`0x00 s16 type` (index into `gDispatchFunctions`) · `0x02 pad02` · `0x04 off name` ("NAME.xxx", "" = no model; `LevelFindModels` tries `.GMD`, `.HMD`, `.EMD` in the PERM hog and `LevelCreateGOBJ` fetches `NAME.HAN` for HMDs) · `0x08 data` (runtime model ptr) · `0x0C off xname` (alternate/X-ray model, e.g. `XEYCARD.GMD`) · `0x10 xdata` (runtime).

### NPCGenerator, 0x10 bytes (`include/npc.h`)

`0x00 u16 flags`: bits 0-10 spawn count (0 = 0x7FF infinite), bits 11-13 cleared on enable (never read), bit 14 enabled (set by hotbox/bomb), bit 15 permanent (else only after level alert) · `0x02 u16 objFlags`: `GameObjectInfo` flags for spawned NPCs (low 5 bits kind: 1/15 special, 3 elite hp 500) · `0x04 u8 numPaths` · `0x05 u8 numVariants` · `0x06 pad06` · `0x08 off paths` → `s32 pathOff[numPaths]` · `0x0C off models` → `u8 modelIndex[numVariants]`. Spawned NPCs reuse reserved type-0x2A objects (`NPCCreateGenerator`, npc.c).

### Paths (three record shapes)

1. **Object path** (`PathData`, `include/path.h`): `s32 numPoints; s32 points; SVECTOR data[numPoints]`. `points` is overwritten at runtime with `&data` (`PathSetupEX`); write 0. Walked at `pathStart` units/tick, ping-pong or wrap; doors need ≥ 2 points, 0x40 lifts start at the last point and use point count as floor count. Point y is world **y-up** (compared to `-frame.pos.vy`, `PathObjectIsAtPoint`/`PathObjectIsAtClosestPoint`, path.c).
2. **NPC waypoint graph** (`NPCPathPoint`, `include/npc.h`): no header; `{s16 x,y,z; u16 flags; s8 links[3]; u8 pad}[]` (12 bytes). Node 0 = spawn; `links` = neighbour indices, -1 none; `flags` bits 8-11 = action at node (1 kneel, 2 stand, 3/4 roll, 5/6 strafe, 7/8 shoot, 9 grenade, 11 flip switch, 12 open door, 15 walk, others CAS actions; `NPCPointIQ`, `NPCPickNextPoint` in npc.c). Generator paths use the same record.
3. **Script camera path** (`GameCamScriptAimAtPlayerView`, gamecam.c): shape 1 walked one-way; the refId'd object's own path is the look-at track.

### Trigger volumes ("hotboxes", `Hotbox` in `include/hotbox.h`; hotbox.c, cobj.c)

Stored per terrain sector (`EGSSectorModel.rotBoxes`, EMD +0x84: `s32 count` then 0x48-byte boxes), not in the object table. Only the player triggers them (`HotboxCallback`).

| Offset | Field | Meaning |
| --- | --- | --- |
| 0x00 | u32 flags | bit 0 solid, bit 4 hotbox (`CobjLoop`); low byte type: 0x10 `HOTBOX_NPC_TRIGGER`, 0x11 `HOTBOX_CLIMB`, 0x12 `HOTBOX_CAMERA` (fixed camera), 0x14 `HOTBOX_FENCE` (damage/electric fence), 0x18 `HOTBOX_CLIMB_UP` (climb without the way down); 0x200 `HOTBOX_FLAG_INSIDE` (runtime) |
| 0x04 | VECTOR center | centre |
| 0x14 | MATRIX mtx | orientation (s16 m[3][3], pad, s32 t[3]) — inverse box frame (world to box) |
| 0x34 | VECTOR size | half extents |
| 0x44 | s32 data | 0x10: object index (`MSG_TRIGGER` 18 enter / `MSG_UNTRIGGER` 19 leave) or `generatorIndex | 0x80000000`; 0x12: self-relative offset to a VECTOR camera position (made absolute by `HotboxInit`); 0x14: damage per hit |

### Object types (`gDispatchFunctions[125]`, system.c; init functions `<CLASS>ObjInit` in `src/init/init.c`)

Every type id has a name and a one-line description, with the model names that use it in the shipped levels, in `enum GobjType` (`GOBJ_TYPE_*`, `include/gameobj.h`); the table below groups them by class. Fields: M matrix, P path, R refId, F flags, H health.

| Type ids | Class | Fields | Notes |
| --- | --- | --- | --- |
| 0x00 | PLAYER | M F H | one per level |
| 0x01 0x02 0x35 0x4C 0x5C 0x65 | NPC (0x35 cop, 0x4C Phagan, 0x5C test subject, 0x65 scientist) | M P R F H | P = waypoint graph; R → bomb (hazmat) or hostage taker |
| 0x04 0x05 | COMPUTER | M R | 0x05 locked; use → msg 0x15 down refId chain |
| 0x06 0x07 0x0A 0x3B 0x49 0x54 0x60 0x61 0x71 0x76 0x3E | DOOR | M P R H | ≥ 2 path points = sliding, none = swing; 0x07/0x3B auto-close; 0x0A/0x60/0x61/0x54 locked; refId chain = linked panels / 0x22 teleport camera |
| 0x08 0x09 | CAMERA | M P R | scripted shot, started by msg 18; refId = watch object or 0x5D quip |
| 0x0B 0x0C 0x0D 0x40 0x78 | ELEVATOR | M P R | 0x0C locked, 0x0D end-of-level, 0x40 multi-floor (0x41 call switches) |
| 0x0E | end-of-level trigger | F | invisible; msg 18 → `LevelDoEOL` |
| 0x10 0x25 0x27 0x30 0x5A | FIRE | M H | flame sizes 0x800/0x4CC/0x999/0xC8 |
| 0x11 0x19 0x4E | GEN (solid prop) | M | |
| 0x12 | LASER | M P H | tripwire sweeping its path |
| 0x13 0x14 0x15 0x23 0x28 0x31 0x33 0x34 0x46 0x47 0x48 0x5E 0x6B 0x6D 0x6F | LIGHT | M P R H | refId = sector light id to toggle; 0x6B/0x6F flicker; 0x6D falls to last path point |
| 0x18 | direction-pointer target | M | invisible |
| 0x1A 0x57 0x58 0x59 0x64 0x6C | INTERACT | M P R | use → `UseSetLevSpecObjCallback`; 0x58 needs C4, 0x59 beacon, 0x64 missile |
| 0x1B 0x1C 0x1D 0x24 0x3A 0x41 0x6A 0x79-0x7C | SWITCH | M R | use → msg 0x14 down refId chain; 0x3A shoot-switch; 0x79-0x7C need flashlight |
| 0x20 0x2D 0x37 0x4D 0x51 0x52 0x55 0x56 0x70 | GLASS | M H | 0x2D breaks on touch, 0x56 invulnerable, 0x70 gas canister |
| 0x21 0x2C 0x38 0x3D 0x42 0x44 0x45 0x4A 0x4B 0x62 0x66 0x67 | TGT (destructible) | M R F H | 0x2C vehicle, 0x3D/0x66 debris, 0x21/0x67 explode |
| 0x22 | invisible anchor (`GOBJ_TYPE_MARKER`) | M R | view/teleport spot of a use object or door; triggered: level callback |
| 0x29 | ANIMATED | M | |
| 0x2A | generated-NPC slot | | reserved |
| 0x2E | BOMB (viral device) | M R H | refId = generator/NPC enabled on defuse |
| 0x2F 0x39 0x5B / 0x36 0x53 0x75 | EFFECTS2 / EFFECTS | M | sparks / fire fx / scrim |
| 0x3F | ROTATING | M | |
| 0x4F 0x50 | PICKUP | M F H | F low byte = item; 0x4F needs flashlight; may have no model |
| 0x5D / 0x5F | quip (XA) / level trigger | M F | overlay callbacks |
| 0x63 | keycard | M R | dropped by NPC with same refId target; locks a switch with refId == switch |
| 0x68 0x69 / 0x73 0x74 | ambient on/off / fog, scrim | F | paired by pathStart |
| 0x77 | use camera (`GOBJ_TYPE_USE_CAMERA`) | M | invisible; fixed camera for using its linked object |
| 0x03 0x0F 0x16 0x17 0x1E 0x1F 0x3C 0x43 0x6E 0x72 | overlay-specific (chopper, falling, spotlight, train, boss, museum targets) | | |
| 0x26 0x2B 0x32 | unused | | |

Invisible classes (no runtime, no model): 0x0E 0x18 0x22 0x5D 0x5F 0x73 0x74 0x77 (`LevelGameObjectIsInvisibleClass`, level.c).

### Binding conventions

- `refId` points from child to parent. `ObjectMatchToRefID(id, type)` finds the object of `type` whose `refId == id` (object.c); switch → door → door → light chains are walked unbounded, camera chains to depth 3.
- `GOBJ_ID_666` (0x29A, `include/gameobj.h`) is a pseudo sender id for the environment; real ids are 0..objCount-1 (< 0x280, `SAVE_OBJECT_MAX`, save.c).
- Message ids (the `MSG_*` enum, `include/system.h`): 2 `INIT`, 5/6 `DEACTIVATE`/`ACTIVATE`, 10 `UPDATE`, 13 `DAMAGED`, 18/19 `TRIGGER`/`UNTRIGGER`, 20/21/27 `TOGGLE`/`USE_COMPUTER`/`UNLOCK`, 24 `OPEN`, 35/36/39 `CALL_ELEVATOR`/`USE_DEVICE`/`USE`, 41/42 `SAVE_STATE`/`RESTORE_STATE`, 45 `MOVIE_DONE`.
- Objectives (`LevelObjectives`), briefings (`Briefing`), locked/use strings, mission-fail rules and all callbacks (`include/level.h`) are overlay code; weapon ids are indices of `gWeaponInfo[0x1A]` (weapon.c).

### Dynamic vs static

The continue block (`ContinueData`, save.c) stores player pose, weapons, six objective masks, timers, 100 generator flag halfwords, an alive bit per object and per-object `ContinueObject {s16 id; s16 data0; s32 data1}` from `MSG_SAVE_STATE` (door path index/state, lift height, switch/pickup flags, keycard position). Everything else — placement, paths, refIds, models — is static and safe for an editor to own.

## Editor implementation guide

Start with a read-only viewer that mounts a level directory, decodes WLDEMD sectors and the .BIN object table, and renders with the VRAM pages; writing is mostly a matter of re-emitting the same images with raw offsets, plus regenerating the handful of derived tables listed below.

### Suggested load order for a viewer

1. Read `gLevelNames` index → directory. Open `\FOG\<LEVEL>.FOG` only if you want CD-image fidelity; on an extracted tree every file exists standalone.
2. `DLF.RFF`: split by its `LevelLoadHeader` into PERM.HOG, HAN hog, cache image, `.BIN`, `.DAT`, MENU.HOG (or read the standalone `.BIN`/`.DAT`).
3. `.DAT` (0x800): fog, `terrain` (cache block size), `collideX/Z`, `sectors.gabeSector`, `sectors.links[n][15]`.
4. `WLDEMD.HOG`: for each block build sector *i*; resolve the 33 header offsets against the flat block (a non-streamed reader can ignore the 4-segment cache split); decode subsectors, vertices, polys, lights, hotboxes.
5. `VLF.RFF` then `VRAM.HOG`/`VRAM1.HOG`: assemble a 1024×512 VRAM image with the page rule; sample textures through tpage/clut exactly as the GPU would.
6. `.BIN`: model table → resolve `.GMD/.HMD/.EMD` in PERM.HOG; object table → place; paths; generators; activation lists.
7. Humanoid animation: parse the embedded hog at EXE offset 0x833EC to preview NPC poses (frame 1 of `ST0.LWR` + `ST02.UPR` is a usable rest pose).

### What a writer must regenerate

| Data | Derived from | Rule |
| --- | --- | --- |
| Terrain polygon normals (w3) | geometry | s8 × 64 unit normal; never recomputed by the engine; `w3 == 0` disables collision |
| Subsector boxes (+0x08..0x12) and sector box | vertices | engine culls, activates and LOS-tests from them |
| Polygon vertex indices | vertex order | store index × 3; ≤ 85 vertices per subsector |
| `EMD.pages` mask and bank | tpages used by the sector's polys | missing pages = untextured streaming misses |
| `sectors.links` | sector adjacency | ≤ 14 entries, `0xFE` before far neighbours, `0xFF` end; the cache must hold a sector plus all its neighbours |
| Object/generator activation lists | object positions | every object in exactly one sector list; the .BIN `numSectors` must match the HOG block count |
| HOG directory | block sizes | 0x800 directory, 0x800-aligned blocks when streamed; destroyed sector variants immediately after their original |
| VRAM page images | texture atlas | respect the +6 remap, framebuffer columns 0-5/16-21, CLUT block at (768,480) |
| DLF.RFF `LevelLoadHeader` | bundle layout | PERM.HOG first (it defines the restart heap boundary); keep standalone `.BIN`/`.DAT` for restarts |
| GMD/HMD runtime fields | — | write 0 at HMD +0x10, bone +0x3C and `PathData.points`; model table `data`/`xdata` pointers 0 |

### Pitfalls

- **Two y conventions.** Geometry, HMD vertices and HAN translations are y-down; object paths and the EGS API are y-up; `matrix.t[1]` in the object table is handled inconsistently by different readers (`NPCGobjInit` negates, `LevelCreateGOBJ` does not). Check against shipped data before authoring.
- **Quads are strips** (v0, v1, v3, v2), and their UVs are generated from (u0, v0) plus the width/height bits — you cannot store arbitrary quad UVs; split into triangles instead.
- **Collision is a rendering by-product.** Polys the renderer culls (fog distance, box tests) are not collidable; keep walkable geometry inside `gCollideXZ` of plausible player positions and subsector counts modest (face pool 150).
- `GameObjectInfo.flags24/26` is zeroed at load for GMD objects — do not rely on it for those types.
- `pathStart` is overloaded per type (velocity, NPC role, XA track, song id, flicker period); the type table in *Entities* says which.
- Gameplay logic per level is overlay C; a new level needs an overlay with `i<Level>Init`, briefing/objective text and the level-table entries in init.c (`mLevelOverlayNames`, `mLevelBriefings`, `mLevelInitFuncs`).

### Still unknown (gaps)

- Subsector bytes 0x00-0x03, 0x14-0x23, 0x28-0x2B (no C struct yet); the 2-bit edge-flag values; sector-name prefix `'8'`.
- Animated sector-light script op-codes beyond the on/off delta words.
- Whether unpacked GMD vertices occur.
- Hand-written GTE assembly: `EGSDisplaySortSector`, `EGSDisplaySectorOnScreen`, `EGSDisplayLOSSectorPolys` (`egsemda.s`), `EGSDisplaySortHMD`, `EGSDisplaySortSmallHMD`, `EGSDisplayGetSectorBox`, `EGSDisplayPointColor` (`egshmdgte.s`), `EGSDisplaySortGMD` (`egstmdgte.s`), the light-array routines (`egsgte.s`); `INCLUDE_ASM` with a `NON_MATCHING` C version: `SortEMDs`, `SortGs` (`SortHMDs` is C).

### Sources

All facts are from this decompilation: `src/main/{egsfile,egshog,stream,terrain,collision,friendly,los,cobj,hotbox,egsdisp,egshmd,egsanim,egstex,sprite,animate,cas,playcas,object,path,npc,pickup,level,save,sniper}.c`, `src/init/init.c`, `include/{gameobj,level,egsanim,egsdisp,egshmd,egshog,terrain,cobj,npc,path,cas,hotbox,egsframe}.h`, `asm/main/egsemda.s`, `egsgte.s`, `egshmdgte.s`, `losgte.s`, `asm/main/nonmatchings/`, and the overlays under `src/<level>/`.
