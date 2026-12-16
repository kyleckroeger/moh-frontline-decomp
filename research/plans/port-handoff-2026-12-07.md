# Port hand-off, 2026-12-07 (for the moh-frontline-pc session)

**Superseded on 2026-12-16** by docs/PortReadiness.md, which was checked against the current code. The file names and line
numbers below are from 2026-12-07; many of those files have been merged since.

What the decomp provides, and what the port has to do as a result, as of HEAD b596d2d4.
This list holds facts only. PC code belongs in moh-frontline-pc (maintainer, 2026-12-06).
Line numbers are at b596d2d4. The sources are the rulings and decisions (a)-(ak) in
research/plans/port-first.md, research/notes/disc-formats.md, research/notes/ptr32.md,
research/notes/pc-hazards.md and research/notes/shared-headers.md. The overview is
docs/PortReadiness.md.

## What the decomp now provides

1. **Routes for all 27 levels** (port-first item 2, complete 12-06). Every route plays the
   same as its control in Dolphin. They are the port's regression tests: docs/Dolphin.md, and
   the `proven` column of research/drafts/status.tsv. No current proof: YUV_WriteRow
   (unreachable) and CParticleSystem::RenderSystem (proven by GX capture only).
2. **Disc-file structs** (item 3, complete 12-06). Every loaded format is in a shared header
   under include/game/: LevelFileContents.h, CharSkel.h, StaticMeshFile.h, CDBFile.h, CPTFile.h,
   MotionData.h, CTexturePack.h, AnimFile.h, PropBSP.h, CDMesh.h, UISScrData.h, AEMSModuleBank.h,
   SNDBank.h, ShapeFile.h, FontFile.h, BPDFile.h/BPDRecords.h, WeaponProperties.h, BIFFile.h and
   ObjLocationCollision.h. Pointer fields are `GAME_PTR32` (include/game/GamePtr32.h). Each
   header documents the format's byte order. Every byte-shuffling ChangeEndian body sits inside
   `#ifndef GAME_LITTLE_ENDIAN` (17 files; research/tools/leguard.py). The six `offsetPtr` bodies
   relocate through `GAME_ADDR32`/`GAME_FROM_ADDR32`. Views still waiting on run-time headers are
   listed in disc-formats.md "Item 3 status".
3. **Data ownership** (item 4). Data-only units exist (`"data_only": true`; gcscratchpad, keymap,
   clsn_table, UISError, memvars, filesysopts, systemvars, mbdefault, DSPCode, MSL errno/float).
   Owners the evidence doesn't settle are picked and noted ("owner inferred",
   research/notes/unowned-data.md). Still unowned: `.data` 8,122 B (including 32 vtables), `.bss`
   36,672 B, `.rodata` 8,634 B, `.sdata` 545 B, `.sbss` 206 B (research/tools/unowned_data.py).
   Most of it waits on whole-file merges (unowned-data.md "What is left").
4. **Shared headers** (item 1, ongoing). About 30 new class headers since 12-05. 234 of 988
   units still keep a view of their own of some header class: CVector3 39, ISceneNode 29, CMatrix
   24, CStaticObject 21, CPlayerObject 15 and others (count and method: docs/PortReadiness.md
   step 3). clang reads layouts and vtables from these declarations, so a unit still on its own
   view can disagree with the header on the PC.
5. **Build support**: `rooted_locals` in unit configs (decision (ag), tests/test_rooted_locals.py),
   research/tools/header_change.py and research/tools/fixweak.py. These affect only the GameCube
   build. They are listed here because the port's source list comes from the same configs
   (progress/GMFE69.port_manifest.json).

## What the port must do

1. **`Ptr32<void>` specialisation without `operator*`** (ruling 8, Q8; decisions (r), (w)).
   `GAME_PTR32(void)` stays in the decomp. Each including unit gives a PC compile error until the
   port supplies the specialisation. The uses are include/game/BPDFile.h:103, 113, 125
   (`GAME_PTR32(GAME_PTR32(void))`) and 127; src/ea/saems.c:70-71;
   src/game/compartment_init.cpp:357, 390; src/game/staticmesh.cpp:495. The last three go through
   the shared `offsetPtr<void>`.
