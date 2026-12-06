# Disc-file formats: on-disc structs, 32-bit offsets and byte order (port-first item 3)

The game loads many files and uses them in place, through structs that mirror the file's layout,
after turning the file's stored offsets into pointers (research/notes/ptr32.md). For the PC port,
each format needs one shared header with its on-disc structs: fixed-size fields, every stored
pointer/offset declared 32 bits (`GAME_PTR32`, include/game/GamePtr32.h) and the byte order on
the disc written down. The decomp does that one format at a time, keeping the GameCube build
byte-identical; how the PC side swaps big-endian formats is not decided here (questions below).

## Inventory (2026-12-05, HEAD 8e4629ec)

Units = units whose source loads or reads the format (token grep, scratch/port1/dA/count.sh);
views = units declaring their own struct for it. Byte order: "LE, swapped" = the GameCube code
byte-swaps it after loading (so it is little-endian on the disc and the PC skips the swap under
`GAME_LITTLE_ENDIAN`); "BE, raw" = read as is (big-endian on the disc, the PC needs swapping).
Ranked by units.

| format | loader(s) | on-disc structs | units / views | shared header | stored offsets | byte order |
| --- | --- | --- | --- | --- | --- | --- |
| level contents (levelfile.lfc) | toilet.cpp TLT_LoadLevelContentsFile | header, entry (LevelFileContentsStruct_), pair; per-type records | 25 / 25 | **game/LevelFileContents.h (done)** | header.entries, entry.data, pair value of types 0/4 (names); record views' name fields | LE, swapped |
| static mesh | staticmesh_init.cpp, staticmesh.cpp | StaticMesh, mesh nodes | 28 / 5 | **game/StaticMeshFile.h (done, materials excepted)** | 17 offsetPtr fields (staticmesh_init) | BE, raw |
| UIStudio screens | IStudioFuncs.cpp, UIStudio.c | screen data, controls, maps, events, objects | 20 / 3 | no; **GAME_PTR32 in place (done)** | 17 in UIStudio.c (PatchScrData) | BE, raw |
| AEMS sound banks | sound.cpp, saems*.c, snddrv.c | bank, module headers | 19 / 5 | no | `(int)bank->modules + (int)bank` (21 in snddrv.c) | BE, raw (EA) |
| weapon parameters | weaponfactory.cpp | weapon property records | 18 / 14 | no | none found | LE, swapped (27 ChangeEndian) |
| shape files (decal, skybox, particles) | texture_load.cpp, decal, skybox | ShapeFile | 17 / 4 | no | ? | BE, raw |
| collision database (CDB) | compartment_sharedsize.cpp, cdbobject_init.cpp, cdbobject_offsetptr.cpp | CDB, groups, leaves, branches, tris | 11 / 11 | **game/CDBFile.h (done)** | 12+7 offsetPtr | BE, raw |
| fonts (.gfn) | font.cpp (CFont), MakeFont | font header, glyph table | 10 / 0 | no | ? | BE, raw |
| skeleton | skeleton.cpp CharRelocateSkeleton | CharSkel_t, joints, hierarchy | 9 / 4 | **game/CharSkel.h (done)** | joint, hierarchy, bone pointers | LE, swapped |
| prop BSP tree | propdat.cpp LoadPropBSPTree | PBSPHeader, nodes, leaves | 8 / 5 | **game/PropBSP.h (done)** | node/leaf links, 5 leaf lists | LE, swapped |
| compartment (CPT) | compartment_sharedsize.cpp, compartment_init.cpp, compartment_offsetptr.cpp | CPTHeader, nodes, chunks, swaps, display lists | 9 / 9 | **game/CPTFile.h (done but texswap views)** | 28+9 offsetPtr | BE, raw |
| dynamic mesh | AnimObjFactory.cpp, dmesh.cpp | CDMesh | 7 / 6 | **game/CDMesh.h (done but the CPartBin records)** | 11 header offsets + 2 per part | BE, raw |
| motion data (.mvd) | staticobjfactory_patchmvd.cpp | MotionData, frames | 6 / 4 | **game/MotionData.h (done)** | none | LE, swapped |
| property data (BPD) | propdat.cpp PatchUpAllPropertyData | BPDHeader and ~12 record types | 5 / 1 | no | 23 offsetPtr instantiations | LE, swapped (291 ChangeEndian) |
| texture pack | texpack.cpp | CTexturePack | 4 / 4 | **game/CTexturePack.h (done but the CTexture records)** | 5 offsetPtr | BE, raw |
| object collision data | AnimObjFactory.cpp | CObjLocationCollisionData, boxes | 4 / 3 | no | none | LE, swapped |
| bullet parameters | bulletfactory.cpp | bullet property records | 3 / 0 | no | none | LE, swapped |
| animation (.emt) | mainloop.cpp, animemot.cpp | AnimFileFormat_t | 3 / 2 | no; **GAME_PTR32 in place (done)** | 12 relocations | LE, swapped |
| BIG archives | locatbig.cpp | BIG header, entries | 3 / 0 | no | none (offsets used as numbers) | BE, read by helper |
| animation plug-ins | anim_callback.cpp | plug-in layouts | 2 / 0 | no | none | either (swapped when the version shows the other order) |
| sound table event/anim files | soundtable.cpp | key, parameter, entry tables | 1 / 1 | in-file, GAME_PTR32 (2026-11-17) | keys, parms, entries | LE, swapped |
| script schedules (BIF) | bsbifunc_schedules.cpp | BIFFile | 1 / 1 | no | 1 relocation `(int)` | LE, swapped |
| text (pumhandler text/index, config, TibText) | pumhandler.cpp, configfile.cpp, TibText.cpp | bytes / index | - | n/a | none | n/a |

