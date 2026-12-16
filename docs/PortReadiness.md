# For the PC port

The native PC port, [moh-frontline-pc](https://github.com/kyleckroeger/moh-frontline-pc), takes its game code from th
repository. This page says what is provided, what the port has to do differently, and what is still open. It replaces
the hand-off notes of 2026-12-07, whose file names and line numbers are out of date.

**Who does what** (maintainer, 2026-11-16 and 2026-12-06). This repository delivers source, headers and data that are
checked on the GameCube. That includes work only the port needs, such as disc structures and data ownership. Platform
layers, hooks, PC build files and PC fixes live in the port's repository. There is no port branch here.

## What you can take

| What | Where | State |
| --- | --- | --- |
| Source of every function | `src/` | All exact. [Remaining.md](Remaining.md) says what that does not prove |
| A list of which file holds what | `progress/GMFE69.port_manifest.json` | Every function and data symbol with its address, size and source file, or `original`. Written by `tools/port_manifest.py`, whose docstring gives the format |
| Types | `include/game/` | One definition per type, with [a few private copies left](Remaining.md#types-and-names) |
| Structures of the loaded files | `include/game/`, listed [below](#files-loaded-from-the-disc) | Each header documents its byte order |
| Scripts of the shell's screens | [ShellScripts.md](ShellScripts.md) | |
| Input routes for all 27 levels | [Emulator.md](Emulator.md#routes) | Usable as regression tests of the original's behaviour |

Compile a file only once: every function the manifest lists comes from one file. The exception is `AIObject.cpp`, which
is still split in two. `AIObject.cpp` also compiles the destructor, the virtual table and the type record that
`AIObject_ctor.cpp` defines, and the GameCube build drops those copies (`file_duplicates` in its manifest).

Functions listed under `discarded_functions` or `linker_stripped` in a unit's manifest are not in the original. They are
harmless in a PC build, but don't treat them as original code.

## Names that changed

Members, types and signatures were renamed as their meaning was found.
[`port-renames-2026-12-16.tsv`](../research/layout/port-renames-2026-12-16.tsv) lists every change in `include/game/` since
commit 61ed75f2 (2026-12-14). Its header explains the columns.

**Some old names now mean another member**, so old code can still compile and read the wrong field. In `CAIObject`, for
example, the old `m_flags` is now `m_statusFlags`, and the old `m_flags1a8` is now `m_flags`. Such rows are marked `NAME
REUSED`: rename those first, in the order the header gives.

Two other changes affect every file:

- **`CVector3`** (2026-12-07) keeps its components in a union: write `v.d.v[0]`, `[1]`, `[2]` instead of `v.x`, `v.y`, `v.z`.
  Size, alignment and mangled names did not change. `research/tools/cvector3_respell.py` rewrites a file. An accessor
  layer for the PC must stay in the port, because the GameCube compiler can't compile anonymous structs.
- **Include paths.** Files now take SDK types from the SDK's own headers instead of private copies. `Screen.cpp` and
  `light.cpp`, for example, include `<dolphin/gx.h>`, so the port's include path must supply it.

## Switches the port defines

| Macro | Effect on the PC |
| --- | --- |
| `GAME_PTR32`, `GAME_ADDR32`, `GAME_FROM_ADDR32` | 32-bit pointer fields in loaded files (`include/game/GamePtr32.h`, [`ptr32.md`](../research/notes/ptr32.md)) |
| `GAME_LITTLE_ENDIAN` | Skips the game's own byte swaps, for files that are little-endian on the disc |
| `GAME_HOST_LIBC` | Takes placement `new`, varargs and file handles from the host's headers |
| `GAME_BIF_FUNCTION`, `GAME_SET_BIF_FUNCTION` | Access to a script built-in's code pointer (`include/game/BIFFile.h`) |

## Files loaded from the disc

The game loads most files into memory and uses them in place, after turning stored offsets into pointers. The
structures are in shared headers with 32-bit pointer fields. "Swapped" formats are little-endian on the disc and the
game swaps them; "raw" formats are big-endian and the game reads them as they are.

| Format | Header | Byte order |
| --- | --- | --- |
| Level contents (`levelfile.lfc`) | `LevelFileContents.h` | swapped |
| Property data (`.bpd`) | `BPDFile.h`, `BPDRecords.h` | swapped |
| Property BSP tree | `PropBSP.h` | swapped |
| Skeleton (`.skl`) | `CharSkel.h` | swapped |
| Animation (`.emt`) and its plug-ins | `AnimFile.h` | swapped |
| Motion data (`.mvd`) | `MotionData.h` | swapped |
| Object collision boxes | `ObjLocationCollision.h` | swapped |
| Weapon and bullet parameters | `WeaponProperties.h`, `BulletProperties.h` | swapped |
| Table of script built-ins | `BIFFile.h` | swapped |
| Behaviour scripts | `BSCode.h` | swapped |
| Compartment geometry | `CPTFile.h` | raw |
| Collision database | `CDBFile.h` | raw |
| Static mesh | `StaticMeshFile.h`, `CMSHMatBin.h` | raw |
| Dynamic mesh | `CDMesh.h` | raw |
| Texture pack, shapes | `CTexturePack.h`, `ShapeFile.h` | raw |
| Fonts | `FontFile.h` | raw |
| Shell screens | `UISScrData.h` | raw |
| Sound banks | `AEMSModuleBank.h`, `SNDBank.h` | raw |

**Behaviour scripts need 32-bit pointers.** `BSFileReadClass` (`bsfile.cpp`) turns the offsets in `BSCode.h`'s records
into pointers in place. These fields are not `GAME_PTR32`, and the records have no 64-bit layout yet.

How each format was established is in [`disc-formats.md`](../research/notes/disc-formats.md).

## What the port must do

Each item is source that must stay as it is, because changing it changes the GameCube bytes, but that does the wrong
thing on a 64-bit little-endian PC.

1. **Specialise `Ptr32<void>`** without `operator*` (ruling 8). `GAME_PTR32(void)` is used in `BPDFile.h`, `CPTFile.h`,
   `CDMesh.h`, `UISParam_t.h`, `saems.c`, `compartment.cpp` and `staticmesh.cpp`.
2. **Back the script built-ins' code pointers with a side table** indexed by entry (ruling 8). The slot in the file is 32
   bits. `bsmachin.cpp` calls through it, and `BSInitBIFuncs` (`bsbifunc.cpp`) fills it.
3. **Convert class images at load** (ruling 8). On the GameCube the game builds a runtime object over the record, virtual
   table slot included. The plain record is declared next to each class:

   | Record | Header | Built by |
   | --- | --- | --- |
   | `CVolBoxRecord` | `ObjLocationCollision.h` | `AnimObjFactory.cpp` |
   | `CTextureRecord` | `CTexturePack.h` | `texpack.cpp` |
   | `CMSHMatBinRecord` | `CMSHMatBin.h` | `staticmesh.cpp` |
   | `CCPTMatBinRecord` | `CPTFile.h` | `compartment.cpp` |
   | `CPartBinRecord`, `CDMeshListRecord` | `CDMesh.h` | `CDMesh::Init` (`dmesh.cpp`), which also rebases list offsets through an integer |
   | `MotionKey` | `MotionData.h` | Read in place as `CStaticObject::MotionFrame` by `CHierObject::SwapOut` and `staticobjfactory.cpp` |

4. **Keep an index out of a pointer slot.** `LoadWeaponObjects` (`weaponfactory.cpp`) stores a record index or -1 in
   `WeaponProperties::mesh` and reads it back before it stores the real mesh.
5. **Give script stack slots a handle or a 32-bit address.** The script interpreter's stack slots are 4 bytes, and these
   built-ins in `bsbifunc.cpp` push pointers through an `int`: `GetMyInstanceData`, `BIFunc_MPGetPlayerBody`, and the
   places that push an AI doodad's data, `g_pGenericSoundMemory`, an event memory block and a record pointer. Search the
   file for `(int)` casts of pointers.
6. **Choose a save format.** The memory card save is `CShellMenu`'s own bytes up to `m_crc`, with bit-fields in big-endian
   order and a checksum over them. `CMemoryCard.h` embeds the SDK's `CARDFileInfo` where the SDK header is included and
   20 plain bytes otherwise, so the port's `CARDFileInfo` must be 20 bytes or the header needs its type.
7. **Fix the byte order of vertex colours.** `_spritepolyvert.h` holds r, g, b, a in one 32-bit word, initialised as
   `0x80808040` and read as bytes.
8. **Replace or widen EA sound code** that passes addresses as 32-bit values: `SNDPLATFORM_memfree` (`sbremove.c`,
   `snddrv.c`) and the tag tables in `stpparse.c`.
9. **Check `weapon_cb`** (`anim_callback.cpp`): it compares a `void*` with a 32-bit field. That is harmless for an id and
   wrong for a pointer.
10. **Build with `-fno-strict-aliasing`** (a suggestion). `CVector3` copies go through a union of doubles and floats, and
    some files cast between position types of the same layout.

[`pc-hazards.md`](../research/notes/pc-hazards.md) has more detail on most of these, and on class casts that are right
only while a base class sits at offset 0. Its line numbers and several file names date from 2026-12-07, before the
last file merges: search for the function instead.

Some original code also reads stack memory it never wrote, so a different compiler can change what the game does even
where the source is right. `SweepAllExtents` (`scene.cpp`) is the known case.

## Layouts settled by evidence

| Class | Settled | Evidence |
| --- | --- | --- |
| `CStaticObject` | 0x280 bytes | size in `new[]` |
| `CThrownObject`, `CTankObject` | 0x300 and 0x1000 bytes | allocation sizes |
| `CAIFilterRealPosition` | 16 bytes: x, y, z and an unused w | array element size |
| `CPathNode` | 24 bytes; its position is three floats, not a `CAIFilterRealPosition` | code |
| `CShellMenu` | 6,620 bytes | code and save size |
| `CCamera` | ten `CPlane`s, not a `CFrustum` member | a member would need a destructor the original lacks |

## Open questions for the port

From [`disc-formats.md`](../research/notes/disc-formats.md), with their numbers there:

- **Q1.** Should raw (big-endian) formats use a `BE<T>` field type? Until that is decided, the headers only document the order.
- **Q2.** Does the PC read the GameCube disc's files unchanged? Skipping the game's swaps assumes so.
- **Q3.** `TLT_LoadFileFromLevelBigFile` and `TLT_LoadFileNormal` are declared with different return types in different files
  (`void*`, `char*`, `const char*`). MSVC includes the return type in the symbol name. Is one shared declaration needed?
- **Q4.** `g_pNumLevelFileContents` (`toilet.cpp`) is an `int*` that holds a count.
- **Q5.** Is a separate macro wanted for reading an offset field before it is relocated (`skeleton.cpp`, `toilet.cpp`)?

Questions 6 to 8 were answered by ruling 8 ([SourceForms.md](SourceForms.md#rulings-on-files-data-and-headers)).
