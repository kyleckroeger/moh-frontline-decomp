# Remaining work and priorities

This file records what is left and in what order it gets done. The figures are
generated from `progress/GMFE69.snapshot.json` by `tools/sync_docs.py`; the rest
is kept by hand and changes in the same commit as the decision or work behind it.

## Why the order matters

The matching source is meant to be the base of a native PC port without
multiplayer. Work is ordered by what that port needs, not by what is cheapest
to match.

From 2026-11-16 the plan for the rest of the project, and for the hand-off to the PC port, is
[research/plans/endgame.md](../research/plans/endgame.md).

1. **Collision, scripting, AI and animation.** The game cannot run correctly
   without them.
2. **Everything else** that is not multiplayer: rendering, shell and HUD, audio,
   video and system code. The port is likely to replace some of it anyway (GX
   rendering, audio, memory cards, movie playback, debug tools).
3. **Multiplayer, last.** It is decompiled for the completeness of the project,
   not for the port.

A cheaper function in a later group does not jump the queue.

Matching is no longer the only work. [PortReadiness.md](PortReadiness.md) is the plan
for what the port needs beyond it: drafts proven in play, all data in source, and one
declaration per class. It sets the overall order; these priorities apply within it.

## What is left

<!-- sync_docs:status -->
Verified: **1,414,400 / 1,414,400 code bytes (100.00%)**. No function is left to match.
<!-- /sync_docs:status -->

The last function, `DMClusterSkelTraverseHeirarchy`, landed on 2026-12-14. Exact code is not the end of the work:
[PortReadiness.md](PortReadiness.md) covers the data that still comes from the original, declarations that several files
keep their own view of, and fragments that could become whole files. How each hard function closed is in its note in
[`research/notes/`](../research/README.md) and, by blocking mechanism, in
[`known-unmatched.md`](../research/notes/known-unmatched.md), which is now history. The ruling lists below still apply to any
change in landed source.

## Partial-source sweep

History: no drafts are left since 2026-12-14.