"?" = not examined yet. A format is only finished when every view of it is on the header
(ptr32.md "A format is converted only when every view of it is").

## Converted

### Level contents (levelfile.lfc), 2026-12-05 [port dA]

`include/game/LevelFileContents.h`: `LevelFileContentsHeader` (version, checksum, count,
`GAME_PTR32` entry table), `LevelFileContentsStruct_` (type, pair count, `GAME_PTR32(TLTPair)`
data), `TLTPair` (type, `int value`; a value of field type 0 or 4 is a relocated 32-bit address,
read with `GAME_FROM_ADDR32`), `enum TLTResourceID`, the three lookup functions, and
`TLT_RESOURCE_DATA(T, entry)` for reading an entry's pairs through a resource type's record view.
Byte order documented: little-endian on the disc, swapped by the loader.

- Loader: toilet.cpp reads the header and pairs through the shared structs; relocations go
  through `GAME_ADDR32`/`GAME_FROM_ADDR32`; `ChangeEndian` is empty under `GAME_LITTLE_ENDIAN`.
  Byte notes: the lookup compares the pair value signed (cmpw) and the loader's null test is
  unsigned (cmplwi), so the value is `int` and the loader tests `*(unsigned int*)&pair->value`;
  an anonymous union for the two views renumbers the unit's `@` labels in other units
  (projectilebullet's stripped object list), so the header has none.
- Users, 24 units, all VERIFIED with one_unit.py: AnimObjFactory, Pause, UserInterface_init,
  UserInterface_timestamp, bsbifunc_fog, bsbifunc_schedules, bsutil, bulletfactory,
  compartment_sharedsize, decal, decal_reset, mainloop_game, objcreate, player_respawn,
  player_weapon_object_head, projectilebullet, pumhandler, shadow, skybox, sound, soundtable,
  staticobjfactory, thrown_obj, weaponfactory. Each dropped its own entry view (13 of them
  declared `LevelFileContentsStruct_` with a typed data pointer; 11 declared
  `TLT_FindNextResourceByType` returning their own view type: `TLTResourceView*`,
  `LevelResourceView*`, `PauseResourceView*`), and reads its record through `TLT_RESOURCE_DATA`;
  the record views' name fields are now `GAME_PTR32`. Units without `include/` on their path got
  it (player_respawn, weaponfactory, objcreate, compartment_sharedsize, shadow).
- PC check (clang -fsyntax-only with the port's flags and game_types.h, scratch/port1/dA/pc.sh):
  no new errors in any of the 25 files; toilet.cpp 6 -> 2 (the remaining two are DwiHashMap.h).
- Not converted: research/drafts/InitMultiplayer.800a6408.cpp (a draft, own view).
- The per-type records (tltheader.h in the original) stay per-unit views; several units view the
  same type (11 = level settings, 13 = player/level resource) with different partial layouts.
  Merging them into one record per type is the next step for this format.

### Skeleton (CharSkel_t), 2026-12-05 [port dA]

`include/game/CharSkel.h`: `CharSkel_t` (1792 bytes: header, 80 entries, 80 orientation triples),
`CharJoint_t`, `CharJointHierarchy_t`, `CharBone_t`, `CharSkelEntry_t`, `CharSkelShorts_t`; the
stored offsets (hierarchy, joints, bones, bone matrix, node parent/children) are `GAME_PTR32`, the
joint's own offset stays an `int` holding a 32-bit address. Byte order documented (little-endian
on the disc, swapped once by CharRelocateSkeleton, flag 0x8000).

- Loader skeleton.cpp: relocations written `GAME_FROM_ADDR32(T, GAME_ADDR32(skel) +
  GAME_ADDR32(field))`. `*(int*)&field` instead of `GAME_ADDR32(field)` costs CharRelocateSkeleton
  one instruction (the bones loop schedules differently); `GAME_ADDR32(field)` is the original
  `(int)field`. On the PC that reads a not-yet-relocated Ptr32 through fromAddr32/toAddr32, which
  round-trips the raw offset (see question 5). `CharSkelShorts_t::EndianSwap` is declared in the
  header and defined inline in skeleton.cpp (after its ChangeEndian helpers).
- Users moved: dmesh (the joint record behind a joint's offset is its `CharJointView`, read with
  `GAME_FROM_ADDR32`; its `data` field is now `GAME_PTR32`, who relocates it is not known),
  dmcluster (the orientations are `shorts`), animskinned (`jointcount`, `shorts[i].v`). dmesh's
  removed view had an anonymous struct, so its two stripped `@` labels in config/GMFE69/dmesh.json
  are renumbered (@291/@292 -> @290/@291). All five units VERIFIED.
- The other units only name `CharSkel_t` (pointer parameters, forward declarations).

### Static mesh (StaticMesh), 2026-12-05 [port dA]

`include/game/StaticMeshFile.h`: `StaticMesh` (header, 48 bytes), `MSHChunk`, `MSHNode`,
`MSHDisplayList`; every stored offset is `GAME_PTR32`. Byte order documented (big-endian, never
swapped by the game). The material records (`CMSHMatBin`, constructed in place over the file) and
the attach node (`MSHAttachNode`: a `CMatrix` and a CRC; both its users keep their own CMatrix
view) stay in the units (questions 7, 8).

- Loader staticmesh_init.cpp: on the header; the display list's array addresses written into the
  GX command list are `GAME_ADDR32(field) & 0x3fffffff` (on the PC that is the game-memory offset,
  Aurora's physical address); `base = GAME_ADDR32(m_mesh)`. The chunk's display list is relocated
  through the shared `offsetPtr<void>` copy, written `offsetPtr(*(GAME_PTR32(void)*)&chunk->list,
  base)`: on the GameCube that is the original call, on the PC it does not compile until
  `Ptr32<void>` does (question 8), on purpose rather than a silent 8-byte write.
- Users moved: staticmesh_draw (its `MSHData` view is `StaticMesh`), Soldier_object_attach and
  Soldier_object_bounds (`AttachListView` is `StaticMesh`, `AttachPointView` is the unit's
  `MSHAttachNode`). include/ added to staticmesh_init and staticmesh_draw. All four VERIFIED; PC
  errors unchanged except staticmesh_init (one `(int)m_mesh` error gone, the deliberate
  `Ptr32<void>` one added).
- Left: staticmesh_mshnode_copy.cpp keeps its `MSHNode` (copy constructor, `CVector3` members; all
  32-bit fields, so its layout is already right on the PC).

### Collision database (CDB), 2026-12-05 [port dA]

`include/game/CDBFile.h`: `CDB` (116-byte header), `CDBVector`, `CDBNode`, `CDBTriGroup`,
`CDBPlane`, `CDBLeafNode` and `CDBBranchNode` (both derived from `CDBNode`, as three units had
them); every stored offset `GAME_PTR32`; byte order documented (big-endian, never swapped). The
group's word at +16 is its triangle count, negated while marked (four units called it `m_mark`,
the loader `m_count`; one name now).

- Loader cdbobject_init.cpp (`base = GAME_ADDR32(m_db)`), and cdbobject_leaf, cdbobject_intersect,
  cdbobject_trigroups, cdbobject_line, cdbobject_csg, cdbgeom_triangle_ctor, surfacetype (the
  material record, its `SurfaceTypeEntryView`, is now the unit's `CDBMaterial`): 8 units, all
  VERIFIED. PC-only spellings that keep the bytes: node children cast through `(CDBNode*)` before
  the derived cast, triangle iterators typed `GAME_PTR32(CDBTri) const*`.
- CDBTri (2026-12-06, dA2): on the header too. Three `GAME_PTR32(CDBVector)` vertex pointers and
  the info word at +12 as the named union `CDBTriInfo`: `m_word` (`CDBTriTexIndex`: 11 bits, the
  11-bit texture-swap index, 10 bits; compartment_fastvec_tri reads it as a word) and `m_bytes`
  (`CDBTriFlags`: two bytes, then in the byte at +14 the index's low six bits, `m_passThru`,
  `m_noLine`; the walkers read it as a byte). The union keeps both access widths (a single
  word bit-field would turn the walkers' `lbz` into `lwz`). cdbobject_init, cdbobject_leaf,
  cdbobject_intersect, cdbobject_trigroups, cdbgeom_triangle_ctor, cdbgeom_triangle_line and
  compartment_fastvec_tri dropped their views (triangle_line's `m_flag1..7` were unused; its
  `m_flag1` is `m_passThru`). All 10 CDBFile.h users VERIFIED; PC errors unchanged or fewer.
  The CDB format is now fully on the header.

### Compartment geometry (CPT), 2026-12-05 [port dA]

`include/game/CPTFile.h` (includes CVector3.h; every user already was on it): `CPTHeader` (the
symbol's name; compartment_init and compartment_draw called it `CPTData`), `CPTNode` (oriented
box, two children, chunks, swaps, the shadow-visibility bit), `CPTChunk`, `CPTTexSwap`,
`CPTDisplayList`; every stored offset `GAME_PTR32` (the swap table is
`GAME_PTR32(GAME_PTR32(CPTTexSwap))`); byte order documented (big-endian, never swapped).
CCPTMatBin records stay per unit (built in place, question 7).

- Loader compartment_init: `base = GAME_ADDR32(m_data)`, GX array addresses
  `GAME_ADDR32(field) & 0x3fffffff` (the swap writer's masked normals through
  `GAME_FROM_ADDR32`), display lists relocated as `offsetPtr(*(GAME_PTR32(void)*)&...)` and
  commands as `offsetPtr(*(GAME_PTR32(gcVertex)*)&...)` (the original `(void*&)`/`(gcVertex*&)`
  casts would be silent 8-byte writes on the PC).
- Users moved: compartment_draw (`m_root` is `m_nodes`), compartment_render (its `CPTDrawNode` is
  a `CPTChunk`: node viewed as the light owner, material, list), compartment_intersect and
  compartment_nodeshadows (`CPTNode` with its `Extent` helper; `m_items20` is `m_chunks`),
  compartment_ctor (`CPTHeader`'s bins, cast to its `CCptBin` list view), compartment_reset (its
  `CPTHeaderItem` is `CPTTexSwap`: `m_current` = `m_bin`, `m_initial` = `m_alternate[0]`,
  `m_byte29` = `m_cached`, `m_flag` = `m_enabled`). 7 units, all VERIFIED; PC errors only drop
  (compartment_init keeps the CCPTMatBin ones and gains the deliberate `Ptr32<void>` one).
- Texture swaps (second landing): compartment_texswap's `CCompartmentGeometry` was `CPTHeader`
  (+40 = the swap table) and its `CDBTri` was `CPTTexSwap` (material at +8, five frames at +0x14,
  delay, countdown, state byte at +0x2b). compartment_fastvec_tri had merged that record with the
  real CDB triangle (whose word at +12 holds the 11-bit texture-swap index, read through
  `dwi::fast_vec<const CDBTri*>`): it now keeps only the triangle's index view and reads swaps as
  `CPTTexSwap`. The header's state byte is `CPTTexSwapState` (named union of the byte and
  `CPTTexSwapBits`: m_reverse, m_kind, m_count), +0x28/+0x29 are `m_delay`/`m_countdown`; the
  loader's former names (`m_numAlternates`, `m_enabled`, `m_cached`) map onto those (Init's
  cache restore sets the countdown and the direction bit). Both units and the loader, reset and
  the other CPT users re-VERIFIED.

### Motion data (.mvd), 2026-12-06 [port dA2]

`include/game/MotionData.h` (includes CVector3.h and CQuaternion.h): `MotionData` (16-byte header:
an unswapped word, `ticks`, `count`, `transform`, then the keys) and `MotionKey` (a 16-byte
`CVector3` position and a `CQuaternion`, 32 bytes). No stored offsets; every field is 32 bits, so
the layout is the PC's too. Byte order documented (little-endian, swapped once by
PatchUpMVDFile; the word at +0 is never swapped or read).

