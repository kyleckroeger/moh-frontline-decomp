# Port readiness plan

This repository exists to be the source of a native PC port of Frontline
([moh-frontline-pc](https://github.com/kyleckroeger/moh-frontline-pc)), but it stays a
decompilation: it delivers source, data and `progress/GMFE69.port_manifest.json` that
match the original, all checked on GameCube. Platform layers, shims, PC build files and
PC-specific fixes belong in the port's repository, not here. The port's
strategy report (in that repo, `reports/`) measured this decomp on 2026-11-09 and found
that matching percentage overstates how ready the code is for a port. This file is the
plan for closing that gap. It sets the work order for everything except
[Remaining.md](Remaining.md)'s area priorities, which still apply inside each step:
collision, scripting, AI and animation first, multiplayer last.

## What "86% matched" doesn't tell the port

The figures in this section are a 2026-11-09 snapshot. On 2026-11-17 the verified figure
is 1,285,620 / 1,414,572 code bytes (90.88%), with 94 functions (about 129 KB) left.

On 2026-12-07 (port-first work, research/plans/port-first.md): 1,355,008 code bytes verified
(95.79%), 39 functions (about 59.4 KB) left. All 27 levels have a Dolphin route (step 1).
Unowned data (`unowned_data.py`): `.data` 8,122 B, `.rodata` 8,634 B, `.bss` 36,672 B, `.sbss`
206 B, `.sdata` 545 B, `.sdata2` 5,275 B (mostly pooled literals); 32 vtables are among the
unowned `.data` (step 2). 234 of 988 units still declare their own view of at least one class
that has a shared header (step 3). Every loaded file format has its on-disc structs in shared
headers (step 5), and the source the port must treat specially is listed in
`research/notes/pc-hazards.md`.

Afternoon of 2026-12-07 (HEAD 0fb8217a): 1,361,796 code bytes exact (96.27%), 35 functions (about
52.6 KB) in 27 files left; 33 of the 35 drafts proven in play. Three whole-file merges changed which
unit owns what: player.cpp (30 fragment units -> `player`), bsbifunc.cpp's tail (20 units -> `bsbifunc`)
and compartment.cpp's static initialiser (`compartment`; the old 192-byte unit is now
`compartment_shadows`), so there are 946 unit configs (941 with a source file). Unowned data: `.data`
6,402 B (22 vtables among it), `.rodata` 7,862 B, `.bss` 72 B, `.sbss` 182 B, `.sdata` 317 B, `.sdata2`
5,267 B. `include/game/` has 177 headers (88 new since the morning). Own views: 107 of 941 units still
declare 213 copies of 85 class names that a shared header defines (step 3); the layout lint shows 53
conflicts. `CVector3` now keeps its components in a union (question 17 (B)): every member access is
spelled `v.d.v[0]` instead of `v.x`, with the layout and mangled names unchanged. What the port has to act
on is in `research/plans/port-handoff-2026-12-07.md`, "Afternoon update".

A PC build compiles source only. It can't use the original image's bytes, and it can't
trust code that has never run. Four things decide whether it can be built, and the match
figure measures none of them directly.

| Measure | Now (2026-11-09) | Needed for the port |
| --- | --- | --- |
| Code with source | 100%: 86.19% exact, the rest drafts (90.88% exact on 2026-11-17) | Have it |
| Code shown to behave like the original | Boot to the main menu with all drafts; gameplay never run | Every draft proven in play |
| Data defined in source | `.data` 47,356 B unowned, `.rodata` 37,221 B, `.bss` 1,157,481 B in 113 symbols, 84 vtables (`research/tools/unowned_data.py`) | Every symbol defined in source |
| One declaration per class | 794 files declare their own views; `CVector3` in 256, `ISceneNode` 170, `CMatrix` 142, `CPlayerObject` 96 | One shared header per class the port compiles |

Most of the unowned data is cheap. The `.bss` gap is buffers that need only a typed
declaration. The `.rodata` and `.sdata2` gaps are mostly string and float literals that
come with their functions, which already have source. What needs real work is 160 named
`.data` tables (30.8 KB, e.g. `masterEventTable`, `g_BIFCRCArray`, `g_config_keymap`) and
the 84 vtables, which a compiler only regenerates correctly from correct class
declarations.

## The milestone: Frontline from source, on GameCube

**A pure-source image**: every unit, draft and data file linked together with no
original bytes. It boots in Dolphin and plays recorded input identically to the original.
That is the port's first native milestone minus the platform layer. Reaching it here
means every later port bug is a port bug, not a decomp bug. Steps 1 to 3 build toward it
and can run in parallel. Step 4 continues alongside.

## Step 1. Prove the drafts in play

The linked build (`research/tools/link_drafts.py`) and the Dolphin harness
(`research/tools/dolphin_boot.py`) already boot and bisect. What's missing is input
and a comparison.

1. **Drive input.** Generate Dolphin input movies (`.dtm`) from a small script format,
   and play them with the harness. Confirm that a movie replays the original
   deterministically: two runs, same frames.
2. **Compare.** Dump frames, or hash them, at fixed intervals. The control is the linked
   image with every patch restored, which `dolphin_boot.py` already builds. It has the
   same memory layout as the drafted image, so any difference comes from a draft. The
   first differing frame starts a bisect.
3. **Routes.** Start with the opening of level 1_1: movement, firing, a grenade, pickups,
   a door, an AI fight. Then the first minute of each of the 27 levels.
4. **Order.** First the 5 drafts flagged `differs`, then the drafts the port needs
   first: `CInputManager::Update`, `TLT_LoadFromRepository` and
   `TLT_LoadLevelContentsFile`, then the priority-1 areas.
5. **Record.** Add a `proven` column to `research/drafts/status.tsv`, and report proven
   bytes as a third figure next to exact and linked.

First result (2026-11-09): the opening of Mission 1 crashed while loading with all
drafts active. The cause was `CreateCollisionVolume`'s view of `BSGO_Basic`, which put the
virtual table pointer first (CodeWarrior places it where the first virtual function is
declared). `check_draft.py` had rated the draft consistent with only 80.5% of its field
offsets agreeing. So any draft under 100% offsets is now a suspect, and those get
reviewed first: 29 are under 95%, including `TLT_LoadFromRepository` at 73.7%.

Already checked: drafts read and write the original's globals, not private copies
(`link_drafts.py` resolves every named symbol to the original). As of 2026-11-09, 11
symbols in 7 drafts stay private, and all are function-local statics (init guards, local
buffers) plus a padding array in the multiplayer `InitMultiplayer` draft. Their
originals are only used by the functions being replaced, so they aren't a risk.

Static review, 2026-11-10 (no Dolphin): the drafts `check_draft.py` newly flagged after
the `SweepAllExtents` fix were reviewed against the original's code. None was a logic bug.
`BSCleanUpBIFuncs`, `displayPromptBuffer`, `BSInitBIFuncs` and `BSResetBIFuncs` were
flagged because the original steps a pointer through an array (`addi r31,r31,4`), which the
checker counted as a field address; it now ignores in-place increments, and all four are at
100%. `CreateCollisionVolume`'s +0x50 is the volume allocator reached from a shared global
base, and its +0x18 is `&m_scriptData`, which the draft also passes.
`TLT_LoadFromRepository` (73.7%) matches the original statement by statement: its two
"missing" offsets are `g_Repository`'s fields, which the original reads through a base
register. `NonVisDestructFarthestSoldiers`' extra +0 is the same indexing difference.
The `SweepAllExtents` fix still needs one Dolphin run to confirm that Mission 1 gets past
the hang.

Input and comparison (2026-11-13, [details](Dolphin.md#testing-drafts-in-the-dolphin-emulator)):
`input_script.py` writes probe scripts and Dolphin movies; `clock_probe.cpp` holds frames to
emulated time and hashes the frame buffer; `link_drafts.py --coverage` and `dolphin_boot.py
prove` fill the new `proven` column of `research/drafts/status.tsv`. Both modes are
deterministic. On the Mission 1 route, 49 drafts are proven. `SweepAllExtents` was fixed:
it needed the original's 32-byte frame, because some original code reads stale stack memory.
`CParticleSystem::RenderSystem` changed particle frames because the draft kept a value in
f19 across `CMatrix::Multiply`, whose hand-written `PSMultMatrix` overwrites f14-f19
without saving them. Fixed, and proven by comparing its graphics commands per call
(`research/probes/gx_capture_probe.cpp`); frame hashes also depend on CPU timing.
Routes for the menu and for levels 1_2, 2_1, 3_1, 4_1, 5_1 and 6_1 (dol2) found one crash,
`__sinit_compartment_cpp` (fixed), and prove 29 more drafts: 79 of the 100 are proven.
Routes 1_4, 2_2, 2_3, 3_2, 3_3, 4_3, 5_2, 5_3, 6_2 and multiplayer 7_1 (rA/rA2, 12-05/06) play
identically to their controls, and so do multiplayer 7_2..7_8 (rA2): all 27 levels have a route
(`docs/Dolphin.md`). Route coverage (port-first item 2) is complete as of 2026-12-06. The only
draft without a current proof is `CParticleSystem::RenderSystem` (proven by GX capture, not by
frame hashes). `YUV_WriteRow`, which no route reaches, landed byte-exact on 2026-12-07 (2db43553).

Exit: every non-multiplayer draft is proven, or bisected and fixed. Multiplayer drafts
are recorded as unproven.

## Step 2. Put all data in source

1. **`.bss` and `.sbss`.** Declare each unowned global with its type and size, in a
   draft beside its users.
2. **Named tables.** Write them as source in `research/data/`, checked by a new tool. It
   compiles each table and compares its bytes, and its relocations against `.rela.data`,
   with the original symbol. Data can be byte-exact even where the code around it isn't.
   Order: input, script and collision tables first (`g_config_keymap`, `masterEventTable`,
   `g_BIFCRCArray`, `g_theCollisionTable`), shell images and UI after, multiplayer last.
   Hardware blobs the port replaces, like `axDspSlave` (DSP code), are transcribed as data
   too (maintainer decision 2026-11-13), so the link has no undefined data; the port still
   replaces them.
3. **Vtables** come from step 3.
4. **Pure-source link.** Link every unit, draft and data file with no original bytes, and
   count undefined and duplicate symbols. That count is the step's progress figure.

Started 2026-11-10: `research/data/` holds the input, script and collision tables, all
byte-exact including relocations (`research/tools/check_data.py`, tested by
`tests/test_data_tables.py`): `g_config_keymap`, `g_BIFCRCArray` (since 2026-12-16 in bsbifunc.cpp, include/game/BIFTable.h), `masterEventTable`,
`g_theCollisionTable` (4,147 bytes). Two format facts came out of them. A script
built-in's CRC is the standard CRC-32 of its name in upper case, without the `BIFunc_`
prefix, for all 288 built-ins. The collision table is the lower triangle of a symmetric
matrix over 29 collision types, indexed `a + b * (b + 1) / 2` for `a <= b`.

2026-11-11: `.bss` and `.sbss` done. `research/tools/bss_decls.py` wrote
`research/data/bss/`, one file per original file (44 files, 404 globals, all the right
section and size by `check_data.py`). Types come from the drafts' and units' own extern
declarations; 25 types no source spells out yet are byte views sized from the original,
and 9 globals have no type at all. A file static unique to one original file is defined
global, because units and drafts split that file into fragments that reach it with
extern. What's left in `.bss`/`.sbss` is function statics (`name$123`), which come with
their functions.

First pure-source resolution (`research/tools/source_link.py`, from symbol and
relocation tables: GNU ld stops at the first unresolvable small-data relocation):
1,236 units, 147 drafts and 48 data files; 197 undefined, 163 fragment-local, 35
duplicate. The undefined are 181 initialised data symbols (sub-step 2, next), one
`extabindex` entry and 15 names the original doesn't have (wrong mangling such as
`Multiply__7CMatrixFR7CMatrixRC7CMatrixRC7CMatrix`, view names in mangled names,
SDK aliases such as `PSVECNormalize`). Fragment-local symbols are a file's statics
reached across its fragments; they resolve when a file's fragments are merged. The
duplicates are 22 between drafts of one file and 13 between units (AIObject.cpp's two fragments that
both defined the `ComputeStatus*` functions, one unit now). Five drafts
reached a large global through r13 because their view was too small; padded to the
original size, all five match better.

Initialised data, 2026-11-12: `research/data/init/` defines the game's undefined
initialised globals from the original's bytes and relocations, one file per original
file as for `.bss` (constants, switches, the default and blend light sets, fog types,
the identity matrix, filename hooks); all exact by `check_data.py`. A file the file map
doesn't name is inferred from the neighbours in the original's section and the users,
and marked; the rest are in `init/unassigned.cpp`. The libraries' data followed: EA's hooks (`SNDAEMS_*`, `REALabortmessage`), print channels, AEMS component table, mix and reverb maps, XA ADPCM tables, MPEG decoder tables, the built-in font (`FONTstandfile`, a whole font file) and MSL's `__float_nan`/`__float_huge`. `axDspSlave` and its length were left platform-owned at first (transcribed 2026-11-16, below). The shell's screen-tool exports came last: `PauseLibraryInfo`, `ShellLibraryInfo`, `PauseScreenInfo` and `ShellScreenInfo` with the 40 file-name and object-slot arrays they point at (`init/is*.cpp`). The 84 vtables wait for step 3.

Pure-source link, 2026-11-13 (`source_link.py --jobs 4`): 1,257 units, 98 drafts and 85 data
files, all compiled. **84 undefined, 152 fragment-local, 53 duplicate**, 0 small-data. Of
the 84 undefined, 67 are vtables (64 global, 3 weak). There are 5 string-block device
calls (`ShellMenuBlockItem` and four like it), which the units strip, and 12 others. Those
are the SDK aliases (`PSVECNormalize` ...), MSL's `nextafter`/`__double_max`, `axDspSlave`,
`_eti_init_info`, `__CARDIsWritable`, one draft's `PATHI_choosebeat` and
`CUcodeRenderBin::Render`. Why the vtables stay undefined is in step 3.2 below.

Whole-file merges, 2026-11-13 (agent merge1; the maintainer's rule: a file's vtables are
defined by merging its fragments into one unit once the file is complete, not from
`research/data/`). 80 original files had all their functions verified but were still split
into fragment units (`research/archive/loop3-scratch/loop3/merge1/complete_files.tsv`: 30 own a global vtable, 21
more have fragment-local statics). Twelve were merged into one unit each, named after the
file and owning its `.text`, `.rodata`, `.data` and `.sdata`. Nine own a vtable, now defined
from source with its base lists and the file's local RTTI records: AIPlayerDoodad, AIPlayerObject,
AISoldierObject, AITankDoodad, AITankObject, AISoldierDoodad, csg_volume, collisionvolume and
bullet. Three are EA files whose static becomes file-local again: locatbig, memalloc and
printstr. These units compile with RTTI on and declare the destructor first as the key
function. When a file has other `.data` (switch tables) or several classes' RTTI, the
original's order only comes out with `-inline auto,deferred` and the functions written in
reverse. The re-run (`source_link.py --jobs 4`, 1,240 units, 80 drafts, 85 data files) gives
**92 undefined, 144 fragment-local, 51 duplicate**, 0 small-data. The merges removed 9
undefined vtables (55 global ones are left) and 3 fragment-local symbols. The undefined count
rose because 18 drafts no longer compile in the link: commit 4c75217f moved them onto the
shared headers, but their settings templates lack the `include` directory. 17 of the
undefined symbols are functions that only those drafts define. Without them the count would
be 75.

Include fix, 2026-11-13 (agent merge2): `source_link.py`, `source_symbols.py`,
`layout_lint.py` and `check_data.py` now append `include/` to a source's include directories,
as `fast.py` does since 4c75217f (`brchk.py` already did). Re-run (1,240 units, 98 drafts,
85 data files, all compiled): **75 undefined, 149 fragment-local, 53 duplicate**, 0
small-data. The 18 drafts compile again and define their 17 functions; they also bring back
5 fragment-local and 2 duplicate symbols that the failed compiles had hidden.

More whole-file merges, 2026-11-13 (agent merge2, `research/archive/loop3-scratch/loop3/merge2/notes.md`): fader,
sprite, animated and animated_volume (vtable owners: `__vt__9CFaderBin`,
`__vt__13CFaderControl`, `__vt__7CSprite`, `__vt__19CSpriteNoTextureBin`, `__vt__9CAnimated`,
`__vt__15CAnimatedVolume` now defined from source), then smixfx, sdspmix, stretch, animseq,
animmot and SearchNode (file statics). Re-run (1,217 units, 98 drafts, 84 data files, all
compiled): **70 undefined, 137 fragment-local, 53 duplicate**, 0 small-data: 5 vtables fewer
undefined and 12 fragment-local symbols gone. The remaining vtable owners (Tank_object,
weapon, attachobject, thrown_obj, sphere, fiber, hierobject, light, thrownbullet, animplayer)
have fragments on private CVector3/CMatrix views; each needs them moved onto the shared
headers before it can be one unit.

More whole-file merges, 2026-11-13 (agent merge3, `research/archive/loop3-scratch/loop3/merge3/notes.md`): filesys,
bsmachin, filedev, dvdStatus_base, UIStudio, UISUtils, snddrv, targimpl, propdat (with the
former propdat_offsetptr unit), soundschedule and collision, plus smixfx.c's last function
(MIX_getwetbuffer) moved from smixfram into smixfx. Re-run (1,162 units, 98 drafts, 79 data
files, all compiled): **70 undefined, 109 fragment-local, 50 duplicate**, 0 small-data: 28
fragment-local symbols gone (file statics now defined by their file's unit; the per-file .bss
data files of filedev, dvdStatus_base, UISUtils, targimpl and soundschedule removed, snddrv's
record out of research/data/bss/unassigned.cpp). Not merged: Gecko_ExceptionPPC (merged
2026-12-14, all under GC 1.3.2), bsutil and world_volume (an inline
function's out-of-line copy and its inlined copies need different local orders), the vtable
owners (fragments on private CVector3 views that the shared header's copy changes), and alarm,
pumhandler, world_object, anim_obj (local dwi templates or private scene-node views).

Vtable owners merged, 2026-11-13 (agent merge4, `research/archive/loop3-scratch/loop3/merge4/notes.md`; the
coordinator's ruling: a merged unit may keep a file-private CVector3/CMatrix view, marked
inferred, where the shared header's copies don't keep the match). Tank_object, attachobject,
sphere and fiber are one unit each and define `__vt__11CTankObject`, `__vt__17CAttachableObject`,
`__vt__10CVolSphere` and `__vt__9CVolFiber` with their files' RTTI records. Tank_object and
attachobject declare CStaticObject : IMovingSceneNode (and CAttachableObject, CHierObject) from
the original's vtables on the shared headers. sphere and fiber keep a file-private CVector3
that copies through an aligned base as the shared header does, but with the implicit
assignment. `tools/port_unit.py`: the exception records of dropped weak duplicates no longer
pin a section's address. Re-run (1,143 units, 98 drafts, 79 data files, all compiled):
**66 undefined, 109 fragment-local, 50 duplicate**, 0 small-data, with 4 vtables fewer
undefined. Not merged: weapon and thrown_obj (fragments on private vector views and
placeholder scene-node views that conflict with CStaticObject's members), hierobject, light,
thrownbullet and animplayer (not attempted).

More vtable owners merged, 2026-11-13 (agent merge5, `research/archive/loop3-scratch/loop3/merge5/notes.md`):
hierobject, weapon, thrown_obj, thrownbullet and animplayer are one unit each and define
`__vt__11CHierObject`, `__vt__7CWeapon`, `__vt__13CThrownObject`, `__vt__13CThrownBullet` and
`__vt__15CAnimatedPlayer` with their files' RTTI records (thrownbullet also
`MP_THROWNBULLET_DRAW_DELAY`, so `research/data/init/thrownbullet.cpp` is gone, and its file
static `SECB_NullifyPointer`). hierobject's CStaticObject (attachobject's declaration with the
motion, path, volume and light members named in its padding) is reused by weapon and
thrown_obj; CBullet, CAnimObject and CSoldierObject are declared from their vtables. File-private
views: hierobject and animplayer use the shared CVector3 with the assignment through the
double-pair union; weapon a vector/matrix pair declared before the shared scene-node headers
(include guards predefined); thrown_obj and thrownbullet constructor-free vectors with private
copies of ISceneNode/IMovingSceneNode (two inline bodies rewritten for the view). Re-run
(1,117 units, 98 drafts, 78 data files, all compiled): **61 undefined, 108 fragment-local,
50 duplicate**, 0 small-data, with 5 vtables fewer undefined. Not merged: light (all 45
functions match; the weak `__vt__17CAnimLightManager` and its RTTI record come out after the
other vtables instead of right after `__vt__19CInstancedAnimLight`, and its two weak functions
in the other order), anim_obj, alarm, pumhandler and world_object (not attempted).

Files without vtables merged, 2026-11-13 (agent merge6, `research/archive/loop3-scratch/loop3/merge6/notes.md`): 20
more original files are one unit each: threads, ipad, saramman, stagpat, eaxadecf, saemsstr,
sbasync, ssysinit, sst, IStudio, IStudioFuncs, bigyuvswizzler, jaw_controller, MathFun,
animchan, renderlist, bsmessage, bsevents, bulletfactory and weaponfactory. Where fragments
read a member with different types, volatility or signedness, the merged view has anonymous
unions of both names; files whose fragments mixed inlining modes use deferred inlining with
the functions written last to first when a later function is inlined into an earlier one
(MathFun, bsevents, weaponfactory: one definition of `BSEventDecrimentReferenceCount` and of
`GetWeaponPropertiesByCRC` replaces their inline/file-duplicate copies). Re-run (1,085 units,
98 drafts, 78 data files, all compiled): **61 undefined, 108 fragment-local, 49 duplicate**, 0
small-data; one duplicate fewer, no vtable change. Not merged: light (still the weak
`__vt__17CAnimLightManager` order; the table lands in place only when some function makes a
virtual call through, or constructs, a `CAnimLightManager`, which none of the original's 45
functions does), rcmp_main (an unexplained 4-byte `.sbss` gap between `g_fw` and Play's
statics), anim_obj, alarm, pumhandler, world_object, AnimObjFactory, ConfigGC,
rcmp_mpc_codec, projectilebullet, pathxSND, saems, camera, animskinned and hearingvolume.

Merges continued, 2026-11-13 (agent merge7, `research/archive/loop3-scratch/loop3/merge7/notes.md`): rcmp_main (the
`.sbss` word after `g_fw` is the global `CurentOPPlayer`, now defined there instead of in
research/data), projectilebullet (with `__vt__26CProjectileBulletRenderBin`; RTTI on,
deferred inlining, written last to first; `g_WorldToCamera`, the axes and `g_bCached` are file
statics again), ConfigGC, rcmp_mpc_codec (RTTI on, deferred, last to first; `tools/port_unit.py`
now closes up dropped exception records in data sections) and animskinned (with
`__vt__12CAnimSkinned` and its RTTI records). Re-run (1,073 units, 98 drafts, 78 data files,
all compiled): **59 undefined, 104 fragment-local, 49 duplicate**, 0 small-data; two vtables
fewer undefined and projectilebullet's four fragment-local statics resolved. Still not merged:
light and bsutil (rulings: stay split), camera (the frustum's `CMatrix` local has no
constructor call, the shared `CMatrix` adds one), hearingvolume (CBullet's weak inlines are
emitted here; needs the full CBullet/ISceneNode chain), saems (conflicting C views of the same
struct names), pathxSND (`-str` flags differ), world_volume (weak copy order), Gecko_ExceptionPPC
(two compilers; merged 2026-12-14), anim_obj, alarm, pumhandler, world_object and AnimObjFactory (not attempted).

Merges continued, 2026-11-13 (agent merge8, `research/archive/loop3-scratch/loop3/merge8/notes.md`): first a
regression fix in `tools/port_unit.py` (merge7's close-up over dropped records also subtracted
the leading ones, which the section address already counts; a sweep of the 302 strip_unused
units now changes only rcmp_mpc_codec, to its committed addresses). Then hearingvolume (with
`__vt__14CHearingVolume`; CHearingVolume on the shared ISceneNode, CBullet : IMovingSceneNode
declared as bullet.cpp's, its weak Penetrate/SetExclusionPair emitted here) and camera (with
`__vt__7CCamera` and `CCamera::ASPECT_4x3`; a file-private CMatrix whose default constructor
does nothing and the planes as a CFrustum member; `research/data/init/camera.cpp` is now
`mainloop.cpp`, since `g_idSet` belongs to mainloop.cpp's record). Both compile with RTTI on and
deferred inlining, written last to first (camera without auto-inlining). Re-run (1,067 units, 98
drafts, 78 data files, all compiled): **57 undefined, 104 fragment-local, 49 duplicate**, 0
small-data; two vtables fewer undefined. Still not merged: alarm, pumhandler and world_object
(the dwi::list destructor's out-of-line copy and the copy inlined into reserve need different
local orders, as world_volume's; alarm's other 10 functions match in one file), anim_obj and
AnimObjFactory (not attempted), and the files listed above.

Merges continued, 2026-11-13 (agents dtor1 and merge9, `research/archive/loop3-scratch/loop3/dtor1/notes.md`,
`research/archive/loop3-scratch/loop3/merge9/notes.md`): the dwi::list destructor case is solved by routing `~list`
through the inline `clear()` (an expanded inline numbers its locals in reverse declaration
order, so the out-of-line copy and the copy inlined into reserve colour alike only when both
expand clear()); `include/game/DwiContainers.h` now does the same (all 115 units on the Dwi and
CScene headers verified unchanged, scene's stripped labels renumbered). alarm, bsutil and
pumhandler are one unit each (pumhandler: deferred inlining written last to first, every list
member defined in the class so the weak copies are emitted before UpdateSubtitles,
`.sdata2` pooled; `pumhandler_block.h` and the file's research/data drafts removed). Re-run
(1,048 units, 98 drafts, 75 data files, all compiled): **56 undefined, 103 fragment-local, 47
duplicate**, 0 small-data (`PumhandlerBlockItem`, `g_pMemAllocators` and the duplicate
`CUserMessageTable::Load` gone). Still not merged: world_volume (all 27 functions match; the weak
`~list` must come out right after `~CWorldVolume`, which inlines it), world_object (its list pair
now matches with the range constructor in two inline helpers; the whole file, deferred with
RTTI like hearingvolume, is not written), anim_obj and AnimObjFactory (not attempted), and the
files listed above.

Merges continued, 2026-11-13 (agents merge10 and merge11, `research/archive/loop3-scratch/loop3/merge11/notes.md`):
anim_obj, AnimObjFactory, saems and world_object are one unit each. world_object (8 fragments,
27 functions) defines `__vt__12CWorldObject`, its RTTI records and statics: deferred inlining
with RTTI, written last to first, CWorldObject on the shared ISceneNode with real dwi::list and
CMemFactory members; one list template serves both reserves with the tail taken from the
sentinel and end() computed from `this`. Re-run (`source_link.py --jobs 4`, 1,025 units, 98
drafts, 72 data files, all compiled): **54 undefined, 103 fragment-local, 47 duplicate**, 0
small-data (`__vt__12CWorldObject` and `__vt__11CAnimObject` gone). world_volume stays split:
its weak `~list` is placed after `~CWorldVolume` only when a function between `~CWorldVolume`
and the constructor needs it out of line. The original's extab label gaps point to functions
that the linker removed, so this needs a gap function, which is on hold.

Agent merge10's part (`research/archive/loop3-scratch/loop3/merge10/notes.md`): anim_obj (11 fragments, 72 functions;
`__vt__11CAnimObject`, 82 slots exact, with animplayer's virtual order; deferred inlining
with RTTI, written last to first), AnimObjFactory (5 fragments; one CAnimObjDef, the
level-contents pointer views as an anonymous union), saems (3 fragments; shared
AEMSCOMPDYNAMIC/SNDAEMSVIEW/AEMSCOMPINFOVIEW views, `SNDAEMSI_destroyinstance` returns int:
it ends with `li r3,0`) and pathxSND (6 fragments; one file setting covers both string modes,
`-str reuse,readonly`, because only `PATHX_createtrack` has strings, built with exceptions on
since the original has an exception record for each function). Re-run after pathxSND
(`source_link.py --jobs 4`, 1,020 units, 98 drafts, 72 data files, all compiled): **54
undefined, 103 fragment-local, 47 duplicate**, 0 small-data, the same counts (pathxSND's
merge removes no cross-unit symbol). Of `research/archive/loop3-scratch/loop3/merge1/complete_files.tsv`, the only
rows still split are light (ruling: it stays split), world_volume (above) and
Gecko_ExceptionPPC (two compilers; merged 2026-12-14).

(Note, 2026-12-16: `include/game/AEMS.h` and `AEMSModuleBank.h` have since replaced the per-file AEMS views named above.)

Agent buddy2's part (`research/archive/loop3-scratch/loop3/buddy2/notes.md`, 5ed2ccfa): buddy.cpp's tail
(DestroyBuddyDataStructures, `__sinit_buddy_cpp`, the weak `dwi::vector` destructors) is one
unit, `src/game/buddy.cpp`, which now defines the file's `.bss` block (real containers, no size
views) and `.sbss`; buddy_destroy, buddy_vec_path_dtor and buddy_vec_info_dtor are gone. The rest
of buddy.cpp stays split until BIFunc_AddBuddy and AddBuddy match (GetInitialBuddyOrders joined buddy_head on 2026-11-17). Re-run
(`source_link.py --jobs 4`, 1,017 units, 94 drafts, 72 data files, all compiled): **54
undefined, 102 fragment-local, 45 duplicate**, 0 small-data (the merge moves the three buddy
containers and two vector destructors into the unit that defines them).

Agent undef's part (2026-11-13, `research/archive/loop3-scratch/loop3/undef/notes.md`): of the 16 undefined names that
were not vtables, 11 are only reached from functions the original's linker dead-stripped, so
none of them is in the original: the four VEC calls of `mtx.c`'s unused `C_MTXReflect`,
`C_MTXRotAxisRad` and `C_MTXLookAt` (`C_VECDotProduct`, `C_VECNormalize`, `PSVECCrossProduct`,
`PSVECNormalize`; the game links no `vec.c`), `__CARDIsWritable` (`CARDFastDeleteAsync`), `__double_max` and `nextafter`
(ansi_fp's `__dec2num`), and the four block-header device calls (`ShellMenuBlockItem`,
`RcmpMainBlockItem`, `UserInterfaceBlockItem`, `BsbifuncBlockItem`). `source_link.py` now models
MWLD's dead-stripping: a reference made only from a unit's `discarded_functions` is listed as
`stripped`, not counted as undefined (the SDK's `__copy_rom_section`/`__init_*` references from
discarded code move there too). `_eti_init_info` is MWLD's exception-table index at the end of
`extabindex` (32 bytes, linker-generated like `_rom_copy_info`), so it joins the link-script
names. `PATHI_eventstart`'s draft names the node view `PATHFINDNODE` (from `PATHI_choosebeat`'s
symbol; code unchanged, 160 lines). particlesystem's `CUcodeRenderBin` view had a `Render` the
original lacks (the manager's table lists `CRenderBin::Render`); it now declares the real weak
`Link` instead to keep the weak table out, unit still exact. Re-run (`source_link.py --jobs 4`,
1,017 units, 94 drafts, 72 data files, all compiled): **40 undefined, 102 fragment-local, 45
duplicate**, 0 small-data, 15 stripped. The 40 are 38 vtables and `axDspSlave`/`axDspSlaveLength`
(the DSP microcode, 6,624 bytes of `.data` and a 2-byte `.sdata` length; platform-owned by
sub-step 2, so not transcribed).

Agent undef's partial merge (font.cpp): `font_dtor` and `font` are one unit (`src/game/font.cpp`,
0x8007cf50..0x8007d26c, 796 bytes, everything after the open `DrawTextCentered`), built with RTTI on
and the destructor declared first, so it emits and owns the file's `.data` (`__vt__5CFont` and the
RTTI base lists), `.rodata` (the RTTI names) and `.sdata` (the three RTTI records); the `"CFont"` name
and the constants link at their `.sdata2` pool addresses. Re-run (`source_link.py --jobs 4`, 1,016
units, 94 drafts, 72 data files, all compiled): **39 undefined, 102 fragment-local, 45 duplicate**,
0 small-data, 15 stripped. Then animmorph.cpp the same way: `animmorph_weight`, `animmorph_dtor` and
`animmorph` are one unit (0x80065198..0x800656b8, 1,312 bytes, 9 functions, everything after the open
`LLCharObjCompositeMorph`) owning `__vt__10CAnimMorph`, its RTTI base list, names and records. Re-run
(1,014 units, 94 drafts, 72 data files, all compiled): **38 undefined, 102 fragment-local, 45
duplicate**, 0 small-data, 15 stripped (36 vtables, `axDspSlave`, `axDspSlaveLength`). Survey of the
other vtables: `research/notes/undefined-survey-2026-11-13.md`.

2026-11-16: `cdbobject_dtor` (the CCDBObject destructor, the class's key function) turns RTTI on
and owns cdbobject.cpp's `__vt__10CCDBObject` and RTTI records without merging its neighbours (the
stepping-stone ruling in docs/Remaining.md); and `axDspSlave`/`axDspSlaveLength` are transcribed in
`research/data/init/axDspSlave.cpp` (generated by `research/tools/gen_axdsp.py`, both exact).
Re-run (1,014 units, 94 drafts, 73 data files, all compiled): **35 undefined, 102 fragment-local,
45 duplicate**, 0 small-data, 15 stripped. All 35 are vtables.
Then world_volume.cpp merged whole (eight fragments, 0x800cbb80..0x800ccb7c, 27 functions,
`__vt__12CWorldVolume`) with the first gap function, `RemoveAllSubVolumes`, stripped at link
(`linker_stripped`): **34 undefined** (1,007 units, 94 drafts, 73 data files).
Then light.cpp merged whole (eleven fragments, 0x80077720, 45 functions, owning `__vt__6CLight`,
`__vt__18CPropertyAnimLight`, `__vt__19CInstancedAnimLight` and the weak `__vt__17CAnimLightManager`,
plus the default light set and its volume, which moved out of `research/data/init/compartment.cpp`)
with the gap function `DestroyAnimLightManager` (deletes a manager; stripped). The weak ISceneNode and
IMovingSceneNode tables it compiles mid-`.data` are weak duplicates listed in `stripped_objects`
(tools/project_build.py and data_strip.py now allow that): **30 undefined, 101 fragment-local**
(997 units, 94 drafts, 72 data files).
Then single-fragment stepping stones (the key function's fragment, RTTI on, owning its file's table
and RTTI records): `capsule_dtor`, `cdbgeom_volbox` (key `TestCollision(const CVolSphere&)`),
`box_dtor`, `static_obj` (hierobject.cpp's CStaticObject declaration) and `debug_prof_bins`
(base RTTI records as file duplicates). Re-run: **25 undefined, all vtables, 101 fragment-local, 45
duplicate**, 0 small-data, 15 stripped (997 units, 94 drafts, 72 data files).

2026-11-16 (endgame plan D1): the last 25 vtables come from a generated stopgap,
`research/data_stopgap/vtables.cpp`. `research/tools/gen_vtable_stopgap.py` writes it from the
original's relocations: each table, the RTTI records, base lists and names it reaches (file-local),
and a self-check that compiles it and compares every word and target with the original. Only
`source_link.py` reads it, and it earns no progress. A table leaves the list
(`research/data_stopgap/vtables.txt`) when a unit comes to own it, which source_link reports as a
duplicate. Re-run (999 units, 92 drafts, 73 data files + the stopgap): **0 undefined, 101
fragment-local, 45 duplicate**, 0 small-data, 15 stripped. Next: a real link of these objects
(fresh layout, GNU ld), which must resolve the fragment-local and duplicate symbols and provide the
tables MWLD makes (`_rom_copy_info`, `_bss_init_info`, `_eti_init_info`).

2026-11-17: `research/tools/pure_link.py` performs that link and it succeeds: 999 units, 73 data
files (with the stopgap) and 92 drafts, no original bytes, GNU ld at a fresh layout from 0x80007100
with one load segment per section as in the original. It weakens 452 duplicate or draft-copied
globals and makes 200 statics global, each under a file-unique name (`name.FILE`) so that the copies
one original file's fragments hold merge into one object, and statics of the same name in other files
stay apart. 11 names only dead-stripped code reaches get a trap stub. The linker script builds
`_rom_copy_info`, `_bss_init_info`, `_eti_init_info`, `_ctors`/`_dtors`, the SDA bases, the stack and
the arena (`.text` is 0x18df0c bytes, against 0x1570c0 in the original, because of drafts, weak copies
and dead-stripped code). Later the same night it **boots through OSInit, `MEM_init`, `InitCORE` and the
static constructors into the shell's first frame**, where a draft's static initializer with the
wrong `.bss` layout leaves a render bin unconstructed. How the link works, each problem found and
where it stops: research/notes/pure-link.md.

Status at the end of 2026-11-17: the pure-source image boots and plays route 1_2 into the level
until a face-morph failure, where reads of animation frames from ARAM return 0x486e486e. With a
probe that patches the morph count, the full 400 s route plays. Finding the writer of 0x486e486e
is W1 in research/plans/endgame.md (research/notes/pure-link.md).

Unowned data into units, 2026-12-05 (port item 4, agent uA, research/notes/unowned-data.md):
whole-file units now define the data the image placed from the original: sound.cpp's buffers (with
`SoundBankHeapStart`, whose `.bss` section marker shows it opens sound.cpp, not Pause.cpp),
`g_MessageQueue`, `g_frame_cache` and the EA mixer and stream globals. `unowned_data.py`: `.bss`
1,079,033 -> 64,264 B unowned, `.sbss` 1,215 -> 1,144 B, `.sdata` 907 -> 882 B, `.data` 36,284 ->
36,264 B; the matching `research/data/` definitions are removed.
A second batch (23 units: the screen-tool export files with their strings, the MPEG decoder's
globals, the built-in font, EA sound tables) gives `.bss` 59,340 B, `.data` 20,234 B, `.rodata`
9,185 B, `.sbss` 768 B, `.sdata` 714 B unowned. A third batch (23 units' small globals) gives `.sbss` 575 B and `.sdata` 664 B; a fourth (smixer, staticobjfactory, toilet) `.sbss` 491 B. What is left needs data-only units, whole-file
merges (file statics shared by fragments) or an owner the evidence doesn't settle.

Data-only units and inferred owners, 2026-12-06 (agents uA2 and uA3, maintainer rulings 6 and 7
in research/plans/port-first.md). uA2's merges (animst.cpp whole; stream.cpp's greedy and kill
parts) let one unit own the file statics their fragments had shared, and 22 more units took the
globals that only they use. hC's staticmesh.cpp merge (15 units into one)
owns that file's tables, RTTI and statics. A unit may now contain data only (`"data_only": true`
in its config, written by `tools/port_unit.py`; `tools/project_build.py` accepts one only with a
file record, data sections and no code; `tests/test_data_only.py`). The original's file records
(STT_FILE followed by one section marker per section the file contributes) decide which file owns
which data, and they corrected several owners the file map had wrong. New data-only units:
gcscratchpad, keymap (`masterEventTable`, `g_config_keymap`), clsn_table
(`g_theCollisionTable`), UISError, memvars, filesysopts, systemvars, mbdefault, DSPCode
(`axDspSlave`, `axDspSlaveLength`; restored_library) and MSL errno/float. Where the evidence names
the file but not which fragment owns the data (`alpha`, `g_NumPlayers`), one owner is picked, with
the evidence and the alternative written in `research/notes/unowned-data.md` ("owner inferred").
Their `research/data/` definitions are removed. Figures after uA3: `.bss` 53,872 -> 36,672 B,
`.data` 18,410 -> 8,122 B unowned. What is left
(`research/notes/unowned-data.md` "What is left") waits on whole-file merges, which wait on
unmatched code: compartment, dmesh, anim_callback, player, bsbifunc, objcreate and AIObject
file statics; pooled named `.sdata2` constants; and the vtables and RTTI records of files still
split into fragments.

Exit: the pure-source link has no undefined symbols, then boots, then passes the step 1
routes.

## Step 3. One declaration per class

The port can't compile 256 differing `CVector3`s. The port report recommends doing this
reconciliation here, not on a port branch, so that every later match doesn't conflict
with it.

1. **Layout lint.** Compile units with `-sym on` and read the struct layouts from DWARF
   (the method `varmap.py` uses). For each class, report its size and the fields every
   view agrees on, plus any conflicts: different types or sizes at one offset. Run it
   in the tests.
2. **Vtables from the original.** `.rela.data` gives the exact target of every slot in
   every `__vt__` symbol. A generator writes each class's virtual method order from it.

   Done 2026-11-13: `research/layout/vtables.tsv` (`vtables.py --tsv`) has every word of the
   113 tables. That is 115 RTTI and offset pairs and 2,721 slots, with 30 pure-virtual zeros.
   Two classes have a second part, and their overrides of the second base are appended after
   it. `vtable_order.py` compares each class view with these tables
   (`research/notes/vtable-order.md`). 1,029 of 1,173 views agree in every slot they declare.
   `include/game/ISceneNode.h` agrees in all 53 slots, so no header needed a fix. Most of the
   144 that differ are deliberate. A fragment that defines a key function but mustn't own
   its class's table declares another virtual first, so MWCC doesn't emit the table there.
   The others are reduced views and 20 mislabelled slots (wrong names at the right offsets),
   listed for the header moves. Every one of the 64 undefined global vtables has its key
   function in a verified unit or draft that keeps the table off on purpose: the table's
   bytes lie outside that fragment. Defining them needs a unit that owns the bytes, or a
   rule for emitting tables from `research/data/`. That is a decision for the maintainer.
3. **Shared headers** in `include/game/`. Do value types first (`CVector3`, `CMatrix`),
   then the classes the port's boot path compiles (`ISceneNode`, `CScene`,
   `CPlayerObject`, `CCamera`, `CScreen`, `CInputManager`). Every move passes the
   complete-image build, so the verified figure can't drop.
