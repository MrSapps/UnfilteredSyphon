# Syphon Filter Level & Asset Format Reference

Nov-11-1998 prototype (SCUS-94240). Derived from the matching decompilation in this
repository; every file:line reference points at the code that reads the field.

## Scope and conventions

This is the data-format reference for the Syphon Filter Nov-11-1998 prototype, derived from the decompiled source in `src/` and `include/`. Every layout below is what the shipped code actually reads; file:line references point at the reader so an editor author can verify or extend a field. Fields the code never touches are marked `unk` and should be round-tripped untouched.

- **Endianness / alignment:** all little-endian; structs are natural-aligned MIPS layouts (4-byte words). CD data is in 0x800-byte sectors and every container keeps blocks sector-aligned.
- **Units:** positions are 32-bit integers in world units; rotations are PsyQ 3×3 `s16` matrices with 4096 = 1.0 (`GOBJ_MATRIX`, `EGSFrame.m`), angles are 0..4095 = 0..360°. **Y grows downward** (`include/gobj.h:46`).
- **Offsets inside files** are stored as byte offsets relative to the start of the containing file/block and are turned into pointers in place at load time ("fixup"). An editor that rewrites a block must re-emit the raw offsets, never pointers.
- **Names** are 8.3 uppercase; block names inside a HOG keep their extension (`FOO.HMD`) and some loaders strip the extension in place (`terrain.c:394`).
- **Status markers:** *verified* = decompiled C reads the field; *partial* = size known, meaning inferred; *gap* = still `INCLUDE_ASM`, see the Editor guide at the end.

## Disc layout and level loading