As of 2026-11-08 the main goal is logically correct source for every remaining
function, with exact matching second. Exact matching had slowed to a crawl, and the
port needs complete, correct logic more than identical bytes. The approach follows
[Rising Sun's partial-source workflow](https://github.com/lifewillbeokay/moh-rising-sun/blob/main/docs/Progress.md#partial-source-workflow),
including its three separate states:

- **Partial:** the whole function compiles and is compared, and the differences are
  known. The original bytes stay in the verified image.
- **Exact, unlinked:** every instruction matches, but it hasn't passed the complete
  build. Near-misses in this state may depend on layout devices or declined forms.
- **Linked and verified:** it passed the complete-image build and earns progress.

Readable source is useful even with a few differences left: its behaviour and types
can be read and reviewed, and a swapped pair of register moves shouldn't keep it
unpublished. So attempts are time-boxed, and the work is published with its
differences measured rather than left in `scratch/`.

Unlike Rising Sun, partial source lives in `research/drafts/` for now, not `src/`,
because a change under `src/` needs a full rebuild. Partial source earns no credit in
the verified figure, and the verified figure won't move because of it.

`research/tools/check_draft.py` compares each draft with the original by content:
calls, floating constants, strings and tables, globals, field offsets. It
writes `research/drafts/status.tsv`. A similarity score is never proof of correctness,
and "consistent" doesn't prove behaviour; the real test is running swept functions
in Dolphin or the port. Every function now has a draft. Drafts still flagged differ in
load counts or one table word, and each is listed in `research/drafts/status.tsv`.
Anything that happens to match exactly still lands the normal way.

### Two progress figures

The verified figure stays the headline and its rules don't change: bytes that match
exactly in the complete-image comparison. The second figure, **linked** bytes, adds
partial source that links into a non-matching build. The two are always reported
separately, and only the first is proof of anything exact.

`research/tools/link_drafts.py` measures it and writes `progress/GMFE69.linked.json`. Run
it after changing drafts, then `tools/sync_docs.py`. A complete relink isn't needed:

1. Each draft is compiled with small data and pooling turned off. Its data can't stay
   in range of the original small-data registers, and pooled globals are reached from
   a section anchor that would leave the draft using its own copies.
2. Its symbols resolve against the original image. Anything else the draft defines
   also resolves to the original, except the functions being linked and statics that
   exist only in the draft. Where a name has several original addresses (file-local
   statics), the one the original function refers to, or nearest to, is used.
3. The compiled code and data become a new load segment at the old start of the arena,
   and both of `OSInit`'s arena assignments (`__ArenaLo`, then `_stack_addr`) move past it.
   The program headers stay at the start of the file, because the game's disc loader
   reads every segment as empty if they move.
4. The first instruction of each original function becomes a branch to its draft.

The result is `build/linked/Moh2RelGC_linked.elf`, which the boot loader loads as
`Moh2RelGC.elf` from a disc image. **Runtime result (Dolphin 2609, 2026-11-09): with
all 170 drafts it boots, plays the three opening movies and reaches the main menu.**
Since then the linked builds have played scripted input routes, and 89 of the 94 drafts in
`research/drafts/status.tsv` are proven in play (2026-11-17; `docs/Dolphin.md`). Two findings got it there: the pooling problem above, and
`__sinit_compartment_cpp`'s draft constructing its render bins with the virtual table
pointer at `+0` instead of `+0x1c`. A bisect over the patched functions found that one,
so the same method applies to later crashes.

Known risks:

- `OSInit` uses the arena start from the boot information block when that's set; the
  new segment assumes it isn't, which held in Dolphin.
- Exceptions can't unwind through a draft, because its exception tables are dropped.
- Drafts are only as right as their inferred layouts. To find a bad one, rebuild with
  `--exclude` and bisect; a function left out runs the original code.

## Known blockers in priority 1

- **`buddy.cpp`:** `DestroyBuddyDataStructures` and `__sinit_buddy_cpp` have landed
  (`config/GMFE69/buddy.json`), and `BIFunc_GetInitialBuddyOrders` is in buddy_head (2026-11-17).
  Left: `AddBuddy` and `BIFunc_AddBuddy` (the `BuddyInfo` partial-scalar knot), and
  `BIFunc_CreateBuddyDataStructures`, which lands with an earlier `.bss` user such as
  `AddBuddy` (`research/plans/matching.md`, `research/notes/buddy.md`).
- **Register near-misses:** many have had repeated attempts. Check the history of
  a function before retrying it.

## Source forms

Every landing must stay byte-exact in the complete-image comparison. Beyond that,
the maintainer has decided which forms are acceptable.

**Accepted:**
- Named copies with no added storage (`T* const self = this`, typed parameter
  copies, an `int i = 0` index local).
- Single-use inline helpers, byte-offset loops and inferred constructors.
- `#pragma dont_inline` in game code, and per-field `volatile` on shared EA data.
- Linker-stripped stubs for classes attested by the original.
- The extab padding patch ([Progress.md](Progress.md)).
- The string functions of `ShellMenu.cpp`: the block's strings whose users the linker
  removed, copied from the original into discarded functions with no logic
  ([Dolphin.md](Dolphin.md)).
- Added 2026-11-12 (maintainer delegated these to the coordinator's recommendations; see
  the State section of research/plans/three-day-loop.md, questions 1-17):
  - `.bss` size views: a fragment defines its file's `.bss` objects in original order with
    exact sizes, container views without constructors and 12-byte destructor-chain
    placeholders, all marked inferred, no `__sinit` (commits tagged "(.bss pooled)").
  - `#pragma auto_inline off` / `reset`, like `dont_inline`, in game and EA code.
  - The block-header form (strings and tables copied into a discarded function with no
    logic) for any file whose `...rodata.0` head holds strings only stripped functions used:
    rcmp_main, UserInterface and pumhandler so far (bsbifunc.cpp, whole since 2026-12-14, needs none).
  - Small value-returning inline helpers (products, differences) where the original's
    register colouring shows a return temporary, single-purpose helpers whose parameter order
    reproduces the original, and two inline copies of a block when the original's two
    copies compile differently. Names are inferred and marked so; real names (CVector3::Sub,
    Scale, Add, Dot, ...) are preferred wherever the original's symbols give one.
  - Redundant tests, redundant zeroing and dead `else` code when the original's instructions
    show them (the compiler cannot create them).
  - Constant initialisation chains (`a = b = c = K` with a literal K), and a store chain into a
    member plus a local the code goes on using (`extra = m_messages[i].m_extra = entry[0];`,
    PopUpMessageHandler ctor, 78daa000). Copy chains that only steer registers stay declined.
  - A member `operator[]` used once to keep a local in memory, and an inferred 3x3 matrix view.
  - Inline helpers whose boundaries are read from the original's stack-slot groups, forwarding
    overloads, and the reference-returning `dwi::min`/`dwi::max`.
  - An identity statement standing in for a compiled-out statement in an otherwise empty
    `case`, with a comment saying so.
  - A second-level assigning inline (CAnimMorph::Draw's `Assign`) when the original's last
    stack slot holds its dead `operator=` temporary; and per-line spelling choices found by
    search (mixed `[i]` and `.x`).
  - A view-based pointer-cast field spelling (LevelField) in place of byte offsets.
  - The shared CVector3 header's base-class copy constructor (`CVector3 : CVector3Base`).
  - Added 2026-11-13 (coordinator ruling): buddy.cpp's empty by-value inline `Check(BuddyState)`
    called first in `BuddyInfo`'s constructor. It reads like a compiled-out debug check; its dead
    whole-struct read makes CW keep only the state part of a `BuddyInfo` temporary in memory, as the
    original does. It replaces the earlier `BuddyState unused = state;` spelling in every buddy unit.

**Accepted by the maintainer (2026-11-16, endgame plan D2), were declined:** `STREAM_kill`'s
`void**` header alias in the handle check (src/ea/stream_kill.cpp) and `UpdateTargetPosition`'s
inline filter step, a second body for the filter beside CalculateTargetPosition's setup
(src/game/AIObject.cpp). Both landed as their own fragments, because the same
spellings in the neighbouring fragment break functions that are already exact there.
`InitMultiplayer`'s form is accepted too, but it can't land as a fragment. Its code reaches
its strings at +0x274 from player.cpp's shared `.rodata` base, and its draft got there only
with a scoring-harness padding array. It waits for a player.cpp merge (multiplayer, last).
Since 2026-12-14 `STREAM_kill` no longer uses its alias: stream.cpp is one unit, and a local pointer to volatile
gives the original's code with the file's one handle check.

**Accepted by the maintainer (2026-11-30, "go with your suggestions", deep-dive run questions):**
- The no-op pair `sum = a + 1; sum -= 1;` where it reproduces an `addi rX,rY,0` the original has (GC 1.3 units:
  random, iSNDrandom). It adds no storage and no instruction the original lacks. Landed 2026-12-06 spelled
  `c = a + 1; c = b + c - 1;` (the same pair in one statement, which also gives the original's add operand order).
- toilet.cpp's linker-stripped gap function `TLT_GetLevelFileName` (TLT_Init's own sprintf), as the 2026-11-13 gap form.
- Assignment inside an expression into a named local the function really reuses (GetObjInfo `(targetOffset = ...)`,
  UpdateAnimation `(fx = front.x)`, no longer needed since 2026-12-16: an initialised local); distinct from the declined chained copies.
- A written-out cross product helper with a named local (UpdateAnimation's `UpCross`) in place of the header's Cross,
  and moving that unit's free `operator*(float, const CVector3&)` / `SetNegative` into include/game/CVector3.h after a
  header trial over every user. DONE 2026-12-05: header trial over all 218 units reaching CVector3.h, all kept;
  `SetNegative` is a member, the free `operator*` sits after the class; player_crouch's and player_weapon_object's
  own copies removed.
- `#pragma inline_max_size(n)` / `inline_max_total_size`, as the accepted dont_inline/auto_inline pragmas.
- The `GelziabarStone : dwi::IVisitor<ISceneNode>` stub in player.cpp, attested only by its RTTI name strings, as a
  linker-stripped stub for a class the original attests.
- As an interim draft form only (not landable until proven): BSFileReadClass's final loop in an inline helper.
- Kept declined: DrawTextCentered's second inline body (landed 2026-12-13 without one, research/notes/drawtextcentered-row67.md), PlayerScreenFlash's by-value operator=, an
  identity Copy() (DoTargetCheck landed 2026-12-12 without one, see the 2026-12-13 ruling).

**Rulings (maintainer, 2026-12-05: "go with your suggestions", tier A/B/C questions):**
- Rotate (row 23): a per-function rewrite of its BuildRot copy is accepted (UpCross precedent), on the landing
  condition that every landed user of the helper (matrix_rotate, matrix) stays byte-exact. The notes
  disagree on matrix_translate (now in matrix.cpp): verify it when the row reaches 0.
- CPartBin::Link (row 50): no new form; the explicit-temporary / temp-chain forms stay declined.
- CStaticMesh::DrawNode (row 71): an inline helper that applies fabs in place to one double is accepted (same family
  as box.cpp's inline fabs helper).
- DoTargetCheck (row 90): a constructor that writes through a cast of `this` would be accepted only if one body
  serves every user of the class. Re-checked 12-05: that body on CAIFilterRealPosition(CVector3) made the then
  AIFilter_queries unit lose ("Linked source sections differ"), so it is not the original constructor. Landed 2026-12-12 with the
  constructor untouched (next ruling).
- _AnimTranDoTransition (row 31): scores use the landed FindTransition body (185); the 177 draft carried a second
  FindTransition body, which is the declined second-inline-body family. Landed 2026-12-13 with one body for both functions
  (research/notes/animtrandotransition-row31.md).
- Better scratch drafts copied back (12-05): CreateDestructable 11 -> 2, CreateDumpObject 56 -> 30.

**Ruling (maintainer, 2026-12-13):**
- DoTargetCheck (row 90): its out-reference inline `ToFilterPosition` is accepted. It performs the conversion the
  original performs (`CVector3` to filter position) into a local the original also never reads, and adds no storage or
  code. An identity copy stays declined.

**Rulings (maintainer, 2026-12-14, run 8 questions (fc)-(fl)):**
- Accepted: profiling timers whose result nothing reads, spelled with a one-pass loop or a one-element array, only in
  functions whose original calls `OSGetTick()` and drops the result (TestCDBBranchNodeCollision<CLine3>, the capsule
  TestCollision, SweepAllExtents). The original has the dead timer arithmetic; the exact wording is inferred, and a
  comment says so. One-element arrays stay declined everywhere else.
- Accepted: the unused `++` in ShellMenu.cpp's inline `SetLanguage` (`switch (m_language = language++)`), with the same
  body in every unit that has the inline.
- Accepted: `_matrix_rot_yzx`'s five floats reused for unrelated values, and CMatrix::Rotate's self-assignment of a
  local float (both landed 2026-12-13).
- Accepted (later the same day): room in a buffer that the function called needs by contract, even where this call leaves it
  unused: SFILTER_unpackxalf's `float discard[2 + 28]`, decoded into at `&discard[2]`, because SND::decodexac stores two
  history samples in front of its output. Unused elements without such a reason (`XAFSTATE saved[2]`) stay declined.
- Declined: a countdown loop standing in for a pointer step (DisplayHint), a 64-bit round-trip cast of a loop counter
  (DMMorphBlendDisplayLists), and stepping a pointer from one local into another (DMClusterSkelTraverseHeirarchy:
  undefined behaviour, a hazard for the port). All three landed the same day without those forms
  (research/notes/displayhint-row51.md, dmmorph-blend-row84.md, dmcluster-hier-row74.md).
- Accepted, for DMClusterSkelTraverseHeirarchy only (the last function): one guessed line, `if (depth--) depth = 0;`, a test
  that is always false. It is defined, behaves as the original and adds no code; what the original tested there is unknown,
  and the source says so. Invented dead logic stays declined everywhere else.

**Rulings (maintainer, 2026-12-16, cleanup questions q1-q4, "go with your suggestions"):**
- (q1) Accepted: the inferred linker-stripped functions in anim_callback.cpp (`TurnTowardTarget`), explosion.cpp (`IsAbove`),
  box.cpp (`SegmentBoxSqrDistance`) and proxtrig.cpp (`IsPointInLightVolume`). Declined: one each for path.c, AISplinePath.cpp and
  AIObject.cpp, where only constants are known and the content would be invented. Those constants stay taken from the original.
  Under the same ruling (coordinator's reading, 2026-12-16), accepted because each holds code its live caller runs, with the constant
  order as evidence: ObjectSpeed (soundschedule), BlendValues (skelblend), FadeFrom (lightvolman_volumes), `CCollision::Reset`,
  `CCamera::UpdateProjection`, TopMessageY (pumhandler), ClearScreen (dvdStatus_base), AngleTolerance (plane_ctor), interpolate
  (sdecmut), ResetFontScale (ConfigGC). Declined, as invented content: one each for Pause.cpp and animskinned.cpp.
- (q2) Accepted: used named locals that keep a function a call (AIFilter.cpp's two UpdateFromGameObject, ShellMenu.cpp,
  bsbifunc.cpp), under the named-copy rule above.
- (q3) Accepted for compartment.cpp only, as a last resort if it can't be one unit: two manifests that share one source file.
- (q4) The port's renames for the merged headers are listed in [PortReadiness.md](PortReadiness.md).

**Declined:**
- Devices that add storage, slots or code only to steer registers: one-element
  local arrays (except the 2026-12-14 dead timers above), padding arrays, chained `x(copy = y)` assignments, `(int)(filter=0)` and
  the `staticobjfactory` offset spelling.
- (Moved to accepted 2026-11-16, above: the `STREAM_kill` alias, `UpdateTargetPosition`'s
  duplicate inline and `InitMultiplayer`'s form.)
- Invented dead functions with made-up logic to hold orphan strings.
- Identity wrappers such as `RetV`: useful for discovery, never landed.
- Using the block header outside the files listed above.
- Dead branches with logic inside a real function to place a string (TLT_LoadLevelContentsFile, which landed 2026-11-30 without one: a stripped gap function places the string).
- Hand-written vtable stores after placement new.
- Different bodies for the same inline in different fragments (DrawTextCentered, FlagAsOccupied).
- An identity `Copy()` to keep dead stack copies, and a by-value `operator=`
  only to move slots (PlayerScreenFlash).

**Accepted by the maintainer (2026-11-13), was on hold:** gap functions with logic, where a unit
compiles a function of its file that the original linker stripped, to reproduce the file's data
layout or weak-copy placement (light.cpp's discarded CAnimLightManager helper, world_volume.cpp's
Probe()). Write the function as plausible source with the logic its references require; its bytes
are stripped, as in the original. (Strings-only block headers are accepted above.)

**Accepted (coordinator ruling 2026-11-13, landed 2026-11-16):** a single fragment that holds its
class's key function may turn on RTTI and own its file's virtual table and RTTI records (.data,
.sdata, .rodata, .sdata2) without merging its neighbours, when byte-exact. It is a stepping stone
toward the whole-file merge (first: cdbobject.cpp's destructor fragment, merged 2026-12-14).

**Rulings of the 2026-11-17/18 matching run, accepted by the maintainer (2026-11-24):**
- Accepted: a single-use typed-read inline over an argument slot (`ReadObject(int* p) { return
  *(BSObjectView**)p; }`, BIFunc_GetObjInfo), as a single-use inline helper; it lands only as
  part of a byte-exact form.
- Accepted: a class `operator new` returning through a named local for one class while other
  classes keep the direct return (BSGO_Tank vs BSGO_Soldier/Destructable): different classes, so
  not two bodies of one inline. Single-use helpers returning through a named local
  (`AllocHier`, `TankOf`, CreateRootHierObject).
- Accepted: buddy.cpp's ready-list dump copy differing from GetInitialBuddyOrders' (two inline
  copies when the original's copies compile differently).
- Accepted: respelling an inline body inside a landed unit, when that unit stays byte-exact and
  every user of the inline takes the new body.
- Declined: an identity-conversion inline used only to keep a parameter copy alive (`KeepU`,
  identity wrapper family), and a macro accessor where a sibling fragment of the same file has
  the body as an inline (different bodies per fragment).
- Tooling: cadmic/mwcc-debugger is not installed; the ptrace tracers in research/tools/alloc/
  cover the need.

**Rulings of the 2026-11-29 coalescing sweep, maintainer (2026-11-29):**
- Accepted: local struct-field wrappers that hold a loop or cursor variable (`struct Er { const
  char* p; } er;`, MIX_audioslice, CShellMenu::MemoryCardBootUpPortCheck). They add no storage
  or instructions; the field is promoted like a plain local.
- Accepted: a no-op int cast inside an index (`fields[(int)(i * 3) + 6]`, staticobjfactory
  `Init`), as with the decal form.
- Accepted: a single-use member that fixes a compare's operand order (`bool Differs(const
  iterator& o) const`, PublishEvent).
- Declined: a nested trivial placement new used only to add a coalesced copy (`new ((void*)new
  (p) char) CVolSphere`, CreateDumpObject). Same family as the copy chains above.

**Accepted by the maintainer (2026-11-13):** `axDspSlave`/`axDspSlaveLength` (SDK DSP microcode,
6,624 B .data + 2 B .sdata) are transcribed into `research/data/` as data, not left platform-owned.