4. **Decision point after the first three classes.** Measure how many fragments kept
   their match. If moves often cost matches, keep a fragment's own view behind a guard
   and report how many guards there are.

Layout lint, 2026-11-10: `research/tools/layout_lint.py` compiles all 1,198 game units and
drafts with `-sym on` and compares 1,299 classes by name (`research/layout/conflicts.tsv`,
`classes.tsv`). There are no vtable-pointer or base-class conflicts. There are 164
conflicts by member name and 6 by scalar width. 24 of them are "draft only": a draft
holds an offset that no matched file does. The 23 outside multiplayer were all checked
against the original, and all are names reused for different fields, not bugs. For
example, a BSP leaf has three count/list pairs, and one draft calls the waypoint pair
"triggers". The rest are matched files that disagree on names, e.g. `CQuaternion` is
xyzw in 34 files and wxyz in 16. They are byte-exact either way, so they are work for
the shared headers, not bugs. On the drafts as they stood before the 2026-11-09 fixes,
the lint flags `SweepAllExtents` and `CreateCollisionVolume`. It misses `BSGO_Soldier`
and the light pool, because no matched file has a view of those classes under the same
name. `layout_lint.py --check FILE SETTINGS` lints one draft in seconds. The lint isn't in
the test suite: a full run takes several minutes, and the naming conflicts must be
resolved by step 3.3 first.