A level is a directory `\<LEVEL>\` on the CD (names from `gLevelNames[20]`, `src/main/level.c:20`: SUBWAY, SUBWAY2, SUBWAY3, PARK, PARK2, MUSEUM, MUSEUM2, BASEEXT, BUNKER, CHOPPER, BASEEXT2, CHURCH, CHURCH2, CATACOMB, WHOUSE, INWHOUSE, CAVE, CAVE2, SILO, TRANSTUN) plus a code overlay `\BIN\<ovl>.OVL` (several levels share one overlay, `src/init/init.c:182`). Everything an editor authors lives in the files below; the overlay holds level-specific logic only.

| File | Container | Contents | Loader |
| --- | --- | --- | --- |
| `\FOG\<LEVEL>.FOG` | FOG | Directory of up to 16 files packed contiguously; once opened, every `EGSFileOpen` name is resolved against it first | `egsfile.c:145`, `:106` |
| `\<LEVEL>\DLF.RFF` | offset bundle | PERM.HOG + level HAN hog + `<LEVEL>.BIN` + `<LEVEL>.DAT` + MENU.HOG, with a word table of offsets at the start | `init.c:834` |
| `\<LEVEL>\<LEVEL>.BIN` | raw | World table: object placements, model table, NPC generators, per-sector activation lists (section *Entities*) | `init.c:291` |
| `\<LEVEL>\<LEVEL>.DAT` | raw, 0x200 bytes | `LevelData`: fog, terrain block size, collide extents, start sector, sector neighbour table | `init.c:58`, `:379` |
| `\<LEVEL>\WLDEMD.HOG` | HOG | One block per terrain sector, streamed on demand (section *Geometry*) | `terrain.c:367` |
| `\<LEVEL>\VRAM.HOG`, `VRAM1.HOG` | HOG (raw sectors) | 16-sector (0x8000-byte) VRAM texture pages, streamed into the texture cache | `terrain.c:278` |
| `\<LEVEL>\VLF.RFF` | raw | Resident VRAM image: `u32` page mask, then one 64×256×16-bit page per set bit, then a 256×32 CLUT block at VRAM (0x300,0x1E0) | `init.c:798` |
| `\<LEVEL>\SLF.RFF` | sound bank | Level sound effects | `init.c:795` |
| `\<LEVEL>\MENU.HOG`, `BOSS.HOG` | HOG | Pause-menu assets; PARK2 boss assets | `menu.c:2927`, `park2.c:499` |
| `\SOL\<LEVEL>`, `\EOL\<LEVEL>` | STR | Start/end-of-level movies | `level.c:175`, `:220` |
| `\COMMON\*` | raw | Fallback search path of `SysLoadData` | `system.c:443` |

### FOG archive (`egsfile.c:59`)

```c
struct FogEntry  { char name[16]; s32 sector; s32 sectors; };          // 0x18
struct FogHeader { u8 unk00[8]; s32 sector; u8 unk0C[4]; FogEntry entries[16]; }; // 0x190
```

`sector` is patched at open time with the FOG file's own LBA; entry sectors are relative to it. `sectors == 0` means "not present". Lookup strips the path and `;1` and compares the bare name (`egsfile.c:113`).

### HOG archive (`egshog.c:8`)

```c
struct HogHeader {
  s32 unk0; s32 numBlocks;
  s32 offsetTable;   // -> s32 blockOffset[numBlocks], relative to dataStart
  s32 names;         // -> packed NUL-terminated names, in block order
  s32 dataStart;     // size of the directory, asserted == 0x800 when streamed
  u8  pad[0x7F8-0x14];
  s32 sector; s32 fileSize;   // runtime-only, filled by EGSFileReadHogDirectory
};
```

Block `i` starts at `dataStart + blockOffset[i]`; its size is the next offset minus its own (last block: `fileSize - offset - 0x800`). Blocks are fetched by name with `strcmp` (`EGSHogGetBlockByName`, `egshog.c:168`) or by index. A HOG may be fully resident (`EGSHogOpen`) or directory-only with blocks streamed by LBA (`StreamHogBlock`, `stream.c:213`), so **every block must start on a 0x800 boundary** in a streamed HOG.

### DLF.RFF bundle (`init.c:834`)

The first words are offsets from the file start: `[0]` PERM.HOG (`gPermHogFile`, the level's model/texture HOG), `[1]` level HAN hog (animations; equal to `[2]` when absent), `[3]` `<LEVEL>.BIN` (`LevelLoadHeader.worldOffset`), `[4]` `<LEVEL>.DAT` (copied, 0x200 bytes), `[8]` terrain cache image, `[11]` where the 0xB8-byte `LevelLoadHeader` copy is placed, `[13]`/`+0x38` preload count and `u8 preload[]` sector ids, `[26]` MENU.HOG. Memory below `[0]` is freed after load and becomes the restart heap, so PERM.HOG must be the first payload.

### Load order (`ENTEROverlay`, `init.c:742`)

1. Open FOG, load overlay, `InitStreaming` (VRAM.HOG LBAs).
2. `SLF.RFF` sound bank; `VLF.RFF` resident textures.
3. `DLF.RFF`: fixup `.BIN` tables (`init.c:291`), apply `.DAT` fog/collide.
4. `SetupTerrain` reads the WLDEMD.HOG directory, builds the sector map and stream cache.
5. Subsystems (`NPCInitData`, `PickupInitData`, `CollisionInit`, `LevelSetupLights`), then `LevelSpecificInit` in the overlay.

### LevelData (`<LEVEL>.DAT`, `init.c:58`; union of the per-TU views)

| Offset | Type | Field | Use |
| --- | --- | --- | --- |
| 0x00 | u8 | fogOn | camera fog (`level.c:50`) |
| 0x01 | u8 | fog falloff shift | `EGSDisplaySetTerrainFog` |
| 0x02 | s16 | fogDist | 0 → 0x7FF (fog off) |
| 0x04 | u8[3] | fog / background RGB | `level.c:52` |
| 0x08 | u8[3] | flashlight RGB | `player.c:102` |
| 0x0B | u8 | terrain | CD sectors per stream cache block, `SetupTerrain` |
| 0x0C | s32[4][4] | zoomPoints x,y,z,sector | `level.c:300` |
| 0x4C | s16 | target movement factor | `target.c` |
| 0x4E | s16 | collideX | `gCollideXZ` (default 0x130) |
| 0x50 | s16 | collideZ | `gFineCollideXZ` (default 0xA5) |
| 0x52 | s16 | maxActiveNPCs | `npc.c:259` |
| 0x54 | s16[4] | camera rect | `gamecam.c:3626` |
| 0x78 | s32 | sectorCount | `terrain.c:130` |
| 0x7C | s32 | gabeSector | player's start sector |
| 0x80 | u8[n][15] | sectorNeighbors | per-sector adjacency, `0xFF` end, `0xFE` separates far neighbours (`terrain.c:420`) |

Remaining bytes up to 0x200 are unread by decompiled code.

## Level geometry: WLDEMD.HOG sectors (EMD)

A level is a set of **sectors**; block *i* of `WLDEMD.HOG` is sector *i* and holds one EMD image: a 0xA0-byte header, up to 30 **subsectors** (each a vertex table plus a polygon list), an optional sector-light array and an optional rotated-box list. Sectors are streamed from CD into a cache of `LevelData.terrain × 0x800`-byte blocks, so a sector may land in up to 4 non-contiguous blocks (`terrain.c:668`). Geometry is stored in **display space: +y down, x/z = world**; gameplay code negates y on the way in (`terrain.c:820`, `cobj.c:613`).

### Block naming rules (`terrain.c:394-417`)

- Name is `SECTOR.ext`; the extension is cut at '.' in memory. The first character is a flag: `'O'` = big/outdoor sector (`flags |= 0x20000`, changes the camera's sector offset), `'8'` = `0x100000` (meaning unknown), `'9'` = `0x200000` **fog off** for that sector.
- `TerrainReplaceSector(s, originalId+1)` (`terrain.c:1301`) swaps a sector for the **next block in the HOG**, so a destroyed/alternate variant must be stored immediately after its original.
- Sector id `0xF0` in the header is a backdrop/sky sector: excluded from point-in-sector tests and pushed to the far end of the ordering table (`egsdisp.c:2869`).

### EMD header, 0xA0 bytes (`terrain.c:104`, `egsdisp.c:161`)

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| 0x00 | u8 | bank | VRAM bank in the high nibble: 0 → VRAM.HOG, 1 → VRAM1.HOG (`terrain.c:613`) |
| 0x01 | u8 | unk | |
| 0x02 | s16 | sectorId | overwritten with the sector index at activation; 0xF0 = backdrop |
| 0x04 | s32[33] | offsets | from EMD start, fixed to pointers in place. `[0..n-1]` subsectors terminated by -1 (max 30); `[31]` (+0x80) light array or 0; `[32]` (+0x84) rotated-box list or 0 |
| 0x88 | u32 | pages | bit i = texture page i of `bank` needed; missing pages are streamed on activation |
| 0x8C | ptr[4] | segments | runtime: cache block per streamed part |
| 0x9C | s32 | offset | fixed up like the others, no reader found (`unk`) |

Fixup: `ptr = segments[off / B] + off % B` with `B = terrain << 11`; `-1` is skipped and `0` stays 0. Object EMDs (static props using the same format) encode `seg = off >> 14`, `ptr = base + seg*0x10000 + (off & 0x3FFF)` (`FixupEMDGameObject`, `terrain.c:1349`).

### Subsector block (asm: `EGSDisplaySortSector`, `EGSDisplayGetSectorBox`)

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

### Polygon, 16 bytes (`egsemda.s` EGSDisplaySortSector, `cobj.c:1192`)

Vertex indices are stored **pre-multiplied by 3** (ordinal = byte / 3).

```
w0 +0x00  bits 0-7 u0 | 8-15 v0 | 16-21 unk (quad with bits 16-30 == 0: collision-only, not drawn)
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
- Per-edge flag byte: 2 bits per edge i (vert i → i+1), nonzero = grabbable ledge (`friendly.c:1127`); the exact 1/2/3 semantics are unconfirmed.
- `ny` is the slope used by all collision: `>= 0x800` floor, `>= 0xB50` steep, `|ny| < 0x800` wall (`collision.c:741-814`). **The engine never recomputes terrain normals** — an editor must write them.

### Sector lights (`EMD+0x80`, asm `egsgte.s`; consumers `object.c ObjectSetLightState`)

Up to 16 `{u16 id; u16 offset}` entries, `id == 0xFFFF` terminates; `id & 0x8000` = animated. `offset` is relative to the array. Data is a list of u32 words: negative → low byte selects the subsector whose vertex table follows (0xFF ends); non-negative → `vertex << 24 | B << 16 | G << 8 | R`, a delta added (light on) or subtracted (off) to that vertex's colour. Light game objects (type LIGHT, refId = light id) toggle these. Animated lights have a 0x10-byte state record followed by a script of such words plus control words (`0xFF00C001` loop) — only partly decoded.

### Texture pages and CLUTs (`terrain.c:200`, `init.c:798`)

