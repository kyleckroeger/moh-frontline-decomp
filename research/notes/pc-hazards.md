# PC hazards in matched source (for the port)

Decision (ai), 2026-12-06: one list the port reads. Each entry is source the GameCube build needs exactly as it is
(changing it changes the bytes), but which does the wrong thing, or something different, on a 64-bit little-endian PC
build. Kinds: a pointer stored in a 32-bit integer (truncation), an index stored where a pointer lives, a value read
from a function that returns none, and 32-bit slots that the game treats as pointers.

Agents add an entry in the same commit as the landing that records it (unit, file:line at that commit, why, what the
port needs). An entry fixed later moves to "Fixed" with the commit. Line numbers below are at 886b9551 (2026-12-06).

Collected by hA9 from research/notes/shared-headers.md, research/notes/disc-formats.md and research/notes/ptr32.md.
Loaded file formats in general (pointer fields kept 32-bit with `GAME_PTR32`, byte order) are ptr32.md's subject and
not repeated here; neither are the port hand-offs that convert whole records at load (disc-formats.md, port-first.md
rulings 8).

## Pointers stored in 32-bit integers

| Unit | Line | What | Why it is kept / what the port needs |
|---|---|---|---|
| bsbifunc_mpplayer | src/game/bsbifunc_mpplayer.cpp:77 | `value.i = (int)player->m_soldier;` (BIFunc_MPGetPlayerBody) | Decision (z2): the value goes into a 32-bit script stack slot (BSValueView), so no pointer-typed variable can hold it. The port needs a handle table or a Ptr32-style mapping for objects pushed on the script stack. |
| bsbifunc_random | src/game/bsbifunc_random.cpp:108 | `**stack = (int)g_pBSObject->user->GetScriptData();` (GetMyInstanceData) | Ruling 9: same 32-bit script stack slot, holding the `void*` script data. Same fix as above. |
| (script stack, general) | src/game/bsbifunc_random.cpp:33 and the other units' `union BSValueView` | The script interpreter's stack slots are 4 bytes (`int**` stacks). | Only the two stores above are recorded; other builtins that push object pointers have not been surveyed. |
| bsmachin, bsbifunc_schedules | include/game/BIFFile.h:40-42; src/game/bsmachin.cpp:307; src/game/bsbifunc_schedules.cpp:239, 244 | `GAME_BIF_FUNCTION` / `GAME_SET_BIF_FUNCTION`: the BIF entry's function slot is an `unsigned int` holding a code pointer. | Ruling 8 (Q6): the slot is 32 bits in the file. The PC defines both macros first and resolves the slot through a side table indexed by entry (port hand-off). |
| dmesh | src/game/dmesh.cpp:325, 329 | CDMesh::Init rebases `part->m_vertices` through `(int)` and each vertex's first word with `*vertex += (unsigned long)this`. | Indexing the record instead changes Init's registers (disc-formats.md, CDMesh). Port hand-off: convert the vertices from CDMeshVertexRecord at load so this rebase never runs on a 64-bit pointer. |
| sbremove | src/ea/sbremove.c:18, 54 | `SNDPLATFORM_memfree(int, unsigned int)` gets the bank slot's `samples` pointer through `(unsigned long)`. | The declaration has a 32-bit address parameter (SNDPLATFORM is platform code the port replaces); `unsigned long` is also 32 bits on Win64. |
| stpparse | src/ea/stpparse.c:24-25, 140-143 | The patch parser's tag tables `int tagvalue[38]`, `int tagdata[38]` hold tag data pointers; the header fields (+0x20, +0x24, +0x2c, +0x30, `extra`, `envelope`) get `tagdata[n] + tagvalue[n]`. | Typing them as pointers needs the voice record (stagpat's SNDVOICEVIEW, run time) on a shared header first (disc-formats.md, sound banks). |
| UISStack | src/game/UISStack.c:21-30 | `UISParam_t`, the UI script interpreter's 4-byte stack slot, is a union of `long` and pointers. | A run-time structure, not a file format (disc-formats.md, UIStudio): on the PC the slot grows to 8 bytes; any code that steps or stores it as 4 bytes is wrong there. Not surveyed further. |
| UIStudio | src/game/UIStudio.c:72, 110 | Run-time records holding pointers into the loaded screen data (UISScreen_t, UISRateFnc_t's `pc`, UISInfo_t). | Not converted (disc-formats.md, UIStudio): they point into a file image whose offsets are 32-bit. |

## Indices stored where a pointer lives

| Unit | Line | What | Why it is kept / what the port needs |
|---|---|---|---|
| weaponfactory | src/game/weaponfactory.cpp:425, 431, 434, 440 | LoadWeaponObjects stores a record index or -1 in WeaponProperties +0x28 `mesh` through `(CStaticMesh*)j`, then reads it back with `(int)props[i].mesh` before storing the real mesh. | The slot is `GAME_PTR32(CStaticMesh)` (include/game/WeaponProperties.h:34): an index is not an address, so Ptr32's mapping breaks it. Port hand-off: keep the index in a side array, or resolve the meshes before storing (disc-formats.md, WeaponProperties). |

## Pointers passed as 32-bit values

| Unit | Line | What | Why it is kept / what the port needs |
|---|---|---|---|
| anim_callback_weapon | src/game/anim_callback_weapon.cpp:273 | weapon_cb compares its `void* weapon` argument to the plug-in record's `unsigned int weapon` with `(unsigned int)weapon`. | The callback's user argument carries a weapon value through a `void*` (the AnimFile.h plug-in field is 32 bits). Harmless if it is an id; wrong if a pointer reaches it. |

## Functions whose result is read but which return nothing

None open. CAnimObject::SetAnimationState (decision (af)) is declared `long` and anim_obj's body returns the value the
original leaves in r3 (hB7, 674f2653).

## Fixed (no longer hazards)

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