Layout lint rerun, 2026-11-12 (full recompile, about a minute with 4 jobs): 1,185 files,
1,304 classes, 170 conflicts (163 member, 6 width, 1 vtable pointer), 18 draft-only;
168 and 16 after the two draft fixes below.
`research/notes/layout-conflicts.md` decides each width conflict and the most frequent
member conflicts from the original's loads and stores. One was a real draft bug: the
PopUpMessageHandler constructor draft built `CColor` as one word where the original stores
four bytes (fixed). `CQuaternion` is wxyz (scalar at +0, from `Rotate`). The new
vtable-pointer row is `decal.cpp`'s CRenderBin view (+0 against +0x1c in 77 files): wrong
but harmless, listed there with the other verified-unit views for the header step.

Shared headers, 2026-11-11: `include/game/CVector3.h` (with `msl_sqrtf.h`). Decision
point reached on the first class. `research/tools/try_header.py CLASS` moves every unit
with its own view onto the header in a copy, rewriting the view's field spellings, and
verifies it as `one_unit.py` does (the unchanged unit first, as a control). Of 256 units,
109 kept their match, 115 lost it and 32 didn't compile
(`research/layout/header_moves/CVector3.tsv`). Decision (user): move the 109; the other
147 keep their own view and count as guards. The complete image stays identical
(86.19%).