- `VRAM.HOG` / `VRAM1.HOG`: one directory CD sector, then 33 pages of 16 CD sectors (0x8000 bytes = a raw 64×256×16-bit VRAM column). No names are used; page p is uploaded at `x = (p & 0xF) << 6` after bumping p by +6 when `(p & 0xF) < 6`, `y = p >= 16 ? 256 : 0`; pages ≥ 0x1C are 224 rows high.
- Hence tpages 0-5 and 16-21 are framebuffers, 6-15 and 22-31 are textures, and the bottom 32 rows of x 768..1023 hold the 32 CLUT rows `(768, 480+n)` that polygon bits 22-26 select. `VLF.RFF` seeds the resident pages the same way.

### Rendering walk (for a previewer)

1. For each sector anim with `flags & 0x1000000`, test its box on screen (`EGSDisplaySectorOnScreen`).
2. Per subsector: box vs camera/player within `±gCollideXZ`, fog cut-off at `z <= gFogEnd * 1.625`.
3. Transform all vertices; add flashlight cone and up to 3 point lights; fog = `((sz*3/4 - fogStart) << shift)` clamped to 0x1500.
4. Emit polys; optional screen-space subdivision for large near polys (max 0x40 per frame, bit 28 opts out).
5. If a point source is near the subsector, build the collision face list (next section) — **collision is a by-product of rendering**.

Objects are lit by averaging terrain vertex colours within ±0x15E x/z of them (`egsdisp.c:3757`, default 450).

## Collision, line of sight and sector activation

There is no separate collision mesh. Collision faces are gathered from the **rendered terrain polygons** near each point source (player, camera) every frame; LOS rays test the same polygons in the GTE. What an editor must get right is therefore in the polygon record itself: a correct unit normal, `w3 != 0` for solid polys, bit 30 for see-through glass, and the per-edge ledge flags.

### Gathered face (`EGSFace`, 0x2C, pool `gFaceList[150]`, `egsdisp.c:327`)

| Offset | Field | Meaning |
| --- | --- | --- |
| 0x04 | next | list link on `anim->faceList` (+0x28) |
| 0x08 | count | 3 or 4 |
| 0x0C | u8* edgeFlags | → poly +0x0F (tri) or +0x04 (quad) |
| 0x10 | s16* normal | → +0x14 |
| 0x14 | s16 nx, ny, nz | from w3 bytes × 64 |
| 0x1A | u16 flags | 0 = a vertex within `gFineCollideXZ` on all axes; 1 = only x/z near (ignored by `collision.c:719`) |
| 0x1C | SVECTOR* verts[4] | pointers into the EMD vertex table, still display-space y |

Probe (`collision.c:647`): box reject, sphere-vs-plane with `normal` and `verts[0]`, then point-in-polygon on the dominant axis. Ledge logic (`friendly.c:1126`) walks the edge flags; the camera (`gamecam.c:2812`) uses the same list. Per sector the number of gathered triangles is counted into `mFaceCollisionSectors[]`, which is how the game decides **which sector the player is in** (`TerrainUpdateActivation`, `terrain.c:778`): the sector with the most faces near him, tie-broken by sector box.

### Collection radii (`LevelData`)

`collideX` → `gCollideXZ` (default 0x130): subsectors whose box is within this distance of a point source are transformed and considered. `collideZ` → `gFineCollideXZ` (default 0xA5): faces with a vertex within this distance on all axes get `flags = 0` and are solid for the probe. Keep subsectors small enough that this stays cheap: at most 150 faces per frame are kept.

### Sector activation and streaming

- Active set = player's sector + the neighbours listed in `LevelData.sectorNeighbors[sector]` up to the `0xFE` separator; entries after `0xFE` are *far* neighbours (kept in cache, drawn only while the player is inside them, `terrain.c:898`). `0xFF` terminates; at most 14 ids per sector.
- Cache size = max over sectors of (blocks of the sector + blocks of all its neighbours); a sector may occupy at most 4 cache blocks (`ASSERT seg < 4`). Overflow is a hard `break` (`terrain.c:554`).
- Objects and generators are activated with their sector via the `.BIN` activation lists (msg 6) and deactivated with it (msg 5); every object must be listed in exactly one sector.
- `LevelLoadHeader` words `[8]` (cache image offset) and `[13]`/`+0x38` (`preloadCount`, `u8 preload[]` sector ids) let DLF.RFF ship an already-filled cache so the first sectors need no CD seek (`terrain.c:300`, `:449`).

### Rotated boxes (`CobjBxv`, `cobj.c:134`)

Each sector and each model gets a runtime `CobjBxv` (`0x80`, 8 corner `s16 x,y,z,pad` of the min/max box, radius in `verts[0].pad` = half the largest dimension + 0xA0). It is derived from the stored boxes, so nothing extra is authored. The hotbox list (section *Entities*) is walked by `CobjLoop` (`cobj.c:1039`) for the query sector and its neighbours; the `MATRIX` in each box is the **inverse** box frame (`CobjHotBoxGetOrigin` uses `-mtx.t`) and the box spans `0..size` in box space.

### Line of sight (`los.c`, `cobj.c:1610`, asm `EGSDisplayLOSSectorPolys`)

A `LOSRequest` (`los.c:41`) builds a `LOSContext` (0x124, `los.c:92`): start sector `gGabeSector`, from/delta/mid, radius = half length + 0xF00. The ray becomes the GTE viewpoint; candidate sectors are the current one plus neighbours whose model is loaded and whose x/z box contains an endpoint (or whose `CobjBxv` is hit). Per subsector the box is projected, and every polygon whose projected vertices straddle the ray origin is recorded (max 26 hits, `LOS_HIT_MAX`); bit-30 polys only in the "windows" pass. `GTELOSFinish` intersects the ray with each face plane (tolerance 4) and sorts hits by z: `LOSHit` 0x50 = `+4 z, +8 type (0 terrain, 1 gobj, 2 window), +0x10 normal, +0x20 point, +0x48 owner, +0x4C face`. Window objects come from `CobjAddWindowGobj`, not terrain.

### Surface types

No per-polygon surface/material field is read by any decompiled code: footstep and impact sounds do not come from terrain data. The only per-poly gameplay data are the normal (slope class), collision enable (`w3 != 0`), see-through (bit 30), no-ledge (bit 27) and the edge-flag byte. Bullet-hole texture kind comes from the **object's** health block (`material`, `GameObjectInfo+0x3A`).

## Model formats: HMD, GMD, EMD props

