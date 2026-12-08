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
| 1 | compartment.cpp (0x80073ac0-0x8007761c, 15,196 B) | 24 | 4 `__sinit_compartment_cpp` (1,128, compiles exact in mF2's tail TU apart from four .data immediates); 60 CCompartment::DrawNode (1,704, LANDED 12-07 in compartment_draw, loop13 mX2) | 1,128 (row 4; row 60 is placed already) | The merge itself (row 60 no longer gates it; the tools feature below is not needed for it any more). (ca) zero-filled weak duplicates (landed by tA, a11e377a). (cb) IVolume's key function changed so that compartment.cpp emits IVolume's table (verify every IVolume.h includer). (bs) CCPTMatBin key function as a file duplicate. Deferred `.data` order (matching-rules "Deferred mode's .data order is codegen order"). The file's bss/init records ((bx)-style permission). The weak fast_vec<CLight*> copies come from head code, so they are only right in the whole file. |
| 2 | particlesystem.cpp (0x8007d394-0x8008144c, 16,568 B) | 21 | 86 CParticleSystem::RenderSystem (4,532, 543); 27 UpdateBoundingBox (2,948, 47, draft NOCOMPILE at HEAD) | 0 until both rows match; then 7,480 | known-unmatched.md: 86 lands only with the whole file (together with 27). Both are blocked inside the function: 86 by the 100-pcode pre-RA block split plus loop allocation, 27 by the degree/graph (beam 97/99). The merge comes after the codegen work, not before. |
| 3 | bsbifunc.cpp (0x8001e0f8-0x80034d2c, 93,236 B) | 67 (mG counted 86 incl. data) | 51 DisplayHint (400, 6); 89 BIFunc_PlayerScreenFlash (388, 39, decision); 90 DoTargetCheck (540, 2 in the queue, draft NOCOMPILE at HEAD, decision) | 0 (every row is blocked in-function) | Run C (20 units incl. `__sinit`) is staged in scratch/loop11/mG/merge.patch. It waits on research/data/bif_crc_array.cpp line 8 (maintainer) and now on tA's placed pool runs (br, a11e377a). Runs A/B are split by rows 90 and 89. The merge is consolidation and port value, not code. |
| 4 | objcreate.cpp (0x8003bf70-0x80040c6c) | 16 | 18 CreateDestructable (2,028, 2, NOCOMPILE at HEAD); 76 CreateDumpObject (1,640, 30) | 0 | Both are colouring/stale-degree. A merge would only give them the shared views. |
| 5 | AIFilter.cpp (0x8005a410-0x8005de58) | 21 | 29 GetClosestWaypointByType (784, 16); 22 ChooseCoverPointByType LANDED 12-07 (loop13 mV2, unit AIFilter_runaway) | 0 | Temp creation order / parameter rank. |
| 6 | anim_callback.cpp (0x8005de58-0x800609a0) | 4 | 59 aim_cb (2,264, 2 in the queue); 37 death_cb (1,064, 5); both drafts NOCOMPILE at HEAD | 0 | Pre-RA preheader order (37) and the addi IV pair (59). |
| 7 | path.c (0x8010acd4-0x80110160) | 11 | 30 PATHI_eventstart (2,296, 160); 28 PATHI_seeknextnode (908, 63 today, 73 in the queue) | 0 | GPR permutation (STUCK) and CSE temps. getnode as `#define` is accepted (ruling 1). |
| 8 | dmcluster.cpp (0x800f4e98-0x800f5860) | 2 | 46 _matrix_rot_yzx (1,016, 109); 74 DMClusterSkelTraverseHeirarchy (604, 6, NOCOMPILE at HEAD) | 0 | 46 is the file's first function, before both units. |

Single-row files: the merge is never the blocker, and most of them are already one or two units:

| File | Units | Row (B, score today) |
| --- | ---: | --- |
| cdbgeom.cpp | 9 | 32 (3,856, 445, NOCOMPILE after CCDBVolBox.h) |
| cdbobject.cpp | 13 | 6 (2,696, 1, NOCOMPILE at HEAD) |
| box.cpp | 13 | 45 (2,308, 86) |
| UserInterface.cpp | 14 | 92 (2,212, 25) |
| capsule.cpp | 6 | 66 (2,092, 194) |
| PathNodeList.cpp | 5 | 79 (1,916, 52) |
| skelblend.cpp | 1 | 65 (1,820, 154) |
| animtran.cpp | 1 | 31 (1,740, 185) |
| salloc.c | 1 | 75 (1,700, 44) |
| dmmorph.cpp | 2 | 84 (1,260, 222) |
| debug_prof.cpp | 3 | 77 (980, 0: LANDED 12-07 into debug_prof) |
| ShellMenu.cpp | 39 | 73 (860, 16) |
| scene.cpp | 31 | 82 (800, 176 today with length -9, 185 in the queue) |
| aramalloc.cpp | 2 | 26 (712, 25) |
| swvideodisplaylist.cpp | 2 | 44 (620, 6) |
| SND supxalf (no file record) | - | 5 (508, 1) |
| font.cpp | 5 | 67 (416, 8 = 7 + one unrelocated `lfs 0(r4)` line) |
| matrix.cpp | 7 | 23 (376, 21, NOCOMPILE at HEAD) |
| quaternion.cpp | 2 | 41 (164, 26, NOCOMPILE at HEAD) |
| bsfile.cpp | 1 | 85 (3,768, 209; 187 interim) |

## Tools feature that would open rank 1 without row 60: a unit with an unplaced function

A whole-file unit has to be byte-exact today, so compartment.cpp can't be merged while DrawNode is off. If project_build
let a unit compile a function that it doesn't place (its original bytes stay in the image as unmatched, the rest
of the unit placed around it), then:

- the whole-file compile would give the sinit its context (table requests from head code, the .data order, the weak
  fast_vec copies);
- row 4's 1,128 B could land with DrawNode's draft in the file.

Conditions: the draft must compile to the original length (it was 1,704 B before the header drift, so recheck when dR
has re-spelled it). Every relocation into the unplaced function must still resolve to the original address.

This is a policy question (a unit with a known-wrong function inside it), so nothing was tried.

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
| 4 | `__sinit_compartment_cpp` | 1,128 | compartment.cpp | - | M (T) | Whole-file merge (rank 1). Row 60 matched (12-07); the merge itself is left. |
| 5 | SFILTER_unpackxalf | 508 | SND supxalf | 1 | R | Dead 8-byte stack object at r1+32. Padding arrays are declined. |
| 6 | TestCDBBranchNodeCollision\<CLine3\> | 2,696 | cdbobject.cpp | 1 / NOCOMPILE | C | Pre-RA pick order in `__construct_array`'s argument block. |
| 18 | CreateDestructable | 2,028 | objcreate.cpp | 2 / NOCOMPILE | C | Placement-new knot: `cmplwi; mr` vs `mr.`. |
| 22 | ChooseCoverPointByType | 1,632 | AIFilter.cpp | 0 | C | LANDED 12-07 (loop13 mV2) into unit AIFilter_runaway. |
| 23 | CMatrix::Rotate | 376 | matrix.cpp | 21 / NOCOMPILE | R, C | FPR order inside the one landed BuildRot body. A second body is declined. |
| 26 | ARAM_alloc_node | 712 | aramalloc.cpp | 25 | C | Stale degree from a coalesced copy. |
| 27 | CParticleSystem::UpdateBoundingBox | 2,948 | particlesystem.cpp | 47 / NOCOMPILE | C, then M | Degree/graph change (beam 97/99), then the file merge with 86. |
| 28 | PATHI_seeknextnode | 908 | path.c | 63 | C | CSE temps / lhax placement. |
| 29 | GetClosestWaypointByType | 784 | AIFilter.cpp | 16 | C | Parameter rank. |
| 30 | PATHI_eventstart | 2,296 | path.c | 160 | C | GPR permutation with spill sweeps (STUCK). |
| 31 | _AnimTranDoTransition | 1,740 | animtran.cpp | 185 | C | GPR colouring. |
| 32 | CCDBVolBox::TestCollision(CTriangle) | 3,856 | cdbgeom.cpp | 445 / NOCOMPILE | S, C | FPR web splitting. |
| 37 | CAnimCallbacks::death_cb | 1,064 | anim_callback.cpp | 5 / NOCOMPILE | C | Pre-RA order in two filter-loop preheaders. |
| 41 | CQuaternion::Multiply | 164 | quaternion.cpp | 26 / NOCOMPILE | C | Pre-RA order (nmap STUCK). |
| 44 | YUV_WriteRow | 620 | swvideodisplaylist.cpp | 0 | C | LANDED 12-07 (loop13 mR2) into unit swvideodisplaylist. |
| 45 | CVolBox::TestCollision(CVolCapsule) | 2,308 | box.cpp | 86 | C | Scheduling plus the operand-rank/projection forms. |
| 46 | _matrix_rot_yzx | 1,016 | dmcluster.cpp | 109 | C | Temp creation order and a propagated value. |
| 51 | DisplayHint | 400 | bsbifunc.cpp | 6 | C | `texts` kept as a real copy (`mr r31,r30`). |
| 59 | CAnimCallbacks::aim_cb | 2,264 | anim_callback.cpp | 2 / NOCOMPILE | C | addi IV pair (preheader scheduled pre-RA). |
| 60 | CCompartment::DrawNode | 1,704 | compartment.cpp | 0 | C | LANDED 12-07 (loop13 mX2) into unit compartment_draw. No longer gates row 4. |
| 65 | _unpack_skel_frame | 1,820 | skelblend.cpp | 154 | S | Header endian-swap block (statement order, one lwz/stw, r14/r15). |
| 66 | FindIntersection(CLine3, CVolCapsule) | 2,092 | capsule.cpp | 0 | C | LANDED 12-07 (loop13 mS2) into unit capsule_plane. |
| 67 | CFont::DrawTextCentered | 416 | font.cpp | 8 | R | Exact only with a second DrawText body (decision row). |
| 73 | CShellMenu::ResetShell | 860 | ShellMenu.cpp | 16 | C | Switch value vreg created before the flag clears. |
| 74 | DMClusterSkelTraverseHeirarchy | 604 | dmcluster.cpp | 6 / NOCOMPILE | C | Pre-RA order of the bounds init block. |
| 75 | SNDVOICEI_alloc | 1,700 | salloc.c | 44 | C | Volatile/callee split of the two passes. |
| 76 | CreateDumpObject | 1,640 | objcreate.cpp | 30 | C | Colouring (stale degree). |
| 77 | PROFILE_UPDATE | 980 | debug_prof.cpp | 0 | C | LANDED 12-07 (loop13 mAC) into unit debug_prof. |
| 79 | CPathNodeList ctor | 1,916 | PathNodeList.cpp | 52 | C | The same 6 mismatching nodes since loop4. |
| 82 | CScene::SweepAllExtents | 800 | scene.cpp | 176 | C | Profiling timers (what the IR dead-code pass keeps). |
| 84 | DMMorphBlendDisplayLists | 1,260 | dmmorph.cpp | 222 | S | Two structural issues; non-CTR counted loop. |
| 85 | BSFileReadClass | 3,768 | bsfile.cpp | 209 | C | `count` as a memory object (inline-region slot). |
| 86 | CParticleSystem::RenderSystem | 4,532 | particlesystem.cpp | 543 | C, then M | 100-pcode block split and loop allocation. Lands with the whole file. |
| 89 | BIFunc_PlayerScreenFlash | 388 | bsbifunc.cpp | 39 | R, C | By-value CColor argument blocks (built right to left). Decision row. |
| 90 | DoTargetCheck | 540 | bsbifunc.cpp | 2 / NOCOMPILE | R | Needs the ctor-cast/declined Copy form. Decision row. |
| 92 | UserInterface::DrawFragCount | 2,212 | UserInterface.cpp | 25 | C | `&g_viewport` in a long-lived pointer local (user-local band). 24 + one unrelocated line. |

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