What the header is based on. The original keeps weak out-of-line copies of 12 CVector3
methods; they give `Normalize()` returning the length, `Scale` with the factor first,
`Abs`, `Cross`, `DotDotDot`, `Add`, `Sub`, and both constructors. Fields are plain `x, y,
z, w`: MWCC 1.3.2 can't reach an anonymous struct's members anywhere (inside the class or
out, with `gcc_extensions` on or off), so the views' `d.v[i]`, `d.c.x` and `c.x` can't
alias them and are rewritten. Why one header can't keep every match: copy behaviour. Some
matched files need copies as two doubles, others memberwise floats, and the original's one
out-of-line `operator=` returns by value, which adds a stack temporary that matched code
such as `CCamera::GetPosition` lacks. Three variants were tried on a sample (by-value
`operator=`, by-reference, implicit assignment); by-reference kept the most. Units that
emit the original's weak copies themselves lose them once the header makes the method
inline (8 "unexpected compiler function set"). Also learnt: the original has no static
`CMatrix::Multiply(CMatrix&, const CMatrix&, const CMatrix&)`, only the member
`Multiply(const CMatrix&, const CMatrix&)`, and its `CMatrix` constructor takes a
defaulted argument (`__defctor__7CMatrixFv`). CMatrix and ISceneNode are next.