- Loader staticobjfactory_patchmvd: dropped its own CVector3 view (a `CVector3Data` double-pair
  union) and moved onto the shared CVector3.h; the vector's swap, which has no symbol, is a
  file-local `inline void EndianSwap(CVector3&)` (the shared header has no EndianSwap). Its
  `data04`/`relative`/`frames` are `ticks`/`transform`/`keys`.
- Users moved: hierobject and static_obj_type (identical views, `keys` was `unsigned char[4]`),
  staticobjfactory (its `data04/08/0c`, `m_frames` view; the header is included after
  CVector3.h, a forward declaration stays where the view was). objcreate_swap and
  staticobjfactory_helmet only name the type. All four VERIFIED; PC errors 0 before and after.
- Name: the key's real name is `CStaticObject::MotionFrame` (the CStaticObject constructor's
  mangled parameter; declared, not defined, in game/CStaticObject.h). The header calls it
  `MotionKey` because MotionData.h cannot see CStaticObject; staticobjfactory still casts
  `keys` to `CStaticObject::MotionFrame*`. Defining the nested struct as this layout (or a
  typedef the other way) is for whoever next touches CStaticObject.h.

### Texture pack (CTexturePack), 2026-12-06 [port dA2]

`include/game/CTexturePack.h`: the 16-byte pack header (a word, `count`, the name table
`GAME_PTR32(CTexturePackName)` where `CTexturePackName` is `char[16]`, so the GameCube type stays
`char (*)[16]`, and the texture table `GAME_PTR32(GAME_PTR32(CTexture))`), with the constructor
and FindTexture. Byte order documented (big-endian, never swapped).