2. **`GAME_BIF_FUNCTION` / `GAME_SET_BIF_FUNCTION` backed by a side table indexed by entry**
   (ruling 8, Q6). In include/game/BIFFile.h:22, `BIFEntry::function` is an `unsigned int`
   (32 bits in the file) that holds a `BIFunction` at run time. The GameCube macros at
   BIFFile.h:40-43 cast it to and from 32 bits, behind `#ifndef GAME_BIF_FUNCTION`, so the PC
   defines both macros first. Users: src/game/bsmachin.cpp:307 (the call) and
   src/game/bsbifunc_schedules.cpp:239, 244 (BSInitBIFuncs stores).
3. **Load-time conversion of the on-disc records into native objects** (ruling 8, Q7). The
   decomp declares a plain record next to each runtime class. On the GameCube the game still
   builds the runtime class in place over the record, vtable slot included.
   - `CVolBoxRecord`, include/game/ObjLocationCollision.h:17 (0x80-byte box record; vtable slot
     `unsigned int`). Loader src/game/AnimObjFactory.cpp, which swaps it through a CVolBox
     view. src/game/animated_volume.cpp passes the image to CVolBox::TransformedCopy as an
     IVolume. src/game/location_collision.cpp reads the names.
   - `CTextureRecord`, include/game/CTexturePack.h:32 (0x40; shape `GAME_PTR32(ShapeFile)`).
     Loader src/game/texpack.cpp. The game code's table stays typed `CTexture`, because its
     offsetPtr<CTexture> instances are image symbols.
   - `CMSHMatBinRecord`, include/game/CMSHMatBin.h:31 (0x70). src/game/staticmesh.cpp:476, 485
     build it in place (`new (mat) CMSHMatBin(base)`).
   - `CCPTMatBinRecord`, include/game/CPTFile.h:38 (0x70). Loader CCompartment::Init,
     src/game/compartment_init.cpp.
   - `CPartBinRecord`, include/game/CDMesh.h:33 (0x38: render-bin words and the vtable slot at
     +0x1c overwritten at load; vertices +0x30, +0x34 target unknown). Loader CDMesh::Init,
     src/game/dmesh.cpp.
   - `CDMeshVertexRecord`, include/game/CDMesh.h:48 (18 bytes, packed 2; the first word is a file
     offset). CDMesh::Init rebases it in place with `*vertex += (unsigned long)this`
     (src/game/dmesh.cpp:324-329), which is a pointer-in-int on the PC. Convert the vertices
     from this record at load, so that the rebase never runs on a 64-bit pointer.
   - `MotionKey`, include/game/MotionData.h:24 (32 bytes: a 16-byte CVector3 and a CQuaternion;
     `count` of them follow the 16-byte MotionData header). CHierObject::SwapOut
     (src/game/hierobject.cpp:769) points `m_keys` at them in place as CStaticObject's nested
     runtime `MotionFrame` (include/game/CStaticObject.h:48, same layout), through a cast between
     unrelated types (pc-hazards.md, hierobject). Convert the keys into native MotionFrames at load
     (byte order included) and point m_keys at those (decision (az)).
4. **WeaponProperties +0x28** (include/game/WeaponProperties.h:34, `GAME_PTR32(CStaticMesh) mesh`).
   LoadWeaponObjects (src/game/weaponfactory.cpp:408, 414, 417) first stores a record index or -1
   there through `(CStaticMesh*)j`. It reads the value back with `(int)props[i].mesh` (line 423)
   before it stores the real mesh. An index is not an address, so Ptr32's mapping breaks it. Keep
   the index in a side array, or resolve the meshes before storing.
5. **The entries in research/notes/pc-hazards.md** (its line numbers are at 886b9551):
   - pointers stored in 32-bit script stack slots: bsbifunc_mpplayer `(int)player->m_soldier`,
     bsbifunc_random `(int)GetScriptData()`. These need a handle table or a Ptr32-style mapping.
     The other built-ins that push pointers have not been surveyed.
   - BIF function slot (item 2 above) and CDMesh vertex rebase (item 3 above).
   - src/ea/sbremove.c: `SNDPLATFORM_memfree` takes a 32-bit address (platform code the port
     replaces).
   - src/ea/stpparse.c: `int tagvalue[38]`/`tagdata[38]` hold tag pointers. They wait on a shared
     SNDVOICEVIEW header.
   - src/game/UISStack.c `UISParam_t` (a 4-byte UI script stack slot that is a union of long and
     pointers), and src/game/UIStudio.c's run-time records that point into the 32-bit screen
     image.
   - WeaponProperties +0x28 (item 4 above).
   - src/game/anim_callback_weapon.cpp: weapon_cb compares a `void*` to a 32-bit plug-in field.
     This is harmless for an id and wrong if a pointer reaches it.
   - No missing-return hazards are open (SetAnimationState returns `long`, hB7).