CVector3 copy constructor, 2026-11-12 (`research/notes/cvector3-header-variants.md`): the
original's weak copies show a user copy constructor in compartment.cpp and hierobject.cpp,
whose other units only matched without one, so the split was the constructor's form, not
different headers. The header now keeps the fields in an 8-byte-aligned plain base,
`CVector3Base`, and the copy constructor copies it; the pair-cast form and no copy
constructor each break a different group. 42 more units moved (matrix_ps, thrown_obj_init and
compartment_intersect among them) and the 168 already on it still match. A re-run over the 110
units still on their own view moved 4 more, each after renaming its stripped extab labels; the
rest differ in code (76) or don't compile (33). Three of the four then moved onto CMatrix.h too, and two onto ISceneNode.h.

CMatrix, 2026-11-12: `include/game/CMatrix.h`, four CVector3 rows `right, front, up, pos`
(named after the original's `SetRight`/`SetFront`/`SetUp`/`SetPos`), 16-byte aligned, every
out-of-line member the original has, its two weak copies (`__defctor__`, `PostMultiply`)
and a few inferred getters. Moving a file rewrites the views' `m[4][4]`, `m[16]` and
forward/position spellings. Of 148 units with their own view, 53 kept their match and were
moved, and 3 more after renaming their stripped extab labels; 87 still have their own CVector3 view, which the header's `game/CVector3.h`
redefines; 5 lost or need code changes (`research/notes/shared-headers.md`,
`research/layout/header_moves/CMatrix.tsv`). The alignment is the original's (it realigns
the stack for local matrices); player_ctor's CPlayerObject view, with matrices at 8-aligned
offsets, is the one conflict. After the CVector3 base form, a re-run over the 92 units still on their own
view moved 31 more; 54 of the rest still have their own CVector3 view.

