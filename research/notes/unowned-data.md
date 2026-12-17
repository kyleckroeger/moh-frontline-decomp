# Unowned data: moving data into the units that own it (port-first item 4)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

"Unowned" is `research/tools/unowned_data.py`'s measure: a data symbol outside every unit's section
ranges in `config/GMFE69/*.json`. A definition in `research/data/` (pure-source link) does not count;
once a unit defines a symbol, its `research/data/` line is removed so the pure link has one definition.

## Finding the owner (evidence, in this order)
1. Section markers: the original ELF has an STT_SECTION symbol at the start of every file's section
   slice. Symbols between two markers belong to one file. `build/audit/file_map.json` lumps
   neighbours and is wrong for several: `SoundBankHeapStart` (204,800 B) opens sound.cpp's `.bss`
   (marker at 0x801f7470), not Pause.cpp's; `pathxinfo` is pathxSND.c's; `g_scratch_pad` is the
   data-only gcscratchpad.cpp's.
2. Symbol-table grouping: the original's global symbols come grouped per file, the file's data
   first, then its functions. A global data symbol followed by file X's functions is X's
   (`sndaems` -> saems.c, `sndpps` -> spktplay.c, `sndaztospkr` -> satospkr.c).
3. Link order: the slices of `.bss` follow the files' `.text` order, so a slice sits between its
   neighbours' files.