6. **disc-formats.md questions Q1-Q5**, still open and port-side decisions
   (research/notes/disc-formats.md "Questions for the maintainer / port"):
   - Q1: big-endian raw formats (compartment, CDB, static mesh, dmesh, texpack, AEMS banks). Should
     the on-disc structs use `BE<T>` field types? Until that is decided, the headers only
     document the byte order.
   - Q2: the PC skips the game's little-endian swaps (`GAME_LITTLE_ENDIAN`). This assumes the PC
     reads the GameCube disc files unchanged.
   - Q3: the `TLT_Load*` functions (e.g. `TLT_LoadFileFromLevelBigFile`) are declared with
     different return types per unit (src/game/bulletfactory.cpp:35 and others). MSVC mangles
     return types, so one shared declaration would be needed.
   - Q4: `g_pNumLevelFileContents` is an `int*` set to the entry count
     (src/game/toilet.cpp:357, `(int*)header->count`), an int-to-pointer cast on the PC.
   - Q5: raw reads of not-yet-relocated offset fields use `GAME_ADDR32(field)`
     (src/game/skeleton.cpp:88-89) or `*(int*)&field` (src/game/toilet.cpp:345, 355). Does the
     port want a separate `GAME_RAW32`-style macro?

## Afternoon update (2026-12-07, HEAD 0fb8217a, pD2)

Changes since b596d2d4 that the port has to know about or act on. Sources: decisions (al)-(dc) and question
17 in research/plans/port-first.md, research/notes/shared-headers.md (the "Where ... stopped" sections and
"Question 17 (B) LANDED"), and research/notes/pc-hazards.md, whose line numbers were re-checked at 0fb8217a.
Status: 1,361,796 code bytes exact (96.27%), 35 functions (about 52.6 KB) left; figures in docs/PortReadiness.md.

### 1. CVector3 member spelling changed everywhere (question 17 (B), a590eb3c)

