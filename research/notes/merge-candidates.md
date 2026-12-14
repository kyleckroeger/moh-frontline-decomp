# Merge candidates and what blocks each unmatched function (mI survey, 2026-12-07)

Research only: nothing here is landed. Written by agent mI (loop11) after the player.cpp merge (d78e63a7, 95.981%).
Scripts: scratch/loop11/mI/survey.py (file spans from build/audit/file_map.json, units by owned function),
gaps.py (every uncovered .text function), difl.py (today's draft diff lines; output in drafts_now.txt).

## Ranking: whole-file merges that could land code

Every byte of .text that no unit owns is one of the 37 non-landed rows of research/plans/matching_queue.tsv
(56,680 B). There are no other gap functions. So a merge lands code only where the merge itself is what keeps a row
out. Unless the row is listed below as needing the merge, merging a file changes none of its unmatched rows:

- mE: the drafts call only global functions (no inline helper out of line), and their scores don't move under any
  inline mode or budget.
- The diffs left today are inside each function: colours, pre-RA order, frame slots, kept copies.
- None of the diffs looked at is a pool base register (the one cross-function codegen effect known, mG's
  .rodata-only function swapping a later function's bases).

| Rank | File | Code units in the span | Unmatched rows (B, score today) | Code a merge can land | What else the merge needs |
| ---: | --- | ---: | --- | ---: | --- |
| 1 | compartment.cpp (0x80073ac0-0x8007761c, 15,196 B) | 24 (+ `compartment`, which places the sinit, .data, .bss) | none: 4 `__sinit_compartment_cpp` LANDED 12-07 (loop11 mK, 649d6cca, unit `compartment`, head code as file duplicates, (ch)); 60 CCompartment::DrawNode LANDED 12-07 (loop13 mX2, unit compartment_draw) | 0 (consolidation only: 25 units -> 1, decision (eq)) | Tried 12-07 (loop13 mX3), NOT exact, research/notes/compartment-merge.md: the head bodies port onto the shared headers and all 67 functions compile exact one at a time, but (1) the image calls fast_vec<CLight*>'s members (incl. the destructor) out of line in DrawNode while HandleExplosion inlines fast_vec<int>/<const CDBTri*>'s destructors: no DwiContainers.h spelling found gives both; (2) the end-of-TU instance order (offsetPtr<ShapeFile> first, fast_vec<CLight*> ctor..size before the offsetPtrs, reserve/dtor after) is not reproduced. Not reached: .data order with the real head, .sbss statics, config. Earlier conditions still apply: (ca) zero-filled weak duplicates (landed, a11e377a); (cb) IVolume::Create inline in the TU; (bs) bin key functions in the TU. |
| 2 | particlesystem.cpp (0x8007d394-0x8008144c, 16,568 B) | 22 | none (27 UpdateBoundingBox landed 12-07, unit particlesystem_visible; 86 RenderSystem landed 12-13, unit particlesystem_render) | 0 | Every row is matched; the fragments still hold separate views of the same file. |
| 3 | bsbifunc.cpp (0x8001e0f8-0x80034d2c, 93,236 B) | 67 (mG counted 86 incl. data) | 51 DisplayHint (400, 6); 89 BIFunc_PlayerScreenFlash (388, LANDED 12-13 into bsbifunc_death); 90 DoTargetCheck (540, LANDED 12-12 into bsbifunc_targetsearch) | 0 (every row is blocked in-function) | Run C (20 units incl. `__sinit`) is staged in scratch/loop11/mG/merge.patch. It waits on research/data/bif_crc_array.cpp line 8 (maintainer) and now on tA's placed pool runs (br, a11e377a). Runs A/B are split by rows 90 and 89. The merge is consolidation and port value, not code. |
| 4 | objcreate.cpp (0x8003bf70-0x80040c6c) | 16 | none (18 and 76 LANDED 12-13, loop15 mAN) | 0 | Done. |
| 5 | AIFilter.cpp (0x8005a410-0x8005de58) | 21 | none: 29 GetClosestWaypointByType LANDED 12-12 (loop14 mAI, unit AIFilter_visit); 22 ChooseCoverPointByType LANDED 12-07 (loop13 mV2, unit AIFilter_runaway) | 0 | Both rows landed. |
| 6 | anim_callback.cpp (0x8005de58-0x800609a0) | 5 | none (37 LANDED 12-13, loop15 mAR, unit anim_callback_init; 59 LANDED 12-07, loop13 mAE, unit anim_callback_aim) | 0 | - | LANDED 2026-12-14 into unit cdbobject_line. |
| 7 | path.c (0x8010acd4-0x80110160) | 11 | none (rows 28 and 30 landed 12-13, loop15 mAJ) | 0 | Every function is matched; the fragments still hold separate views of the same structs. |
| 8 | dmcluster.cpp (0x800f4e98-0x800f5860) | 2 | 46 LANDED 12-13 (loop15 mAL, dmcluster_init); 74 DMClusterSkelTraverseHeirarchy (604, 6, NOCOMPILE at HEAD) | 0 | dmcluster_init now starts at the file's first function. |

Single-row files: the merge is never the blocker, and most of them are already one or two units:

| File | Units | Row (B, score today) |
| --- | ---: | --- |
| cdbgeom.cpp | 9 | 32 (3,856, 0: LANDED 12-13 into cdbgeom_volbox_line) |
| cdbobject.cpp | 13 | 6 (2,696, 1, NOCOMPILE at HEAD) |
| box.cpp | 13 | 45 (2,308, 86) |
| UserInterface.cpp | 14 | none (92 LANDED 12-13, loop15 mAT) |
| capsule.cpp | 6 | 66 (2,092, 194) |
| PathNodeList.cpp | 5 | none (79 LANDED 12-13, loop15 mAQ) |
| skelblend.cpp | 1 | 65 (1,820, 0: LANDED 12-13 into skelblend) |
| animtran.cpp | 1 | none (31 LANDED 12-13, loop15 mAS) |
| salloc.c | 0 | 75 LANDED 12-13 (loop15 mAL): salloc is a whole-file unit. |
| dmmorph.cpp | 2 | 84 (1,260, 2) |
| debug_prof.cpp | 3 | 77 (980, 0: LANDED 12-07 into debug_prof) |
| ShellMenu.cpp | 39 | 73 (860, 16) |
| scene.cpp | 31 | 82 (800, 176 today with length -9, 185 in the queue) |
| aramalloc.cpp | 0 | 26 LANDED 12-13 (loop15 mAP): aramalloc is a whole-file unit. |
| swvideodisplaylist.cpp | 2 | 44 (620, 6) |
| SND supxalf (no file record) | - | 5 (508, 1) |
| font.cpp | 5 | 67 LANDED 12-13 (loop15 mAS) into font_centeredf |
| matrix.cpp | 7 | none (23 LANDED 12-13, loop15 mAQ) |
| quaternion.cpp | 2 | 41 (164, 26, NOCOMPILE at HEAD) |
| bsfile.cpp | 1 | 85 (3,768, 209; 187 interim) |

## Tools feature that would have opened rank 1 without row 60 (obsolete)

Not needed any more: row 4 landed with the head code as file duplicates (mK, 12-07) and row 60 is matched (mX2, 12-07).
A unit that compiles a function it doesn't place was never built.

## Every unmatched row by blocker

Kinds:

- **C**: codegen inside the function (allocator colouring, pre-RA scheduling, IR propagation, frame layout). No
  merge, header or tool reaches it.
- **R**: exact or near only with a declined form, or waiting on a ruling.
- **S**: structure not reconstructed.
- **M**: needs a whole-file merge.
- **T**: needs a tool feature.
- **H**: needs a header.

NOCOMPILE means the draft stopped compiling after the Q17 (B)/U4 header changes. It is being re-spelled by dR under
(cd).

| Row | Function | Bytes | File | Today | Kind | Blocker |
| ---: | --- | ---: | --- | ---: | --- | --- |
| 4 | `__sinit_compartment_cpp` | 1,128 | compartment.cpp | 0 | - | LANDED 12-07 (loop11 mK, 649d6cca) in unit `compartment`. The whole-file merge (rank 1) is consolidation only; tried 12-07 by mX3, not exact (research/notes/compartment-merge.md). |
| 5 | SFILTER_unpackxalf | 508 | SND supxalf | 1 | R | Dead 8-byte stack object at r1+32. Padding arrays are declined. |
| 6 | TestCDBBranchNodeCollision\<CLine3\> | 2,696 | cdbobject.cpp | 0 | - | LANDED 2026-12-14 into unit cdbobject_line. |
| 18 | CreateDestructable | 2,028 | objcreate.cpp | 0 | - | LANDED 12-13 (loop15 mAN) into unit objcreate_createplayer. |
| 22 | ChooseCoverPointByType | 1,632 | AIFilter.cpp | 0 | C | LANDED 12-07 (loop13 mV2) into unit AIFilter_runaway. |
| 23 | CMatrix::Rotate | 376 | matrix.cpp | 0 | - | LANDED 12-13 (loop15 mAQ) into unit matrix_rotate, with its own BuildRot copy (ruling 12-05). |
| 26 | ARAM_alloc_node | 712 | aramalloc.cpp | 0 | - | LANDED 12-13 (loop15 mAP) into unit aramalloc. |
| 27 | CParticleSystem::UpdateBoundingBox | 2,948 | particlesystem.cpp | 47 / NOCOMPILE | C, then M | Degree/graph change (beam 97/99), then the file merge with 86. |
| 28 | PATHI_seeknextnode | 908 | path.c | 0 | - | LANDED 12-13 (loop15 mAJ) into unit path_restore. |
| 29 | GetClosestWaypointByType | 784 | AIFilter.cpp | 0 | LANDED | LANDED 12-12 (loop14 mAI, unit AIFilter_visit). |
| 30 | PATHI_eventstart | 2,296 | path.c | 0 | - | LANDED 12-13 (loop15 mAJ) into unit path_restore. |
| 31 | _AnimTranDoTransition | 1,740 | animtran.cpp | 0 | - | LANDED 12-13 (loop15 mAS) into unit animtran_quickscan. |
| 32 | CCDBVolBox::TestCollision(CTriangle) | 3,856 | cdbgeom.cpp | 0 | - | LANDED 12-13 (loop15 mAO) into unit cdbgeom_volbox_line. |
| 37 | CAnimCallbacks::death_cb | 1,064 | anim_callback.cpp | 0 | - | LANDED 12-13 (loop15 mAR) into unit anim_callback_init. |
| 41 | CQuaternion::Multiply | 164 | quaternion.cpp | 0 | - | LANDED 12-12 (loop14 mAH) into unit quaternion. |
| 44 | YUV_WriteRow | 620 | swvideodisplaylist.cpp | 0 | C | LANDED 12-07 (loop13 mR2) into unit swvideodisplaylist. |
| 45 | CVolBox::TestCollision(CVolCapsule) | 2,308 | box.cpp | 86 | C | Scheduling plus the operand-rank/projection forms. |
| 46 | _matrix_rot_yzx | 1,016 | dmcluster.cpp | 0 | - | LANDED 12-13 (loop15 mAL) into unit dmcluster_init. |
| 51 | DisplayHint | 400 | bsbifunc.cpp | 6 | C | `texts` kept as a real copy (`mr r31,r30`). |
| 59 | CAnimCallbacks::aim_cb | 2,264 | anim_callback.cpp | 0 LANDED 12-07 (mAE) | C | landed as unit anim_callback_aim. |
| 60 | CCompartment::DrawNode | 1,704 | compartment.cpp | 0 | C | LANDED 12-07 (loop13 mX2) into unit compartment_draw. No longer gates row 4. |
| 65 | _unpack_skel_frame | 1,820 | skelblend.cpp | 0 | - | LANDED 12-13 (loop15 mAK) into unit skelblend. |
| 66 | FindIntersection(CLine3, CVolCapsule) | 2,092 | capsule.cpp | 0 | C | LANDED 12-07 (loop13 mS2) into unit capsule_plane. |
| 67 | CFont::DrawTextCentered | 416 | font.cpp | 0 | - | LANDED 12-13 (loop15 mAS) into unit font_centeredf. |
| 73 | CShellMenu::ResetShell | 860 | ShellMenu.cpp | 0 | - | LANDED 2026-12-14 into unit ShellMenu_dtor. |
| 74 | DMClusterSkelTraverseHeirarchy | 604 | dmcluster.cpp | 6 (0 pending) / NOCOMPILE | C | 0 form held for a ruling (dmcluster-hier-row74.md). |
| 75 | SNDVOICEI_alloc | 1,700 | salloc.c | 0 | - | LANDED 12-13 (loop15 mAL) into unit salloc. |
| 76 | CreateDumpObject | 1,640 | objcreate.cpp | 0 | - | LANDED 12-13 (loop15 mAN) into unit objcreate_dump. |
| 77 | PROFILE_UPDATE | 980 | debug_prof.cpp | 0 | C | LANDED 12-07 (loop13 mAC) into unit debug_prof. |
| 79 | CPathNodeList ctor | 1,916 | PathNodeList.cpp | 0 | - | LANDED 12-13 (loop15 mAQ) into unit PathNodeList_closest. |
| 82 | CScene::SweepAllExtents | 800 | scene.cpp | 185 | C | Profiling timers. A 0 form (one-pass timer loops) is in research/drafts/pending and waits for a ruling. |
| 84 | DMMorphBlendDisplayLists | 1,260 | dmmorph.cpp | 2 | S | Non-CTR counted loop with `cmplw j,count; blt`; exact form waits for a ruling (u64 cast). |
| 85 | BSFileReadClass | 3,768 | bsfile.cpp | 209 | C | `count` as a memory object (inline-region slot). |
| 86 | CParticleSystem::RenderSystem | 4,532 | particlesystem.cpp | 0 | - | LANDED 12-13 (loop15 mAM), unit particlesystem_render. |
| 89 | BIFunc_PlayerScreenFlash | 388 | bsbifunc.cpp | 0 | - | LANDED 12-13 (loop15 mAQ) into unit bsbifunc_death, no by-value operator=. |
| 90 | DoTargetCheck | 540 | bsbifunc.cpp | 0 | - | LANDED 2026-12-12 (loop14 mAI2) into bsbifunc_targetsearch; runs A and B are now adjacent (no gap at 0x8001e59c). |
| 92 | UserInterface::DrawFragCount | 2,212 | UserInterface.cpp | 0 | - | LANDED 12-13 (loop15 mAT) into unit UserInterface_score. |

Totals:

| Kind | Rows | Bytes |
| --- | --- | ---: |
| M as the primary blocker | 4 | 1,128 |
| C/S, with a merge after them | 27, 86 | 7,480 |
| R | 5, 23, 67, 89, 90 | 2,228 |
| C/S | all the rest | 45,844 |

No row needs a header (H) or a tool feature (T) as its primary blocker. The one tools lever is the unplaced-function
unit for row 4.

Scoring note: score.real normalises relocated `lis`/`addi` immediates, but not a relocated `lfs fN,0(rX)`. Rows 67 and
92 each carry one line that would vanish in a linked unit.
