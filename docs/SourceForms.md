# Source forms and rulings

Accepted source must compile to the original's exact bytes. That alone is not enough: many spellings give the right
bytes and some of them mislead a reader or the PC port. This page lists which spellings the maintainer has accepted and
declined. Read it before changing accepted source. [Game.md](Game.md#conventions-in-the-source) has the everyday conventions.

Two kinds of entry appear here:

- A **ruling** was made by the maintainer. It stands until the maintainer changes it.
- A **coordinator decision** was made by the session that ran the work at the time. It is reversible, and a ruling overrides it.

Dates are when the form was decided; (q1) to (q3) are questions of the cleanup that the maintainer answered on 2026-12-16. The discussions behind them are in the work log and the plans, which were removed from
the tree on 2026-12-16 and can be read in the tag `pre-cleanup-2026-12-16`
(`git show pre-cleanup-2026-12-16:research/log/autopilot.md`).

## The principle

Accepted: a form that a programmer could have written, or that the original's code shows, and that adds no storage and
no instruction the original lacks. What is inferred is marked as inferred in a comment.

Declined: a form whose only purpose is to steer the compiler by adding storage, stack slots or code, and content that is made up.

## Accepted forms

### Names, copies and locals

| Form | Example | Decided |
| --- | --- | --- |
| A named copy that adds no storage: `T* const self = this`, a typed parameter copy, an index local | many files | 2026-10-30 |
| A used named local that keeps a function over the size at which the compiler expands it | `AIFilter.cpp`'s two `UpdateFromGameObject`, `ShellMenu.cpp`, `bsbifunc.cpp` | 2026-12-16 (q2) |
| A local reference to a parameter or variable: `CVector3& tr = target;` | `anim_callback.cpp` | 2026-12-07 |
| A reference to a temporary built with the class's own constructor | | 2026-12-07 |
| Assignment inside an expression, into a named local the function really reuses | `bsbifunc.cpp`, `targetOffset` | 2026-11-30 |
| A local struct with one field that holds a cursor: `struct Er { const char* p; } er;` | `ShellMenu.cpp` | 2026-11-29 |
| A constant initialisation chain with a literal, `a = b = c = K`, and a store chain into a member plus a local that is used afterwards | `pumhandler.cpp`, `extra = m_messages[i].m_extra = entry[0]` | 2026-11-12 |
| A local reused for an unrelated value | `dmcluster.cpp`, `_matrix_rot_yzx` | 2026-12-14 |
| A no-op self-assignment, with a comment: of a member just read into a local, of a local, or of an inline function's by-value parameter | `matrix_rotate.cpp`, `one = (float)one` | 2026-10-23, 2026-12-07, 2026-12-14 |
| A dead initialiser that emits nothing: `double f0, f1 = 0.0, f2;` | `staticmesh.cpp`, `CStaticMesh::DrawNode` | 2026-12-06 (4) |
| The chain of named copies of the light position | `dmesh.cpp`, `CPartBin::Link` only | 2026-12-07 |

The last row reversed a ruling of 2026-12-05, for that one function.

### Inline helpers

| Form | Example | Decided |
| --- | --- | --- |
| A single-use inline helper, a byte-offset loop, an inferred constructor | many files | 2026-10-29 |
| A small helper that returns a value (a product, a difference, a typed read) where the original shows a return temporary. Use the original's name wherever a symbol gives one (`CVector3::Sub`, `Scale`, `Dot`) | `particlesystem.cpp`, `Sec`; `bsbifunc.cpp`, `ReadObject` | 2026-11-12, 2026-11-24, 2026-12-06 (3) |
| A helper that writes through a reference parameter | `particlesystem.cpp`, `Kin`; `bsbifunc.cpp`, `ToFilterPosition` | 2026-12-06 (3), 2026-12-13 |
| A written-out cross product helper | `Soldier_object.cpp`, `UpCross` | 2026-11-30 |
| A helper that applies `fabs` in place to one double | `staticmesh.cpp`, `AbsInPlace` | 2026-12-05 |
| Two inline copies of a block, when the original's two copies compile differently | `AIObject.cpp`, the target filter step; `buddy.cpp`, the ready list | 2026-11-12, 2026-11-16, 2026-11-24 |
| A single-use member that fixes the operand order of a compare | `DwiHashMap.h`, `Differs` | 2026-11-29 |
| A class `operator new`, or a single-use helper, that returns through a named local | `objcreate.cpp`, `BSGO_Tank`, `AllocHier` | 2026-11-24 |
| `#define getnode`, one macro body for all its users | `path.c` | 2026-12-06 (1) |
| A view-only accessor in a shared header, commented with the unit its name is inferred from | many headers | 2026-12-06 (11) |
| An empty inline called with a by-value argument, which reads like a compiled-out debug check | `buddy.cpp`, `Check(BuddyState)` | 2026-11-13, coordinator |

Changing an inline helper's body is fine as long as every user takes the new body and stays exact (2026-11-24).

### Casts and expressions

| Form | Example | Decided |
| --- | --- | --- |
| A pointer cast between types of the same layout, so that a file can use a shared header | | 2026-12-06 (5) |
| `(EClsnId)-1`: an integer cast to an enum, rather than an invented enumerator | | 2026-12-06 (10) |
| A no-op `(int)` cast inside an index | `staticobjfactory.cpp`, `Init` | 2026-11-29 |
| The no-op pair `c = a + 1; c = b + c - 1;` where the original has `addi rX,rY,0` | `random.cpp`, `srandom.c` | 2026-11-30 |
| Spellings found by search: `v.d.v[i]` or `((float*)&v)[i]` per use, a repeated subexpression, the order of independent statements | `particlesystem.cpp` | 2026-12-07 |
| A multiply that first builds a vector of three equal factors and then multiplies by component | `particlesystem.cpp` | 2026-12-06 (3) |
| The unused `++` in `switch (m_language = language++)`, with one body for all users | `ShellMenu.cpp` | 2026-12-14 |
| Redundant tests, redundant zeroing and a dead `else`, when the original's instructions show them | | 2026-11-12 |
| `(void)0;` statements that stand in for compiled-out debug code, where the original's function was too long to be inlined, with a comment | `sound.cpp`, `AEMS_Update` | 2026-10-21 |
| A pointer to one pointer type passed as a pointer to another, for an output parameter | `stream.cpp`, `validhandle` | 2026-11-16 |
| An identity statement for a compiled-out statement in an otherwise empty `case`, with a comment | `pumhandler.cpp` | 2026-11-12 |

### Compiler controls

`#pragma dont_inline` (2026-10-29), `#pragma auto_inline off` (2026-11-12) and `#pragma inline_max_size` /
`inline_max_total_size` (2026-11-30) are accepted, as is per-field `volatile` on shared EA data.
Use them only where the plain form does not give the original's code; several were removed again on 2026-12-16.

The [extab padding patch](Progress.md#extab-padding-patches) (2026-10-27) is the one place where the build changes compiler output.

### Code the original's linker removed

The original's linker dropped functions that nothing calls, but their strings, constants, class names and the placement
of other data can survive. Source may hold such a function, marked as inferred, in these cases:

- **Stubs of classes** that the original names (2026-10-29). Bodies are minimal: `Screen.cpp`'s two screen modes,
  `player.cpp`'s `GelziabarStone` (2026-11-30).
- **Gap functions with logic** where the file's layout needs the function and its content follows from the references
  (2026-11-13): `light.cpp`'s `DestroyAnimLightManager`, `world_volume.cpp`'s `RemoveAllSubVolumes`, `toilet.cpp`'s
  `TLT_GetLevelFileName`.
- **Block functions** (2026-11-12): a file's leftover strings, copied into a function with no logic. Used by
  `ShellMenu.cpp`, `UserInterface.cpp` and `rcmp_main.cpp` (`rcmp_main_block.h`). Declined for any other file.
- **The inferred functions of 2026-12-16** (q1): `TurnTowardTarget` (anim_callback.cpp), `IsAbove` (explosion.cpp),
  `SegmentBoxSqrDistance` (box.cpp) and `IsPointInLightVolume` (proxtrig.cpp).
- **Ordinary functions whose callers expand them** (coordinator's reading of q1, 2026-12-16). Each holds code its live
  caller runs, and only its being a separate function is inferred, from the order of the constants: `ObjectSpeed`
  (soundschedule), `BlendValues` (skelblend), `FadeFrom` (lightvolman_volumes), `CCollision::Reset`,
  `CCamera::UpdateProjection`, `TopMessageY` (pumhandler), `ClearScreen` (dvdStatus_base), `AngleTolerance` (plane_ctor),
  `interpolate` (sdecmut), `ResetFontScale` (ConfigGC), and `skybox.cpp`'s out-of-line `CSkyBox` constructor:
  `CreateInstance` runs its body, and only its being out of line is inferred.

### Accepted for one function only

- **Dead profiling timers** (2026-12-14), spelled with a one-pass loop or a one-element array, only where the original
  calls `OSGetTick()` and drops the result: `TestCDBBranchNodeCollision<CLine3>`, the capsule `TestCollision`,
  `SweepAllExtents`. The exact wording is inferred.
- **A guessed line** in `DMClusterSkelTraverseHeirarchy` (2026-12-14): `if (depth--) depth = 0;`, a test that is always
  false. What the original tested is unknown, and the source says so.
- **Room a callee needs** (2026-12-14): `SFILTER_unpackxalf`'s `float discard[2 + 28]`, because the decoder it calls stores
  two samples in front of its output.
- **Two manifests for one source file** (2026-12-16, q3), for `compartment.cpp` as a last resort. Not needed: the file is one unit.

## Declined forms

- Anything that adds storage, slots or code only to steer registers: one-element arrays (except the timers above),
  padding arrays, unused array elements, chained copies `x(copy = y)`, `(int)(filter = 0)`.
- Invented functions or dead branches with made-up logic to hold leftover strings or constants. On 2026-12-16 this was
  applied to `path.c`, `AISplinePath.cpp`, `AIObject.cpp`, `Pause.cpp` and `animskinned.cpp`: their leftover constants
  [stay taken from the original](Remaining.md#data-taken-from-the-original).
- Identity wrappers and identity copies (`RetV`, `KeepU`, `Copy()`), and a by-value `operator=` used only to move stack slots.
- A second body for the same inline function in another file or function, and a macro where another file has an inline.
  Two copies whose originals compile differently are the accepted exception above.
- Hand-written virtual table stores after placement new; a nested trivial placement new that only adds a copy (2026-11-29).
- A countdown loop that stands in for a pointer step, a 64-bit round trip of a loop counter, and stepping a pointer from
  one local into another, which is undefined behaviour (2026-12-14).
- Inserted assembly in place of compiled code, and any patch of instructions ([CONTRIBUTING.md](../CONTRIBUTING.md)).

## Rulings on files, data and headers

Headers and notes cite the numbered rulings of 2026-12-06 as "ruling N":

| Ruling | Content |
| --- | --- |
| 1 | `#define getnode` is accepted (above). |
| 2 | An extra parameter plus a carry copy in the random generators is accepted. Not used since 2026-12-16. |
| 3 | The three-equal-factors multiply and the `Sec` and `Kin` helpers are accepted (above). |
| 4 | The dead initialiser in `CStaticMesh::DrawNode` is accepted (above). |
| 5 | Pointer casts alone may move a file onto a shared header, if its bytes stay identical. |
| 6 | A unit may hold data only. It keeps the category of its file. |
| 7 | When the evidence names no single owner for a piece of data, pick one, and write the evidence and the alternative in [`unowned-data.md`](../research/notes/unowned-data.md) ("owner inferred"). |
| 8 | Records loaded from disc: a code pointer is a plain 32-bit field behind one accessor; a class image gets a separate plain record, which the PC converts at load; `GAME_PTR32(void)` stays; the `#ifndef GAME_LITTLE_ENDIAN` guards around byte swaps stay. |
| 9 | `void*` results stay `void*` in headers. A use stores them in a pointer variable if the bytes allow it, else casts to `(int)` and is listed as a hazard for the port. |
| 10 | Integer-to-enum casts are accepted; name an enumerator only when evidence gives the name. |
| 11 | View-only accessors go into shared headers as inlines, commented "name inferred from <unit>". |
| 12 | `CStaticAnimMesh : private CStaticMesh`, from its type record. |
| 13 | A file whose original shows deferred inlining is written in reverse image order. The evidence decides per file. |

Other rulings that still hold:

- **`CVector3` is a union** of doubles and floats, `v.d.v[i]` (2026-12-07).
- **The DSP microcode** (`axDspSlave`) is transcribed as data (2026-11-13).
- **172 bytes that are not code** are left out of the progress total (2026-12-14, [Progress.md](Progress.md#counting-rules)).
- **PC-only work belongs in the port's repository**, `moh-frontline-pc`, and there is no port branch here (2026-11-16).
  Headers, disc structures and data ownership are this repository's work even when only the port needs them (2026-12-06).
- **Multiplayer** is part of the decompilation; it was only left for last.

## Lettered decisions

Comments in the source, the tools and the notes cite coordinator decisions by letter, such as "decision (y)". These are the
ones that are cited. All of them are coordinator decisions: reversible, and overridden by a ruling. They date from 2026-12-05 to 12-07.

### Names and types

| Decision | Content |
| --- | --- |
| (a) | `CStaticObject` +0x24 is typed as a pointer, because an `int` that holds a pointer breaks on a 64-bit target. |
| (b) | A member object whose class has no header yet is an opaque range of bytes. The same letter marks an inline placement `operator new` in a class header (`CSprite.h`); it emits no symbol. |
| (c), (l) | A member's name comes from the file that defines the class, unless that name is a placeholder or the file only copies the field; then the readers' name is used. |
| (g) | Where two readers disagree on a field's type, its meaning depends on the record's kind: use a named union or one record per kind. |
| (h), (j) | A view shared by several kinds of record is typed as the common head plus one record per kind. Two kinds share a type only if their layouts are the same. |
| (w), (r) | `GAME_PTR32(void)` stays for a slot whose type is unknown; a slot whose type the readers show gets that type. |
| (z1) | `CPlayerObject` +0x7c8 is `CAnimatedPlayer* m_soldier`, the multiplayer body. |
| (z2), (ai) | A place that would break on the PC and cannot change without changing the bytes is listed in [`pc-hazards.md`](../research/notes/pc-hazards.md). |
| (af) | `CAnimObject::SetAnimationState` returns `long`: a caller in `bsbifunc.cpp` tests the result. |
| (am), (ct) | A class's size follows from its allocations: `CStaticObject` is 0x280 bytes, `CAIFilterRealPosition` is 16 (the element size its array constructor is given). |
| (an), (bn) | Mangled names are evidence of the original's names and signatures: `CStaticObject::MotionFrame` is a real nested struct, and `fast_vec::begin()` and `end()` are not `const`. |
| (ao) | Between classes that really derive from each other, write `static_cast` or the implicit conversion. Any other cast that relies on the layout goes into `pc-hazards.md`. |
| (as) | `CLightVolumeManager` is 24 bytes, as its own file uses it. |
| (ax) | A result type follows the file that defines the function; a caller whose bytes need another type keeps its own declaration. |
| (az) | A pointer read in place from a disc record is listed in `pc-hazards.md` and converted when the PC loads the file. |
| (bb) | `CFrustum` is a real class, but `CCamera` holds `CPlane m_planes[10]`: with a `CFrustum` member the player's constructor emits a weak destructor that the original lacks. |
| (cv) | `CDBTriTexIndex::m_surface`: every reader uses it as the surface type. |
| (da) | `CPathNode` holds a position of three floats, with `m_searchNode` behind it at +0xc. |
| (dd) | `CParticleSystem::GetRenderType` returns `int` and `RenderSystem` returns `bool`, as the instructions show. |

Some names are this project's and not attested by the original: `CVector3Base`, `SExtentData`, `CFontTexture`, `CPathNodePosition`.

### Inline functions, weak copies and virtual tables

The compiler emits a "weak copy" of an inline or virtual function in every file that needs one, and the linker keeps one of
them. Where the original kept it shows which file compiled it, so the source has to emit it there.

| Decision | Content |
| --- | --- |
| (i) | `CVector3(const float (&)[3])` is an inferred inline constructor, for units where building the vector from its three components at the call (f) does not give the bytes. |
| (k), (cu), (cz) | Where two units compile an inline helper differently, the header has one body, and the other unit writes the expression out at the call, in the original's load order. |
| (n) | A file whose original holds a weak copy of an inline method calls that method through its base class. |
| (s) | Units whose class embeds `CAnimated`, `CAnimSkinned` or `CAnimMorph` moved to the shared headers together with that class. |
| (x), (bv) | Overrides may be declared in another order where the virtual table stays the same, to place the table in the right file. |
| (y), (z3) | A member whose weak copy one file places in the original is only declared in the header, and that file defines it `__declspec(weak)` (y). An inline that only one file uses is declared `inline` in the header and defined in that file (z3). |
| (z5) | A weak copy whose caller is unknown is left out; no caller is invented for it. |
| (ab) | When a unit starts to emit a weak copy, the original decides: if its copy lies in this unit's range, (y) applies; if not, this unit's is a dropped duplicate and goes into the manifest's `weak_duplicates`. |
| (ac) | `SelectWeapon` and `SelectFirstWeapon` in `CSoldierObject.h` are inlines with inferred names (ruling 11). |
| (ah), (ak) | An inline that only one unit uses still goes into the header when it is a member of the class: `BSGO_Basic::Unlink`, whose copies unlink `this` through the class's own links. |
| (aj), (cb) | `IVolume`'s key function is taken to be `Create`. The original proves that a key function existed, not which. |
| (al) | `CMatrix`'s rows are the plain base `CVector3Base`, the three-float constructor goes through `Set` and `operator=` takes its argument by value. These give the inline costs the original shows. |
| (ap), (at), (cg) | The game's C++ files are compiled with `inline_max_total_size(6300)`; values from 6,220 to 6,380 fit the units measured. The C files are not. |
| (ar) | `CPlayerWeaponObject`'s table belongs to the file whose data range holds it, `player_weapon_object.cpp`. |
| (bc), (bl) | (y) does not apply to a class with a weak table and no key function, nor to a body that other files inline: those bodies stay in the class. |
| (bm) | `CRenderBin::IsUsed` is only declared in the header; `Init` keeps its body because `staticmesh.cpp` inlines it. |
| (bu) | `player.cpp` is compiled with `-inline on,deferred`: the original calls `MathFunClamp` out of line 11 times. |
| (bw) | `GelziabarStone` is a stub of a class that only its type name attests. |
| (cl), (cy) | A single-use inline may be split in two around a named copy, and may write its result through a reference. |
| (eh) | An inline may assign a by-value parameter to itself, with a comment: the compiler then evaluates each argument into a temporary. |
| (fb) | `DwiHashMap.h`'s probe loops step with `Next()`. |

### Expressions

| Decision | Content |
| --- | --- |
| (f) | A foreign record of three floats is converted at the call, `CVector3(p.x, p.y, p.z)`. |
| (o) | A reference cast of a disc record to `const float (&)[3]` is accepted under ruling 5. |
| (de), (dt), (dw) | `((float*)&v)[i]` and `v.d.v[i]` may be mixed in one function where the original keeps the vector in memory. The choice comes from search, not meaning. |
| (dy), (el) | A repeated subexpression written at each use, and a named `double` between `fabs` and the conversion to `float`, are ordinary spellings. |

### Build bookkeeping

| Decision | Content |
| --- | --- |
| (p) | Renumbering the compiler's `@` labels in a manifest, after a header change shifts them, changes no claim. |
| (ag), (au), (bs), (ch) | A unit may compile a function that it does not place, because the original's copy lies elsewhere or the linker dropped it. It is stripped, and it earns no credit. |
| (bf) | Objects behind a stripped one keep their alignment. |
| (br) | A unit may place a run of its file's constant block. |
| (bx) | A file's statics belong to its unit. |
| (ca) | The original's linker left some dropped weak tables in place as zeros; the build does the same. |
| (cn) | A static that only a dropped duplicate uses links at its original address. |

The decisions that are not listed concerned the order of work, or drafts of functions that are now exact. They can be read in
the old plan: `git show pre-cleanup-2026-12-16:research/plans/port-first.md`.