ISceneNode, 2026-11-12: `include/game/ISceneNode.h` with its bases (IDestructible, ISubject,
IObserver: the chain the original's RTTI gives) and the original's vtable order. Every
ISceneNode virtual is weak in the original, so the header defines them inline (Moh2.cpp's
matched bodies). Of 179 units with their own view, 54 still have their own CVector3 or
CMatrix view; of the other 125, 12 kept their match and were moved. 63 lost only because
MWCC emits a weak copy of each inline virtual a unit calls, which the unit configs didn't
list. The original's objects had those copies too (the linker kept Moh2.cpp's), so the
configs now list them as `weak_duplicates`: 53 of the 63 kept their match, 52 were moved (and compartment_ctor after renaming its stripped extab labels)
(`research/notes/shared-headers.md`). After the CVector3 base form and the CMatrix re-run, 8 more
moved (4 with their weak copies listed); 38 still have their own CVector3 or CMatrix view.

CScreen, 2026-11-13: `include/game/CScreen.h` (with CScreenFieldMode) and the value types it
holds, `CColor.h` and `CRect.h`. The virtuals are in the original's table order with its names
(GetHeight, GetWidthScale; two pure slots named by CScreenFieldMode's table: Rebuild, SetDraw).
GetHeightScale and GetWidthScale are inline (weak in the original), everything else out of line
in Screen.cpp. Of 38 units with their own view, 29 kept their match and were moved (3 with the
weak GetWidthScale copy listed); 5 still have their own CVector3 view, 4 need code changes
(`research/notes/shared-headers.md`).

CCamera, 2026-11-13: `include/game/CCamera.h` with its base `IMovingSceneNode.h` (all inline:
weak in the original) and `CPlane.h`. Of 14 units with their own view only 2 moved: 9 still
have their own CVector3 or ISceneNode view, camera_dtor keeps its view to keep the table off,
2 need code changes.

CInputManager, 2026-11-13: `include/game/CInputManager.h` with `CDeviceManager.h`. The device
manager is a member at +0, not the base two views made it (the weak destructor destroys it as a
member). 20 of 23 units with their own view moved; 3 call the device manager as a base (same
code, different source) and stay on their views.

CScene, 2026-11-13: `include/game/CScene.h`: every member function the original has, the fields
the views agree on, and the dwi containers as byte ranges until they get a header (their types
are in the mangled names). It includes no other header, so units still on their own ISceneNode
or CVector3 view can use it. 74 of 94 units moved (4 after renaming stripped labels); the 10
scene units that use the containers by member wait for a dwi header.

CPlayerObject, 2026-11-13: `include/game/CPlayerObject.h`, 0x12d0 bytes, the original's 72-slot
table with its weak members inline, the agreed fields and flag bits, and byte ranges for the
embedded objects that have no header yet. 41 of 103 units moved; 40 still have their own
CVector3/CMatrix/ISceneNode view, player_dtor keeps the table off, the rest need code changes.
With this the boot-path classes of this step (ISceneNode, CScene, CPlayerObject, CCamera,
CScreen, CInputManager) all have a shared header.

dwi containers, 2026-11-13: `include/game/DwiContainers.h` (list, vector, fast_vec and their
iterators, min/max) and `include/game/DwiHashMap.h` (hash_map with the prime table every including
file emits). 54 of 114 units moved (13 with relabelled stripped labels or listed weak copies);
the fragments that place the weak template copies by explicit class instantiation stay on their
views (instantiating the whole header changes them).
CScene's containers are now typed (with DwiContainers.h included first; ISceneNode.h gained
SExtent for the extent lists): scene and objcreate moved; the other scene units use
invented helpers in their CScene views (Matches, FindExclusion, ProcessCommands, InvolvesBullet).