Three model formats share the PERM hog, chosen by extension when the model table is resolved (`init.c:471`: try `.GMD`, then `.HMD`, then `.EMD`). **Despite the name, `.HMD` is not PsyQ HMD** — it is Eidetic's own boned mesh; `.GMD` is a rigid mesh (weapons, pickups, small props); `.EMD` props use the terrain sector format of the previous section with a different offset encoding. Each distinct model file gets one `EGSModel` (0x78) at runtime, keyed by file pointer (`egsanim.c:84`, max 200).

### HMD — boned character model (`egsdisp.c:372`, `egshmd.c:74`, asm `EGSDisplaySortHMD`)

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| 0x00 | s32 | flags | bit 0 = "small" model (flat shaded, FT3, scratchpad path) |
| 0x04 | s32 | numBlocks | bone count; humanoids are 15, hard limit 16 (u16 bone mask), light tables assume ≤ 15 |
| 0x08 | s32 | primOffset | in **words** from +0x24 → first bone block |
| 0x0C | s32 | unk | |
| 0x10 | s32 | runtime | `HMDCacheList*` written at link time (write 0) |
| 0x14 | s32 | coordOffset | byte offset to a table patched only for 15-bone models (`+0x1A4/0x1B4/0x1C4/0x1D4` set to -0x33/-0xA/-0x14/0x14, `egsdisp.c:2381`); otherwise unread |
| 0x18 | u8[0xC] | unk | |
| 0x24 | Poly[] | polygons | 16 bytes each; total count comes from the **last** bone block's `+0x04` |
| +0x24 + primOffset×4 | Block[] | bone blocks | variable size, chained by `size` |

**Polygon (16 bytes), triangles only:**

```
+0x00 u32  u0 | v0<<8 | clut<<16            (copied verbatim into the GT3 clut word)
+0x04 u32  u1 | v1<<8 | tpage<<16           (GPU tpage id; no +6 remap, unlike GMD)
+0x08 u32  lo16 = u2 | v2<<8 ; hi16 = vertex0 OFFSET
+0x0C u32  lo16 = vertex1 OFFSET ; hi16 = vertex2 OFFSET
```

Vertex offsets are **pre-multiplied**: index × 12 for normal HMDs (transformed-vertex record = sxy, sz, rgb), index × 8 when header bit 0 is set. Indices are global across all bones in block order. Backfaces are culled; the whole model becomes semi-transparent when it is closer than z 70 to the camera (`egshmd.c:627`).

**Bone block (`egsdisp.c:359` + asm):**

| Offset | Type | Field |
| --- | --- | --- |
| 0x00 | s32 | size (bytes, header + verts + normals); next block = this + size |
| 0x04 | s32 | polyCount — only the last block's value is read, as the model total (likely a running total) |
| 0x08 | s32 | numVertTriplets (vertex count / 3, RTPT batches) |
| 0x0C | s32 | numNormalTriplets |
| 0x10 | s16[9] | bind-pose rotation, **column-major**, 4096 = 1.0 |
| 0x22 | s16[3] | bind-pose translation relative to parent |
| 0x28 | u8[0xC] | unk |
| 0x34 | u16 | numVerts (= numNormals) |
| 0x36 | u16 | unk |
| 0x38 | s16 | parent block index, -1 = root |
| 0x3A | s16 | unk |
| 0x3C | ptr | runtime `EGSFrame*` (write 0) |
| 0x40 | u32 | unk |
| 0x44 | SVECTOR[] | vertices `{s16 x,y,z,pad}` in bone space, then normals 1:1 (12-bit, 4096 = 1.0) |

Per bone the renderer composes `EGSFrame.matrix` with the camera, transforms vertices with `rtpt` and lights normals with `ncdt`; the per-bone light-colour matrix comes from a DLA table of 15 × 12 bytes (`egshmd.c:120`). Damage decals are stored as **normal addresses** (`EGSDisplayRegisterHMDDamage`, up to 10 per instance) whose vertex colour gets `& 0xFF0000FF` (blood). Default bounds for HMD anims are `{-48,-100,-32}..{48,100,128}` (`egsanim.c:71`). Skeleton instancing: `EGSAnimHMDCreate(..., copies=5)` builds a shared cache of 5 frame sets per HMD, so at most 5 NPCs of one model are posed at once (`egsdisp.c:2338`).

### GMD — rigid model (asm `EGSDisplaySortGMD`; box `egsanim.c:61`)

| Offset | Type | Field |
| --- | --- | --- |
| 0x00 | u16 | unk |
| 0x04 | u16 | numPolys |
| 0x06 | u16 | vertOffset (bytes from file start) |
| 0x08 | u16 | normOffset |
| 0x0A | s16[3] | box min (x,y,z) → `EGSModel.min` when flag 0x04000000 |
| 0x10 | s16[3] | box max |
| 0x16 | u16 | pad |
| 0x18 | Poly[numPolys] | 16 bytes each |

```
+0x00 u32  u0 | v0<<8 | tpage<<16 (8 bits) | clutRow<<24 (7 bits) | semitrans<<31
+0x04 u32  u1 | v1<<8 | u2<<16 | v2<<24
+0x08 u32  v0 | v1<<8 | v2<<16 | type<<24 (7 bits) | packedVerts<<31 (read from poly 0 only)
+0x0C u32  n0 | n1<<8 | n2<<16
```

- Indices are bytes (≤ 256 vertices/normals). Vertices at `vertOffset`: packed `u32` (x bits 0-9, y 10-19, z 20-31, signed) when poly 0 has bit 31, else `SVECTOR` (8 bytes). Normals at `normOffset`: `s8 nx, ny, nz, pad` (× 64), stride 4 (packed) or 8.
- `tpage` low nibble < 6 is remapped +6 at draw time (same rule as VLF pages); CLUT = row `clutRow` of the 32-row block at VRAM (768, 480) — **GMD palettes must live there**.
- `type`: 0 = muzzle-flash poly (drawn unlit only while firing), 1 = hidden while the object is attached to an owner (holstered), other = normal. Output is lit Gouraud GT3.
- `X<name>.GMD` is the alternate-state model (weapon drop model, broken/destroyed state, keycard X-ray) stored at `EGSModel+0x24` and shown when `flags2 & 4`.

### EMD props

Same layout as a terrain sector (header 0xA0, subsectors, polygons) but offsets encode `segment:offset` as `seg = off >> 14`, `off & 0x3FFF`, with 64 KB segments (`FixupEMDGameObject`, `terrain.c:1349`). `SCRIM.EMD` is a special full-screen prop (`gamecam.c:3615`).

