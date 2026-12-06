# 32-bit pointers in loaded data (for the PC port, 2026-11-17)

The game uses many loaded files in place: it reads a file into memory and works through structs
that mirror the file's layout, after relocating the file's offset fields into pointers
(`offsetPtr(m_file->m_keys, base)`, `(char*)((int)bank->modules + (int)bank)`). On a 64-bit host a
pointer field is 8 bytes, so every such struct would stop matching its file.

The PC port's decision (moh-frontline-pc, 2026-11-17): those fields stay 32 bits, and on PC a
32-bit address is an offset from the start of game memory (Aurora's MEM1). The decomp marks them
with `include/game/GamePtr32.h`:

| Macro | GameCube | PC port |
| --- | --- | --- |
| `GAME_PTR32(T)` | `T*` | a 4-byte field holding an offset from game memory |
| `GAME_ADDR32(p)` | `(int)(p)` | the pointer's 32-bit game address |
| `GAME_FROM_ADDR32(T, a)` | `(T*)(a)` | back to a `T*` |
| `GAME_LITTLE_ENDIAN` | undefined | defined: skip the game's own byte swaps |

On the GameCube the preprocessed source is unchanged, so a converted file must still verify with
one_unit.py. The port's tools/hazards64.py stops listing an `offsetPtr` call once its field is
declared `GAME_PTR32` in the same file or in `include/game/`.

## Byte order

Two kinds of loaded file:
- **Swapped by the game** (it calls `ChangeEndian`/`EndianSwap` after loading): little-endian on
  the disc. Level contents (TLT_LoadLevelContentsFile), skeletons, propdat, soundtable,
  script schedules. The host is little-endian too, so the port only needs the pointer fields and
  `#ifndef GAME_LITTLE_ENDIAN` around the swap helpers' bodies.
- **Read raw**: big-endian on the disc. compartment, cdbobject (collision), staticmesh, dmesh,
  texpack, EA's AEMS banks (saems). These will also need a big-endian field type for the fields
  the CPU reads; bulk vertex and texture data goes to the GPU layer (Aurora) as on the GameCube.

## A format is converted only when every view of it is

Files declare their own views of a format, and each view's pointer fields need `GAME_PTR32` too.
soundtable, for example, reads the level contents file's entries through its own
`LevelResourceView` (the relocated data pointer, then two relocated name strings in the data).
So the order is: move a format's structs into one shared header (endgame W2.3), mark its pointer
fields there, then convert its loader and its users.

## Converted

- soundtable (2026-11-17): the key, parameter and entry tables, its `ChangeEndian` helpers, and
  its view of the level resource entry (`LevelResourceView`, `LevelResourceNamesView`; the level
  contents format's other views are not converted yet).
- level contents (2026-12-05, port dA): include/game/LevelFileContents.h (header, entry, pair;
  byte order documented), the loader (toilet.cpp) and all 24 units that read it; the record
  views' name fields are GAME_PTR32. Per-format status: research/notes/disc-formats.md.
- skeleton (2026-12-05, port dA): include/game/CharSkel.h, skeleton.cpp's CharRelocateSkeleton and
  the three units that read a skeleton (dmesh, dmcluster, animskinned).
- static mesh (2026-12-05, port dA): include/game/StaticMeshFile.h, staticmesh_init's relocation and
  display-list build, staticmesh_draw, Soldier_object_attach, Soldier_object_bounds (CMSHMatBin
  records not converted: runtime class built over the file).
- collision database (2026-12-05, port dA): include/game/CDBFile.h, CCDBObject::Init and seven units
  that walk or read it; CDBTri joined 2026-12-06 (dA2, six more units).
- compartment geometry (2026-12-05, port dA): include/game/CPTFile.h, CCompartment::Init and six
  units that read it (CCPTMatBin records not converted); texture-swap views moved 2026-12-06 (dA2).
- motion data (2026-12-06, port dA2): include/game/MotionData.h (no offsets; byte order documented),
  PatchUpMVDFile and three readers.
- texture pack (2026-12-06, port dA2): include/game/CTexturePack.h (name and texture tables
  GAME_PTR32), texpack.cpp and three users (CTexture records not converted: runtime class).
- animation .emt (2026-12-06, port dA2): animemot.cpp's three views of the file converted in place
  (all stored pointers GAME_PTR32, relocations through GAME_ADDR32) and animdb's frame table; no
  shared header yet (disc-formats.md).
- prop BSP tree (2026-12-06, port dA2): include/game/PropBSP.h, propdat's PatchUpPropBSPTree*
  and four readers (proxtrig_leafs/messages/point, AIFilter_astar).
- dynamic mesh (2026-12-06, port dA2): include/game/CDMesh.h (header offsets GAME_PTR32), CDMesh::Init
  and five users (CPartBin records not converted: runtime class built over the file).
- UIStudio screen data (2026-12-06, port dA2): UIStudio.c's PatchScrData and the record views in
  UIStudio.c, UISUtils.c, UISStack.c (GAME_PTR32 in place; no shared header yet).
- AEMS system and module banks (2026-12-06, port dA2): saems.c's relocations and record views,
  and the views in saemsamb, saemsmbf, saemsbnk, saemsstr (GAME_PTR32 in place).
- fonts (2026-12-06, port dA2): include/game/FontFile.h (FONT's CFont slot GAME_PTR32), four units.
- shape files (2026-12-06, port dA2): include/game/ShapeFile.h (no pointers), three of four views.
- little-endian swaps (2026-12-06, port dA2): every byte-shuffling ChangeEndian is empty under
  GAME_LITTLE_ENDIAN (17 files, research/tools/leguard.py).
- offsetPtr (2026-12-06, port dA2): the six template bodies relocate through GAME_ADDR32 /
  GAME_FROM_ADDR32 (local pointers copied out of a field round-trip on the PC).
- property data, partly (2026-12-06, port dA2): propdat's BPDHeader, light volumes, tweakers and
  the trigger core's strings and message lists, plus the same fields in proxtrig_leafs/messages/
  point, light, lightvolman_volumes, staticmesh_cmshmatbin_dtor and AIFilter_global (poly path
  points). The MOH_* records are not converted.
- property data (2026-12-06, port dB): include/game/BPDRecords.h (trigger core, the 15 MOH_* records,
  light/path records) and include/game/BPDFile.h (header, particle record, tweakers); propdat,
  bsmachin and 16 readers on them; every pointer field in the remaining own views of the core
  (bsbifunc_soundoffset, bsmessage, objcreate_*) GAME_PTR32 in place.