Port-first item 1, 2026-12-05..12-07 (agents hA..hA10, hB..hB8, hC; per-class status and every
"Where ... stopped" list in `research/notes/shared-headers.md`; rulings and decisions (a)-(ak) in
`research/plans/port-first.md`). New shared headers for the game's object classes: CStaticObject,
CWeapon, CWeaponFactory, CPlayerWeaponObject, CSoldierObject (with CSoldierObjectWeapons.h),
CAnimObject, CAnimated, CAnimatedPlayer, CAnimSkinned, CAnimMorph, AnimRuntime, DMRender, CBullet,
CVolBox, CCDBObject, CCollision, CHearingVolume, CParticleSystem, CDrawContext, CCharacterShadow,
CAIDoodad, CAISoldierDoodad, CAIPlayerDoodad, CAIFilterSoldierObject, SClsnContact, CVector4,
CJawController, BSGO_Dummy, BSGO_Player, UserInterface and Cheats, plus the disc-format headers
of step 5. CCollision's own views went from 71 to 0, and BSGO_Basic's to one. Every move is
byte-checked. The tools: `research/tools/header_change.py` edits a header with control compiles
and relabels the includers, and `research/tools/fixweak.py` drops the weak copies a unit stops
compiling. Units may list `rooted_locals` (decision (ag); `tests/test_rooted_locals.py`). These
are file-local functions the unit places but nothing in it calls, kept by a global size-0 label
in the link input, so that a file-local helper survives SN's strip.
Conventions that matter for the port: a member whose weak copy one fragment places is declared
in the header and defined `__declspec(weak)` in that fragment (decision (y)). Inline accessors
whose names are inferred are commented "name inferred from <unit>" (ruling 11). IVolume's key
function is `Create` (decision (aj)).

Own views left, 2026-12-07 (HEAD b596d2d4). Counted as source units whose file declares a
`class`/`struct` with the name of a class that `include/game/` defines. The layout tables in
`research/layout/` date from 2026-12-06 17:57 and are not current (decision (ak): the next header
agent regenerates them). 234 of 988 units keep at least one such view. Per class: CVector3 39,
ISceneNode 29, CMatrix 24, CLine3 24, CAIFilterRealPosition 24, CStaticObject 21, CRenderBin 21,
CScene 18, CPlayerObject 15, CRenderBinData 15, CVolFiber 13, IObserver 13, dwi::fast_vec 13,
IDestructible 12, ISubject 12, IVolume 12, CVolCapsule 12, CAISplinePathTraversal 12, CPlane 11,
CCDBObject 11, CPlayerWeaponObject 10, CWeapon 10, CAnimObject 9, IMovingSceneNode 9,
CLightVolumeManager 9, CScreen 8, CSoldierObject 8, CBullet 8, CFont 8, dwi::hash_map 8,
CUcodeRenderBin 8, dwi::vector 8; 7 or fewer for each of 44 others. Some are deliberate (merged
units may keep a file-private CVector3/CMatrix, 2026-11-13 ruling), and generic names such as
`list`/`vector` may also match unrelated local structs. This count is not comparable with the
2026-11-09 "794 files" figure, which counted every class, drafts included.

