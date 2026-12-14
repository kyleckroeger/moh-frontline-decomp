# PC hazards in matched source (for the port)

Decision (ai), 2026-12-06: one list the port reads. Each entry is source the GameCube build needs exactly as it is
(changing it changes the bytes), but which does the wrong thing, or something different, on a 64-bit little-endian PC
build. Kinds: a pointer stored in a 32-bit integer (truncation), an index stored where a pointer lives, a value read
from a function that returns none, and 32-bit slots that the game treats as pointers.

Agents add an entry in the same commit as the landing that records it (unit, file:line at that commit, why, what the
port needs). An entry fixed later moves to "Fixed" with the commit. Line numbers below were re-checked at 0fb8217a
(2026-12-07 afternoon, pD2) after the day's merges and header moves; the cast table was re-scanned with
scratch/port1/hA11/casts.py over the listed units (output in scratch/port1/pD2/casts.txt).

Collected by hA9 from research/notes/shared-headers.md, research/notes/disc-formats.md and research/notes/ptr32.md.
Loaded file formats in general (pointer fields kept 32-bit with `GAME_PTR32`, byte order) are ptr32.md's subject and
not repeated here; neither are the port hand-offs that convert whole records at load (disc-formats.md, port-first.md
rulings 8).

## Pointers stored in 32-bit integers

| Unit | Line | What | Why it is kept / what the port needs |
|---|---|---|---|
| bsbifunc_mpplayer | src/game/bsbifunc_mpplayer.cpp:74 | `value.i = (int)player->m_soldier;` (BIFunc_MPGetPlayerBody) | Decision (z2): the value goes into a 32-bit script stack slot (BSValueView), so no pointer-typed variable can hold it. The port needs a handle table or a Ptr32-style mapping for objects pushed on the script stack. |
| bsbifunc_random | src/game/bsbifunc_random.cpp:89 | `**stack = (int)g_pBSObject->basic->GetScriptData();` (GetMyInstanceData) | Ruling 9: same 32-bit script stack slot, holding the `void*` script data. Same fix as above. |
| (script stack, general) | src/game/bsbifunc_random.cpp:32 and the other units' `union BSValueView` | The script interpreter's stack slots are 4 bytes (`int**` stacks). | Only the two stores above are recorded; other builtins that push object pointers have not been surveyed. |
| bsmachin, bsbifunc | include/game/BIFFile.h:40-42; src/game/bsmachin.cpp:289; src/game/bsbifunc.cpp:1734, 1739 (BSInitBIFuncs; bsbifunc_schedules was merged into the bsbifunc unit, mG 30b11b72) | `GAME_BIF_FUNCTION` / `GAME_SET_BIF_FUNCTION`: the BIF entry's function slot is an `unsigned int` holding a code pointer. | Ruling 8 (Q6): the slot is 32 bits in the file. The PC defines both macros first and resolves the slot through a side table indexed by entry (port hand-off). |
| dmesh | src/game/dmesh.cpp, CDMesh::Init | CDMesh::Init rebases `part->m_lists` through `(int)` and each list record's file offset with `*list += (unsigned long)this`. | Writing the rebase through the record's pointer instead changes Init's registers (disc-formats.md, CDMesh). Port hand-off: convert the list records from CDMeshListRecord at load so this rebase never runs on a 64-bit pointer. |
| sbremove | src/ea/sbremove.c:18, 54 | `SNDPLATFORM_memfree(int, unsigned int)` gets the bank slot's `samples` pointer through `(unsigned long)`. | The declaration has a 32-bit address parameter (SNDPLATFORM is platform code the port replaces); `unsigned long` is also 32 bits on Win64. |
| stpparse | src/ea/stpparse.c:24-25, 140-149 | The patch parser's tag tables `int tagvalue[38]`, `int tagdata[38]` hold tag data pointers; the header fields (+0x20, +0x24, +0x2c, +0x30, `extra`, `envelope`) get `tagdata[n] + tagvalue[n]`. | Typing them as pointers needs the voice record (stagpat's SNDVOICEVIEW, run time) on a shared header first (disc-formats.md, sound banks). |
| UISStack | src/game/UISStack.c:21-30 | `UISParam_t`, the UI script interpreter's 4-byte stack slot, is a union of `long` and pointers. | A run-time structure, not a file format (disc-formats.md, UIStudio): on the PC the slot grows to 8 bytes; any code that steps or stores it as 4 bytes is wrong there. Not surveyed further. |
| UIStudio | src/game/UIStudio.c:72, 109, 139 | Run-time records holding pointers into the loaded screen data (UISScreen_t, UISRateFnc_t's `pc`, UISInfo_t). | Not converted (disc-formats.md, UIStudio): they point into a file image whose offsets are 32-bit. |

## Indices stored where a pointer lives

| Unit | Line | What | Why it is kept / what the port needs |
|---|---|---|---|
| weaponfactory | src/game/weaponfactory.cpp:384, 390, 393, 399 | LoadWeaponObjects stores a record index or -1 in WeaponProperties +0x28 `mesh` through `(CStaticMesh*)j`, then reads it back with `(int)props[i].mesh` before storing the real mesh. | The slot is `GAME_PTR32(CStaticMesh)` (include/game/WeaponProperties.h:34): an index is not an address, so Ptr32's mapping breaks it. Port hand-off: keep the index in a side array, or resolve the meshes before storing (disc-formats.md, WeaponProperties). |

## Pointers passed as 32-bit values

| Unit | Line | What | Why it is kept / what the port needs |
|---|---|---|---|
| anim_callback_weapon | src/game/anim_callback_weapon.cpp:265 | weapon_cb compares its `void* weapon` argument to the plug-in record's `unsigned int weapon` with `(unsigned int)weapon`. | The callback's user argument carries a weapon value through a `void*` (the AnimFile.h plug-in field is 32 bits). Harmless if it is an id; wrong if a pointer reaches it. |

## Casts that assume a base class at offset 0

Decision (ao), hA11 2026-12-07. A C-style cast between class pointers is a static_cast (correct on the PC) only when
both classes are complete and related; through an incomplete type or a file's own view it reinterprets the pointer,
which is right only while the base really sits at offset 0. The RTTI records show single-inheritance chains with every
base at offset 0 (__RTTI__6CLight: IMovingSceneNode, ISceneNode, ...; __RTTI__11CTankObject: CHierObject,
CStaticObject, IMovingSceneNode, ISceneNode, ...), and clang puts a primary base at 0 too, so these work on the PC as
long as no class in the chain gains a second polymorphic base. Each becomes a static_cast when the class gets a shared
header (or the unit moves onto it). Found with clang's AST (CStyleCastExpr <BitCast> between class pointers over every
C++ unit; scratch/port1/hA11/casts.py); scene-node classes only, at the commit that adds this section.

