# PC hazards in the matched source (for the port)

Source that the GameCube build needs exactly as it is, because a change would change the bytes, but that does the wrong thing,
or something different, in a 64-bit little-endian PC build. This is the one list the port reads (decision (ai)).
An entry names the file and the function; line numbers are left out because they go stale. Re-checked against the source on 2026-12-16.

Loaded files in general (pointer fields kept at 32 bits with `GAME_PTR32`, byte order) are in [`ptr32.md`](ptr32.md) and
[`disc-formats.md`](disc-formats.md), with the rulings on records that are converted as a whole at load.

## Pointers stored in 32-bit integers

| Where | What | Why it is kept, and what the port needs |
| --- | --- | --- |
| `bsbifunc.cpp`, `BIFunc_MPGetPlayerBody` | `value.i = (int)player->m_soldier;` | The value goes into a 32-bit slot of the script stack (`BSValueView`), so a pointer variable cannot hold it. The port needs a handle table, or a mapping like `Ptr32`, for objects on the script stack. |
| `bsbifunc.cpp`, `BIFunc_GetMyInstanceData` | `**stack = (int)g_pBSObject->basic->GetScriptData();` | The same slot, holding the `void*` script data (ruling 9). The same fix. |
| `bsbifunc.cpp`, all builtins that use `BSValueView` | The script interpreter's stack slots are 4 bytes (`int**` stacks). | Only the two stores above are recorded. The other builtins that push object pointers have not been surveyed. |
| `BIFFile.h`; `bsbifunc.cpp`, `BSInitBIFuncs`; `bsmachin.cpp`, `BSOpCodeFunc_BIFNCALL` | `GAME_BIF_FUNCTION` and `GAME_SET_BIF_FUNCTION`: the function slot of a BIF entry is an `unsigned int` that holds a code pointer. | The slot is 32 bits in the file (ruling 8). The PC defines both macros first and resolves the slot through a side table indexed by entry. |
| `dmesh.cpp`, `CDMesh::Init` | Rebases `part->m_lists` through `(int)`, and the file offset in each list record with `*list += (unsigned long)this`. | Doing it through the record's pointer changes the registers. Convert the list records from `CDMeshListRecord` at load, so that this code never runs on a 64-bit pointer. |
| `sbremove.c`, `SNDbankremove` | `SNDPLATFORM_memfree(int, unsigned int)` gets the bank's `samples` pointer through `(unsigned long)`. | The parameter is a 32-bit address. `SNDPLATFORM` is platform code that the port replaces; `unsigned long` is also 32 bits on Win64. |
| `stpparse.c`, `SNDI_parsetimbre` | The tag tables `tagvalue[38]` and `tagdata[38]` are `int` and hold pointers to tag data; the header's curve, envelope and LFO fields get `tagdata[n] + tagvalue[n]`. | Typing them as pointers needs the voice record in a shared header first (disc-formats.md, sound banks). |
| `UISParam_t.h`; `UISStack.c` | `UISParam_t`, the slot of the UI script stacks, is a union of `long` and `GAME_PTR32` pointers. | A run-time structure, not a file format. If the port widens the slot to 8 bytes, code that steps over or stores it as 4 bytes is wrong there. Not surveyed further. |
| `UIStudio.c` | Run-time records (`UISScreen_t`, the rate functions' `pc`, `UISInfo_t`) hold pointers into the loaded screen data. | They point into a file image whose offsets are 32 bits (disc-formats.md, UIStudio). |

## Indices stored where a pointer lives

| Where | What | Why it is kept, and what the port needs |
| --- | --- | --- |
| `weaponfactory.cpp`, `CWeaponFactory::LoadWeaponObjects` | Stores a record index or -1 in `WeaponProperties::mesh` with `(CStaticMesh*)j`, and reads it back with `(int)props[i].mesh` before it stores the real mesh. | The slot is `GAME_PTR32(CStaticMesh)`. An index is not an address, so `Ptr32`'s mapping breaks it. Keep the index in a side array, or resolve the meshes before storing (disc-formats.md, WeaponProperties). |

## Pointers passed as 32-bit values

| Where | What | Why it is kept, and what the port needs |
| --- | --- | --- |
| `anim_callback.cpp`, `CAnimCallbacks::weapon_cb` | Compares its `void* weapon` argument with the plug-in record's `unsigned int weapon` through `(unsigned int)weapon`. | The callback's user argument carries a weapon value through a `void*`. Harmless if it is an id, wrong if a pointer reaches it. |

## Casts that assume a base class at offset 0

A C-style cast between class pointers is a `static_cast`, which is right on the PC, only when both classes are complete and
related. Through an incomplete class it reinterprets the pointer, which is right only while the base sits at offset 0
(decision (ao)). The type records show single inheritance with every base at offset 0, and clang puts a primary base at 0 too.
So these work on the PC until a class in the chain gains a second polymorphic base. Including the class's header in the unit fixes one.

| Where | Cast | Note |
| --- | --- | --- |
| `static_obj.cpp`, `CStaticObject::CommitUpdate` and `SetAttachedLight` | `(IMovingSceneNode*)m_attachedLight` | `CLight` is only forward-declared. |
| `static_obj.cpp`, `CStaticObject::HandleBulletCollision` | `(ISceneNode*)AsHierTankObject()` | `CTankObject` is only forward-declared. |
| `CThrownBullet.h`, `GetAttachedLight` | `(CLight*)m_light`, from `ISubject*` | Reinterprets in every file that has not included `CLight.h` before this header. |
| `hierobject.cpp`, `CHierObject::OnCollision` | `(ISceneNode*)other->AsAnimObject()` | `CAnimObject` is only forward-declared. |
| `thrownbullet.cpp`, `CThrownBullet::CommitUpdate`; `weapon.cpp`, `CWeapon::FireBullet` | `(ISceneNode*)` of a `CPlayerObject*` | `CPlayerObject` is only forward-declared. |
| `Soldier_object.cpp`, `CSoldierObject::Init` | `(CAnimatedSphereView*)sphere` and `(CAnimatedVolume*)sphere`, from `CVolSphere*` | The file's own `CAnimatedSphereView` reaches the owner pointer of the animated volume, which the allocator returns typed as a sphere. `animplayer.cpp`, `CAnimatedPlayer::Init`, has the second cast. |

These casts are between unrelated types, or read a record through its first member. The layouts agree on the PC:

| Where | Cast | Note |
| --- | --- | --- |
| `hierobject.cpp`, `CHierObject::SwapOut`; `staticobjfactory.cpp`, `AllocateStaticObject` (four constructor calls) | `(CStaticObject::MotionFrame*)motion->keys` | `m_keys` points at the `MotionKey` records of the loaded file, read in place as 32-byte run-time frames. The keys must be converted at load, and `m_keys` pointed at the converted copy (decision (az)). |
| `thrownbullet.cpp`, `CThrownBullet::OnCollision`; `weapon.cpp`, `CWeapon::Update` | `(const CVector3*)collision.m_contacts` | Reads the first contact's `m_normal`, its first member. A port can write `m_contacts->m_normal`. |
| `AIFilter.cpp`, the line checks; `static_obj.cpp`, `CStaticObject::UpdatePathMotionDestAndSpeed` | `*(const CVector3*)&position`, from a `CAIFilterRealPosition` | Both are four floats. The original copies the position as two doubles, so a converting constructor does not fit. |
| `bsbifunc.cpp`, the noise builtin; `AIObject.cpp`, `CAIObject::StoreClosestCoverPoint` | `CVector3` read or written as `CAIFilterRealPosition` | Keeps the original's copy, float by float. Only strict aliasing is at stake. |
| `CAIFilterRealVector3.h` | The copy constructor and `operator=` copy through `CVector3Data` | Strict aliasing only. |

## Saved or shared records whose layout the PC changes

| Where | What | What the port needs |
| --- | --- | --- |
| `CShellMenu.h`, everything before `m_crc` (+0x18dc); `ShellMenu.cpp`'s save and load functions | The save data is the bytes of `CShellMenu` up to `m_crc`, written to the memory card raw with a CRC over them. It holds bit-field records (`StarLevelsInBits`, `UnlockedLevelsInBits`, `ShellSecretsInBits`, `ShellMedalsInBits`, the flags at +0x218), whose order follows big-endian allocation, and big-endian integers. | A save format for the PC: either saves that only the PC reads, with the CRC over its own bytes, or a conversion field by field to read GameCube saves. |
| `CMemoryCard.h` | `m_fileInfo` is `CARDFileInfo` for a file that includes the SDK's card header, and 20 bytes for the others. | If the port's `CARDFileInfo` is not 20 bytes, the two disagree: give both the port's type. |

## Colour words whose byte order is the GameCube's

`_spritepolyvert.h` holds a vertex colour as one word, `unsigned long color`, so that the vertex tables can be aggregates
(`{u, v, x, y, z, 0x80808040}`). `sprite.cpp` reads it as the bytes r, g, b, a. On the GameCube 0x80808040 is
r = g = b = 0x80 and a = 0x40; on a little-endian machine it is a = 0x80 and r = 0x40. `TibPolygon_process.cpp`,
`UserInterface.cpp` and others write single bytes through a cast of `&color`, which is the same on both. The port can write the
initialisers with a macro that packs r, g, b, a for the host, or have its `DrawPoly` read the word as 0xRRGGBBAA.

Users of the header: `ConfigGC.cpp`, `Moh2.cpp`, `Pause.cpp`, `ShellMenu.cpp`, `TibPolygon_process.cpp`, `UserInterface.cpp`,
`player.cpp`, `player_weapon_object.cpp`, `pumhandler.cpp` and `sprite.cpp`.

## Floating-point contraction

MWCC and clang don't fuse the same multiply-adds under `-fp_contract on` / `-ffp-contract=on`. MWCC leaves a square of a
value it loads in the same expression, and a product it reuses, unfused. The rule, the evidence and how to check a site
are in [`mwcc-fp-contract.md`](mwcc-fp-contract.md).

## Functions whose result is read but which return nothing

None. `CAnimObject::SetAnimationState` is declared `long` and returns the value the original leaves in r3 (decision (af)).
Three more were found by the port's prototype check (`tools/proto_check.py` in moh-frontline-pc) and now return what the
original leaves in r3, with the same bytes: `MEM_initadr` (meminitadr.cpp, read by `MEM_init` and `MallocInit.cpp`),
`SNDMEMI_restore` (smemman.c, read by `SNDSYS_restore`) and `aems_BankAlloc` (sound.cpp, which `SNDAEMSI_addmodulebank`
calls to move the bank and then uses the block it returns).

## Declarations that differ from the definition on purpose

A caller whose bytes need another result type keeps its own declaration (decision (ax)). These differ from the definition
in a way that matters on a 64-bit PC, which has to declare them as defined:

| Where | Declared | Defined |
| --- | --- | --- |
| `UIStudio.c` | `int UISExecuteFnc(...)` | `signed char` (UISUtils.c); declared as `signed char`, the callers' bytes change |
| `sound.cpp` | `int SNDAEMS_asyncloadmodulebankdone(void)` | `unsigned char` (saemsmbf.c); declared as `unsigned char`, the caller's `> 0` test changes bytes |
| `snddrv.c` | `MIX_playinit(...)` with an `int` sixth parameter | `unsigned char* stretch` (smixer.c): the caller passes the patch header's `stretch[]`, which `stpparse.c` fills with pointers kept in ints (above) |
| `IStudio.cpp` | `UISProcessEvent(..., float*, ...)` | `UISParam_t*` (UIStudio.c): the caller passes a float that the studio reads as a parameter |

## Reads past the end of an array

| Where | What | Why it is kept, and what the port needs |
| --- | --- | --- |
| `Soldier_object.cpp`, `CSoldierObject::OnCollision` | Looks for a contact whose normal points up with `contact++`, not along `m_next`, so it walks through `collision.cpp`'s pool of 300 `g_aClsnContacts` from the first contact on, and past the pool's end if no later contact points up. | It is the original's code. On the GameCube what follows the pool is the same every run; on the PC it is different memory. The port stops at the pool's end (`contact < g_aClsnContacts + 300`), which gives the same answer whenever the original stays in the pool. |

## Results that depend on what memory held before

The original reads memory nobody wrote for this purpose, and scripts branch on it. A PC build that gives a natural value
(0, or a cleared block) gets the other branch. Each was found with the parity trace.

| Where | What | What the port needs |
| --- | --- | --- |
| `animemot.cpp`, `AnimFileRelocate` | The transitions share their data records, and each pointer to a record swaps it once more, so a record with an even number of pointers stays in the file's byte order and reads as a type that matches no case. Details in [`anim-transition-blobs.md`](anim-transition-blobs.md). | Its files are little-endian, so it swaps nothing; it swaps a record once for every pointer after the first. |
| `bsbifunc.cpp`, `BIFunc_GetWayPointInfo`, info 4 | `result = *(int*)&flag` reads the word that holds the bool: 0x00 and three stale stack bytes, never 0 in Dolphin. Details in [`getwaypointinfo-stale-flag.md`](getwaypointinfo-stale-flag.md). | A nonzero constant of the same form. |
| `explosion.cpp`, `CExplosion::Visit`; `bsutil.cpp`, `GetFreeElement` | The copy of an unhandled hit is the block just freed, and scripts read event blocks after the event. Details in [`explosion-event-block-reuse.md`](explosion-event-block-reuse.md). | The event blocks must not be cleared when handed out. |