### Binding a model to an object (`init.c:400`, `LevelCreateGOBJ`)

- **HMD**: fetch `<name>.HAN` from the PERM hog unless the object is a humanoid (then the shared animation table is used), `EGSAnimHMDCreate(model, han, ...)`.
- **EMD**: `EGSAnimSimpleCreate(model, &info.matrix, 0x01100000)` + fixup.
- **GMD**: `EGSAnimSimpleCreate(model, &info.matrix, 0x04000000)`; the object's placement `GOBJ_MATRIX` in the .BIN **is used in place as the render frame**, which is why `flags` (+0x24) is zeroed for GMD objects (it becomes the frame's node pointer).
- `EGSModel.flags`: 0x10000 rigid, 0x100000 EMD prop, 0x400000 HMD, 0x1000000 sector (no box), 0x2000000 single-animation HMD, 0x4000000 box from model header, 0x10000000 billboard (no caller — unsupported).

### Unknowns

HMD header +0x0C, +0x18..0x23 and the coord table; bone block +0x28..0x33, +0x36, +0x3A, +0x40; GMD bytes 0-3; whether unpacked GMD vertices ever occur. The bit layouts above were read from hand-written GTE assembly and deserve a second check against real files.

## Textures, palettes and VRAM

Textures reach VRAM by three routes, and all three are **authored placements**, not allocated at runtime: level texture pages are raw 64×256×16-bit VRAM columns with a fixed page → position rule, GMD/terrain palettes live in one fixed 32-row CLUT block, and interface/effect TIMs carry their own VRAM coordinates in the TIM header.

### VRAM map (1024×512)

| Region | Contents | Source |
| --- | --- | --- |
| x 0-383, y 0-239 and 256-495 | two 384×240 framebuffers (tpage columns 0-5 and 16-21) | `system.c:471`, `egsdisp.c:1846` |
| columns 6-15 and 22-31 (x 384-1023) | level texture pages; pages ≥ 0x1C are 224 rows high | `terrain.c:200`, `init.c:798` |
| (768, 480) 256×32 | 32 CLUT rows: terrain poly bits 22-26, GMD `clutRow`, font row 3, particle rows 6/8 | `init.c:826`, `text.c:477` |
| (0x340, 0) 8-bit | font, CLUT (0x300, 0x1E3) | `text.c:477`, `egsdev.c:617` |
| (0x300, 0xA0) 16×32 | shadow blob | `shadow.c:518` |
| wherever the TIM says | INTRFACE.HOG, SPFX.HOG, title/menu TIMs | `init.c:580`, `title.c:868` |

### Page numbering rule

A level page id `p` (0..31, bit in `EMD.pages` / `VLF.RFF` mask) maps to VRAM as: if `(p & 0xF) < 6` then `p += 6`; `x = (p & 0xF) * 64`, `y = p >= 16 ? 256 : 0`. So ids 0-5 alias 6-11 and the texture-page byte written in GMD polys (low nibble < 6 is bumped +6 at draw time) and in terrain polys (stored as the final GPU tpage) must agree with this. `gTexturePageMap[2][32]` tracks residency per bank; loading a page evicts the aliased `p ± 6` slot in both banks (`terrain.c:208`).

### Streamed pages: `VRAM.HOG` / `VRAM1.HOG` (`terrain.c:262`)

Bank 0 is required, bank 1 optional. Layout: one 0x800-byte directory sector, then 33 pages of 16 CD sectors (0x8000 bytes) each — page *i* at `hogSector + 1 + 16 i`. Block names in the directory are unused. A sector's EMD header gives `bank` (byte 0 high nibble) and `pages` (u32 mask at 0x88); missing pages are streamed into the texture cache (`gTextureCache`, 0x9800 bytes) and uploaded with `LoadImage` on activation.

### Resident pages: `VLF.RFF` (`init.c:798`)

A HOG whose block 0 is `u32 pageMask` followed by one 64×256×16-bit page (0x8000 bytes) per set bit in ascending order, then a 256×32×16-bit block uploaded to (0x300, 0x1E0) — the CLUT block. Pages loaded here are marked resident and never streamed over.

### TIM textures (`egstex.c`)

`EGSTexture` (0x2C): `+0 u32* tim`, `+4 VramSlot*`, `+8 animated`, `+9 loaded`, `+0xC GsIMAGE` (pmode, px, py, pw, ph, pixel*, cx, cy, cw, ch, clut*). `EGSTextureCreate` (`:67`) requires a standard PsyQ TIM (`tim[0] == 0x10`); `EGSTextureLoad` (`:133`) uploads pixels at the TIM's own (px, py, pw, ph) and the CLUT at (cx, cy) when `pmode & 8`. Sprites are built from it as `tpage = GetTPage(pmode & 3, 0, px, py)`, `u = (px - (tpage & 15) * 64) << (2 - mode)`, `v = py`, `clut = cy << 6 | (cx >> 4)` (`egsdisp.c:881`). Animated textures use a pool of 50 `VramSlot`s and `MoveImage` (`:80-180`); `EGSDisplayInitTextureAnimation` cycles a 16×64 rect between frame positions every *n* ticks (`egsdisp.c:2716`).

### Name lookup

Textures are found **only by HOG block name at load**, then addressed by table index:

- Interface: `D_80105C20[64]` TIM names (`sprite.c:68`) → `SpriteGet(i)`; index 0 is the health meter.
- Effects (`gMultiTextures[5]`, `sprite.c:101`): bullet holes `BHOLE CBHOLE DBHOLE WBHOLE3 GBHOLE2`, `FIRE0000-0015`, `EXPL000-011`, `BRETH00-15`, `VAPOR000-007`, all from `\COMMON\SPFX.HOG`. `BulletTextureGet(type)` maps bullet type 0-25 to a hole texture.
- Foot prints `SNOPRTR.TIM`, `SNOPRTL.TIM`; menu `MAP%d.TIM`, `GLOKSIL.TIM`; title `\COMMON\NEWB.TIM`, `LOADB.TIM`.
- Terrain and model polys never reference textures by name; they carry GPU tpage/clut ids directly, so an editor must own the VRAM page layout of a level.

### Colour depth

Terrain and HMD tpage bytes allow 4- and 8-bit pages only (bit 7 of the tpage byte, 16-bit is never used); the 15-bit vertex colours and the `ncdt` lighting modulate the texel. Semi-transparency on terrain comes only from infrared mode; GMD polys may set bit 31 of word 0.