Fixed in the same commit by including the real header (the casts are now static_casts, bytes unchanged): scene
(CPlayerObject, CCamera), propdat and AIPlayerDoodad (CPlayerObject), particlesystem_visible (CCamera),
static_obj_commit (CPlayerObject; its cast is now the implicit upcast), bsbifunc_attach, bsbifunc_floatingbone,
bsbifunc_mountedmg, bsbifunc_obstacle (CStaticObject).
Later (hA13): scene's SetWorld (CWorldObject, now game/CWorldObject.h; implicit upcasts); objcreate_thrown's
BSGO_Destructable store (CThrownObject derives from CStaticObject: implicit upcast).
Later (hB12..hA18, found gone by pD2's re-scan at 0fb8217a): objcreate_swap (CTankObject.h/CHierObject.h),
staticobjfactory's `(CStaticObject*)new (slot) CTankObject/CHierObject/CAttachableObject` and pool-slot views (now the
real classes), bsbifunc_hierfire, bsbifunc_attach (CAttachableObject.h), bsbifunc_aistatus (merged into bsbifunc).
Not listed (script and file records, not class hierarchies): bsbifunc.cpp:839, 845, 877 and objcreate_swap.cpp:205 view
a `MOH_core_Struct` as a larger script record (`PlacementView`, `MOH_tank_Struct`), and the TLTPair -> resource record
casts of LevelFileContents.h:51 (disc-formats.md, ptr32.md).