- Loader texpack.cpp: on the header; the base is `GAME_ADDR32(this)` (was
  `reinterpret_cast<int>(this)`). PC errors 4 -> 0 (`CTexture::m_shape` is still a `void*` in
  CTexture.h and relocated through `offsetPtr<void>`: question 7/8, not touched).
- Users moved: AnimObjFactory (declared `void* FindTexture`), dmesh (`int FindTexture`; its
  CPartBin's `m_texture` word holds a name index from the file and then the texture, now
  written `GAME_ADDR32(pack->FindTexture(name))`), player_weapon_object_head (methods only).
  All four VERIFIED; PC errors unchanged for the users.
- Left: the CTexture records (question 7) and the dynamic mesh's CPartBin texture slot (that
  format is not converted yet).

### Animation (.emt, AnimFileFormat_t), 2026-12-06 [port dA2]

Converted in place, no shared header yet: animemot.cpp is the loader (AnimFileRelocate: swap,
version check, relocation), the copier (CopyAnimFileFormatStructureToDynMem builds a copy of the
meta-data in its own block) and the query functions, and it views the file three times (the
copier's `AnimEmot*`/`Anim*` structs, the queries' `AnimFile*` structs, the relocator's `Rel*`
structs). Every stored pointer in all three is now `GAME_PTR32` (states, animations, frame
table; each state's anims, info, transitions; each animation and its compressed data with its
two tables; each transition's blob, each state-anim's plug-in data). The copy's pointers point
into game memory (DWI_alloc), so 32 bits is right for them too.