Tools (scratch/port1/uA/): `chunks.py` (slices with owners and referring units), `owner.py`
(grouping), `cobj.py UNIT [src]` (compile with the unit's flags, print the data layout), `cmp.sh`
(old vs new object: data layout and code diff).

## Method for a whole-file unit
Replace the `extern` declarations with definitions in the original's section order (file statics
`static`, as the original's binding says); CW emits data in definition order, a function's statics
where the function is compiled (sound.cpp: gMusicBuf/gMusicBufSize/gMusicMap follow AEMS_Pause,
whose `handle` static precedes them in `.sbss`). A view whose size disagrees with the original
symbol is sized from it (SoundPlayOptsView = EA's 24-byte SNDPLAYOPTS; SNDPPSVIEW 900 B = 32 player
slots). Check the code is unchanged (cmp.sh), then `port_unit.py --like` and `one_unit.py`.

## Runs
- 2026-12-05 uA batch 1: sound (.bss 921,720 B incl. SoundBankHeapStart, .sbss, .sdata, .data),
  bsmessage, Pause, animemot, smixfx (sndfx), satospkr, spktplay (sndpps), sst (sndss), pathxSND
  (pathxinfo), saems (sndaems). unowned_data.py before -> after: .bss 1,079,033 -> 64,264 B
  (88 -> 59 symbols); .sbss 1,215 -> 1,144 B; .sdata 907 -> 882 B; .data 36,284 -> 36,264 B.
- 2026-12-05 uA batch 2 (23 units): smixer (sndmix), saramman (sndaram), salloc (sndgs), mainloop_game
  (g_soundStreamFilename, six .sbss globals, g_idSet), ConfigGC (movementText/MovementText),
  animtran_quickscan (AnimTran_TransListArray), saems (the SNDAEMS_ hooks and aemscompinfo),
  lightvolman_volumes (blend lights), printstr (PRINTchannellist), fontdriver (FONTcurrentdriver,
  FONTcurrentdriverext), fontchar (FONTstandfile, the built-in font), stpparse (snddefaultenvelope),
  ssysinit (sndlibauthor), sdfx (fxdefault), sbasync (sndbas), scalcpitch (sndcents), smixfx
  (tablecopyto, filtermodsizetable), eaxadecf (SND::xafilterf/xatablef), rcmp_mpc_codec (the MPEG
  decoder's 97 MPD* globals: 3 tables, 86 .sbss, 8 .bss; MPDbase 8-aligned) and the four screen-tool
  export files isShellLibrary, isShellGroup, ispauselibrary, ispausegroup (tables plus their
  17.6 KB of file-name strings in .rodata). Sizes from the original: SNDMIXVIEW padded to 512.
  Several research/data comments had named the wrong file (file map): fxdefault is sdfx.c's,
  not coda.cpp's; tablecopyto smixfx.c's, not srandom.c's.
  unowned_data.py before -> after: .bss 64,264 -> 59,340 B; .data 36,264 -> 20,234 B;
  .rodata 28,725 -> 9,185 B; .sbss 1,144 -> 768 B; .sdata 882 -> 714 B; .sdata2 5,324 -> 5,323 B.

- 2026-12-05 uA batch 3 (23 units, small globals): bsevents (11 file-local queue/hash pointers),
  ObstacleAvoidance, alarm, UISStack, isexportdefs, IStudioFuncs, weaponfactory, fontinit, printstr,
  AIStatus and destructor_queue and publisher_publish (class statics), pathxSND (the four path hooks),
  coda (SND::CODANew/CODADelete), animseq, animemot (.sbss), smixfx (.sbss; pconhead and
  lastoutputchannels are not used by the file: typed void* / int, placed by the original's order),
  shadow (.sbss plus its six .sdata tunables), projectilebullet, renderlist, Pause
  (g_PauseScreenLockedController, g_FinalSinglePlayerController), mainloop_game
  (g_soundStreamRequest), saemsamb (SNDAEMS_addmodulebank). toilet's nine .sbss globals were left:
  (done in batch 4).
  unowned_data.py before -> after: .sbss 768 -> 575 B (260 -> 190 symbols); .sdata 714 -> 664 B.
  smixfx's .sbss now starts 8-aligned, so it no longer needs input_alignment; the three
  input-alignment tests in tests/test_data_strip.py use staticobjfactory instead (no unit both
  needs it and strips nothing else, so the header test compares stripping with and without it).

- 2026-12-05 uA batch 4: smixer (the seven MIX*fn driver hooks, void* as slinkmix.c declares them),
  staticobjfactory (the five g_pStaticObject* weapon objects, ahead of the file's statics), toilet
  (its nine big-file globals; the earlier refusal was apply.py passing linker_stripped's dict key).
  staticobjfactory's .sbss now starts 8-aligned too, so the input-alignment tests use
  objcreate_german. unowned_data.py before -> after: .sbss 575 -> 491 B (190 -> 166 symbols).

- 2026-12-06 uA2 merge 1: animst.cpp whole (animst + animst_transprecheck -> `animst`, 4,628 B of
  code unchanged): the unit defines the file statics `_AnimSt_pStatAnimList` (.bss 3,004 B),
  `_AnimSt_FinishCb`, `_AnimSt_CallbackTable` (.sbss) and owns its 16 B of .sdata2 (no pool);
  research/data/bss/animst.cpp removed. The fragment's `extern "C" inline` copy of
  AnimStGetCurrentState became unnecessary (the real definition precedes its users and -inline auto
  inlines it, as the original did).

- 2026-12-06 uA2 batch 1 (17 units, code unchanged): file globals and statics that one fragment
  can define because nothing between them in the original's section belongs to another unit.
  matrix (_Mat_Data .data 64 B as a float[4][4] view, CMatrix::s_ClassInit), devicemgr
  (s_minus_buttons/s_plus_buttons .sdata, g_connectedBits; the file's only data), AIFilter_global
  (CAIFilterGlobal::s_rNextSoundPropagateTime), PathNodeList (CPathNodeList::s_pnlCurrent,
  s_pPathNodeMapEntries), ShellMenu_update (pSoundStream, g_bIsRubberGrenadeCheatEnabled,
  g_bInMultiplayerMode ahead of Update's static), UserInterface (the 12 HUD sprite/font class
  statics in .sbss; TempVerts[24] and the four 48-byte stamp texts in .bss after teamColors),
  UserInterface_xfilestime (the ten stamp-state globals ahead of its statics), UserInterface_score
  (headshotImages and the seven HUD vertex tables, 1,520 B of .data, values from the original;
  vertex = u, v, x, y, z, RGBA, a plain struct because _spritepolyvert's CColor has a
  constructor), player_respawn (g_fScriptExplosion*OnPlayer), debug_prof
  (CPerformanceCount::m_ModeCounter0/1 and the file statics g_pScreen/g_pRenderList, so its .sbss
  now starts at the file's), proxtrig_leafs (g_PopUpMsgTimer: local, read only there; link order
  propdat < proxtrig < soundschedule settles the file, owner.tsv's "next=soundschedule" was
  wrong), bsfile (g_pcClassList; link order bsevents < bsfile < bsmachin), AIObject_init
  (g_iAIObjectCount), objcreate (the German creation queue indices), objcreate_destroy (box,
  German and tank lists, active-soldier count and limit), objcreate_german
  (g_iNumberOfEnemiesSpawned ahead of its statics), path (pfstates .bss 1,696 B and the six .sbss
  globals). research/data definitions removed (8 files deleted, unassigned/objcreate trimmed).
  objcreate_german's manifest was edited by hand (.sbss 0x8034e8a8, 9 B; the external dropped):
  a port_unit redraft loses its RTTI file-duplicate setup. Its .sbss now starts 8-aligned, so the
  input-alignment tests in tests/test_data_strip.py use the fixture of compartment_initclass (.sbss at 4 mod 8;
  merged into compartment.cpp 2026-12-16).

- 2026-12-06 uA2 merge 2: stream.cpp's stream_greedy + stream_kill (adjacent, same flags) -> one
  `stream_greedy` unit (2,964 B, code unchanged), which defines the file static `requestidcounter`
  (.sbss) both parts share. STREAM_kill's volatile queue links compile the same in the greedy
  functions; its void** handle check stays as an overload. research/data/bss/stream.cpp removed.

- 2026-12-06 uA2 batch 2 (5 units, code unchanged): IStudioFuncs (`szShellBigFileName`, .sdata, and
  its string, the file's 21 B of .rodata), Soldier_object_cleanup (`g_bConstraint`, a static only it
  reads), debug_prof (`g_bDebugStatsDisabled`, `g_bProfileUpdateHistory`, the file's first .sdata),
  bsbifunc (`g_CurrentMission`, `g_CurrentLevel`, `g_CurrentSoundBank`, `g_levelWeaponSetID`; the
  four prompt statics before them stay shared), memblock (`mb_default`: grouped with memblock's
  functions, link order memalloc < memblock < initosalloc). Values from research/data (checked
  against the original); those definitions removed.
  After merge 1, batch 1 and merge 2: .bss 59,340 -> 53,872 B; .data 20,234 -> 18,650 B; .sbss
  491 -> 300 B (before batch 2).

- 2026-12-06 hC merge: staticmesh.cpp whole (15 units -> `staticmesh`, 8,092 B code unchanged).
  The original was compiled RTTI on and **-inline auto,deferred** (evidence: ~CStaticMesh inlined
  into the earlier ~CStaticAnimMesh; IsFoggingEnabled's weak copy first in the file; function statics
  numbered against image order, bReady$594 < CurIndexType$720; offsetPtr copies in reverse first-use
  order), so the source is in reverse image order. Also needed: MSHNode's copy constructor under
  `#pragma dont_inline` (DrawNode calls it); CStaticAnimMesh::Relocate defined last (template block
  order); the CMSHMatBin(int) and both CMshSimpleBin constructors out of line as linker-stripped gap
  functions with their real bodies (they place MSHMaterial's weak destructor after Render and give the
  RTTI record order CUcodeRenderBin < MSHMaterial < CMSHMatBin < CMshSimpleBin; manifest
  `linker_stripped`); `CStaticAnimMesh : private CStaticMesh` (its RTTI record has no base list, which
  CW writes for a private base). The unit owns .data 0x8018b400 (272 B: g_GCFogType, 4 tables, 5
  base lists; the weak CRenderBin/CUcodeRenderBin tables stripped), .sdata 68 B (8 RTTI records),
  .rodata 132 B, .sbss 61 B (13 statics + 4 guards), .bss 720 B, .sdata2 40 B.
  research/data/bss/staticmesh.cpp and research/data/init/staticmesh.cpp removed.
  unowned_data.py: .data 18,650 -> 18,410, .rodata 9,164 -> 9,069, .sbss 296 -> 250, .sdata 637 -> 577 B.

- 2026-12-06 uA3 batch 1 (rulings 6-7): **data-only units** and owners settled by file records.
  The original's file records (STT_FILE) are each followed by one STT_SECTION marker per section
  the file contributes; a record with data markers and no .text marker is a data-only file. They
  settle every "unsettled" owner but one fragment choice (scratch/port1/uA3: frec.py, fileof.py,
  survey.py). Tooling: port_unit places a unit with no code by its named data objects and writes
  `"data_only": true`; project_build accepts such a unit only with a file record, data sections,
  no code section and no function (tests/test_data_only.py).
  New data-only units: gcscratchpad (g_scratch_pad .bss, SPR_BEGIN/SPR_END .sdata), keymap
  (masterEventTable, g_config_keymap .data), clsn_table (g_theCollisionTable .rodata), UISError
  (RuntimeErrorFnc), memvars (memclass), filesysopts (gFileSysOpts), systemvars (vbltmrsub/tmrsub
  .data, REALabortmessage .sdata, vblticks/TIMERhz/ticks/libticks .sbss), DSPCode (axDspSlave,
  axDspSlaveLength; restored_library), MSL errno and float (__float_nan/__float_huge; TWW sources,
  restored_library). Code units that now define their file's data: ipad (vgPadStatus, gPadStatus,
  giPADStarted, OldCallBack: pad.cpp's record has only a .text marker), sfxrevc (filtersizetable,
  mapchannel, sndfb, sndfxnummodules, filehead, modlist, conlist, SNDMIXfxv2inited), path
  (volscale, bankservice), UserInterface_xfilestime (alpha). The file map had named the wrong file
  for several: gFileSysOpts (SISamplingRate.c), vbltmrsub/tmrsub (exit.cpp), REALabortmessage
  (abortmsg.cpp), filtersizetable/mapchannel (sdecmut.c), sndfb.. (srandom.c).
  **Owner inferred** (ruling 7): alpha is UserInterface.cpp's only .sdata item (the file record
  settles the file); the fragment is UserInterface_xfilestime, its only reader. Alternative: any
  UserInterface fragment without other .sdata (UserInterface, _update ...) or a later merge.
  research/data removed: master_event_table, config_keymap, collision_table, init/axDspSlave,
  init/abortmsg, init/exit, init/sdecmut, bss/srandom, bss/unassigned; init/unassigned trimmed.
  unowned_data.py before -> after: .bss 53,872 -> 36,672; .data 18,410 -> 8,146; .rodata 9,069
  -> 8,634; .sbss 250 -> 206; .sdata 577 -> 549 B.

- 2026-12-06 uA3 batch 2: mbdefault (data-only unit; mb_default, which uA2 batch 2 had put in
  memblock: the file record mbdefault.cpp opens .sbss at 0x8034f3c0, memblock.cpp's has only
  .text) and ShellMenu_shellinit (g_NumPlayers, ShellMenu.cpp's first .sdata item).
  **Owner inferred** (ruling 7): no ShellMenu fragment reads g_NumPlayers; shellinit is chosen
  because it reads the next item (the file-local g_ConfigFilename). Alternatives: the ShellMenu
  unit, or whichever fragment a ShellMenu merge produces. unowned_data.py: .sdata 549 -> 545 B.

- 2026-12-07 loop11 mH2 merge: player.cpp whole (30 units -> `player`, 45,684 B code, InitMultiplayer landed).
  Compiled RTTI on, `-inline on,deferred` (bu), source in reverse image order. The unit owns .rodata 882 B (dwi
  primes, Draw's tables, the file's strings and type names), .data 684 B (3 jump tables, 5 base lists,
  `__vt__13CPlayerObject`; the weak BSGO_Basic/ISceneNode/IMovingSceneNode/CFadeOut/IVisitor tables stripped),
  .sdata 60 B (RESPAWN_FIRE_DELAY, MMG_TURNSPEED, g_MPAnimMeshZOffset, 6 RTTI records; the records of the dropped weak
  tables are `stripped_objects`), .bss 272 B (camera offsets, g_pMGCrossHairMem, fadeOut$, standingAxis$), .sbss 65 B
  (g_fScriptExplosion*OnPlayer, the crosshair/overlay/screen/camera statics, the function statics and guards); .sdata2
  stays pooled. The statics are `static` again (file-local in the original). research/data/bss/player.cpp and
  research/data/init/player.cpp removed. Tool note: port_unit cannot anchor .data/.sdata when a dropped weak table's
  RTTI record (a local name other files also define) sits between kept objects; the draft was made with
  `--pool .sdata` plus `--linker-stripped=@N` (CFadeOut's base list) and then hand-moved to `stripped_objects`
  (scratch/loop11/mH2/fixcfg.py); one_unit verifies the result.

## What is left (after uA3 batch 2, 2026-12-06) and why
- File statics shared by several fragment units (local in the original: only a unit holding every
  user can define them), so they wait for merges, which wait for unmatched code:
  compartment (36.5 KB .bss, 2 gaps), dmesh (1,492 B gap), anim_callback (2 gaps;
  _AnimObj_StateSelFuncArray, _AnimObj_StateDef), matrix (Rotate unmatched; its data is owned now),
  objcreate's queue/destroy statics, (player.cpp: merged and owned, mH2 2026-12-07),
  debug_prof's none left. AIObject.cpp's g_paioAIObjectListStart: users span the whole file with
  mixed -inline/RTTI flags. (staticmesh.cpp: merged and owned, hC 2026-12-06.)
- ShellMenu.cpp's .sdata (g_NumPlayers, g_ConfigFilename, emptyString): owned by the whole-file unit since 2026-12-14.
- Named constants in pooled .sdata2 (CONTACT_EPSILON/_SQRD in collision,
  DEFAULT_FOV in player, CCamera::ASPECT_4x3): owning them needs the unit's
  .sdata2 unpooled in the original's order. random.cpp's `seed` (.data): owned since 2026-12-06 (unit random, mA).
- sndvoicereserved, lasthandle and its guard (salloc.c .sbss): owned by salloc since 2026-12-13 (row 75, mAL).
- Vtables and RTTI records of multi-unit files (particlesystem, AIFilter, player, compartment,
  dmesh, staticmesh ...) come with merges or key-function placement.
- Literal pools (.sdata2, .rodata @N) of whole-file units stay pooled where the original's order
  isn't reproduced.

- 2026-12-14 cD merge: objcreate.cpp whole (16 units -> `objcreate`, 19,708 B code unchanged; RTTI on, -inline
  auto,deferred, source in reverse image order). The accessors the headers only declare are defined `inline` in the file
  instead of `__declspec(weak)`: their copies then come out where the original has them (a weak definition of
  BSGO_Basic::Destroy made it the key function and its table global). Destroy__10BSGO_BasicFv's copy lies between
  AllocateAnimatedVolume and DelayDestroyObject: something compiled there and stripped later called it. That is the
  delayed-destruction helper UpdateObjectCreation and ShutdownObjectCreators inline, now an ordinary function at that
  place (linker-stripped). The unit owns .rodata 1,241 B, .data 288 B, .sdata 48 B, .sbss 57 B and .sdata2 116 B;
  research/data/bss/objcreate.cpp removed.

- 2026-12-14 cD merge: particlesystem.cpp whole (22 units -> `particlesystem`, 16,568 B code unchanged; RTTI on,
  -inline auto,deferred, source in reverse image order). Three facts that carry over to other merges:
  - **Automatic inlining stops at 30 statements, counted before the helpers are expanded** (a `for` counts about 5, an
    initialised local 1). An ordinary function under that limit is a candidate in deferred mode wherever it is defined,
    and its whole expanded size counts in every caller. IsBoxVisible (called from IsVisible) and
    CPropertyParticleSystem's constructor (which made CreateInstance too big to inline) are called in the original, so
    their sources have at least 30: the box half-sizes and the plane distance are locals, and the corner sorting is
    written out. An `inline` function has no statement limit; its expanded size must stay under about 512.
  - **A private base in a multiple-inheritance class shows in the RTTI base list**: `0x80000000 | offset`, the number of
    its bases, then those bases again, and the public bases' records come first. The manager's is `private ISceneNode`.
    The only other such list is CBulletDecalManager's (`private CUcodeRenderBin`, decal.cpp).
  - Tables whose key functions are in the file come out in the image order of the key functions.
  The unit owns every section of the file; research/data/{bss,init}/particlesystem.cpp removed.

- 2026-12-14 cD merge: UserInterface.cpp whole (14 units -> `UserInterface`, 19,496 B code unchanged; RTTI on, -inline
  auto,deferred, source in reverse image order). The order of the constants names helpers that the linker removed after
  inlining: 21, 1/59.94, 0, 63 come before DisplayTimeStamp's (the whole fade of UpdateXFilesText is a function defined
  after it, and its static xxxFadeValue is the last .sbss item), and 4.5 and 5 come between DrawRadar's and Update's (two
  short functions that set the health panel's time and mode, used by DrawCompass and Init). The strings of two more
  stay in layout functions: "Team Score: %d" ... "Accuracy: %d%%" between DrawViewportEdge and DrawScore, and "Please
  reconnect the Controller\n", " to Socket %d\n" between DrawScore and Draw. UserInterface_block.h is gone (the prime list
  comes from DwiHashMap.h, the tables from the functions that use them).

- 2026-12-14 cD merge: scene.cpp whole (32 units -> `scene`, 20,880 B code unchanged; RTTI on, `-inline deferred`
  without auto, source in reverse image order). With auto, Remove was expanded in Shutdown and Shutdown in ~CScene,
  which the original calls: here only `inline` functions are expanded. The sort templates (iter_swap, median,
  unguarded_partition_, sort_, quick_sort_) are therefore `inline`, and the copies inside sort_'s expanded recursion
  come out right. RemoveNode_now has IsNodeInScene's test expanded, through a helper (IsLinked, inferred).
  dwi::vector::reserve stays a call because its expanded size is just over the compiler's limit of 512 (508 without the
  `bytes` local). The unit owns .rodata, .data (the five member pointers), .sbss and .sdata2.
  TIME_STEP_EPSILON (global, read by collision.cpp) is scene.cpp's: the file's .sdata2 only lines up with it first.

- 2026-12-14 cD merge: ShellMenu.cpp whole (39 units -> `ShellMenu`, 42,248 B code unchanged; `-inline auto,deferred`,
  RTTI off, source in reverse image order). The unit owns .rodata 2,805 B, .data 1,296 B, .sdata and .sbss; .sdata2 stays
  pooled (constants of removed functions stand between its own). ResetAudio is PassAudioSettingToIStudio +
  SetupAudioSettings, both expanded: that gives its arrays' slots in both its own code and MemoryCardLoadGame's.
  GetNextLevel and GetNextLevelCheat have the level step written out (the former AdvanceLevel helper): with it they have
  the 30 statements that keep them calls. GetSecretsStatus, GetMedalStatus and CheckDataCRC are calls in the original and
  are written with named locals for the same reason. The start screen's quad is in a helper that follows
  PlayBriefingMovie (its constant comes after the briefing's).

- 2026-12-14 cD merge: bsbifunc.cpp whole (68 units -> `bsbifunc`, 93,236 B code unchanged). The whole file compiles with
  `-inline auto,deferred`, RTTI on, source in reverse image order: the earlier functions expand appendMessageToPrompt and
  displayPromptBuffer, which come later in the image. The unit owns every section: .rodata 1,046 B, .data, .bss 2,936,
  .sdata, .sbss, .sdata2 264, .ctors. bsbifunc_block.h and research/data/init/bsbifunc.cpp are gone: with the whole file
  compiled no string is left over. g_promptstart and the other prompt variables are file statics again.
  GetMPWeaponPrompt sets a local and returns it once: with a return per case it has one statement too few to stay a call.
  MakeNoise's body is in an inline helper that takes the AI filter's position type; the two built-ins that make a noise
  at a trigger's position call the helper. CAIFilterObject::ShouldILeaveMMG returns bool (it was int): DoMMGPointCheck
  passes it on without a conversion. Tool note: port_unit also drops CFaderControl's base list, the object between the
  dropped IVisitor table and CScreenFlash's table; it was put back by hand (.data 928 -> 940 B).
  Fixed 2026-12-14 (cE): `kept_span` now follows the kept named objects too, and port_unit drafts the 940 B itself.

- 2026-12-14 cE merge: AIFilter.cpp whole (21 units -> `AIFilter`, 14,920 B code unchanged). `-inline auto,deferred`, RTTI
  on, source in reverse image order: the derived filters' destructors expand ~CAIFilterObject, which comes after them in
  the image. The unit owns every section: .rodata 137 B, .data 400 (five tables with their base lists, two jump tables),
  .bss 264, .sdata 48, .sbss, .sdata2 120, .ctors. No file duplicates are left. The tank's and the player's
  UpdateFromGameObject need 30 statements to stay calls in PreUpdate and SetOneTimeVars and had 26: they have named
  references to the location, the previous location and the velocity, and a typed pointer to the script object (the
  soldier's has them too; its code is the same either way). INFERRED: which four statements the original has is not known.
  recent_sounds passes its growth (0) to the shared fast_vec constructor, whose default is 12.

- 2026-12-16 dA merge: compartment.cpp whole (16 units -> `compartment`, 15,196 B code unchanged). The unit owns every section: .rodata 209 B,
  .data 980 (ISceneNode's and IVolume's tables zero-filled in place), .bss 36,504, .sdata 108, .sbss 77, .sdata2 28, .ctors. No duplicates
  or pools are left. IVolume's name string (8 bytes, so it lies in .sdata2) goes with its stripped type record; port_unit doesn't
  draft that, the .sdata2 slice was set by hand (`stripped_objects`). research/data/bss/compartment.cpp removed. How the two blockers went:
  research/notes/compartment-merge.md.

- 2026-12-16 dB (cleanup run 2): the remaining data in files that are whole. Start: .data 3,866 B, .sdata2 3,013, .rodata 1,340, .sbss 58,
  .sdata 16 (8,293 B). **Most of it needed no source change or one of three.**
  1. 34 units compiled the original's constants and strings already; only the manifest said "pooled". Try that first on every whole file.
  2. A game file whose constants come out in another order is usually `-inline auto,deferred` with the source in reverse image order
     (skybox, destructor_queue).
  3. **A constant numbered before its user's neighbours belongs to an ordinary function that stood there**: the compiler expanded it in
     its users and the linker dropped its own copy. Turning our inline helper, or a block written out twice, into an ordinary function at
     that place gives the original's pool: ObjectSpeed (soundschedule), BlendValues (skelblend), FadeFrom (lightvolman_volumes: both
     callers' label gaps, 21 and 24, then match too), CCollision::Reset, CCamera::UpdateProjection, TopMessageY (pumhandler),
     ClearScreen (dvdStatus_base), AngleTolerance (plane_ctor), interpolate (sdecmut), gethdr's parsers without `inline`. The names are inferred.
     A function that then gets expanded although the original calls it has too few statements: declare its locals first, assign after.
  4. A weak class's type-record order follows the order its inline members are emitted in (skybox: CRenderBin::IsUsed inline).

  End: .data 135, .rodata 513, .sdata2 1,385, every other section 0 (2,033 B).

  **What stays taken from the original, and why:**
  - player.cpp .sdata2 (475 B): EjectCasing, as an ordinary function, explains -0.5, 0.01668 and 2.0. But 5.0 (@2756) and 0.5, 3.0, 0.5f, 2.5
    (@2824) come from two dropped functions that no remaining function expands: their contents are unknown. DEFAULT_FOV (35.0f) opens the pool,
    so it is defined in player.cpp.
  - ConfigGC.cpp .rodata (380 B): the string "blahblah\n" is from a dropped function. Its .sdata2 (90 B) is owned since 2026-12-16: file
    reversed, auto,deferred, DrawControl/DrawCurrentControl ordinary, and Init's own SetScale(1.0f, 1.0f) call in an ordinary function
    after it (ResetFontScale, inferred; accepted because Init runs it).
  - ShellMenu.cpp .sdata2 (186 B), rcmp_main.cpp (.rodata 133, .sdata2 37) and aramalloc.cpp .data (135): strings or constants of dropped
    functions (memory card and progressive-scan screens; a reset function and the option parser; ARAM_free).
  - projectilebullet.cpp .sdata2 (88 B): a 1.0f 49 labels before Link's 0.0f, from an unknown function between the destructor and Link.
  - Pause.cpp .sdata2 (58 B): DrawObjectives as an ordinary function explains 56.0; an unsigned conversion after it belongs to an unknown function.
    Final: a helper for it was declined 2026-12-16 (invented content).
  - bullet.cpp .sdata2 (16 B): we compile a 1.0f between the others, from ISceneNode's inline direction getters, which the original lacks.
  - animskinned.cpp .sdata2 (8 B): a dropped helper cleared a vector; BindSkeleton and UpdateAnimation both fit as its user.
    Final: declined 2026-12-16 (invented content).
  - path.c (49), AISplinePath.cpp (68), AIObject.cpp (328): an invented function each, declined 2026-12-16. matrix.cpp (72): agent dA.