| Unit | Line | Cast | Why it is kept / what the port needs |
|---|---|---|---|
| static_obj_commit, static_obj_setlight | src/game/static_obj_commit.cpp:201; src/game/static_obj_setlight.cpp:91 | `(IMovingSceneNode*)m_attachedLight` (CLight) | CLight.h exists since hB11 (8 units on it); these two units don't include it yet (CLight is forward-declared). |
| CThrownBullet.h (all includers: weapon, static_obj_setlight, thrownbullet, ...) | include/game/CThrownBullet.h:63 | `GetAttachedLight() { return (CLight*)m_light; }` of an `ISubject*` | The header forward-declares CLight. Right while ISubject sits at offset 0 of CLight (single-inheritance chain, RTTI); a static_cast once CLight.h is included there. (pD2 re-scan) |
| static_obj_setlight | src/game/static_obj_setlight.cpp:136-137 | `(ISceneNode*)AsHierTankObject()` (CTankObject) | CTankObject.h exists since hB12; the unit doesn't include it. |
| AITankDoodad | src/game/AITankDoodad.cpp:61 | `((CAITankObject*)filter->m_aiObject)->Init()` of a CAIObject* | The unit's own CAITankObject view (line 14) declares no base; no shared CAITankObject.h. The `(CHierObject*)tank` cast of the earlier list is gone (CTankObject.h). (pD2 re-scan) |
| Soldier_object_cleanup, Soldier_object_draw | src/game/Soldier_object_cleanup.cpp:303-304; src/game/Soldier_object_draw.cpp:58-59, 91, 93 | `(ISceneNode*)` / `(CStaticObject*)` of a CWeapon* and back | CWeapon.h exists; these units only forward-declare CWeapon. |
| Soldier_object_cleanup | src/game/Soldier_object_cleanup.cpp:373-374 | `(CAnimatedSphereView*)sphere`, `(CAnimatedVolume*)sphere` of a CVolSphere* | The unit's own CAnimatedSphereView (line 96) reaches the animated sphere's `m_owner`; the volume allocator returns the animated volume typed as CVolSphere. Right only while the sphere is the animated volume's base at offset 0. (pD2 re-scan) |
| hierobject | src/game/hierobject.cpp:540 | `(ISceneNode*)other->AsAnimObject()` (CAnimObject*) | CAnimObject.h exists; the unit forward-declares CAnimObject. (bsbifunc_aistatus's cast of this kind went with the bsbifunc tail merge; the merged unit has none.) |
| hierobject, staticobjfactory | src/game/hierobject.cpp:621 (SwapOut); src/game/staticobjfactory.cpp:503, 515, 528, 566 (the CTankObject/CHierObject/CAttachableObject/CStaticObject constructors' last argument) | `(CStaticObject::MotionFrame*)motion->keys`, `(CStaticObject::MotionFrame*)t->m_motionData->...` | m_keys is pointed at MotionData.h's on-disc MotionKey records, read in place as CStaticObject's nested runtime MotionFrame (same 32-byte layout: CVector3 + CQuaternion). Unrelated types; on the PC the keys must be byte-swapped/converted at load and m_keys pointed at the converted copy (port hand-off, decision (az)). staticobjfactory's four casts were found by the pD2 re-scan. |
| thrownbullet, weapon | src/game/thrownbullet.cpp:899, 948; src/game/weapon.cpp:362, 413 | `(ISceneNode*)` of a CPlayerObject* | Both units only forward-declare CPlayerObject. |
| thrownbullet, weapon | src/game/thrownbullet.cpp:633; src/game/weapon.cpp:307 | `(const CVector3*)collision.m_contacts` (SClsnContact*) | Reads the first contact's `m_normal` (SClsnContact +0x00, a CVector3). First-member access: right on the PC too; listed so a port rewrite can spell it `m_contacts[0].m_normal`. (pD2 re-scan) |
| AIFilter_linechecks, AIFilter_collisiondist, static_obj_pathbegin | src/game/AIFilter_linechecks.cpp:114, 135; src/game/AIFilter_collisiondist.cpp:115; src/game/static_obj_pathbegin.cpp:116, 129, 138 (hA17) | `*(const CVector3*)&position` / `*(CVector3*)&next` of a CAIFilterRealPosition | Unrelated types: the 16-byte AI position (x, y, z, unused w) read as a CVector3 (four floats in its union). Same layout on the PC as long as both stay four floats; the original's code copies it as two doubles, so the source can't use a converting constructor. |
| CAIFilterRealVector3.h (all includers) | include/game/CAIFilterRealVector3.h:24, 26 | copy constructor and operator= copy through `*(CVector3Data*)this = *(const CVector3Data*)&o` | The 16-byte position copied as CVector3's union (two doubles). Same layout on the PC (both 16 bytes, no vtable); strict-aliasing only. (pD2 re-scan) |
| bsbifunc_makenoise | src/game/bsbifunc_makenoise.cpp:82-83 (hA18) | `*(CAIFilterRealPosition*)&p = *(const CAIFilterRealPosition*)&position` and back (CVector3 <-> CAIFilterRealPosition) | Unrelated classes, x/y/z at +0/+4/+8 in both (also on the PC); the copy through CAIFilterRealPosition's operator= keeps the original's float-by-float order, which the shared CVector3 (union copy) doesn't. Strict-aliasing only; a port may write a member-wise copy. |

## Saved or shared records whose layout the PC changes

| Unit(s) | Where | What | Port needs |
|---|---|---|---|
| ShellMenu_savegame, ShellMenu_load, ShellMenu_fade, ShellMenu_cardquery | include/game/CShellMenu.h (everything before `m_crc`, +0x18dc) | The save data is CShellMenu's own bytes up to m_crc, written to and read from the memory card raw, with a CRC over them (DataCRC). It holds bit-field records (StarLevelsInBits, UnlockedLevelsInBits, ShellSecretsInBits, ShellMedalsInBits, the +0x218 flags) whose bit order follows the GameCube's big-endian allocation, and big-endian ints. | A PC save format: either keep PC saves PC-only (any layout, CRC over the PC bytes), or convert field by field to read GameCube saves. (hB9) |
| MemoryCardGC vs CMemoryCard.h | src/game/MemoryCardGC.cpp (own view, `CARDFileInfo m_fileInfo`); include/game/CMemoryCard.h (`unsigned char m_fileInfo[20]`) | The defining file keeps its own view with the SDK's CARDFileInfo; the shared header declares the same 20 bytes. | If the port's CARDFileInfo is not 20 bytes, the two views disagree: give CMemoryCard.h the port's type (or move MemoryCardGC onto the header). (hB9) |

## Colour words whose byte order is the GameCube's

| Unit(s) | Where | What | Port needs |
|---|---|---|---|
| ConfigGC, Moh2, Pause, ShellMenu_update, player (was player_draw; merged into player.cpp, mH2 d78e63a7), sprite (also its `PolyVertWords` word view of the vertex, src/game/sprite.cpp:252) (CSprite::Link reads `((const CColor*)&vert.color)->r`..`a`, src/game/sprite.cpp:333-334, hA16), player_weapon_draw, pumhandler, TibPolygon_process, UserInterface, UserInterface_bulletstats/_draw/_radar/_score/_timestamp (includers at 0fb8217a) | include/game/_spritepolyvert.h (`unsigned long color`, +0x14) | The vertex colour is one word so that the vertex tables can be aggregates (`{u, v, x, y, z, 0x80808040}`); CSprite::DrawPoly reads it as the bytes r, g, b, a (sprite.cpp's CColor). On the GameCube 0x80808040 is r=g=b=0x80, a=0x40; little-endian it is a=0x80, r=0x40. TibPolygon_process writes the bytes through `(unsigned char*)&color` and the UserInterface units through `(CColor*)&color` (the same bytes on both). | Write the initialisers byte-order-independent (a CColor, or a macro packing r, g, b, a for the host), or have the PC DrawPoly read the word as 0xRRGGBBAA. (hB10) |

## Functions whose result is read but which return nothing

None open. CAnimObject::SetAnimationState (decision (af)) is declared `long` and anim_obj's body returns the value the
original leaves in r3 (hB7, 674f2653).

## Fixed (no longer hazards)

- Placement `operator new` defined without a guard in 11 units (a redefinition against the host's `<new>` on the PC):
  include/game/PlacementNew.h holds the one copy behind `GAME_HOST_LIBC` (the PC defines it and gets `<new>`); alarm,
  AnimObjFactory, compartment_init, dmesh, light, objcreate_swap, scene_list_reserve, staticmesh, staticobjfactory,
  UserInterface_init, world_volume include it (hB12, 08be8da1).

- player_weapon_object_head's `(CAnimObject*)this` casts: the unit is on CPlayerWeaponObject.h (derived from
  CAnimObject), so they are upcasts now (hB9, decision (ar)).
- CStaticObject +0x24 is `CStaticObject* m_link` (was `int data24`; decision (a), hA4).
- CStaticObject +0xec is `CPlayerObject* m_pathLeader` (was `int`; static_obj_scale stores g_scene.GetPlayer(0) there,
  static_obj_pathbegin reads the leader's position through it; hA10).
- CAIFilterObject ChooseTarget/ChooseMMGPoint keep `void*`; bsbifunc_choosetarget and bsbifunc_mmg store into pointer
  variables with no `(int)` cast (ruling 9, hA3).
- CSoldierObject attachment memsets name `m_attachments`/`m_attachTypes` (were `&m_weapons[9]`/`[17]`, a layout
  hazard; hB4).
- AnimChanStartAnim/AnimChanSwitchAnimByDuration take the file as `void*` (were `int`; dB4). saemsstr's stream request
  `file` is `char*` (was `int`; dB4). stpparse's `userdata[4]` is `unsigned char*` (dB5).
- ssysinit sizes the bank slot table as `count * sizeof(SNDBANKSLOT)` (was `* 12`, a heap overflow on the PC; dB5).
- StaticMesh attach nodes: player_mmg, attachobject, bsbifunc_mpprompt, bsbifunc_dump, hierobject read them through
  `StaticMesh` (their views held native pointers inside the file image; dB4).