- include/game/CVector3.h: `struct CVector3Base { CVector3Data d; }` (aligned 8), with
  `union CVector3Data { double pair[2]; float v[4]; CVector3XYZW c; }`. Members are spelled `v.d.v[0]`,
  `v.d.v[1]`, `v.d.v[2]` (and `d.v[3]` for w) instead of `v.x`, `v.y`, `v.z`. Only `Set` stores through
  `d.c.x/y/z`. operator= is `d = other.d` (the original's weak `__as__`).
- **The layout (16 bytes, 8-aligned), the class names and every mangled name are unchanged.** Only the
  spelling changed: 3,012 sites in 121 files, plus the headers CAIFilterRealVector3, CAnimatedPlayer, CLine3,
  CPlane and ISceneNode.
- Port action: any PC-side code (hooks, shims, tools) that names CVector3's `x/y/z` will stop compiling
  against this pin. research/tools/cvector3_respell.py rewrites a file type-exactly (clang AST; it parses the
  file with the decomp's include paths). MSVC and clang accept anonymous structs, so a PC-only accessor layer
  is possible, but it must not go into the decomp headers: MWCC can't compile them (bj).
- CMatrix rows are `CVector3Base` (decision (al), 8dca2ed6), so `m[i][j]` reads as `row.d.v[j]`.
  CVector3's converting constructor and operator= from CVector3Base are this project's spelling (aq).
- Copies go through the union's `double pair[2]`, and some views cast to `CVector3Pair`/`CVector3Data`
  (pc-hazards.md, casts). On x86-64 SSE a double move keeps the bit pattern, so it is safe. It is still type
  punning. Suggestion: build the game code with `-fno-strict-aliasing`.

### 2. Layouts settled today (all byte-checked over every includer)

| Class | Settled | Evidence / decision |
|---|---|---|
| CStaticObject | 0x280; `m_keys` is `CStaticObject::MotionFrame*` (nested struct, MotionKey's layout) | `new[]` element size 640 (am); mangled name (an) |
| CAIFilterRealPosition | 16 bytes (x, y, z, unused `w`), was 12 in the header | AITankObject's `__construct_array` element size 16 (ct, dc1c33d7). Holders' member offsets did not move (their views had padded the gap). |
| CAIFilterRealVector3 | 16 bytes, 8-aligned, derived from CAIFilterRealPosition | hC3; copies go through CVector3Data |
| CPathNode (new) | 24 bytes: three-float `CPathNodePosition` (project name) at +0, `m_searchNode` +0xc, `m_childCount` +0x10, bits at +0x11, `m_children` +0x14 | (da), 2831370d. The position is **not** a CAIFilterRealPosition. |
| CTankObject (new) | 0x1000 | hB12 |
| CThrownObject (new) | 0x300, BSGO_Dummy at +0x2d0 | hB12 |
| CShellMenu (new) | 6,620 bytes; its first 0x18dc bytes are the memory-card save (pc-hazards.md) | hB9 |
| CLightVolumeManager | 24 bytes; the paddings in CStaticObject, CAnimObject and CThrownBullet shrank to match, so those classes' sizes did not change | (as) |
| CAnimObject | +0x24.. are `m_prev`, `m_next` (the scene's animated list) and `m_freeNext` (factory free list) | hB14 |
| CRenderBin | `IsUsed` is declared only (the key function, defined in compartment_shadowbins); `Init` keeps its in-class body | (bm)/(bp) |
| dwi::fast_vec | `begin()`/`end()` are non-const (the original's mangled names), plus a const pair | (bn) |
| IVisitor | `Visit` returns `bool` | hB11 |
| CCamera | keeps `CPlane m_planes[10]`; CFrustum.h exists, but a CFrustum member would make the destructor non-trivial | (bb)/(bi) |

In flight at 0fb8217a (hA18, not landed yet): CViewport.h's `unknown1c[4]` becoming implicit padding
(Moh2, scene_draw, viewport, UserInterface_drawcompass), and font_driver's `CFontTexture : CTexture` (0x48).

### 3. New headers

88 headers were added under include/game/ since b596d2d4 (177 in all). The ones the port is most likely to
touch are CPathNode, CTankObject, CHierObject, CAttachableObject, CThrownObject, CThrownBullet,
CProjectileBullet, CLight, CLightPool, CCompartment, CWorldObject, CWorldVolume, CShellMenu, CMemoryCard,
CViewport, CFrustum, IVisitor, SubjectEvent, CPublisher, BSGO_Destructable/Soldier/Tank, BSObject, BSSchedule,
CAIFilterRealVector3, CAITankDoodad, _spritepolyvert, Pause, KEYMAP and **PlacementNew.h**.
PlacementNew.h holds the one inline placement `operator new`. Under `GAME_HOST_LIBC` it includes `<new>`
instead (GameVarargs.h has used the same switch since before). The PC defines `GAME_HOST_LIBC`. This
removes 11 PC redefinitions of placement new (hB12).

### 4. PC hazards: new, moved and fixed (research/notes/pc-hazards.md)

- **New casts** (re-scan at 0fb8217a):
  - CThrownBullet.h:63 `(CLight*)m_light` of an `ISubject*`;
  - AITankDoodad.cpp:61 `(CAITankObject*)` of a CAIObject* (own view, no base);
  - Soldier_object_cleanup.cpp:373-374, the animated sphere through `CAnimatedSphereView`;
  - CAIFilterRealVector3.h:24, 26, whose copies go through CVector3Data;
  - bsbifunc_makenoise.cpp:82-83, CVector3 <-> CAIFilterRealPosition (hA18);
  - thrownbullet.cpp:633 and weapon.cpp:307, the contact normal read as `(const CVector3*)m_contacts`
    (first member, benign).
- **MotionKey conversion now has five users.** staticobjfactory.cpp:503, 515, 528 and 566 pass
  `(CStaticObject::MotionFrame*)` of the on-disc keys to the CTankObject, CHierObject, CAttachableObject and
  CStaticObject constructors. hierobject.cpp:621 (SwapOut) is the fifth. Hand-off item 3's load-time
  conversion has to cover the factory path too.
- **Fixed**: placement new (above); objcreate_swap, staticobjfactory's pool and placement casts,
  bsbifunc_hierfire and bsbifunc_attach (now on the real headers); bsbifunc_aistatus (merged).
- **Line moves for the items above** (morning line -> 0fb8217a):

  | Item | Morning | Now |
  |---|---|---|
  | BIF macro users | bsmachin.cpp:307; bsbifunc_schedules.cpp:239, 244 | bsmachin.cpp:289; **bsbifunc.cpp:1734, 1739** (the schedules unit is merged) |
  | CDMesh rebase | dmesh.cpp:324-329 | dmesh.cpp:291, 295 |
  | WeaponProperties index | weaponfactory.cpp:408, 414, 417, 423 | weaponfactory.cpp:384, 390, 393, 399 |
  | CMSHMatBin in place | staticmesh.cpp:476, 485 | staticmesh.cpp:438 |
  | `offsetPtr` through `GAME_PTR32(void)` | compartment_init.cpp:357, 390; staticmesh.cpp:495 | compartment_init.cpp:280, 313; staticmesh.cpp:457. compartment.cpp:334, 367 compile the same code as file duplicates. |
  | MotionKey | hierobject.cpp:769 | hierobject.cpp:621, plus staticobjfactory (above) |
  | script stack | bsbifunc_mpplayer.cpp:77; bsbifunc_random.cpp:108 | :74; :89 |

  The other lines in items 1-6 above are unchanged.

### 5. Merges, ownership and the source list

- **player.cpp is one unit** (mH2, d78e63a7). 30 fragment units (player_begincrouch .. player_weapon) are
  gone. `player` owns the file's statics (made `static` again), `__vt__13CPlayerObject` and the .rodata.
  The eight `player_weapon_*` units are a different file and stay.
- **bsbifunc.cpp's tail is the `bsbifunc` unit** (mG, 30b11b72): shake, reload, events, playercoll,
  collision, ground, aistatus, movewalk, obstacle, coverleave, orient, coverpoint, cover, coverstart,
  astar, aim, choosetarget, ai, schedules and the old __sinit unit. The schedule statics (BSSchedule,
  PopUpMessage, CScreenFlash, the hint and prompt buffers) are real objects with constructors. Runs A/B
  (66 units) are still fragments, split by rows 89 and 90.
- **compartment.cpp**: the unit `compartment` now places `__sinit_compartment_cpp`, the file's .data and its
  .bss (36.5 KB of statics, so unowned .bss is down to 72 B). The old 192-byte unit is renamed
  `compartment_shadows`. Every other function in src/game/compartment.cpp is a **file duplicate**
  (decision (ch)) of the unit that places it, among them IntersectNode, DrawNodeShadows, the bins and row
  60's DrawNode draft. A PC build that compiles whole files must take each function only from the file
  `progress/GMFE69.port_manifest.json` names (e.g. DrawNode from research/drafts/DrawNode.80075024.cpp,
  IntersectNode from compartment_intersect.cpp), or it gets duplicate definitions. The same applies to the
  other stripped file duplicates under (au)/(bs) (e.g. AIFilter_soldier_dtor, input_init's IsReady).
- **zero_fills** (decision (ca), config/GMFE69/zero_fills.json). The original linker left two duplicate weak
  tables as zeros in place (0x128 B at 0x80183b04: ISceneNode's and IVolume's). This is image bookkeeping
  only: the PC must not treat it as data.
- **GameCube-only build flags, no source change for the PC**: the global inline budget
  `-pragma "inline_max_total_size(6300)"` in the 605 GC 1.3.2 game C++ configs ((cg), fe3e9f18; not the C
  units), player.cpp's `-inline on,deferred` (bu), `rooted_locals`, `stripped_objects`, and the land.sh,
  commit_paths.sh and port_unit changes. None of these changes the PC source list beyond the merges above.
- Unowned data now: `.data` 6,402 B (22 vtables), `.rodata` 7,862 B, `.bss` 72 B, `.sbss` 182 B, `.sdata`
  317 B, `.sdata2` 5,267 B (research/tools/unowned_data.py).

### 6. Still open on the port side

1. The morning's items 1-6 stand: the `Ptr32<void>` specialisation; the BIF side table (users moved, see the
   table); load-time record conversion (MotionKey now with five users); the WeaponProperties index; script
   stack slots; disc-formats.md Q1-Q5 (unchanged today).
2. Re-spell PC-side CVector3 member uses (section 1).
3. Define `GAME_HOST_LIBC` in the PC build if it doesn't already (PlacementNew.h, GameVarargs.h).
4. Drop file duplicates when compiling whole files (section 5).
5. CShellMenu's raw save bytes and CMemoryCard's 20-byte file info; the colour words in
   `_spritepolyvert.color`, whose includers now include `player` (pc-hazards.md).
6. Own views that are left: 107 of 941 units still declare 213 private copies of 85 class names that a
   shared header defines (CVector3 11, fast_vec 10 ...; docs/PortReadiness.md step 3). Each of them can
   disagree with the header on the PC.
