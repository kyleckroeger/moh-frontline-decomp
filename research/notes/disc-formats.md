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
| level contents (levelfile.lfc) | toilet.cpp TLT_LoadLevelContentsFile | header, entry (LevelFileContentsStruct_), pair; per-type records (all read types shared, dB3) | 25 / 25 | **game/LevelFileContents.h (done)** | header.entries, entry.data, pair value of types 0/4 (names); record views' name fields | LE, swapped |
| static mesh | staticmesh_init.cpp, staticmesh.cpp | StaticMesh, mesh nodes | 28 / 5 | **game/StaticMeshFile.h (done; material image CMSHMatBinRecord in CMSHMatBin.h, ruling 8)** | 17 offsetPtr fields (staticmesh_init) | BE, raw |
| UIStudio screens | IStudioFuncs.cpp, UIStudio.c | screen data, controls, maps, events, objects | 20 / 3 | **game/UISScrData.h (done, dB3)**; GAME_PTR32 in place | 17 in UIStudio.c (PatchScrData) | BE, raw |
| AEMS sound banks | sound.cpp, saems*.c, snddrv.c | system, bank (MODULEBANK), module and component records | 19 / 5 | **game/AEMSModuleBank.h (MODULEBANK dB3; stream table, player definitions dB4)**; GAME_PTR32 in place (done) | 21 relocations in saems.c | BE, raw (EA) |
| EA sound banks (patches, samples) | sbadd.c SNDbankadd, sbasync.c | BANKVER5 header, self-relative patch table; SNDBANKSLOT (run time); SNDIPATCHHEADER (parsed timbre) | 17 / 16 | **game/SNDBank.h (dB5)** | none (patch offsets self-relative, added on use) | BE, raw (EA) |
| weapon parameters | weaponfactory.cpp | weapon property records | 18 / 14 | **game/WeaponProperties.h (done)** | +0x28 mesh, +0x40 sprite (run-time pointers the game writes) | LE, swapped (27 ChangeEndian) |
| shape files (decal, skybox, particles) | texture_load.cpp, decal, skybox | ShapeFile | 17 / 4 | **game/ShapeFile.h (done; texture image CTextureRecord, ruling 8)** | first shape at +0x14, added on use | BE, raw |
| collision database (CDB) | compartment_sharedsize.cpp, cdbobject_init.cpp, cdbobject_offsetptr.cpp | CDB, groups, leaves, branches, tris | 11 / 11 | **game/CDBFile.h (done)** | 12+7 offsetPtr | BE, raw |
| fonts (.gfn) | font.cpp (CFont), MakeFont | FONT, FONTCHAR | 10 / 7 | **game/FontFile.h (done; all 7 views, dB4)** | shape offset (+0x1c, added on use); CFont slot +0x70 | BE, raw |
| skeleton | skeleton.cpp CharRelocateSkeleton | CharSkel_t, joints, hierarchy | 9 / 4 | **game/CharSkel.h (done)** | joint, hierarchy, bone pointers | LE, swapped |
| prop BSP tree | propdat.cpp LoadPropBSPTree | PBSPHeader, nodes, leaves | 8 / 5 | **game/PropBSP.h (done)** | node/leaf links, 5 leaf lists | LE, swapped |
| compartment (CPT) | compartment_sharedsize.cpp, compartment_init.cpp, compartment_offsetptr.cpp | CPTHeader, nodes, chunks, swaps, display lists | 9 / 9 | **game/CPTFile.h (done; material image CCPTMatBinRecord, ruling 8)** | 28+9 offsetPtr | BE, raw |
| dynamic mesh | AnimObjFactory.cpp, dmesh.cpp | CDMesh | 7 / 6 | **game/CDMesh.h (done; part image CPartBinRecord, ruling 8)** | 11 header offsets + 2 per part | BE, raw |
| motion data (.mvd) | staticobjfactory_patchmvd.cpp | MotionData, frames | 6 / 4 | **game/MotionData.h (done)** | none | LE, swapped |
| property data (BPD) | propdat.cpp PatchUpAllPropertyData | BPDHeader and ~12 record types | ~41 units view a record | **game/BPDRecords.h + BPDFile.h (19 units; the rest keep views that disagree in type, see the dB sections)**; every pointer field in a view of the core GAME_PTR32 | 23 offsetPtr instantiations | LE, swapped (291 ChangeEndian) |
| texture pack | texpack.cpp | CTexturePack | 4 / 4 | **game/CTexturePack.h (done; CTexture image as CTextureRecord, ruling 8)** | 5 offsetPtr | BE, raw |
| object collision data | AnimObjFactory.cpp | CObjLocationCollisionData, boxes | 4 / 3 | **game/ObjLocationCollision.h (done; CVolBox image as the plain CVolBoxRecord, ruling 8)** | none | LE, swapped |
| bullet parameters | bulletfactory.cpp | bullet property records | 3 / 0 | **game/BulletProperties.h (done, hB8: projectile 64 B, thrown 76 B)** | +0x2c sprite (GAME_PTR32, written at load) | LE, swapped |
| animation (.emt) | mainloop.cpp, animemot.cpp | AnimFileFormat_t, state/animation lists, plug-in records | 10 / 1 | **game/AnimFile.h (done, dB4)** | 12 relocations | LE, swapped |
| BIG archives | locatbig.cpp | BIG header, entries | 3 / 0 | no | none (offsets used as numbers) | BE, read by helper |
| animation plug-ins | anim_callback.cpp | plug-in layouts | 5 / 1 | **game/AnimFile.h (per-kind records, dB4)** | none | either (swapped when the version shows the other order) |
| sound table event/anim files | soundtable.cpp | key, parameter, entry tables | 1 / 1 | in-file, GAME_PTR32 (2026-11-17) | keys, parms, entries | LE, swapped |
| script schedules (BIF) | bsbifunc_schedules.cpp | BIFFile, BIFEntry | 77 / 1 | **game/BIFFile.h (done; function slot behind GAME_BIF_FUNCTION, ruling 8)** | 1 relocation, GAME_PTR32 | LE, swapped |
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
- The per-type records (tltheader.h in the original) stay per-unit views, except types 11 and 13
  (below).

Per-type records 11 and 13, 2026-12-06 [port dB2]: game/LevelFileContents.h declares a record
as its pairs, a field being a whole pair (`TLTPair`, `TLTFloatPair`, `TLTStringPair` with a
`GAME_PTR32(const char)` value; readers use `.value`): `TLTSettingsResource` (type 11: the fonts,
the parameter files per difficulty and for multiplayer, the thrown-object recycle limit, the dump
collision radius) and `TLTLevelResource` (type 13: the bullet texture, the six sky box faces, fov,
fog, clear and ambient colours, three lights as `TLTLightPairs`, the texture pack, soldier and
object-pool limits, the compass flag, the script message list size). Names inferred from the
readers. Units moved, own views or raw offsets gone: bulletfactory, weaponfactory, Pause,
UserInterface_timestamp, UserInterface_init (two raw `+0x1d4`/`[3]` reads), pumhandler (three
raw indices), objcreate (two raw offsets), staticobjfactory (thrown and pool views), mainloop
(LevelSettingsView and its LevelValue/LevelFloat/LevelLightView), bsbifunc_fog,
projectilebullet, player_weapon_object_head, skybox, and the type-13 reads of bsutil and
AnimObjFactory (their shared views keep the fields other types use). All VERIFIED.