## Animation: HAN / UPR / LWR streams and CAS

Animations are delta-compressed Euler keyframe streams, one keyframe per rendered frame, with no interpolation in normal play. A humanoid has 15 bones addressed by a 16-bit mask; the extension names the **layer**: `.HAN` full body (type 0), `.UPR` upper body (type 0x8000, bones `{0,2,3,5,8,9,11,13}` = mask 0x2B2D), `.LWR` lower body (type 0x4000, bones `{1,4,6,7,10,12,14}` = mask 0x54D2).

### Where streams live

| Set | Container | Ids |
| --- | --- | --- |
| Gabe and every humanoid NPC (155 blocks, `gGabeAnimFiles`, `player.c:365`) | HOG image **embedded in the EXE** at `gPCHan` (0x80092BEC, file offset 0x833EC of `scus_942.40`) | `iAnimationArray[0..0x9A]` |
| Per-level extras (up to 8, `gAddlLevelAnimFiles[level]`, `player.c:396`) | DLF.RFF word `[1]` HAN hog | `0x9B..0xA2` |
| Non-humanoid HMD objects | PERM hog, `<MODEL>.HAN` next to `<MODEL>.HMD` | single-anim model (flag 0x2000000) |
| Hans boss | `gHansAnimFiles[7]`, `park2.c:259` | |

Name convention: prefix = posture/motion (ST stand, WK walk, RN run, KN kneel, CW crouch-walk, JP jump, PUL pull-up, SHIM shimmy, DETH death), digit = weapon hold (0 none, 1 one-hand, 2 two-hand), suffix AIM/RLD/DRW/RHL/LOB/PSG/FIRE.

### Block layout