- Relocations `(T*)((char*)field + (int)file)` are `GAME_FROM_ADDR32(T, GAME_ADDR32(field) +
  GAME_ADDR32(file))` (operands kept in order), pointer differences
  `GAME_ADDR32(a) - GAME_ADDR32(b)`; byte-identical.
- The pointer swap `template <class T> ChangeEndian(T*&)` is now `ChangeEndian(GAME_PTR32(T)&)`
  (same instantiation on the GameCube). Calling the int swap directly instead
  (`ChangeEndian(*(unsigned int*)&field)`) moves AnimFileRelocate's stack temporaries (the
  file's header comment: the typed wrappers set their order), so the template stays.
- The int/short swaps are empty under `GAME_LITTLE_ENDIAN` (as soundtable.cpp).
- animdb.cpp's view: the frame table at +0x18 is `GAME_PTR32(GAME_PTR32(unsigned char))`; the
  table's own address goes to UploadFramesToARAM as
  `(unsigned char*)(GAME_PTR32(unsigned char)*)file->frames` (a no-op cast pair on the
  GameCube). include/ added to animdb.json. mainloop only names the type.
- Both units VERIFIED; PC errors animemot 14 -> 0, animdb 0 -> 0.
- Left for a shared header (include/game/AnimFile.h): the copier's names for a state's +8 and
  +16 lists are swapped against the symbols. AnimFileGetStateAnimList reads +8 (entries: id,
  plug-in data) and AnimFileGetStateTransList +16 (entries: five shorts, blob), and the
  relocator agrees; the copier calls +8 `transitions` (AnimTransition_t {state, blob}) and +16
  `anims` (AnimStateAnim_t {values[5], blob}). The count fields also differ in type per view
  (`int`, `long`, `unsigned int`), which sets signed or unsigned compares, so one merged view
  needs per-loop checks.