Per-type records 9, 10, 19, 21, 2026-12-06 [port dB3]: the object definitions, in the same
pair style (`TLTNamePair` added: a `GAME_PTR32(char)` name the readers pass as `char*`).
- `TLTAnimObjectResource` (type 9, animated objects: soldiers, the player models): skeleton, mesh,
  texture, head mesh/texture, morph target, head node state, the helmet's static mesh and
  offset, three collision files (hard/medium/easy), `id` (+0x70), the helmet values (+0x78..).
  AnimObjFactory's `LevelObjectInfo` and `LevelFileInfo` (`fields[15..19]`) views and
  staticobjfactory's `AIDefView` (the helmet mesh becomes a thrown-object template) are gone.
- `TLTStaticObjectResource` (type 10, static objects): mesh, `id` (the key
  TLT_FindNextResourceByTypeAndVal matches), flags, no lighting/fog, motion, and the thrown
  physics: friction, restitution, min roll speed, `recycled`, lifetime, impulse scale.
  staticobjfactory's `StaticDefView`/`ObjectDefinitionView`, thrown_obj's
  `ThrownPropertiesView` and AnimObjFactory's ".msh" count are on it.
- `TLTPlayerWeaponResource` (type 19, player weapons): skeleton, mesh, static mesh, the three
  sprites, name, `id`, then the values AllocateObject copies to CPlayerWeaponObject (named after
  those members: flashEffect, offset/rotation/scale[3], zoom, zoomType, flashScale, ...).
  AnimObjFactory's `LevelWeaponInfo` and `fields[3..26]`, staticobjfactory's `LevelDefView`,
  player_respawn's crc read are on it.
- `TLTVariantObjectResource` (type 21, static objects with variants; variant 0 may be an AI
  tank): count, id, hasAI, no lighting/fog, then `TLTObjectVariant variants[]` (mesh, flags,
  motion). staticobjfactory indexes the variants' pairs from the record start as before
  (`TLT_RESOURCE_DATA(TLTPair, r)[i * 3 + 6]`; `variants[i].motion.value` reorders the
  address arithmetic). Its `VariantDefView`, `LevelField` and `LevelFileInfo` are gone; the
  unit's stripped `@` labels renumbered (the local view's anonymous union cost one).
- Types 11/13 gain fields from player_respawn (its `LevelResourceData` view is gone): type 11
  `crossHair` (+0xe8), `playerValues[3]` (+0x1d8, floats), `explosionVelocityScale`/
  `explosionHeightScale` (+0x1f8); type 13 `startCrouched` (+0x1c8), `weaponSpeedScale`
  (+0x1d8, a float).
All 25 LevelFileContents.h users VERIFIED; PC clang errors in their 25 sources 14 -> 14.

The rest, 2026-12-06 [port dB3]: `TLTFileResource` (one file name: types 1 BIF, 2/3 compartment
database and header, 4 prop BSP tree, 5 property data, 7 scripts; bsbifunc_schedules,
compartment_sharedsize, bsutil), `TLTSoundResource` (type 12: system, banks, music, the event and
animation tables; sound, soundtable), `TLTDecalResource` (type 20: count, then six pairs per decal
type; decal reads each type's name through the `TLTStringPair` array, as its view's union did;
its stripped `@` labels renumbered), the type-13 shadow settings (`hasShadow`, `shadowImage`,
fade/alpha/projection/scale/z-delta floats at +0x208..+0x24c) and type 11's `shadowImage`
(+0x190) from shadow; UserInterface_init's raw `[7]` is `multiplayerFont`. No reader of a
level-contents record keeps its own view now (type 22, the multiplayer weapon set, is only looked
up, not read; research/drafts/InitMultiplayer still has one). All 25 users VERIFIED; PC errors in
those 9 sources 6 -> 6.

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
- Bone readers, 2026-12-06 [port dB4]: Soldier_object_draw, _bounds, _cleanup and
  player_weapon_object_head had a `SkeletonView`/`SkeletonNodeView` (count +0x10, 24-byte nodes
  at +0x14: name, bone matrix index, matrix): CharSkel_t's bones. CharBone_t's fields are named
  from them (`name`, `boneIndex`; `matrix` was already). Soldier_object_cleanup's +0xc list is
  the joints: its parent lookup reads the joint's 32-bit address as
  `GAME_FROM_ADDR32(BoneDataView, skeleton->joints[bone].offset)` (the dmesh form), and its
  view's `Find` is a static inline `FindBone(const CharSkel_t*, const char*)` (-1 when absent;
  player_weapon_object_head's `Find`, returning the count, was unused). 40 CharSkel.h users
  VERIFIED; PC errors 0 -> 0.

### Static mesh (StaticMesh), 2026-12-05 [port dA]

`include/game/StaticMeshFile.h`: `StaticMesh` (header, 48 bytes), `MSHChunk`, `MSHNode`,
`MSHDisplayList`; every stored offset is `GAME_PTR32`. Byte order documented (big-endian, never
swapped by the game). The material records (`CMSHMatBin`, constructed in place over the file; declared in
`include/game/CMSHMatBin.h` since 2026-12-06, hC, 0x70 bytes) and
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
  32-bit fields, so its layout is already right on the PC). (Gone since: hC merged that unit into
  staticmesh.cpp, which uses the header's MSHNode.)
- More readers, 2026-12-06 [port dB4]: views that never named StaticMesh. player_mmg
  (`MeshDataView`), attachobject (`MeshDataView`), bsbifunc_mpprompt and bsbifunc_dump (their
  "SkeletonView" was the mesh: attach nodes at +0x28, count +0x2c) read the attach nodes; now
  `StaticMesh` (`attachNodes`, `attachNodeCount`; native pointers before, wrong on a 64-bit
  host). Their node views are local `MSHAttachNode` definitions (matrix, CRC) like
  Soldier_object_attach's: the header can't define it until every reader is on CMatrix.h (the
  two Soldier_object units still have their own CMatrix). attachobject and the two bsbifunc
  units compare the CRC signed (`int`; `unsigned` changes cmpw to cmplw), player_mmg and
  Soldier_object_bounds unsigned. objcreate_swap's `MeshDataView`/`BoxAxesView` (+0x20, the
  box's axes and centre) is the root `MSHNode` (`nodes`, axis0..2, center). static_obj_type's
  two views were unused (removed). thrown_obj keeps its view (its root-node box is read as a
  CVolBox, and the unit has its own CVector3, so MSHNode's CVector3 members are not visible).
  7 units VERIFIED; PC errors 0 -> 0.

- Attach nodes and the last mesh-data views, 2026-12-06 [port dB5]: StaticMeshFile.h now defines
  MSHAttachNode (CMatrix `m_matrix`, `int m_crc`, 12 bytes) under `#ifdef GAME_CMATRIX_H` (as MSHNode's
  vectors sit under GAME_CVECTOR3_H), so attachobject, player_mmg, bsbifunc_mpprompt and
  bsbifunc_dump dropped their copies (player_mmg's `unsigned int` CRC compiled the same as `int`).
  thrown_obj's and hierobject's `MeshDataView` (a "box" at +0x20 read as a CVolBox, attach points at
  +0x28 as `AttachPoint`) was the StaticMesh header: +0x20 is `nodes`, and the box they read is the
  root MSHNode's `axis0..2`/`center` (the CVolBox view only lined up because the node's box sits at
  the same offsets as CVolBox's members); +0x28/+0x2c are `attachNodes`/`attachNodeCount` (hierobject
  looks the id up in `m_crc`). Both now use `StaticMesh*` with no cast. Before this, both units'
  views held native pointers inside the file image (wrong offsets on a 64-bit host). Soldier_object_
  attach/_bounds keep their MSHAttachNode (own CMatrix view, item 1). 6 units + the other 4
  StaticMeshFile.h users VERIFIED; PC errors unchanged (0; staticmesh 10).
- BPDFile.h, decision (w): MOH_particle_Struct `shape` stays `GAME_PTR32(void)`. It points at a
  ShapeFile, but its one reader (CPropertyParticleSystem's texture-bin lookup) compares it as void*,
  and propdat's original instantiates only `offsetPtr<void>` for it, so the original declared it
  void*; a ShapeFile type would need a punning cast at propdat's two offsetPtr calls. Commented.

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
  format is not converted yet). Both since done (dB, ruling 8: CTextureRecord, CPartBinRecord).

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
- The copier's names for a state's +8 and +16 lists were swapped against the symbols
  (AnimFileGetStateAnimList reads +8: entries id + plug-in data; AnimFileGetStateTransList
  +16: five shorts + blob; the relocator agrees). Renamed 2026-12-06 (dA2, names only,
  VERIFIED): +8 `anims` (AnimStateAnimList_t of AnimStateAnim_t), +16 `transitions`
  (AnimTransList_t of AnimTransition_t), and the copy inlines with them.
- Left for a shared header (include/game/AnimFile.h): the three views' count fields differ in
  type (`int`, `long`, `unsigned int`), which sets signed or unsigned compares, so one merged
  view needs per-loop checks.
- Shared header, 2026-12-06 [port dB4]: include/game/AnimFile.h holds the file's records and the
  animemot.cpp API. The three animemot views and animdb's are merged; mainloop and anim_callback
  (AnimFilePluginData_t, the plug-in head) include it. Per-loop sign checks: the state and
  animation lists' counts are `long` (the relocator swaps the state count through the long
  wrapper, which sets its stack temporaries, and both relocator loops compare signed); the
  per-state anim and transition lists' counts `int` (signed relocator loops; the copier and the
  queries index them unsigned, so their compares stay unsigned). The copier's frame-count test
  became `index < list->count - 1U` (the relocator's spelling; with a signed count the `1U` keeps
  the unsigned compare). An animation's data is `GAME_PTR32(unsigned char)` (CopyCompressedData's
  symbol takes `unsigned char*`); the relocator views it as AnimCompressedData_t through
  `(AnimCompressedData_t*)(unsigned char*)` casts, and the magic swap stays on the unsigned-int
  wrapper (`*(unsigned int*)(unsigned char*)data`; the int overload moves the temporaries). The
  frame table is `GAME_PTR32(unsigned int)` (game addresses, then ARAM addresses); animdb passes
  its first entry as `GAME_FROM_ADDR32(unsigned char, *file->frames)`. The queries' file view
  read the animation list as a pointer array from +4 (`animations[index + 1]`); now
  `animations->items[index]`, same code. CopyBlob is one overload per blob type (a template
  doesn't deduce through the PC's Ptr32). The query results' run-time lists (AnimTranTransListArray_t,
  AnimFileStateAnimList_t) are only forward-declared there. Not merged: animseq's
  AnimSeqFrameList_t (its own mangled type for the same animation record: frame rate at +0,
  opcodes at +8) and animchan's AnimFrameListHeaderView (+2 flags), both reached through
  AnimFileGetAnimation's result. animemot, animdb, mainloop_game, anim_callback VERIFIED; PC errors
  0/0/0/0 -> 0/0/0/0.
