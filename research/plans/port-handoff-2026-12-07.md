# Port hand-off, 2026-12-07 (for the moh-frontline-pc session)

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