### Prop BSP tree (PBSPHeader, _PropBSPNode, _PropBSPLeaf), 2026-12-06 [port dA2]

`include/game/PropBSP.h`: `PBSPHeader` (40 bytes, the root's offset at +0x24), `_PropBSPNode`
(split, two `PBSPNodeOrLeaf` children, two leaf flags), `PBSPNodeOrLeaf` (named union:
`GAME_PTR32` node / leaf, or the stored `int offset`), `_PropBSPLeaf` (48 bytes: four counts, the
x/y extent, five lists). Byte order documented (little-endian, swapped once by the loader).
The inventory's "1 view" was low: four more units declared the leaf (and proxtrig_leafs the node).

- Leaf lists: the two that walkers read through pointers are `GAME_PTR32(unsigned short)`
  (`triggers` +0x20, `covers` +0x28); the other three (+0x1c pairs, +0x24, +0x2c) stay `int`
  32-bit addresses (only the loader touches them; +0x2c is tested `> 0`, signed). The extent is
  `float` (it was `int` in the loader, swapped through `*reinterpret_cast<int*>`).
- Loader propdat (PatchUpPropBSPTreeLeaf/Node): additions `GAME_ADDR32(base) + offset`, list
  reads `GAME_FROM_ADDR32(short, ...)`, empty lists `GAME_ADDR32(&field)`; byte-identical.
  PC errors 49 -> 37 (the rest are the property data, BPD, below in the inventory).
- Users moved: proxtrig_leafs (leaf and node views; walks g_pPBSPHead), proxtrig_messages and
  proxtrig_point (`count` is `triggerCount`), AIFilter_astar (`coverCount`, `covers`; include/
  added). All five VERIFIED; PC errors 0 in the four readers.

### Dynamic mesh (CDMesh), 2026-12-06 [port dA2]

`include/game/CDMesh.h`: the 0x74-byte file header as `class CDMesh` (its five methods; no
vtable), every stored offset `GAME_PTR32` (skeleton references, parts, texture names, node
table, variants, part indices, joint names and positions, three vertex-stream tables); version
6.1.3 at +4..+7; byte order documented (big-endian, never swapped). The parts are CPartBin
images built in place by placement new (a runtime class with a vtable, question 7), so only a
forward declaration is in the header; their own offsets (+0x30 vertices, +0x34) and render-list
links stay in dmesh.cpp.

- Loader dmesh.cpp: CDMesh::Init's relocations are `GAME_FROM_ADDR32(T, GAME_ADDR32(field) +
  GAME_ADDR32(this))`; `(int)m_parts` stores into the render bins are `GAME_ADDR32(m_parts)`.
  Its unnamed +0x3c/+0x40/+0x44 are dmgeom's node table, variants and part indices. PC errors
  39 -> 14 (the rest: CRenderBin/CPartBin links and a virtual's return type, not this format).
- Users moved (types unified, pointer casts at the use sites per ruling 5): dmcluster
  (`m_orientSource` = `m_version`, `m_synth` = `(DMSynthEntry*)(unsigned char*)m_refs`,
  `m_orients` = `(CharOrient3_t*)(short*)m_jointPositions`), AnimObjFactory (`m_minor` =
  `m_version`, part bytes through `(unsigned char*)(CPartBin*)m_parts`, names through
  `(char (*)[16])(char*)m_textureNames`), dmgeom (its node fields), Moh2 (methods only),
  animated (its `CDMeshMaterialView` is now its partial `CPartBin` view: a cast at each use
  changed the `[index]` store's addressing, `stwx` instead of `add`+`stw`, so the view takes the
  real record name instead). All six VERIFIED; PC errors 0 in the five users.

### UIStudio screen data (UISScrData_t), 2026-12-06 [port dA2]

Converted in place, no shared header yet. The screen file (ResLoadScreen, IStudioFuncs.cpp) is
relocated by PatchScrData (UIStudio.c) when its control table offset is below the file's own
address: the controls, each control's state record, sub-control (map) table, each sub-control
and its event refs and their code addresses, the event links, the map table and the
records it points at, the fixup list (each fixup turns a map index in the file into that map's
address) and the objects. Three files declare these records: UIStudio.c (all of them, with the
pre-relocation views `UISControlEntryView`, `UISSubControlView`, `UISEventRefView`,
`UISEventLinkView`, `UISMapView`, `UISObjectView`), UISUtils.c (`UISControl_t`, `UISMap_t`,
`UISEventEntry_t`, `UISScrData_t`, `UISControlList_t`) and UISStack.c (`UISScrData_t`: the map
table as `char*`).

- Every stored pointer in those records is `GAME_PTR32` (the event code address `pc` is
  `GAME_PTR32(unsigned char)`: script byte code, and `Ptr32<void>` doesn't compile, question 8).
  Code-address fields that the views already hold as `unsigned long` stay so (32 bits).
- PatchScrData: `(T*)((unsigned long)data + (unsigned long)field)` is
  `GAME_FROM_ADDR32(T, (unsigned long)GAME_ADDR32(data) + (unsigned long)GAME_ADDR32(field))`,
  the "already relocated?" test compares `(unsigned long)GAME_ADDR32(...)` (unsigned, as the
  original's `cmplw`), the fixups store `GAME_ADDR32(&data->maps[i])`. Casts from one view to
  another go through the field's own type (`(UISControlColorView*)(UISControlInfo_t*)...`) or
  use the union's other member (`data->entries`). include/ added to the three units.
- All three VERIFIED; PC errors 0 before and after (the old `(unsigned long)` casts compile on
  the PC but truncate or widen silently; that is what the hazard scan listed).
- Not converted: runtime records that hold pointers into the screen data (UISScreen_t,
  UISRateFnc_t's `pc`, UISInfo_t) and the interpreter's 4-byte stack slots (UISStack.c
  `UISParam_t`: pointers in a 32-bit slot; a runtime hazard, not a file format). A shared
  header (include/game/UISScreen.h) would merge the three files' views: UIStudio's
  `UISMapAction_t` {type, state, data} and UISUtils' {type, control} agree on the layout.

## What blocks the other formats (found while measuring)

- Script built-ins (BIF file, bsbifunc_schedules.cpp): each 16-byte `BIFEntry` starts with a slot
  that BSInitBIFuncs overwrites with a *function* pointer (`m_function`); about 75 bsbifunc units
  read the table through their own `BSBuiltinView`. A code address can't live in a 32-bit
  game-memory offset on the PC (question 6).
- Object collision data (AnimObjFactory.cpp, location_collision.cpp, animated_volume.cpp): each
  128-byte box record embeds a `CVolBox` image, vtable slot included (`unknown00[4]` at +0), and
  `CVolBox::EndianSwap` runs on it in place. On the PC a class with a vtable has another layout,
  so the record can't be the runtime class (question 7).
- Texture packs (texpack.cpp; the pack header is converted): the in-file `CTexture` records are
  the runtime class `CTexture` (`Set` fills them in), and `shape` is relocated through the shared `offsetPtr<void>` copy
  (propdat.cpp). `GAME_PTR32(void)` doesn't compile on the PC (`Ptr32<void>::operator*` forms
  `void&`), and typing it `ShapeFile` would instantiate another weak `offsetPtr` on the GameCube.
- Compartment / CDB / static mesh: the largest pointer sets (offsetPtr 28 + 12 + 17), big-endian
  raw; they wait on question 1 for the byte order, but their `GAME_PTR32` fields don't.

## Questions for the maintainer / port (not decided here)

1. Big-endian ("BE, raw") formats: the port's note (moh-frontline-pc research_notes/
   64bit-loaded-data.md "Endianness") recommends `BE<T>` field types in the on-disc structs. Is
   that the decision? Until it is, the decomp's shared headers only document the byte order and
   leave the fields as plain `int`/`float`.
2. Little-endian formats: the PC skips the game's swaps (`GAME_LITTLE_ENDIAN`). This assumes the
   PC reads the GameCube disc's files unchanged. Confirm (a PC data set re-exported by tools
   would change it).
3. `TLT_LoadFileFromLevelBigFile` (and the other TLT loaders) are still declared with different
   return types per unit (`char*`, `const char*`, `void*`, `ShapeFile*`). Harmless for the
   GameCube and Itanium mangling; MSVC mangles return types, so a Windows link would see
   different symbols. Should the TLT functions get one shared declaration (needs casts at the
   call sites)?
4. `g_pNumLevelFileContents` is an `int*` global that the loader sets to the entry *count*
   (`(int*)header->count`), as in the original. The port sees an int-to-pointer cast there.
5. Relocations read a not-yet-relocated offset field as `GAME_ADDR32(field)` (skeleton.cpp), which
   on the PC goes through `fromAddr32`/`toAddr32` and gives the raw offset back (debug builds check
   it against the game memory size, which a file offset passes). Does the port want a separate
   macro for "the field's raw 32 bits" (e.g. `GAME_RAW32(field)` = `.raw()` on PC, `(int)field` on
   the GameCube)? toilet.cpp uses `*(int*)&field` where that keeps the bytes.
6. BIF built-in table: the loaded file's 32-bit `m_function` slot holds a code pointer at run time.
   On the PC: a side table indexed by entry, a 32-bit index into g_BIFCRCArray, or another scheme?
7. Disc records that embed runtime class images (CVolBox in the object collision data, CTexture in
   texture packs): convert at load into native objects, or keep the image and give the class a
   PC layout without the vtable slot? (Affects how the decomp should declare those records.)
8. `GAME_PTR32(void)`: `pc::Ptr32<void>` doesn't compile (`T& operator*` with `T = void`). Files
   relocate untyped fields through the one shared `offsetPtr<void>` instantiation (static mesh
   chunks, texture pack shapes, CPT lists), and typing those fields differently would instantiate
   new weak `offsetPtr` copies on the GameCube. Can the port make `Ptr32<void>` valid?