- More views on AnimFile.h, 2026-12-06 [port dB4] (decision (h)): animtran_quickscan's transition
  list was a fourth view of the file's AnimTransList_t (its entry names give the five shorts:
  `from`, `to`, `state`, `low`, `high`; `int` count with signed loops, as chosen). The plug-in
  records are the head plus one record per selection callback: AnimRandomPlugin_t (random_cb),
  AnimTurnPlugin_t (turn_cb), AnimWeaponPlugin_t (weapon_cb), AnimAimPlugin_t, AnimFlocoPlugin_t
  (EndianSwapAnimPlugIn's casts); the callbacks cast the list entry's `AnimFilePluginData_t*` to
  their kind (ruling 5; byte-identical). The query results are on the header too:
  AnimTranTransListArray_t (8 entries, the size of animtran's AnimTran_TransListArray) and
  AnimFileStateAnimList_t (250 entries, animst's 0xbbc-byte static), replacing the views in
  animemot, animdb, animtran_quickscan, animst and anim_callback_finish/_init/_weapon. The
  callbacks' "anim"/"flags" entry fields were the file and the animation id; their
  AnimChanStartAnim/AnimChanSwitchAnimByDuration declarations now take the file as `void*` (was
  `int`, a PC truncation; animchan defines `void*`). animst's `value08` is the state's first
  animation id (`entries[0].id`). 10 units VERIFIED; PC errors unchanged (anim_callback_weapon's 1
  is its own `(unsigned int)weapon` compare). Not merged: anim_callback_weapon's
  FlocoStateInfoView (reads the floco record's steps through a second framing at +0x10 that its
  header comment says the code needs) and the drafts' own views (_AnimTranDoTransition, aim_cb,
  death_cb).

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

- Shared header, 2026-12-06 [port dB3]: `include/game/UISScrData.h` holds the screen-data records
  as UIStudio.c declared them (UISEventEntry_t, the pre-relocation views, UISMapAction_t,
  UISMap_t, UISControl_t/UISControlEntry_t, UISScrData_t, UISControlList_t; the two before/after
  unions stay anonymous: three includers). UISUtils.c dropped its copies (its action's `control`
  is the loader's `data`; the relocated control table is `entries`), UISStack.c its UISScrData_t
  (`count`/`table` are `mapCount`/`maps`, the 12-byte map records addressed as before through
  `(char*)(UISMapView*)maps + n * 12`). All three VERIFIED; PC errors 0 -> 0. The runtime records
  (UISScreen_t, UISControlInfo_t, UISParam_t, UISInfo_t ...) still differ per file (item 1 work).

### AEMS system and module banks (EA), 2026-12-06 [port dA2]

Converted in place, no shared header yet: the five EA files each keep their own views
(saems.c's are the full set). The system file (SNDAEMSI_installsystem) and each module bank
(SNDAEMSI_resolvemodulebank) are relocated in saems.c: the system's parameter, trigger-ref,
trigger and global tables, each trigger's parameter list and three reference lists, each
global's list; the bank's global links, extra block (version 5+), module table, each module's
component definitions, each definition's input links and its kind-specific data (kinds 4, 6, 8,
17, 25, 30). The bank's info record and each module's instance list are allocated at load
(SNDMEMI_allocz) and their addresses stored in the file's 32-bit slots.

- saems.c: those fields are `GAME_PTR32` (`AEMSSYSTEMVIEW`, `AEMSTRIGGERVIEW`,
  `AEMSREFLISTVIEW`, `MODULEBANK`, `AEMSMODULERECVIEW`, `AEMSCOMPRECVIEW`); the definition's
  untyped slots and the bank's extra block are `GAME_PTR32(void)` (kind 4 stores the bank
  itself there; question 8: deliberately a PC compile error until `Ptr32<void>` exists).
  Relocations `GAME_FROM_ADDR32(T, GAME_ADDR32(a) + GAME_ADDR32(b))` in the original operand
  order; the "already relocated?" test `(unsigned int)GAME_ADDR32(bank)`. PC errors 50 -> 5
  (1 the deliberate one, 4 the instance buffers' alignment arithmetic, runtime).
- The other views of the same records: saemsamb and saemsmbf (`MODULEBANK::info`; the patch
  and MIDI banks at file offsets, `GAME_FROM_ADDR32(void, offset + GAME_ADDR32(data))`),
  saemsbnk (`AEMSPLAYERDEFVIEW` = a player component definition: outputs, sound table, and the
  bank that kind 4 stored; `AEMSPLAYERBANKVIEW::bank` is the bank's info record;
  `AEMSPLAYERTABLEVIEW::sounds`), saemsstr (the same player views; the bank's +0x34 extra block
  is its stream table). include/ added to all five. All five VERIFIED.
- Not converted: snddrv.c (its remaining PC errors are DSP/ARAM addresses and DMA staging,
  platform code the port replaces, not this file format); the runtime structs
  (AEMSCOMPDYNAMIC, MODULEINSTANCE, SNDAEMSVIEW).

- Shared header, 2026-12-06 [port dB3]: `include/game/AEMSModuleBank.h` holds MODULEBANK (the two
  views merged: saems.c's version/moduleCount/modules/id/globalLinkCount/globalLinks/info/extra
  and saemsamb/saemsmbf's size, patchOffset, moduleSize, midiOffset, soundBankSize; no offset
  disagreed), AEMSBANKINFOVIEW (saems.c's four fields; the installers read the first two) and
  AEMSGLOBALLINKVIEW. saems, saemsamb, saemsmbf dropped their copies; saemsbnk's
  AEMSPLAYERBANKVIEW was the bank too (`version`, and +0x30 read as `int*`: the info record's
  `soundBank`), so a player definition's `bank` is `GAME_PTR32(MODULEBANK)`. All four VERIFIED.
  PC errors 5/0/0/0 -> 5/1/1/1: the installers and saemsbnk now see `extra`'s `GAME_PTR32(void)`
  (question 8; gone with the port's `Ptr32<void>` specialisation, as for BPDFile.h). Left:
  saemsstr's AEMSPLAYERBANKVIEW reads the same +0x30 info record as a stream file record (+8
  file, +0xc base, where saems.c's has name and user) and +0x34 as its stream table: a per-kind
  union of the info record (decision (g)) or its own view; kept.
- saemsstr merged, 2026-12-06 [port dB4]: no union was needed. SNDAEMSI_resolvemodulebank is called
  with the stream file name and offset (saemsmbf: `SNDAEMSalmbstreamfilename`,
  `SNDAEMSalmbstreamfileoffset`), which become the info record's `name` and `user`; saemsstr's "+8
  file, +0xc base" are those two (SNDSTRM_queuefile, sst.c, takes the name as `char*`). So
  saemsstr reads `def->bank->info->name` / `->user`, and its stream request's `file` is `char*`
  (was `int`, a PC truncation). The bank's +0x34 block is typed `GAME_PTR32(AEMSSTREAMDEFVIEW)
  streams` (saemsstr is its only reader; saems.c only relocates it), so MODULEBANK no longer has
  a `GAME_PTR32(void)`. The player definition (component kind 4: outputs +8, sound table +0xc,
  bank +0x10) and its table are on the header too; saems.c's own copy (plain pointers), saemsbnk's
  and saemsstr's are gone. saems, saemsamb, saemsmbf, saemsbnk, saemsstr VERIFIED; PC errors
  5/1/1/2/2 -> 5/0/0/0/0 (saems.c's 5 are the instance buffers' arithmetic and its component
  definitions' own `GAME_PTR32(void)` slots). Left (run-time, item 1): AEMSCOMPDYNAMICPLAYER (3
  copies) and SNDAEMSVIEW (5 views of `sndaems`, which disagree at +0x10 and +0x24).

### EA sound banks (BANKVER5, SNDBANKSLOT), 2026-12-06 [port dB5]

`include/game/SNDBank.h` holds the bank file header BANKVER5 (name from the mangled
`SNDBANKI_getppatch__FP8BANKVER5i`) and the run-time bank slot SNDBANKSLOT, which ten units each
declared (sballoc, sbhdrsze, sbvalid, sbhdrcpy, sbplay, sbpatinf, sbremove, sbadd; sbasync's
SndBankHeaderView/SndBankSlotView/SndBankFileHeaderView and sbasync_done's SndBankSlotView). No
offset disagreed. Header: patch count +6, `headersize` +8 (sbhdrsze returns it, the asynchronous
loader copies that much, and sbadd downloads the samples from there: the views called it
`sampleoffset`/`headerSize`/`header[2]`), `samplesize` +0xc (`dataSize`, `unknown0c`), the
self-relative patch table from +0x14. The file has no stored pointers. The slot (header, the
sample data in sound memory as `char* samples` (sbasync's `dest`; sbremove's `unsigned int`, now
passed to SNDPLATFORM_memfree as `(unsigned long)`), signed `loading`) is run-time memory; it
keeps native pointers. ssysinit sizes the slot table as `count * sizeof(SNDBANKSLOT)` (was `* 12`,
a heap overflow on the PC). sbasync_done's read-buffer alignment goes through `unsigned long`.
All 11 VERIFIED; PC errors 0 everywhere except sbasync_done 4 -> 0.

### EA sound banks: the parsed patch header (SNDIPATCHHEADER), 2026-12-06 [port dB5]

SNDI_parsetimbre (stpparse.c) fills a SNDIPATCHHEADER (name from the mangled symbols) from a
timbre's tag stream inside a loaded bank's patch; callers keep it on the stack. Eight units had
their own view (stpparse's full set of offset names, stagpat's play fields, snddrv's sample
fields, susercb/spkt_tail's render-mode check, sbadd's user data, sbremove/sresopat's opaque
blocks of 200/196 bytes); now one struct in `include/game/SNDBank.h`, 0xc0 bytes (stpparse
writes `start` at +0xbc), with the tag that fills each field. Reconciled (decision (l): the
parser only copies tags, so the readers name the fields):
- +3 `channels` (stagpat `voiceCount`, susercb `unknown03`; spkt_tail had it unsigned): signed char.
- +0x18 `rendermode` (susercb; sresopat read it as `*(unsigned short*)(data + 24)`).
- +0x1a `envelopeLevel` (stagpat shifts it as the envelope's start level).
- +0x64 `data`: snddrv's `unsigned char**`, the tag-138 data, i.e. the 32-bit sample-address slot
  inside the loaded patch that SNDPLATFORM_asyncresolvetimbre fills: `GAME_PTR32(unsigned char)*`,
  read back as `(unsigned int)GAME_ADDR32(*header->data)`.
- +0x68 `offsets[4]`: snddrv had `offset` and `offsets[4]` from +0x6c, read as `(&offset)[i]`; the
  parser fills +0x68..+0x74 from tags 136, 137, 148, 149, so it is one array of four (+0x78 is tag
  26's value).
- +0x7c `extra[4]` and +0x8c `extraLength[4]` (snddrv's `extra[8]` ran over both and `links`).
- +0x94 `links[4]`: stagpat had `links[8]`; it reads `channels` (at most 4) of them.
- +0x9c `coefs[4]`, +0xac `loopContext[4]` (snddrv's types; the parser casts its int tag data).
- +0x34 `userdata[4]` is `unsigned char*` (sbadd's callback info `data` too), so the parser no
  longer stores a pointer in an int.
No per-kind difference (decision (g)) turned up: every disagreement was a partial or wrong view.
The size change (stagpat 0xc4, spkt_tail 0xbc, sbremove 200, sresopat 196 -> 0xc0) keeps every
frame. All 8 VERIFIED. PC errors: stpparse 8 -> 7, snddrv 9 -> 7, the others 0/1 unchanged. Left
in stpparse: the parser's tag tables are `int` arrays holding tag data pointers, and the
data-plus-value fields (+0x20, +0x24, +0x2c, +0x30, and `extra`) are ints the voice record copies
(stagpat's SNDVOICEVIEW, run time): typing them as pointers needs the voice record first (item 1).

### Shape files (ShapeFile header), 2026-12-06 [port dA2]

`include/game/ShapeFile.h`: the header as the readers see it ("SHPG" tag, the first shape's
offset at +0x14, an `int` added on use). texture_load, compartment_init (`m_shapeOffset` is
`shapeOffset`) and staticmesh_init moved; VERIFIED, PC errors unchanged. particlesystem_link keeps
its view: it has a CTexture image at +0x20 (question 7). The shapes themselves (Shape, the
texture headers inside) are not converted.
- 2026-12-06 [port dB3] (ruling 8, Q7): ShapeFile.h declares the +0x20 image as the plain
  `CTextureRecord texture` (CTexturePack.h); particlesystem_link moved, loading it through
  `reinterpret_cast<CTexture&>` (the CVolBoxRecord precedent). All four ShapeFile.h users
  VERIFIED; PC errors unchanged (particlesystem_link 0). Port hand-off: a particle shape
  file's texture record is converted to a native CTexture at load, like the texture pack's.
- Shapes and palettes, 2026-12-06 [port dB4]: ShapeFile.h declares `Shape` (named by
  CTexture::Set: format byte, signed 24-bit palette offset as bit-fields, size, mip nibble at
  +0xe, data at +0x10) and `ShapePalette` (type character, count at +4, entries at +0x10).
  texture_load's, staticmesh's and compartment_init's views (`ShapeHeader`/`PaletteHeader`,
  renamed to the header's fields) are gone; the two different `GetPalette` inlines stay in their
  units. Byte order note for the port: the first word's bit-fields assume the GameCube's
  big-endian bit-field order. compartment_init, particlesystem_link, staticmesh, texture_load
  VERIFIED; PC errors unchanged (4/0/10/10).

### Fonts (FONT, FONTCHAR), 2026-12-06 [port dA2]

`include/game/FontFile.h`: `FONT` (the font header as the game reads it: the shape offset at
+0x1c, the scale at +0x38/+0x3c, and at +0x70 a 32-bit slot the game fills with the drawing
CFont, now `GAME_PTR32(CFont)`) and `FONTCHAR` (a glyph: u, v, size, offsets). Byte order
documented (big-endian, never swapped). Four units declared them (the inventory said none:
the token grep looked for `FontFile`/`FontHeader`): font, font_centeredf, font_draw,
font_driver (its `font` field is `m_owner`). All four VERIFIED; PC errors unchanged (font 1,
font_draw 3: declarations, not this format). font_driver's and font_render's `FontDataView`
(scale at the same offsets) is probably FONT too; not merged.
- Merged, 2026-12-06 [port dB4]: FontDataView is FONT (colour +0x20, line height +0x24, depth
  +0x28, scale +0x38), and EA's font library had two more views (fontdraw.cpp's FONT/FONTCHAR,
  fontkern.cpp's FONTVIEW/FONTCHARVIEW). FontFile.h now has the union of all of them: FONT's glyph
  count, flags (0x40000 = 16-byte glyphs), ascent/descent, glyph table and kerning offsets;
  FONTCHAR's code, size, texture position, advance, offsets, kerning count/index and wide advance.
  The game's old FONTCHAR names had size and texture position swapped (+2/+3 "u, v", +4/+6
  "width, height"); fontdraw sizes its rectangles with +2/+3 and font_render divides +4/+6 by the
  texture size, so +2/+3 are `width`/`height` and +4/+6 `u`/`v`; font_draw's and font_driver's
  packet views are renamed to font_render's names (same order, same code). font_driver's and
  font_render's CFont views point at `FONT* m_font` (CFont.h's name); font_driver's colour copy is
  a static inline `GetColor(const FONT*)` (the colour is `unsigned char m_color[4]` in the header
  because font_render still has its own CColor with a copy constructor). font, font_centeredf,
  font_draw, font_driver, font_render, fontdraw, fontkern VERIFIED; PC errors unchanged (1/0/3/0/0/0/0).

### Property data (BPD), partly, 2026-12-06 [port dA2]

In place, no shared header. propdat.cpp's `BPDHeader` (paths, path-finding nodes, particle
shapes, trigger records, particles, animated lights, light volumes, two tweaker tables),
`BPDLightVolume` (planes, lights), `BPDParticleTweaker` and the trigger record's core
(`MOH_core_Struct`: the four script/name strings at +0x40..+0x54 and the six message lists at
+0x58..+0x6c) are `GAME_PTR32`; the untyped ones (shape table entries, trigger table, a
tweaker's +4) are `GAME_PTR32(void)` (question 8). PatchUpCore and PatchUpAllPropertyData
relocate through `GAME_ADDR32`/`GAME_FROM_ADDR32`; untyped reads go through
`GAME_FROM_ADDR32(T, GAME_ADDR32(field))` or a cast through the field's own type. PC errors
propdat 31 -> the `Ptr32<void>` ones only.

The same fields in the other units that view them: the core's message lists in proxtrig_leafs
(its +0x58..+0x6c; +0x6c was `void*`, proxtrig_point shows it is a message list too),
proxtrig_messages (enter, leave, restore enter/leave) and proxtrig_point (deactivate,
activate); the light volume's planes/lights in proxtrig_leafs, light, lightvolman_volumes,
staticmesh_cmshmatbin_dtor; the poly path's points in AIFilter_global (relocated there;
propdat swaps the same word as a float). All eight units VERIFIED; PC errors 0 in the seven
readers.

Also the particle's shape (`fieldec`, `GAME_PTR32(void)`; particlesystem_cpropertyparticlesystem_dtor's
`shape`) and the animated light's frame arrays (`field74`/`field78`; light.cpp's `colors`, a
`GAME_PTR32(LightColorFrame)` of 4-byte frames, and `intensities`); VERIFIED.

Left: the rest of the MOH_* record types are viewed by ~40 units (mostly bsbifunc_*, objcreate_*, particlesystem_*); their pointer
fields are still native. A shared include/game/BPDFile.h is the way to finish this format.

### Property data (BPD): shared header, 2026-12-06 [port dB]

include/game/BPDFile.h holds the format: BPDHeader, the trigger record core MOH_core_Struct and
the 15 MOH_* record types (each embeds the core as `core`; finer fields from bsmachin's
_LoadPropertyData views), the light volume, light, poly path and particle tweaker records. Core
member names where the views agree: `type` (+0x0c), `position[3]`, `rotation` (+0x1c), `crc`
(+0x48), `scriptName` (+0x4c, the object script objcreate_* passes to CreateBSObject); the
others keep their offsets as names. propdat.cpp includes it (its own copies removed).
Every pointer field in another unit's view of the core is now GAME_PTR32 in place:
bsbifunc_soundoffset (+0x44 property list), bsmessage (+0x44 message groups),
objcreate_collvol/createplayer/german/swap/thrown (+0x4c script name). All eight units VERIFIED.

Units on the header (their own views of the core or records removed; members renamed to the
header's at the same offset and type, scratch/port1/dB/automove.py; all VERIFIED): bsmachin (the
15 records its _LoadPropertyData overloads name; its flat views became `rec->core.field2c` etc.),
AIFilter_astar, AIObject_mmgpoint, proxtrig_leafs (with its light volume and plane), and the
bsbifunc units attach, corpsesearch, distance, explosion, getpropbyid, grenade, hier,
makenoise_bi, mpweapons, particle, pathfinder, playercoll (their `TriggerCoreView`; x/y/z became
position[0..2]). Core names added: `flags` (+0x34), `team` (+0x35), `createArgument` (+0x50).
The header is split (dB, same day): include/game/BPDRecords.h holds the core, the records and
the light/path records; include/game/BPDFile.h adds BPDHeader, MOH_particle_Struct and
BPDParticleTweaker, the three with `GAME_PTR32(void)` slots, so only propdat and bsmachin
instantiate the PC's `Ptr32<void>` (question 8; one error each). The other units include
BPDRecords.h. PC clang errors over the 78 units that touch the format: 22 before, 23 after
(bsmachin +1).

Light and path records named from their readers (2026-12-06, dB): BPDLight `type`, `position`,
`direction`, `color` (float[3] each; propdat's PropVector3 swap now takes `float (&)[3]`),
BPDLightVolume `centre`, `priority`, the animated light's `mode`, `frameCount`, `intensities`,
BPDPolyPath `id`, `count`; bsbifunc_level's trigger core view moved onto the header. The record
names BPDHeader, BPDLight, BPDLightVolume and xyzProperty_Struct are the game's (EndianSwap
symbols). Readers that read a word with another type than propdat swaps it kept their own views here
(light.cpp, lightvolman_volumes, staticmesh, AIFilter_global); anonymous unions in the header
cost one compiler label (@NNN) each in every includer, which breaks light's data stripping
(tried and reverted). Named unions settled them (dB2, below).

Message lists typed (2026-12-06, dB): the core's six lists are `GAME_PTR32(BPDMessageList)`
(`count`, then the message ids) named `enter`, `leave`, `restoreEnter`, `restoreLeave`,
`deactivate`, `activate` (proxtrig_messages' and proxtrig_point's names); propdat's PatchUpCore
passes each to EndianSwapList as `unsigned long*`. Core +0x2c..+0x32 named `shape`, `size[3]`.
proxtrig_point moved onto the header (its +0x0c `enabled` is the core's `type`). proxtrig_messages
keeps its view: it reads +0x34..+0x3a as four shorts (`acquire`), where bsmachin reads two bytes
at +0x34/+0x35.

### Property data (BPD): readers with other types, 2026-12-06 [port dB2] (decision (g))

Where propdat swaps a word with another type than its readers use, the header now carries both
as a named union (named types only: an anonymous union costs a compiler label in every
includer). All VERIFIED, image unchanged:
- BPDLight +0x28 `intensity` is `BPDLightIntensity { float value; unsigned long bits; }`:
  propdat swaps `.bits` (typing it `float` changes the inlined swap in EndianSwap(BPDLight&)),
  light.cpp, lightvolman_volumes and staticmesh read `.value`. Their own BPDLight /
  BPDLightVolume / LightView views are gone (initialisers spelled out: `{1.0f}` for the union).
- The animated light's +0x74 `colors` is `BPDLightFrames { GAME_PTR32(unsigned long) words;
  GAME_PTR32(BPDColorFrame) frames; }`: propdat relocates `.words` (its offsetPtr<unsigned long>
  instance is an image symbol), light.cpp reads `.frames` (4-byte colours). light.cpp's
  MOH_animatedLight_Struct view is gone (`range` is the core's `size[0]`, `crc` the core's).
- BPDPolyPath +0x08 is `GAME_PTR32(_aifilter_simple_v3) points` (a plain pointer type: propdat's
  swap of it compiles the same as the float it swapped before); AIFilter_global's view is gone.
- MOH_particle_Struct +0x90..+0xeb is `BPDParticleParams`, a union of `words` (the 23 ints
  propdat swaps and bsmachin's _LoadPropertyData returns) and `values` (`extents[12]`,
  `velocity[3]`, `rotationSpeed[2]`: the particle system's floats); +0xec is `shape`.
  particlesystem_create and particlesystem_cpropertyparticlesystem_dtor include BPDFile.h
  (create gains the PC's one `Ptr32<void>` error, question 8; the dtor's view had it already).

proxtrig_messages still keeps its core view: it reads +0x34..+0x3a as four shorts (a type-0
trigger's acquire set; propdat swaps them as shorts) where the soldier records' readers (~100 uses)
read bytes `flags`/`team`. A union there means either an anonymous union in the core (a label in
every includer) or renaming every `core.flags`/`team`/`field36..3a` use.

### Property data (BPD): per-kind records in the readers, 2026-12-06 [port dB2] (decision (h))

Readers that read past the core now take the record type propdat swaps for that kind (a pointer
cast from the trigger's core, which compiles away) instead of a core view of their own:
- MOH_enemy_Struct (type 3, soldiers): +0x70 `health`, +0x79 `searchScale`, +0x98 `weapons[3]`
  (objcreate_german CreateGerman, objcreate_swap's tank records, which read the same two fields;
  bsbifunc_getobjinfo cases 70/71, bsbifunc_targetsearch).
- MOH_mechanic_Struct (type 2, the unique objects; player starts are among them): +0x70 `health`
  (CreatePlayer in objcreate_german/collvol, bsbifunc_getobjinfo case 45, bsbifunc_setobjinfo).
- MOH_mechanicEnvMod_Struct (type 8, collision volumes): +0x70 `health` (CreateCollisionVolume).
- The core's +0x35 is `BPDCoreState state`, a named union: `team` (soldiers) or `created` (a
  player record, set when the player is created from it); the old `core.team` uses read
  `core.state.team`.
Core view members renamed to the core's: `model`/`type` (+0x48) are `crc`, x/y/z `position[]`.
objcreate_createplayer waits: its own CVector3 view has no 3-float constructor (hA's CVector3.h
move, decision (f)). All includers VERIFIED.

### Property data (BPD): more per-kind readers, the +0x44 property list, 2026-12-06 [port dB2]

- Named from their readers (bsmachin's and propdat's uses renamed with them): MOH_enemy_Struct
  +0x71 `dumpFlag`, +0x90 `dumpType`; MOH_mechanic_Struct and MOH_mechanicEnvMod_Struct +0x71
  `dumpFlag`, +0x74 `dumpType` (bsbifunc_dump's BIFunc_CreateDumpObject switches on the core's
  type and reads each kind's pair). MOH_wayPoint_Struct +0x70 is `BPDWayPointFlags wayFlags`, a
  named union of the byte (bsmachin) and eight one-bit flags (bsbifunc_waypointinfo).
  MOH_particle_Struct's `params` union now starts at +0x88: `values.field88` is the float
  objcreate_create tests (non-zero: no particle system is created).
- Units onto the records: bsbifunc_hiermap (MOH_enemy_Struct: its +0x76..+0x98 reads, +0x98 is
  `weapons[0]`), bsbifunc_dump, bsbifunc_mpprompt, bsbifunc_waypointinfo, objcreate_create (the
  particle's +0x88 and the animated light's `mode` through casts). dump's and mpprompt's own
  CVector3 views take the record's `float (&)[3]` position (their `TriggerPositionView` is gone):
  dump's 3-float constructor orders the loads and stores differently, so decision
  (f)'s spelling does not keep the bytes there. dump now uses CQuaternion.h:
  `CQuaternion(r.x, r.y, r.z, r.w)` from the core's rotation builds the same object as its old
  x-first view did from +0x1c..+0x28.
- Core +0x44 is `properties`, `GAME_PTR32(unsigned long)`: the count, then `(key << 16) | value`
  words (bsmessage's message groups; bsbifunc_soundoffset's sound type 11 and bank 12). bsmessage
  is on the header (its list locals `unsigned long*`, same code). bsbifunc_soundoffset reads it as
  `unsigned long*` too (`list + 1`, `list[0]`; same code as its old `PropertyListView`).
- CDMesh vertices: game/CDMesh.h declares `CDMeshVertexRecord` (18 bytes under `#pragma pack(push,
  2)`: `GAME_PTR32(unsigned char) field00`, the offset CDMesh::Init rebases with
  `+= (unsigned long)this`, then 14 bytes of vertex data). dmesh.cpp keeps its `unsigned long*`
  rebase: indexing the record there (either as `record + j` or `(record*)(vertices + j * 18)`)
  changes Init's register allocation. Port hand-off: the PC converts the vertices from the
  record at load (with the CPartBinRecord conversion), so that rebase never runs on a 64-bit
  pointer. The six CDMesh.h includers VERIFIED.
- Not moved: objcreate_thrown and player_mmg (both moved later by dB3, below).

### Property data (BPD): the last core views, 2026-12-06 [port dB2]

- Core +0 is `id`, the record class hash propdat switches on. The class-0x4d078f23 records are
  `BPDAcquireRecord` (propdat's `PropertyShortsView`, the eight halfwords it swaps at +0x2c;
  +0x34..+0x3a `acquire[4]`): proxtrig_messages reads the acquire set through it and the
  message lists (`BPDMessageList`) and light volumes through the header; its own core, list and
  light volume views are gone.
- objcreate_createplayer (now on CVector3.h, hA5) and player_respawn read the player's record as
  MOH_mechanic_Struct (`health`; player_respawn's script value); bsbifunc_soundoffset reads the
  core's `properties` and `position`. All VERIFIED.
- Left: player_mmg (the mounted machine gun's record, type 2 like the player starts): it reads the
  core's +0x34 as bit-fields (`ownWeapon` = bit 1, which bsmachin reads as `(flags >> 1) & 1`) and
  MOH_mechanic_Struct's +0x70/+0x71 as turn rate and clip size, where the player readers see
  `health` and bsbifunc_dump `dumpFlag`. Two named unions (core +0x34; mechanic +0x70..+0x71
  per kind: player, gun) would cover it, at the cost of renaming every `core.flags` use (about 15).
  objcreate_thrown: its +0x70 flag byte's record kind is unknown.

### Property data (BPD): tank records and record positions, 2026-12-06 [port dB3] (decisions (i), (j))

- `MOH_tank_Struct` (BPDRecords.h) is `typedef MOH_enemy_Struct`: no reader names a tank kind of
  its own, and objcreate_swap's CreateRootHierObject reads the soldier record's `health` (+0x70)
  and `weapons[3]` (+0x98) at the same offsets (decision (h)). objcreate_swap reads it by that name.
- CVector3.h gains `CVector3(const float (&)[3])` (a record's `position`; name and form inferred
  from bsbifunc_dump and bsbifunc_mpprompt, body-assignment like the 3-float constructor, no
  symbol). Both units moved onto CVector3.h (their own views gone; dump's `Normalize` is the
  header's `Unitize`, the same body). All 297 users of CVector3.h, BPDRecords.h and BPDFile.h
  VERIFIED.

### Property data (BPD): the mounted gun and thrown objects, 2026-12-06 [port dB3]

- `MOH_mechanicGun_Struct` (BPDRecords.h): the mounted machine gun's record, the record class of
  MOH_mechanic_Struct, whose +0x70/+0x71 the gun reads as turn rate (/ 20) and clip size where
  the player readers see `health` and bsbifunc_dump `dumpFlag` (decision (g), per-kind record
  struct: no renames elsewhere). player_mmg reads it from the trigger's core (a pointer cast);
  the turn limits are the core's `field3a`/`field3c`, the weapon crc the core's `crc`, and its
  own-weapon bit the core's `flags` bit 1, read `(flags >> 1) & 1` as bsmachin and
  bsbifunc_getobjinfo read it (the view's bit-field compiled the same). Its core view is gone.
- objcreate_thrown (CreateSpecialThrownObject): its trigger view is gone; the +0x70 byte it gives
  the destructable game object is `health` (BSGO_Destructable +0x10 is `m_health` in
  objcreate_german/collvol, which store the envMod record's health there), read through
  MOH_mechanic_Struct. The record kind is inferred: the triggers come from the calling script
  (bsbifunc_distance's CreateChild*Object pass the script's trigger and its model crc), and every
  kind with a byte at +0x70 that reaches a destructable calls it health.
All BPDRecords.h/BPDFile.h users VERIFIED; PC errors in both sources 0 -> 0.

### Property data (BPD): the AI filters', light volumes', particle and player-health views, 2026-12-06 [port dB4]

Two BPD views the token grep missed (they never name a MOH_ type):
- The AI filters read their object's trigger record through the script object (`GetScriptObject()
  ->trigger->core`, the TriggerObject_struct path bsbifunc_dump uses) as `PlayerPropsView`,
  `SoldierPropsView`, `TankPropsView` (AIFilter_player, _player_ctor, _player_update,
  _soldier_dtor, _tank_dtor, _tank_update): +0x35, +0x38, +0x70..+0x83, the core's
  `state`/`field38` and the soldier record's tail. Their TriggerObject view's +4 is now
  `MOH_core_Struct* core` (as TriggerObject_struct names it) and the readers cast it to their
  kind (the bsbifunc_dump/targetsearch form): soldiers MOH_enemy_Struct, tanks MOH_tank_Struct
  (decision (j)), the AI player MOH_mechanic_Struct (the player's record, dB3). +0x35 is read as
  `core.state.team` by all three (the AI filter stores it where the soldier's team goes). The
  TriggerObject views themselves stay (item 1). 6 units VERIFIED; PC errors 0 -> 0.
- animated.cpp's `CLightVolume`/`LightRecordView` were BPDLightVolume/BPDLight (count +0x20,
  lights +0x24; type, direction +0x10, colour +0x1c, intensity +0x28): now the BPD records
  (`intensity.value`). VERIFIED; PC errors 0 -> 0.
- The particle record (MOH_particle_Struct, BPDFile.h) had three more views: the
  CPropertyParticleSystem readers' `ParticlePropertiesView` (particlesystem_property, _color,
  _emit). Its fields are named from them: `fogFlags` (+0x70), the colours `color71`, `color75`,
  `color7a` (CColor; BPDFile.h now includes CColor.h), `renderType` (+0x79), `emissionRate`,
  `emissionDelay` (+0x82, +0x84), and a third member of the params union (decision (g)),
  `system`: lifetime, seed, position/velocity/acceleration vectors and ranges, five sizes,
  particle lifetime, rotation and its rate. bsmachin's property getters (cases 23, 24, 42-50,
  59-62, 66) read the same bytes through the new names (`color71.r` etc.), and propdat's swap
  uses them. particlesystem_property/_color/_emit, bsmachin, propdat, objcreate_create,
  particlesystem_create, particlesystem_cpropertyparticlesystem_dtor VERIFIED. PC errors: the
  three particlesystem units 0 -> 1 each, BPDFile.h's `GAME_PTR32(void) shape` (decision (r),
  gone with the port's `Ptr32<void>`); the others unchanged.
- player_health's `PickupPropertiesView` was the player's own record (+0x70: the maximum health,
  read through the player's script trigger): MOH_mechanic_Struct `health`, through
  `MOH_core_Struct* core` as in the AI filters. VERIFIED; PC errors 0 -> 0.

### Weapon parameters (WeaponProperties_struct), 2026-12-06 [port dB2]

include/game/WeaponProperties.h: the 80-byte record (the game's name, from the EndianSwap symbol)
of the weapon parameter file the level contents' type-11 resource names. Field names from the
readers, weapon.cpp's where they differ except its placeholder `bulletFlag` (+0x0e is
`projectile`, three readers). Two slots are run-time pointers the game writes into the loaded
records, so they are `GAME_PTR32`: +0x28 `mesh` (CStaticMesh; LoadWeaponObjects first stores a
record index or -1 there through `(CStaticMesh*)j` and reads it back with `(int)`, a PC hazard: an
index is not an address) and +0x40 `sprite` (the CSprite LoadMeshes creates; weaponfactory's old
view called it `mesh` and the name before it `name`, now `spriteName`). The 18 units that viewed
it moved onto the header (16 with automove.py, player_health, weapon, weaponfactory by hand):
bsbifunc_ammo, death, dump, events, givegrenade, grenade, mpprompt, setobjinfo, player_health,
player_mmg, player_weapon, player_weapon_donereload, _drawenabled, _object_init, _selectable,
thrownbullet, weapon, weaponfactory. All VERIFIED; PC errors over them unchanged (weaponfactory 1).
Port hand-off: the index-in-pointer slot at +0x28 needs the PC's own pass (keep the index in a
side array, or resolve the meshes before storing).

### offsetPtr bodies (every copy), 2026-12-06 [port dA2]

The six definitions of the relocation template `offsetPtr(T*& pointer, int base)`
(cdbobject_offsetptr, compartment_offsetptr, staticmesh, propdat, texpack, soundtable) now read
`pointer = GAME_FROM_ADDR32(T, GAME_ADDR32(pointer) + base)` (was
`reinterpret_cast<T*>(reinterpret_cast<int>(pointer) + base)`; the same on the GameCube, all six
VERIFIED). On the PC a `GAME_PTR32` field goes to the port's `pc::offsetPtr(Ptr32<T>&, int)`;
this body serves the callers that relocate a local pointer copied out of a field
(propdat's particle and light tables): once that field is `GAME_PTR32` (propdat's BPD views
are not yet), the local holds `fromAddr32(offset)` and `GAME_ADDR32` gives the offset back
before the base is added. PC errors: cdbobject_offsetptr
7 -> 0, compartment_offsetptr 9 -> 0, propdat 37 -> 31.

### Little-endian swaps skipped on the PC (every file), 2026-12-06 [port dA2]

Every byte-shuffling `ChangeEndian` body in the game code is now inside
`#ifndef GAME_LITTLE_ENDIAN` (the PC port defines it; the GameCube build is unchanged, and all
17 units re-VERIFIED). Before, only toilet, skeleton, soundtable and animemot had it. A swap in
the GameCube code means the bytes are little-endian (the GameCube is big-endian), so a
little-endian host never needs it, whatever the data's source: disc files, saved data or
anything the game writes back. Files: AIFilter_global, AnimObjFactory (object collision),
CoverPoint_collision/modified/peek/unoccupied (cover-point data), animmorph, anim_callback
(animation plug-ins), bsbifunc_schedules (BIF), bulletfactory, matrix_endian (CMatrix::EndianSwap),
propdat (BPD and the prop BSP tree), pumhandler (text), quaternion (CQuaternion::EndianSwap),
sound, staticobjfactory_patchmvd (motion data), weaponfactory. The delegating wrappers
(`ChangeEndian(unsigned int&)`, the templates, `EndianSwap(float&, bool)`) call these and need
nothing. Tool: research/tools/leguard.py. This settles the byte order for every "LE,
swapped" row above (question 2 still asks whether the PC reads the GameCube files unchanged).

## Item 3 status (2026-12-06, dB5)

Every disc-format view outside item 1 is on a shared header. What is left waits on run-time headers
(item 1): Soldier_object_attach/_bounds' MSHAttachNode (own CMatrix views); stpparse's int tag tables
and SNDIPATCHHEADER's data-plus-value ints, which the voice record (SNDVOICEVIEW) copies;
anim_callback_weapon's FlocoStateInfoView, animseq's AnimSeqFrameList_t, animchan's
AnimFrameListHeaderView (dB4 notes). Run-time EA views (sndgs, SNDVOICEVIEW, SNDSAMPLEATTR) are item 1.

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

### Rulings on Q6-Q8 (maintainer, 2026-12-06; research/plans/port-first.md ruling 8)

- Q6 BIF code pointer: the decomp declares the slot as a plain 32-bit field (`unsigned int`,
  commented as a run-time code pointer) behind one accessor; the PC resolves it through a side
  table indexed by entry.
- Q7 class images in records: convert at load. The decomp declares a separate plain record struct
  for the on-disc image (vtable slot as a 32-bit field) next to the runtime class; the PC builds
  native objects from it.
- Q8 `GAME_PTR32(void)`: stays; the port gives `Ptr32<void>` a specialisation without operator*.
- The `#ifndef GAME_LITTLE_ENDIAN` guard on byte-shuffling ChangeEndian bodies stays everywhere.

### Object collision data, 2026-12-06 [port dB] (ruling 8, Q7)

include/game/ObjLocationCollision.h: CObjLocationCollisionData (24 boxes, count at +0xc00) and
CObjLocationCollisionBox (0x80: the CVolBox image, the location name at +0x50, the bone at +0x70);
the image is the plain `CVolBoxRecord` (vtable slot `unsigned int`, half extents, basis and
centre as float[4] CVector3 images). AnimObjFactory swaps it through its CVolBox view
(`reinterpret_cast<CVolBox&>(box.box).EndianSwap()`, the game's CVolBox::EndianSwap on the image);
animated_volume still passes the image to CVolBox::TransformedCopy as an `IVolume` (the PC
conversion at load replaces that); location_collision reads the names. AnimObjFactory,
animated_volume, location_collision VERIFIED (anim_obj only forward-declares the record).

### Texture pack records and the BIF table, 2026-12-06 [port dB] (ruling 8, Q7 and Q6)

- Texture packs: game/CTexturePack.h declares `CTextureRecord`, the on-disc image of a CTexture
  (0x40: the shape as `GAME_PTR32(ShapeFile)`, the GX object words CTexture::Set fills in, the
  size bits). The pack's table stays typed `CTexture` in the game code: its offsetPtr<CTexture>
  and offsetPtr<CTexture*> instances are symbols in the image. The PC builds native CTexture
  objects from the records at load. texpack, AnimObjFactory, dmesh, player_weapon_object_head
  VERIFIED.
- BIF: include/game/BIFFile.h (BIFFile, BIFEntry: `unsigned int function`, crc, counts at +0x0a,
  +0x0c). The function slot is read and written only through GAME_BIF_FUNCTION /
  GAME_SET_BIF_FUNCTION (bsmachin's BIFNCALL, BSInitBIFuncs), macros the PC defines first (side
  table by entry). The 75 units' own `BSBuiltinView` (a 4-byte function pointer at +0, so 24
  bytes per entry on a 64-bit host) are gone: they index `BIFEntry`. The file's entry offset is
  `GAME_PTR32(BIFEntry)`. 77 units VERIFIED; PC errors over them unchanged (16; bsmachin and
  bsbifunc_schedules use the macros, whose GameCube bodies cast a pointer to 32 bits, until the
  PC supplies its own).

### Material and part records, 2026-12-06 [port dB] (ruling 8, Q7)

The three in-place render-bin records get their plain on-disc images next to the format:
`CMSHMatBinRecord` (game/CMSHMatBin.h, 0x70), `CCPTMatBinRecord` (game/CPTFile.h, 0x70),
`CPartBinRecord` (game/CDMesh.h, 0x38). Each starts with CRenderBinData's seven words and the
vtable slot at +0x1c (both overwritten at load), then the file fields (shape offsets as
`GAME_PTR32(ShapeFile)`; CPartBin's vertices `GAME_PTR32(char)` and +0x34 `GAME_PTR32(unsigned
char)`, target unknown). The game code still constructs the runtime classes in place (its
offsetPtr<CMSHMatBin>/<CCPTMatBin> instances are image symbols); the PC builds native objects
from the records. Not yet in the records: CDMesh's 18-byte vertices, whose first word is a file
offset rebased with `+= (unsigned long)this` (dmesh.cpp), a pointer-in-int on the PC.
staticmesh, the 9 CPTFile.h and 6 CDMesh.h includers VERIFIED; PC errors unchanged.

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