Own views left, 2026-12-07 afternoon (HEAD 0fb8217a, same method): 107 of 941 units keep at least one,
213 copies of 85 class names in all (try_header's `research/layout/header_moves` puts it at about 210 in 82
classes). Per class: CVector3 11, dwi::fast_vec 10, dwi::vector 8, vec_iter 7, PopUpMessage 7,
dwi::hash_map 6, CLine3 6, CBullet 5, CRenderBin 5, CPublisher 5; 4 or fewer for each of the rest
(CStaticObject, ISceneNode, IMovingSceneNode, CPlane and CAIFilterRealVector3 have 3 each; CMatrix and
CPlayerObject 2, CAIFilterRealPosition 1, CScene and CPathNode 0). The layout tables are current
(layout_lint at b9a516c3: 796 files, 0 failed, 1,126 classes, 53 conflicts: 51 member, 2 width).
What happened in between (agents hA10..hA18, hB9..hB14, hC2..hC6; `research/notes/shared-headers.md`
"Where ... stopped" sections, decisions (al)..(dc) in `research/plans/port-first.md`):
- `CVector3` union storage (question 17 (B), a590eb3c): `CVector3Base { CVector3Data d; }` with
  `CVector3Data` = `union { double pair[2]; float v[4]; CVector3XYZW c; }`. Members are spelled
  `d.v[i]`, and Set stores through `d.c`. Size (16), alignment (8) and every mangled name are as before.
  `research/tools/cvector3_respell.py` re-spells a file's x/y/z uses. `CMatrix` rows are `CVector3Base`.
- Layouts settled from allocation and mangled-name evidence: CStaticObject 0x280 with a nested
  `MotionFrame`; CTankObject 0x1000; CThrownObject 0x300; CShellMenu 6,620 B; CLightVolumeManager 24 B;
  CAIFilterRealPosition 16 B (an unused `w`); CAIFilterRealVector3 16 B, 8-aligned, derived from it;
  CPathNode 24 B with a three-float position (not a CAIFilterRealPosition).
- About 88 new headers, among them CPathNode, CTankObject, CHierObject, CAttachableObject, CThrownObject,
  CLight, CCompartment, CWorldObject, CWorldVolume, CShellMenu, CMemoryCard, CViewport, CFrustum,
  IVisitor, SubjectEvent, the BSGO_* object headers and PlacementNew.h (placement new behind
  `GAME_HOST_LIBC`, so the PC takes it from `<new>`).
- Key-function and weak-copy placement follow the original (decisions (y), (bl), (bc), (bm)/(bp)):
  CRenderBin's IsUsed is declared only (defined in compartment_shadowbins). Inline bodies that other
  includers inline stay in the headers.
- Still open: views waiting on file merges ((bl)/(bc)/(cj): skybox, bsbifunc, csg_volume,
  volume_query_test, the compartment_* bins, box_ivolume, cdbgeom*, debug_picker,
  particlesystem); views
  whose code differs on the header (bsbifunc, box_testtriangle, alarm,
  Soldier_object, world_volume, UserInterface's vertex colour); player onto
  CThrownBullet.h (verified, not landed: needs a test-line change).

Exit: every class the pure-source link compiles has one header, and the lint is clean.

## Step 4. Exact matching, re-ranked for the port

Matching remains the only proof of exact code, and it continues within the source-form
rules in [Remaining.md](Remaining.md). The order changes:

1. Land the `code_exact` drafts that only need the complete build (15, 6.4 KB on 2026-11-09;
   3, 2.0 KB on 2026-11-17, per [Remaining.md](Remaining.md#partial-source-sweep)).
2. Then drafts on the port's first path: input, level loading, the scene tick, and the
   script VM.
3. Then the rest of the priority-1 areas, then priority 2, then multiplayer.

## Step 5. What the port reads from here

The port's source-list generator needs one generated file, not a crawl of the repo.

- `progress/GMFE69.port_manifest.json`, written by `tools/port_manifest.py` (the
  tests fail if it's stale; `land.sh` regenerates it). For each function symbol: its
  address, size, status (verified, exact, consistent, differs, none) and source file. For
  each data symbol: its owning unit's file, or `original`. First version 2026-11-09:
  1,210,428 B of function symbols verified, 6,440 exact, 178,544 consistent, 10,144
  differs, none without source; data owned 723,834 of 1,976,252 B. Verified code outside
  sized function symbols (about 8.8 KB) isn't listed. A `proven` status comes with step 1.
- No `port` branch here (maintainer, 2026-11-16): work done only for the PC port, such as
  TARGET_PC hooks, lives in `moh-frontline-pc`. See research/plans/endgame.md.
- Format knowledge goes in `docs/` as it's recovered from loaders: scripts
  (`research/tools/bs_disasm.py`), `.lfc`, `.mvd`, `.skl`, `.dmf`, `.emt`.
- Disc-file structs (port-first item 3, complete 2026-12-06; `research/notes/disc-formats.md`,
  `research/notes/ptr32.md`). Every loaded format's on-disc structs are in shared headers, with
  pointer fields as `GAME_PTR32` (`include/game/GamePtr32.h`), byte order documented, and each
  game-side byte swap inside `#ifndef GAME_LITTLE_ENDIAN`. The headers: level contents, skeleton,
  static mesh, collision database, compartment, motion data, texture pack, .emt animation, prop
  BSP, dynamic mesh, UIStudio, AEMS and EA sound banks, shape files, fonts, BPD property data,
  weapon parameters and the BIF table. Records that hold a runtime class image get a plain record
  struct for the port to convert at load (`CVolBoxRecord`, `CTextureRecord`, `CMSHMatBinRecord`,
  `CCPTMatBinRecord`, `CPartBinRecord`, `CDMeshListRecord`). The BIF function slot is reached
  only through `GAME_BIF_FUNCTION`/`GAME_SET_BIF_FUNCTION`. Some views are left; they wait on
  run-time headers (disc-formats.md "Item 3 status").
- PC hazards: `research/notes/pc-hazards.md` (decision (ai), 2026-12-06) is the one list of
  matched source that must stay as it is for the GameCube but behaves differently on a 64-bit PC:
  pointers in 32-bit ints, an index stored in a pointer slot, and the like. Agents add entries in
  the landing commit.
- The current hand-off list for the port session is
  `research/plans/port-handoff-2026-12-07.md` (its "Afternoon update" section lists what changed since
  the morning).
- Renames for the port when it takes the headers of the 2026-12-14 merges: `CDMeshVertexRecord` is now `CDMeshListRecord` (it is a
  display-list record; the port's loader uses the old name), and `CCDBTriangle`'s array `m_vertices` is now `m_v0`, `m_v1`, `m_v2`.

## Order of work

Historical (2026-11-09). From 2026-11-16 the order was research/plans/endgame.md; since
2026-12-05 it is research/plans/port-first.md (shared headers, routes, disc-file structs, unowned
data; routes and disc-file structs are complete).

1. Input movies and frame comparison (step 1.1-1.2). This finds bad drafts, and nothing
   else does.
2. `port_manifest.json` and the `unowned_data.py` figures in the generated docs (step 5).
   These are cheap, and they make progress visible.
3. Layout lint and vtable generator (step 3.1-3.2). These are tools only; they don't
   change any source. Both exist as of 2026-11-10 (`layout_lint.py`, `vtables.py`).
4. Prove 1_1's opening, fixing drafts as they're found (step 1.3-1.4).
5. `.bss` declarations and the first data tables, then the first pure-source link
   attempt (step 2). The first four tables are done (2026-11-10).
6. Shared headers for the first three classes, then the decision point (step 3.3-3.4).

Step 4 fills gaps between these and stays in port order.

Compiling this source for PC is the port's job, in its own repository. Here, a PC
compiler (clang, installed in WSL on 2026-11-09) may only check the decomp's own source,
for example that every file declares a class with the same layout (step 3.1).