```
[optional hip-motion prefix, only if byte0 == 0xEA]
  +0x00 u8  0xEA
  +0x01 u16 N = prefix size = offset of the keyframe stream
  +0x03 u8  0
  +0x04 {s8 x, y, z, pad}[frames]   root offset per keyframe (entry = frame-1)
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

Rotation records (`egshmd.c:836`), YXZ Euler in 1/4096 turn in the y-down frame, deltas accumulated into a persistent per-bone `SVECTOR rot[i]`:

| First byte | Size | Payload |
| --- | --- | --- |
| `0xxxxxxx` | 2 | three 5-bit signed deltas: `0 xxxxx yy | yyy zzzzz` |
| `100xxxxx` | 3 | three 7-bit signed deltas |
| `11xxxxxx` | 4 | three 10-bit signed deltas |
| `101sxxxx` | 6 | **absolute**: x = sign-extended 13-bit, y and z = big-endian s16; replaces `rot[i]` |

Frame 1 must contain an absolute record for every bone of the layer mask (all 155 shipped blocks do). Frame-1 translations set the bone's rest offset from its parent; on later frames only bone 0's 3 bytes are present and they are skipped (`egshmd.c:874`). Root motion is **not** taken from the stream: `CASGetHipMotion` (`cas.c:557`) reads the 0xEA prefix array for ledge/climb moves; models without one get a synthetic 14-frame cosine table.

### Playback (`EGSDisplayHAnimate`, `egshmd.c:738`; `HAnimation` pool of 14 × 0xAC, `egsdisp.c:183`)

- `EGSDisplayHAStart3(anim, id, loops, type, speed)`: `loops` 0 = once, n = n passes, -1 = forever; starting a type-0 anim stops all layers, starting a layer anim stops a type-0 one. `speed` is stored but never read.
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

### CAS: how gameplay picks animations (`cas.c`, `playcas.c`)

CAS is table-driven code, not level data, but an editor adding animations must extend it.

- **Action table** `gActionInfo[99]` (0x2C each, `playcas.c:750`): `0x00 stateMask` (must contain `1 << cas->active`), `0x08 require` / `0x0C forbid` flag bits, `0x10 setFlags`, `0x14 clearFlags`, `0x18 CASSequence*`, `0x1C onDone`, `0x20 doneMsg`, `0x24 s32[8]* collision box` (stand/kneel/crouch/roll). `CASRequestAction(id, n)` indexes this table.
- **Sequence rows** (0x18, `cas.c:40`, terminated by `action < 0`): `0x00 s16 mode` to match (posture + weapon hold; 0 = default), `0x02 s16 stanceBit`, `0x04/0x05` suppress masks, `0x06 u8 anim[3]` = animation ids for upper / lower / full (0xFF none), `0x09 s8 loops[3]` (-1 forever, 0 once, -2 leave layer, -3 force restart), `0x0C prio` (lower wins), `0x0D newActive`, `0x0E newMode`, `0x0F nextAction`, `0x10 onStart`, `0x14 startMsg`.
- **Per-animation table** `gCASAnimInfo[0xA3]` (0x20 each, filled by `CASAnimInit`, `init.c:1789`): flags set/cleared while running, `done.event`, and a `CASEvent {u8 valid; s32 frame; fn}` list in **ascending frame order** (-1 = on end). This is where footsteps (WK0.LWR frames 0xB/0x17, RN0.LWR 7/0xE), weapon fire (*AIM.UPR frame 1), reload sounds, grenade release and ledge-grab probes are wired.

### Adding an animation

1. Author the block (optional prefix, absolute frame 1 for the layer's bones, sequential codes, `FA FC` end, 4-byte pad).
2. Put it in the HOG the object loads from and append its name to `gGabeAnimFiles` or a free per-level slot (ids must stay < 0xA3 or the two tables must grow).
3. If it needs events or flags, fill `gCASAnimInfo[id]`.
4. Reference the id from a sequence row of the right action, with a `stateMask/require/forbid` that admits the state.

### Caveats

`cas.c:643` has the layer comment inverted (data proves 0x8000 = upper). Single-`.HAN` non-humanoid objects are loaded but no decompiled code starts their playback — treat as unimplemented in this build.

## Entities, paths, triggers and scripting

All placed objects live in `<LEVEL>.BIN` (the "WorldBin" image inside DLF.RFF, `init.c:248`); trigger volumes live in the terrain sector blocks; mission logic is overlay code that binds to objects by *type* and *refId*. There is no bytecode script format.

### WorldBin header (`init.c:248`)

| Offset | Field | Points to |
| --- | --- | --- |
| 0x00 | unk00 | unread |
| 0x04 | numSectors | must equal the WLDEMD.HOG block count |
| 0x08 | objCount | `GameObjectInfo[objCount]` at 0x14 |
| 0x0C | uniqueObjCount | `GameObjectModelInfo[uniqueObjCount]` at 0x10 |
| 0x18 | objActivation | `{s32 count; s32 idsOff}[numSectors]`, ids = object indices; drives msg 6/5 (activate/deactivate) as sectors stream in/out (`terrain.c:1068`) |
| 0x1C | playerOffset | index of the type-0 player object |
| 0x20/0x24 | generatorCount / generators | `NPCGenerator[count]` |
| 0x28 | generatorActivation | `{s32 count; s32 off}[numSectors]`, off → `u8 generatorIndex[]` |

All offsets are from the start of the .BIN image and are converted to pointers in place (`init.c:305-369`).

### GameObjectInfo, 0x4C bytes (`include/gameobj.h:13`)

| Offset | Type | Field | Meaning |
| --- | --- | --- | --- |
| 0x00 | s32 | modelIndex | into the model table |
| 0x04 | s16[3][3] + pad | matrix.m | orientation, 4096 = 1.0; column 2 = facing (`object.c:333`) |
| 0x18 | s32[3] | matrix.t | start position; **y-sign caveat:** `npc.c:1212` and `pickup.c:745` write `t[1] = -y`, `init.c:451` passes it straight to `EGSFrameSetPosition` — verify against real data |
| 0x24 | u32 | flags | per type (below) |
| 0x28 | s32 | pathStart | overloaded scalar: path velocity per tick (doors, lifts, lasers, lights, cameras); NPC role (0/1 special, 3/4 → `gLevelSpecificNpcID/2`, `npc.c:1249`); quip 0x5D = XA track (+100 = play immediately); 0x68/0x69 song id+1; 0x6B/0x6F flicker period; 0x75 scrim rate |
| 0x2C | s32 | path | file offset → path record, 0 = none |
| 0x30 | s32 | refId | parent/target object index, -1 none |
| 0x34 | ptr | runtime | zero on disc |
| 0x38 | 0x14 | health block | 0x3A s16 material (bullet-hole kind), 0x3C lastAttacker, 0x3E armor, 0x40 health, 0x42 lastAttackerBy, 0x44 pendingDamage, 0x46 damageType (`damage.c:76`). Many inits overwrite health with 0x7FFF |

**flags (0x24) by type.** NPC: bits 0-7 weapon id (0 = default), bits 8-9 awareness, bit 12 grenades, bit 13 gas grenades, bit 14 flak jacket (armor 600 / 2400 for type 2), bit 15 start hidden (`npc.c:333`, `:1197`, `:1226`). Pickup 0x4F/0x50 and target 0x2C: low byte = `armor<<7 | weaponId` (`pickup.c:396`). Special triggers: bit 5 = already fired (runtime, saved). Word is zeroed at load for invisible classes and non-GMD/EMD models (`init.c:445`, `:555`).

### GameObjectModelInfo, 0x14 bytes (`include/gameobj.h:26`, `init.c:271`)

`0x00 s16 type` (dispatch index) · `0x04 off name` ("NAME.xxx", "" = no model; loader tries `.GMD`, `.HMD`, `.EMD` in the PERM hog and also fetches `NAME.HAN` for HMDs, `init.c:424`, `:471`) · `0x08` runtime model ptr · `0x0C off xname` (alternate/X-ray model, e.g. `XEYCARD.GMD`) · `0x10` runtime.

### NPCGenerator, 0x10 bytes (`npc.c:128`)

`0x00 u16 flags`: bits 0-10 spawn count (0 = 0x7FF infinite), bit 14 enabled (set by hotbox/bomb), bit 15 permanent (else only after level alert) · `0x02 u16 npcFlags` for spawned NPCs (low 5 bits kind: 1/15 special, 3 elite hp 500) · `0x04 u8 numPaths` · `0x05 u8 numVariants` · `0x08 off` → `s32 pathOff[numPaths]` · `0x0C off` → `u8 modelIndex[numVariants]`. Spawned NPCs reuse five reserved type-0x2A objects (`npc.c:2980`).

### Paths (three record shapes)

1. **Object path** (`path.c:5`): `s32 numPoints; s32 pad; {s16 x,y,z,pad}[numPoints]`. Walked at `pathStart` units/tick, ping-pong or wrap; doors need ≥ 2 points, 0x40 lifts start at the last point and use point count as floor count. Point y is world **y-up** (compared to `-frame.pos.vy`, `path.c:103`).
2. **NPC waypoint graph** (`npc.c:13`): no header; `{s16 x,y,z; u16 flags; s8 links[3]; u8 pad}[]` (12 bytes). Node 0 = spawn; `links` = neighbour indices, -1 none; `flags` bits 8-11 = action at node (1 kneel, 2 stand, 3/4 roll, 5/6 strafe, 7/8 shoot, 9 grenade, 11 flip switch, 12 open door, 15 walk, others CAS actions; `npc.c:420`). Generator paths use the same record.
3. **Script camera path** (`gamecam.c:3140`): shape 1 walked one-way; the refId'd object's own path is the look-at track.

### Trigger volumes ("hotboxes", `hotbox.c:5`, `cobj.c:545`)

Stored per terrain sector (`EGSSectorInfo+0x84 rotBoxes`: `s32 count` then 0x48-byte boxes), not in the object table. Only the player triggers them.

| Offset | Field | Meaning |
| --- | --- | --- |
| 0x00 | u32 flags | bit 0 solid, bit 4 hotbox; low byte kind: 0x10 trigger, 0x11 climb up, 0x12 fixed camera, 0x14 damage/electric fence, 0x18 climb down; bit 9 runtime inside |
| 0x04 | VECTOR32 | centre |
| 0x14 | MATRIX | orientation (s16 m[3][3], pad, s32 t[3]) — inverse box frame |
| 0x34 | VECTOR32 | half extents |
| 0x44 | s32 data | 0x10: object index (msg 18 enter / 19 leave) or `generatorIndex | 0x80000000`; 0x12: self-relative offset to a VECTOR32 camera position; 0x14: damage per 4 ticks |

### Object types (`gDispatchFunctions[125]`, `system.c:20`; init functions in `src/init/init.c`)

Fields: M matrix, P path, R refId, F flags, H health.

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
| 0x22 | invisible anchor | M R | teleport-camera target |
| 0x29 | ANIMATED | M | |
| 0x2A | generated-NPC slot | | five reserved |
| 0x2E | BOMB (viral device) | M R H | refId = generator/NPC enabled on defuse |
| 0x2F 0x39 0x5B / 0x36 0x53 0x75 | EFFECTS2 / EFFECTS | M | sparks / fire fx / scrim |
| 0x3F | ROTATING | M | |
| 0x4F 0x50 | PICKUP | M F H | F low byte = item; 0x4F needs flashlight; may have no model |
| 0x5D / 0x5F | quip (XA) / level trigger | M F | overlay callbacks |
| 0x63 | keycard | M R | dropped by NPC with same refId target; locks a switch with refId == switch |
| 0x68 0x69 / 0x73 0x74 | ambient on/off / fog, scrim | F | paired by pathStart |
| 0x77 | teleport point | M | invisible |
| 0x03 0x0F 0x16 0x17 0x1E 0x1F 0x3C 0x43 0x6E 0x72 | overlay-specific (chopper, falling, spotlight, train, boss, museum targets) | | |
| 0x26 0x2B 0x32 | unused | | |

Invisible classes (no runtime, no model): 0x0E 0x18 0x22 0x5D 0x5F 0x73 0x74 0x77 (`level.c:143`).

### Binding conventions

- `refId` points from child to parent. `ObjectMatchToRefID(id, type)` finds the object of `type` whose `refId == id` (`object.c:303`); switch → door → door → light chains are walked unbounded, camera chains to depth 3.
- `GOBJ_ID_666` (0x29A) is a pseudo sender id for the environment; real ids are 0..objCount-1 (< 0x280, `save.c:272`).
- Message ids: 2 init, 5/6 deactivate/activate, 10 tick, 13 damaged, 18/19 trigger enter/leave, 20/21/27 unlock/use-by-link, 24 open door, 35/36/39 player use, 41/42 save/restore, 45 movie done (`system.h:20`).
- Objectives, briefings, locked/use strings, mission-fail rules and all callbacks (`include/level.h:7-18`) are overlay code; weapon ids are indices of `gWeaponInfo[0x1A]` (`weapon.c:58`).

### Dynamic vs static

The continue block (`save.c:46`) stores player pose, weapons, six objective masks, timers, 100 generator flag words, an alive bit per object and per-object `{s16 id; s16 d0; s32 d1}` from msg 41 (door path index/state, lift height, switch/pickup flags, keycard position). Everything else — placement, paths, refIds, models — is static and safe for an editor to own.

## Editor implementation guide

Start with a read-only viewer that mounts a level directory, decodes WLDEMD sectors and the .BIN object table, and renders with the VRAM pages; writing is mostly a matter of re-emitting the same images with raw offsets, plus regenerating the handful of derived tables listed below.

### Suggested load order for a viewer

1. Read `gLevelNames` index → directory. Open `\FOG\<LEVEL>.FOG` only if you want CD-image fidelity; on an extracted tree every file exists standalone.
2. `DLF.RFF`: split by its word table into PERM.HOG, HAN hog, `.BIN`, `.DAT`, MENU.HOG (or read the standalone `.BIN`/`.DAT`).
3. `.DAT` (0x200): fog, `terrain` (cache block size), `collideX/Z`, `gabeSector`, `sectorNeighbors[n][15]`.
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
| `sectorNeighbors` | sector adjacency | ≤ 14 entries, `0xFE` before far neighbours, `0xFF` end; the cache must hold a sector plus all its neighbours |
| Object/generator activation lists | object positions | every object in exactly one sector list; the .BIN `numSectors` must match the HOG block count |
| HOG directory | block sizes | 0x800 directory, 0x800-aligned blocks when streamed; destroyed sector variants immediately after their original |
| VRAM page images | texture atlas | respect the +6 remap, framebuffer columns 0-5/16-21, CLUT block at (768,480) |
| DLF.RFF word table | bundle layout | PERM.HOG first (it defines the restart heap boundary); keep standalone `.BIN`/`.DAT` for restarts |
| GMD/HMD runtime fields | — | write 0 at HMD +0x10 and bone +0x3C; model table `model`/`xmodel` pointers 0 |

### Pitfalls

- **Two y conventions.** Geometry, HMD vertices and HAN translations are y-down; object paths and the EGS API are y-up; `matrix.t[1]` in the object table is handled inconsistently by different readers (`npc.c:1212` negates, `init.c:451` does not). Check against shipped data before authoring.
- **Quads are strips** (v0, v1, v3, v2), and their UVs are generated from (u0, v0) plus the width/height bits — you cannot store arbitrary quad UVs; split into triangles instead.
- **Collision is a rendering by-product.** Polys the renderer culls (fog distance, box tests) are not collidable; keep walkable geometry inside `gCollideXZ` of plausible player positions and subsector counts modest (face pool 150).
- `GameObjectInfo.flags` is zeroed at load for GMD objects (it doubles as the frame node pointer) — do not rely on it for those types.
- `pathStart` is overloaded per type (velocity, NPC role, XA track, song id, flicker period); the type table in *Entities* says which.
- Gameplay logic per level is overlay C; a new level needs an overlay with `i<Level>Init`, briefing/objective text and the level-table entries in `init.c:182-237`.

### Still unknown (gaps)

- EMD header +0x9C; subsector bytes 0x00-0x03, 0x14-0x23, 0x28-0x2B; polygon w0 bits 16-21 and the 2-bit edge-flag values; sector-name prefix `'8'`.
- Animated sector-light script op-codes beyond the on/off delta words.
- HMD header +0x0C/+0x18.., coord table, bone block +0x28.., GMD bytes 0-3.
- `.DAT` bytes outside the ranges listed; DLF words [5-7], [9], [10], [12]; `GameObjectInfo` +0x38/0x39, +0x48..0x4B; model table +0x02.
- Hand-written GTE assembly with no C yet: `EGSDisplaySortSector`/`SortEMDs`, `EGSDisplaySortHMD`, `EGSDisplaySortGMD`, `EGSDisplayLOSSectorPolys`, the light-array routines (`egsgte.s`); NON_MATCHING C: `CobjLoop`, `SortHMDs`, `SortGs`, `CASAnimInit`.

### Sources

All facts are from this decompilation: `src/main/{egsfile,egshog,stream,terrain,collision,los,cobj,hotbox,egsdisp,egshmd,egsanim,egstex,sprite,animate,cas,playcas,object,path,npc,pickup,level,save}.c`, `src/init/init.c`, `include/{gameobj,gobj,level,egsframe}.h`, `asm/main/egsemda.s`, `egsgte.s`, `egshmdgte.s`, `losgte.s`, and the overlays under `src/<level>/`.
