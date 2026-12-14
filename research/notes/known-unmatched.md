# Known unmatched functions (2026-12-05)

This lists every queue row still open after the tier A run (95.64%, 1,352,840 / 1,414,572). It covers:

- tier C;
- the parked tier A rows;
- the decision rows;
- `__sinit_compartment_cpp`;
- InitMultiplayer.

That is 30 rows and 46,204 B. The 14 tier B rows (27, 28, 29, 40, 41, 43, 44, 59, 60, 62, 63, 75, 77, 79) are being worked in the 2026-12-05 tier B pass (research/plans/tierBC-agents.md), so they are not listed here.

The point of this list is to avoid broad sweeps. A row is reopened only when one of these happens:

- a new compiler finding reaches its mechanism;
- the maintainer changes a ruling;
- the merge it waits for is done.

Entries are grouped by the mechanism that blocks them. The table at the end maps each finding to every row it could reach.

## How to read an entry

**Score** is `research/tools/score_draft.py`'s real line count, with blind in parentheses where the queue has it.

Scores marked "(rescored 12-05)" were confirmed on 2026-12-05 with `scratch/loop9/cL/rescore.py`. That script is score_draft.py applied to any file, using the index row's settings.

Where a scratch draft scores lower than the file in `research/drafts/`, both are given. None was copied back, because this pass was documentation only. They are listed under "Unharvested drafts" at the end.

Sources are the most useful notes. Every row also has its queue note in `research/plans/matching_queue.tsv`.

---

## A. Blocked by a declined form or an open ruling

These rows are code-exact or nearly so with a form the maintainer declined, or they wait on an open tier A question. A ruling reopens them. No compiler finding is needed.

### 67 CFont::DrawTextCentered (font.cpp, 416 B)
- **LANDED 2026-12-13 (loop15 mAS)** into unit font_centeredf with the one shared DrawText body: research/notes/drawtextcentered-row67.md. The text below is history.
- **Score:** 8 (blind 1), research/drafts/DrawTextCentered.8007cdb0.cpp (rescored 12-05). Other forms:
  - 0: research/drafts/pending/DrawTextCentered.DTC_BEST0.cpp, which uses the declined form.
  - 9: the shared DrawText body, scratch/loop7/dD/dtc_best.cpp.
- **Why:** The only exact form gives the inlined DrawText a body that declares scaleY before scaleX. The out-of-line DrawText and the landed DrawTextCenteredF need scaleX first: they go 0 -> 4 and 1 -> 5 with the other order.
  - That makes two bodies of one inline, which is declined and was kept declined on 2026-11-30.
  - With one shared body, nmap is STUCK: viewWidth needs f30, which a neighbour holds. All 60 declaration orders score 9.
- **Reopens on:**
  - a reversal of that ruling; or
  - a single DrawText body that keeps all three users exact.
- **Sources:** scratch/loop7/dD/notes.md.

### 89 BIFunc_PlayerScreenFlash (bsbifunc.cpp, 388 B)
- **LANDED 2026-12-13 (loop15 mAQ)** into unit bsbifunc_death, without the declined form; research/notes/screenflash-row89.md. The text below is history.
- **Score:** 39 (blind 24), research/drafts/BIFunc_PlayerScreenFlash.80030658.cpp. The declined by-value `operator=` form reaches 34 (loop3 slots1). It is not exact even then.
- **Why:** The diff is the stack slots of the two by-value CColor argument blocks.
  - The original builds the `from` block first (c@16, copy@20), then `to` (c@8, copy@12).
  - MWCC lays out by-value argument blocks first-argument-highest but evaluates them right to left. So one `Set(to, from)` call cannot give both the layout and the build order.
  - Two statements give the slots but break the load schedule (83).
- **Reopens on:** an accepted form that builds the first by-value argument block first, for example a two-step construction that keeps one call. The ruling alone is not enough (34).
- **Sources:** scratch/loop7/dD/notes.md, scratch/loop3/slots1/notes.md.

### 90 DoTargetCheck (bsbifunc.cpp, 540 B)
- **LANDED 2026-12-12 (loop14 mAI2)** into unit bsbifunc_targetsearch; how it closed: research/notes/dotargetcheck-row90.md
  (single-use out-reference inline writing the dead copy through a float pointer). The text below is history.
- **Score:** 2 (12-06 mC; was 96), research/drafts/DoTargetCheck.8001e59c.cpp: a reference bound to a temporary
  (`const CAIFilterRealPosition& targetPosition = CAIFilterRealPosition(otherPosition);`, landed mem-init ctor) read
  for dx/dy keeps the temporary's stores; the 2 lines are those reads (original reads otherPosition). Pending forms:
  - **0 (rescored 12-05):** research/drafts/pending/DoTargetCheck.DISC0_ctorcast.cpp. A CVector3 constructor writes through a cast of `this`. Ruled 12-05: acceptable only if one body serves every user; re-checked 12-05, it makes the landed AIFilter_queries lose, so not landable.
  - 2: research/drafts/pending/DoTargetCheck.copy_bool.cpp, which uses the declined identity `Copy()`.
- **Why:** In case 1 the original keeps two dead stack copies of the other node's position (slots 40/44).
  - CW 1.3.2 keeps stores to an unread temporary only if source reads it, or if its constructor writes through a cast of `this`.
  - Unused locals, discarded results and unread references are all dropped.
- **Reopens on:**
  - a ruling on the ctor-cast form (0 lines; it was never put to the maintainer as such, see the questions); or
  - a natural reader of the copy. Untried: the accepted CAnimMorph::Draw `Assign` body `CVector3 t = s; d = t;`.
- **Sources:** scratch/loop7/dD/notes.md, scratch/loop3/slots1/notes.md, research/plans/three-day-loop.md (question 11).

### 76 CreateDumpObject (objcreate.cpp, 1,640 B)
- LANDED 12-13 (loop15 mAN) into unit objcreate_dump, without the nested placement new; research/notes/createdumpobject-row76.md.

### 50 CPartBin::Link (own file at 0x800f5930, 1,492 B)
- **Score:** 4 (blind 4), research/drafts/CPartBin_Link.800f5930.cpp. The old 0-forms used the declined explicit-temporary chain. On today's shared CVector3.h they score 183/185.
- **Why:** The diff is the stack-slot order of three copies of `m_lightPos[i]`.
  - The original stores them to 72, 56 and 88. That needs the read copy created first, the first-written copy second, and W2 = W1 third.
  - Every non-chain form creates the first-written copy last.
  - RVO or by-value returns collapse it to two copies.
- **Reopens on:**
  - tier A question 2 (still open): an acceptable form for a three-copy chain whose first copy is created before the copy it feeds; or
  - a natural form with that creation order.
- **Sources:** scratch/loop8/tC/notes.md, scratch/loop4/near/notes.md.

### 71 CStaticMesh::DrawNode (staticmesh.cpp, 800 B)
- **LANDED 2026-12-06 (rA2):** in staticmesh_mshnode_copy.cpp with the dead initialiser (ruling 4, research/plans/port-first.md).
- **Update 12-05 (tF):** the draft is now code-exact (1 = the blind reloc line) with the accepted in-place helper and a dead initialiser on f1; it waits on the dead-initialiser question (research/plans/tierBC-agents.md). Mechanism: late split webs are numbered in first-definition order (research/notes/matching-rules.md, Tier B run).
- **Score:** 5 (blind 1), research/drafts/DrawNode.800f2090.cpp. Other states at 5 are in scratch/loop6/nb (c010.cpp, x/P_W2.cpp, dn.cpp).
- **Why:** Only the FPR temp creation index differs: all 57 nodes are in sweep 1 and none is near K.
  - ixfit/fitF get 46 of 48 colours right. The fix needs node 45 (the v2.z load) numbered between 62 (dot1's fmadds) and 63, or 62 below 45.
  - The original's `fabs f6,f6` shows that dot1 and |dot1| share one vreg.
  - A two-definition local fixes that pair but splits the second definition into a new web.
- **Reopens on:**
  - tier A question 3 (still open): a helper that applies fabs in place to one double; or
  - a form that keeps dot1 and |dot1| in one vreg without a web split.
- **Sources:** scratch/loop8/tC/notes.md, scratch/loop6/nb/notes.md, scratch/loop5/fitA/notes.md.

### 23 CMatrix::Rotate (matrix.cpp, 376 B)
- **LANDED 2026-12-13 (loop15 mAQ)** into unit matrix_rotate; how it closed: research/notes/rotate-row23.md. The text below is history.
- **Score:** 21, research/drafts/Rotate.800904e8.cpp (rescored 12-05). That score uses a respelled BuildRot body; with the landed body it is 24.
  - The notes conflict on whether the respelled body still compiles matrix_translate's out-of-line BuildRot exactly. The draft header says yes; loop4/regB says MulV breaks.
- **Why:** The FPR colour order inside the inlined BuildRot.
  - `s`, `ty` and `sz` must colour before the 1.0 constant, axis.x and txx.
  - Those three are codegen temps, and codegen temps are always numbered above every IR '@' temp. PERM sim (loop4/tr4) and cons.py (loop8/tA) prove this.
  - axis.x is a temp because it is offset 0 of the inline's by-value parameter copy.
- **Reopens on:**
  - tier A question 1 (still open): may Rotate use a per-function BuildRot rewrite?; plus
  - a shape where 1.0, axis.x or txx are not codegen temps.
- **Sources:** scratch/loop8/tA/notes.md, scratch/loop4/tr4/notes.md.

### 26 ARAM_alloc_node (aramalloc.cpp, 712 B)
- **LANDED 2026-12-13 (loop15 mAP)** into unit aramalloc; how it closed: research/notes/aramalloc-node-row26.md. The text below is history.
- **Score:** 25 in the queue, but that draft (research/drafts/ARAM_alloc_node.801503b4.cpp) breaks the landed ARAM_NEW_pool's BListPop/append bodies, which is the declined two-bodies family. The consistent baseline is **56** (scratch/loop4/regrules/ar/cons.cpp).
- **Why:**
  1. First the inline bodies: no pop/append spelling suits both functions. A 7x10 grid was tried.
  2. Then allocator push order. The original pops pool > size > manager in sweep 2, with &sentinel in sweep 1. In ours the hoisted &sentinel temp pops first, at degree 29 = K.
- **Reopens on:**
  - a list-helper body that keeps ARAM_NEW_pool exact and helps alloc_node (allowed by the 2026-11-24 respell ruling); then
  - the sentinel/pool rank.
- **12-07 (loop13 mX2):** gmove (exact GPR replay of an nmap DUMP) on the 56: index moves alone reach 37/39 hits;
  pool and the hoisted &sentinel stay wrong (no pair of moves fixes them), so it needs a degree change, not a
  creation order. A named sentinel pointer, outer sentinel locals and self-assigned parameters are inert.
- **Sources:** scratch/loop4/regrules/notes.md, scratch/loop8/tB/notes.md, scratch/loop13/mX2/notes.md.

## B. A value the original keeps that CW propagates or deletes before the backend

In each of these the original keeps a variable, copy or instruction that our source loses to IR const/copy propagation, codegen aliasing or IR dead-code elimination. One finding of the form "this construct survives propagation into codegen" could reach several rows.

### 73 CShellMenu::ResetShell (ShellMenu.cpp, 860 B)
- **LANDED 2026-12-14** into unit ShellMenu_dtor; research/notes/resetshell-row73.md. The text below is history.
- **2026-12-13 (loop15 mAP): code-exact form found, not landed; waits for a ruling.** research/notes/resetshell-row73.md. The finding does not reach 92.
- **Score:** 16, research/drafts/ResetShell.800e7a7c.cpp (rescored 12-05; the queue says 18). Of those 16, 8 are SDA string relocations. The real code diff is one r3/r4 swap.
- **Why:** The switch value 1 (vreg 91) must be created before the flag-clears' `li 0` (vreg 87).
  - The inliner substitutes the constant 1 into the IR before propagation, so no variable exists.
  - Every holder is propagated: `int t = 1`, struct-field wrapper, `t += 0`, array, comma forms.
- **Reopens on:** a construct that keeps a constant-initialised local alive into codegen. That is the same finding as for 92.
- **Sources:** scratch/loop8/tD/notes.md, scratch/loop6/nb/notes.md, scratch/loop5/fitA/notes.md.

### 92 UserInterface::DrawFragCount (multiplayer HUD, 2,212 B)
- **LANDED 2026-12-13 (loop15 mAT)** into unit UserInterface_score: research/notes/drawfragcount-row92.md. The text below is history.
- **2026-12-13 (loop15 mAP): 23.** Two nodes left, both codegen temps that need a user-band number: `&g_viewport` (between scoreWidth and k1) and the first name loop's int-to-float constant (after `vr`, before `L`). Degree changes are ruled out by replay.
- **Score:** 25 (blind 6), research/drafts/DrawFragCount.800bd864.cpp (= scratch/loop8/tD/df0.cpp). Under GC 1.3 it is 246.
- **Why:** The original keeps `&g_viewport` in a named long-lived pointer local (r19). sim3 gives the original's colours only if that local is numbered in the user-local band.
  - loop8/tD traced the compiler: codegen itself rewrites uses of `vp = &g_viewport` onto the address temp, and DCE drops the `mr`.
  - A local survives only when it is assigned on two converging paths or also passed by value, and both change code.
  - Also left: vtop f28/f30 and the loop-1 int-to-float magic f30/f29.
- **Reopens on:** a construct that keeps an address-initialised local alive into codegen without changing code. It would also reach 73.
- **Sources:** scratch/loop8/tD/notes.md, scratch/loop7/mB/notes.md, matching-rules.md "Tier A run".

### 51 DisplayHint (bsbifunc.cpp, 400 B)
- **LANDED 2026-12-14** (loop16 nC) as unit bsbifunc_displayhint, without the countdown loop; research/notes/displayhint-row51.md. The text below is history.
- **Code-exact, waits for a ruling (loop15 mAR, 2026-12-13):** research/notes/displayhint-row51.md.
- **Score:** 6 (blind 3), research/drafts/DisplayHint.8001e0f8.cpp. Of those 6, 3 are SDA relocation artefacts. Equal: scratch/loop6/cC2/displayhint_h8.cpp.
- **Why:** The original keeps `texts` as a real copy (`mr r31,r30`) while r30 advances as &next.
  - CW's IR copy propagation merges `texts = hint` both ways, so texts becomes the root and DWARF has no `texts`.
  - Over 120x6 permutations, inlines, struct-field wrappers and self-redefinitions were tried (6-95).
- **Reopens on:** a construct that blocks IR copy propagation of a pointer copy while the source pointer is modified.
- **Sources:** scratch/loop8/tB/notes.md, scratch/loop6/cC2/notes.md, scratch/loop4/tr3/notes.md.

### 82 CScene::SweepAllExtents (scene.cpp, 800 B)
- **LANDED 2026-12-14** into unit scene_sweepall; research/notes/sweepallextents-row82.md. The text below is history.
- **0 form held for a ruling (2026-12-13, loop15 mAQ):** research/drafts/pending/SweepAllExtents.onepass.cpp scores 0 in the harness with one-pass loops on three timer starts; research/notes/sweepallextents-row82.md.
- **Score:** 185 (blind 178), research/drafts/SweepAllExtents.800d8bac.cpp.
- **Why:** Everything matches except the profiling timers.
  - The original keeps lone `neg`s of three round-1 OSGetTick starts across the timed call.
  - sched2 found the cause. A block-local post-RA pcode dead-code pass (0x579e50) deletes the dead `add`, but the `neg` survives in the earlier block. So in the original, round 1's adds reached pcode. Round 2's adds, and all of ours, were removed by the IR optimizer.
  - What kept them alive through the IR is unknown. Only `long* p = &t[i]; *p op= ...` keeps the negs, and it adds wrong stack stores.
  - The draft has an unused volatile array for the 32-byte frame (Dolphin fix 07468c0c).
  - loop13 (mAA): the IR log (mAB's ircc) shows the dead-assignment pass loops to a fixpoint, one chain level per round, so the original's round-1 adds were read in its IR by something the backend later dropped. Type classes, struct fields, `t = t;`, `(void)&t`, an empty `long*` inline and a two-iteration loop all drop every neg (or keep stack stores).
- **Reopens on:** a reading of the IR dead-code pass that shows what it skips (or what IR use generates no pcode).
- **Sources:** scratch/loop5/sched2/notes.md, scratch/loop5/big/notes.md, matching-rules.md (line ~275).

(37 death_cb and 84's first loop also need a value the IR removes: a dead temp-to-temp copy. 74 needs two float constants sharing one vreg past const-prop. They are listed under C (37, 74) and G (84), where their visible symptom is.)

## C. Pre-RA scheduling and block splitting

### 74 DMClusterSkelTraverseHeirarchy (dmcluster.cpp, 604 B)
- **LANDED 2026-12-14** into unit dmcluster_init; research/notes/dmcluster-hier-row74.md. The text below is history.
- **A defined 0 form exists since 2026-12-14 (loop16 nB, second session; research/drafts/pending/, .deadtest), held for a ruling:** an always-false test between the two fills leaves the block boundary the load order needs.
- **Run 9 (loop16 nB, 2026-12-14): still 6.** No walk over one bounds object can be the original (frame and hoisting proofs), nor `v = &high` (aliasing). Left: one register for both constants, or an invisible block boundary between the fills. research/notes/dmcluster-hier-row74.md.
- **A 0 form exists since 2026-12-13 (loop15 mAQ; research/drafts/pending/, .unrolled), held for a ruling:** it relies on `high` lying just below `low` in the frame. research/notes/dmcluster-hier-row74.md. The text below is older; its "no source form" claim is wrong.
- **Score:** 6 (blind 6), research/drafts/DMClusterSkelTraverseHeirarchy.800f53c0.cpp (= scratch/loop5/fitA/DM_BEST6.cpp). The registers are exact.
- **Why:** The pre-RA order of the low/high bounds init block differs.
  - In ours the high `lfs` has no incoming edge, so it issues at c1 in any input order. fitA2 proved that no statement order gives the original's.
  - The original needs a WAR/WAW edge (one vreg for both constants, i.e. a float variable that survives const-prop) or a memory edge. A constant-pool load has its own alias object.
  - Ruled out: one-trip loops, globals/static/volatile, Fill inlines, a struct, `#pragma schedule`.
- **Reopens on:** two float constants that share a vreg past const-prop (a mechanism B finding), or a real variable for `high` that does not change code.
- **Sources:** scratch/loop5/fitA2/notes.md, scratch/loop8/tC/notes.md.

### 37 CAnimCallbacks::death_cb (anim_callback.cpp, 1,064 B)
- **LANDED 2026-12-13 (loop15 mAR)** into unit anim_callback_init; how it closed: research/notes/death-cb-row37.md. The text below is history.
- **Score:** 5 (blind 5), research/drafts/death_cb.8005fb58.cpp. The colours match.
- **Why:** The instruction order in two filter-loop preheaders differs.
  - Both blocks are rescheduled post-RA, and ties keep input order, so the difference is pre-RA.
  - The ssim replay gives both original orders only if the dead loop-index init is a copy of the counter (`mr i,kept`), not `li i,0`.
  - loop6/cp read the compiler: IR propagation turns `i = count` into `li`, and value numbering makes `mr` only between two compiler temps. DCE then removes a dead one.
- **Reopens on:** a form that leaves a dead temp-to-temp copy of the counter as the index init at pre-RA scheduling. It is the same lead as 84's first loop.
- **Sources:** scratch/loop6/cB2/notes.md, scratch/loop6/cp/notes.md, scratch/loop6/TRICKS.md, scratch/loop5/sched/notes.md.

### 6 TestCDBBranchNodeCollision<CLine3> (cdbobject, 2,696 B)
- **LANDED 2026-12-14** into unit cdbobject_line; research/notes/testcdb-line-row6.md. The text below is history.
- **Code-exact, waits for a ruling (loop15 mAR, 2026-12-13):** research/notes/testcdb-line-row6.md. It also names the compiler step.
- **Score:** 1, research/drafts/TestCDBBranchNodeCollision_6CLine3_.800701d4.cpp.
- **Why:** The pre-RA pick order in the compiler-generated `__construct_array` argument block differs.
  - The original issues the dtor-address ADDI at c1, which means the ctor-address chain was one pcode shorter (no MR).
  - The triage tool and nmap say it is not colouring.
  - Ruled out: local array and push forms (exhaustive survey), push by value, out-of-line or weak SLocalFrame ctor/dtor.
- **Reopens on:** a source lever over `__construct_array` argument generation, i.e. what removes the ctor-address copy.
- **Sources:** scratch/loop7/dF/notes.md, scratch/loop6/cA/notes.md, scratch/loop8/tA/notes.md.

### 45 CVolBox::TestCollision(CVolCapsule) (box.cpp, 2,308 B)
- **LANDED 2026-12-14** into unit box_dispatch; research/notes/testcollision-capsule-row45.md. The text below is history.
- **12 since 2026-12-13 (loop15 mAL):** every colour is exact; only the first block is left (lines 30-56, not rescheduled after allocation in ours). research/notes/testcollision-capsule-row45.md. The text below is older.
- **Score:** 102 (blind 19), research/drafts/TestCollision.800c290c.cpp. Other forms:
  - **100 (rescored 12-05):** the loop3 opswap result scratch/loop3/opswap/it/TestCollision__7CVolBoxCFRC11CVolCapsule/r1/TestCollision__7CVolBoxCFRC11CVolCapsule.best.cpp, never applied.
  - 96: scratch/loop4/on2/bcv/val.cpp, with the declined identity `Val()`.
- **Why:** loop7/dF found three separate problems:
  1. The operand order of `(h*ax) * n`. The rule is leaf < tree < call result, and the original's n behaves like a call result. Only the identity `Val()` gives it.
  2. The original's `cmpwi r30,2` tests a result copy. About ten spellings were tried (102-190).
  3. The first block's c8 pick (LFS at slack 7 vs STFD at slack 8). No single input-order, edge or latency change gives it.
  - The FPR verdict is STUCK.
- **Reopens on:** a natural carrier that makes n a call result (or a ruling on an identity value inline), plus a pre-RA scheduler finding for the c8 pick.
- **Sources:** scratch/loop7/dF/notes.md, scratch/loop4/on2/notes.md.

### 86 CParticleSystem::RenderSystem (particlesystem.cpp, 4,532 B)
- **LANDED 2026-12-13 (loop15 mAM)** as unit particlesystem_render; how it closed: research/notes/rendersystem-row86.md. The text below is history.
- **Score:** 543 (blind 735), old draft. It has the same length as the original, and the fog block and frame are exact.
- **Why:** The particle loop's pre-RA scheduling blocks split at different points.
  - dB2's rule: CW starts a new block when the current one passes 100 generated pcodes, at IR statement boundaries (0x433695 and six sibling sites; matching-rules.md).
  - The original's boundaries need +12..17 pcodes by vel.x's store, +13..21 by color[1], and 4 fewer by the `if (!rotate)` compare. No uniform per-Random extra satisfies all three.
  - Patched-threshold probes show the split is worth only about 20 lines. The rest is loop allocation, and the original spills four FPR doubles that we keep.
  - It lands only with the whole particlesystem.cpp file (with row 27).
- **Reopens on:** a source form that moves generated-pcode counts per statement (measure with gencnt.py/gc.sh in scratch/loop7/dB2), then inlines for the spill pattern.
- **Sources:** scratch/loop7/dB2/notes.md, scratch/loop7/dB/notes.md, scratch/loop5/big3/notes.md.

## D. Allocator colouring: temp creation order (index)

### 22 CAIFilterGlobal::ChooseCoverPointByType (AIFilter, 1,632 B)
- **LANDED 12-07 (loop13 mV2)** into unit AIFilter_runaway: 20 -> 8 (mL's out-reference distance, (cy)) -> 0 (mV: Delta/Sub
  inlines with self-assigned by-value parameters, (eh)); research/notes/choosecoverpointbytype-row22.md.

### 66 FindIntersection(CLine3, CVolCapsule) (capsule.cpp, 2,092 B)
- **LANDED 12-07 (loop13 mS2)** into unit capsule_plane: 266 -> 194 (on4) -> 137 (mN3) -> 63 (mS) -> 0 (mS2).
  Inline helpers for the basis, fA, the radius square, fabs and sqrtf depth; research/notes/findintersection-row66.md.

### 46 _matrix_rot_yzx (dmcluster.cpp, 1,016 B)
- **LANDED 2026-12-13 (loop15 mAL)** into unit dmcluster_init; how it closed: research/notes/matrix-rot-yzx-row46.md. The text below is history.
- **Score:** 68 (blind 0), the former draft (loop13 mAA, 12-07; was 109/77). Notes: research/notes/matrix-rot-yzx-row46.md.
- **loop13 (mAA):** the blind 77 was the pre-RA block split (generation pcode count > 100): the original's first body block holds the three sx*front products and ends before `newRight += t4`. A compound `t4.x = front.x; t4.x *= sx;` keeps the products as IR statements (plain products are substituted into the +=), placed before `newRight *= cx`; statement order nR.x, nU.x, nU.y, nR.y, nR.z, nU.z (preorder.py on a threshold-103 compile: block order exact). Left: the products' operand order (orig sx*fx; the sx-first `t4.x = sx; t4.x *= front.x` is exact under a threshold-103 compiler but generates one pcode too many for 100) and FPR colours (nmap STUCK on 68).
- **Why:**
  - (Before loop13) Blind 77 looked like the order of the matrix row lfd/stfd pair copies; it was the block split above.
  - The sin/cos results fold into temps, and every spelling that keeps them as variables is inert. A 22-local declaration climb is inert too, and the FPR verdict is STUCK.
  - A whole-union `d = o.d` operator= folds away the `GetRight()` temp copies (253), so the pair-wise copy view must stay.
- **Reopens on:** a spelling that generates one pcode less before the split with the sx-first compound (then colours), or a reading of why front.x is reloaded for every read.
- **Sources:** scratch/loop4/on3/notes.md, scratch/loop6/cB/notes.md, scratch/loop7/dG/notes.md.

(71 and 23 in section A are also creation-index problems once their rulings are settled.)

## E. Allocator colouring: stale degree, coalesced copies, field rank

### 18 CreateDestructable (objcreate.cpp, 2,028 B)
- LANDED 12-13 (loop15 mAN) into unit objcreate_createplayer; research/notes/createdestructable-row18.md.

### 31 _AnimTranDoTransition (animtran.cpp, 1,740 B)
- **LANDED 2026-12-13 (loop15 mAS)** into unit animtran_quickscan: research/notes/animtrandotransition-row31.md. The text below is history.
- **Replayed 2026-12-13 (loop15 mAK), no change (30).** On the 30 draft's graph (replay 189/189) no single or paired group change of degree
  or index gives r17-r20 (best 112 of 116 nodes). The scans alone come right with +1 on the first, +3 on the second, both counts -4 and the
  transition +3; the first FindTransition's nextAnim group (r19, r20, r17) stays wrong in all of them. Putting StrongestChannel one or two
  inlines deeper lowers its temps from index 110-117 to 75-86, still above that group's 47-74 (lines 30-46). FindTransition called from
  a helper is not inlined; a two-return StrongestChannel changes the code.
- **Score:** 177, research/drafts/_AnimTranDoTransition.8006862c.cpp (rescored 12-05). There is a WIP at scratch/loop7/dA2/atd_h3_wip.cpp that scores 347 but has the top six colours right.
  - **Settled 12-05:** the 177 draft carried a second FindTransition body (declined family); research/drafts/ now holds atd3 on the landed body, 185.
- **Why:** This is pure GPR colouring.
  - dA2's spill-sweep replay reproduces the original's top five with +1 stale degree on the parameters at entry, before `array` is defined. That means a coalesced copy of the parameters, or the parameters being inline locals.
  - A whole-body static inline gets the colours, but it makes `transition`/`failed` temps and loses their `mr` copies (-5 instructions).
- **Reopens on:** a natural entry copy of the parameters that keeps `transition`/`failed` named.
- **Sources:** scratch/loop7/dA2/notes.md, scratch/loop4/regB/notes.md.

### 30 PATHI_eventstart (path.c area, 2,296 B)
- **LANDED 2026-12-13 (loop15 mAJ)** into unit path_restore; how it closed: research/notes/path-eventstart-row30.md. The text below is history.
- **Score:** 160 (blind 0), old draft.
- **Why:** This is pure GPR permutation over r14-r31 with spill sweeps (STUCK).
  - The SROA'd field webs rank differently. The original ranks +24/+26/+28 on top, then track > event > restore > +20. Ours puts +20 on top in offset order.
  - Declaration orders, unions, nested structs, copy/restore forms and macros were tried (160-560).
- **Reopens on:** a model of how SROA field webs are ranked, or a spill-sweep-capable simulator (sim2 does not reproduce these sweeps).
- **Sources:** scratch/loop4/regB/notes.md, scratch/loop4/tr1/notes.md, scratch/loop6/thr/notes.md.

(76 and 26 in section A also need stale degree from a coalesced copy once their forms are settled.)

## F. Frame and stack layout

### 5 SFILTER_unpackxalf (SND supxalf, 508 B)
- **LANDED 2026-12-14** into unit supxalf; research/notes/unpackxalf-row5.md. The text below is history.
- **Code-exact, waits for a ruling (loop16 nD, 2026-12-14):** research/notes/unpackxalf-row5.md. There is no separate dead object: the 8 bytes are the front of `discard`, and the text below is history.
- **2026-12-13 (loop15 mAT): 1.** About 130 more forms (helper structs, inlined save/restore, constructors and destructors on XAFSTATE, 64-bit locals): the 8-byte slot only appears together with live code. The sibling decoders have no such block to copy.
- **Score:** 1, research/drafts/SFILTER_unpackxalf.80164370.cpp.
- **Why:** The original has a dead 8-byte stack object at r1+32, between `saved` and `discard`.
  - loop6/one decoded slot assignment: it runs after the IR optimizer. So the object survived the IR and its code vanished in the backend, likely the ARRAY->REGISTER pass on a 1-8 element local array.
  - Dead locals, address-taken locals, constant-index arrays, chained and inline assigns, and operator= forms were tried.
  - Padding arrays are declined (2026-10-25).
- **Reopens on:** a natural small array that survives the IR but whose code the backend array-to-register pass removes.
- **Sources:** scratch/loop6/one/notes.md, scratch/loop8/tB/notes.md.

### 85 BSFileReadClass (bsfile, 3,768 B)
- **LANDED 2026-12-07 (loop12 mO3)** into unit bsfile; how it closed: research/notes/bsfilereadclass-row85.md. The text below is history.
- **Score:** 187 (blind 1, rescored 12-05), scratch/loop7/dC/BEST187.cpp. It uses the final loop in an inline helper, accepted as an interim draft form only. research/drafts/BSFileReadClass.80035aa8.cpp is still the 209 form, and its header says 234 (stale).
- **Why:** The original's `count` is a memory object read in the final loop's test.
  - It sits at the third depth-1 inline-region slot (100, after ChangeEndian's two byte slots), so LICM hoists its load late.
  - As a user local it shifts every inline slot.
  - As an inline by-value parameter it gets slot 100 but adds a return temp that cannot coalesce.
  - The frame is 544 vs 528, unexplained. Also left: cls r3/r4.
- **Reopens on:** what the original's `count` is. Untried candidates: a ChangeEndian overload returning a reference through a static, or a dwi::min/max const-reference temporary in the loop test. An explanation of the +4 bytes would help too.
- **Sources:** scratch/loop7/dC/notes.md, scratch/loop5/fitB/notes.md, scratch/loop5/TRICKS.md.

(89, 50 and 90 in section A are also slot-layout problems.)

## G. Structure not yet reconstructed

### 32 CCDBVolBox::TestCollision(CTriangle) (cdb collision, 3,856 B)
- **LANDED 2026-12-13 (loop15 mAO)** into unit cdbgeom_volbox_line; how it closed: research/notes/volbox-triangle-row32.md. The text below is history.
- **Score:** 449 (blind 0), old draft. **445 (rescored 12-05):** scratch/loop4/sweep/hc/r32_best.cpp, never harvested.
- **Why:** The GPRs match and every diff is FPR.
  - nmap shows several of our FPR nodes mapping to two original registers, so the original splits its webs differently. The pre-RA structure differs.
  - The natural CVector3 form keeps one callee FPR too few (955).
  - The coalesced FMR from `normal.Unitize()`'s sqrtf is a real signal, but no form removes it.
- **Reopens on:** a shape that reproduces the original's FPR web splits (local scoping, a normalize without the coalesced FMR).
- **Sources:** scratch/loop7/dC/notes.md, scratch/loop6/sq/notes.md.

### 65 _unpack_skel_frame (skelblend.cpp area, 1,820 B)
- **LANDED 2026-12-13 (loop15 mAK)** into unit skelblend; how it closed: research/notes/unpack-skel-frame-row65.md. The text below is history.
- **Score:** 155 (blind 85), old draft (rescored 12-05; the queue says 157). There is a 154 at scratch/loop3/split2/dsr/_unpack_skel_frame__FP11CharFrame_tP20An.cpp (one declaration move). That move and on4's swap-block reorder (156) were never combined.
- **Why:** Blind 85 is all in the header endian-swap block: its statement order, one lwz/stw pair the draft lacks, and one extra callee-saved register (r14 vs r15). The original keeps count/ref in volatile r12/r11.
- **Reopens on:** a reconstruction of the swap block, which is ordinary decomp work rather than a compiler finding. Combining the 154/156 changes is a cheap first step.
- **Sources:** scratch/loop6/iv/notes.md, scratch/loop4/on4/notes.md, scratch/loop7/dG/notes.md.

### 84 DMMorphBlendDisplayLists (dmmorph, 1,260 B)
- **LANDED 2026-12-14 (loop16 nA)** into unit dmmorph_buffers: the returned count includes the base shape, so the loop runs to `count - 1`. How it closed: research/notes/dmmorph-blend-row84.md. The text below is history.
- **Exact form waiting for a ruling (2026-12-13, loop15 mAS):** 0 with a no-op cast through 64 bits in the weight loop's test, research/drafts/pending/DMMorphBlendDisplayLists.u64cast.cpp; the question is in research/notes/dmmorph-blend-row84.md.
- **Score:** 2 (2026-12-13, loop15 mAK; was 222), research/drafts/DMMorphBlendDisplayLists.800f712c.cpp. Registers are exact; only the weight loop's `cmplw j,count; blt` is left (item 1 below; item 2 is solved). See research/notes/dmmorph-blend-row84.md.
- **Why:** Two structural issues.
  1. The inner weight loop is non-CTR in the original, with a 32-bit `cmplw`. Every 32-bit counter spelling becomes a CTR loop. `unsigned short j` gives the shape plus a stray clrlwi.
  2. The first loop's `mr r5,r9` preheader. This is 37's dead temp-copy problem. Moving the loop into a `CollectWeights` inline reproduces it but recolours the rest (247).
- **Reopens on:** a 32-bit counter form CW does not CTR-convert (untried lead: `count++; if (count == 0) return;`, suggested by the original's `count + 1 == 0` test), plus 37's dead-copy finding.
- **Sources:** scratch/loop5/big/notes.md, scratch/loop5/big3/notes.md, scratch/loop6/cp/notes.md.

## H. Waiting for a whole-file merge

### 4 __sinit_compartment_cpp (compartment.cpp, 1,128 B)
- **LANDED 12-07 (loop11 mK, 649d6cca)** in unit `compartment` (the TU = the whole file, head code as file duplicates, decision (ch)). The whole-file merge that would fold the 24 fragment units into it is consolidation only; tried 12-07 by loop13 mX3, not exact: research/notes/compartment-merge.md.
- **Score:** none. research/drafts/compartment_init.cpp does not compile under fast.py. It is consistent in the partial sweep and proven in Dolphin.
- **Why:** It is a static initialiser that reaches the file's pooled .data/.bss and vtables through one base register, so it only compiles right inside a whole compartment.cpp. The vtable keys sit on both sides of CCompartment::DrawNode (row 60, landed 12-07 in compartment_draw).
- **Reopens on:** a compartment.cpp merge (row 60 matched 12-07, loop13 mX2).
- **Sources:** research/notes/pure-link.md, research/notes/undefined-survey-2026-11-13.md, scratch/loop7/dG/notes.md.

### 91 CPlayerObject::InitMultiplayer (player.cpp, 1,220 B)
- **Score:** 0 in a harness with a padding array (form accepted, D2). It reaches its strings at +0x274 from player.cpp's shared .rodata base, so it needs the player.cpp merge (30 fragment units, every other function of the file matched; measured 2026-12-07, scratch/loop10/mD).
- **Why (updated 2026-12-07, mD):** the merge's inlining blocker is now explained: player.cpp was compiled with deferred inlining and BeginUpdate is cut by the per-caller inline budget (research/notes/matching-rules.md "Loop 10", deferred budget rule). research/probes/player_beginupdate_budget.cpp (the beginupdate fragment with every helper body in class, `-inline auto,deferred`, `#pragma inline_max_total_size(6000)`) scores 0. It needs inline costs the shared headers don't give yet: CMatrix() and its copy <= 32 (CMatrix.h: 47/40, because each CVector3 row's user default ctor costs ~7.5; POD rows give 9/10), CVector3(x,y,z) > 32 (CVector3.h: 28; `{ Set(x, y, z); }` 38) and CVector3::operator= > 32 (22 by reference; player.cpp's weak `__as__` is by value, 34). All other player fragments stay exact under auto,deferred + RTTI on + that budget; InitMultiplayer's own code too (only its .rodata offsets move with the pool order).
- **Reopens on:** a CVector3/CMatrix header decision giving those costs (header owner, trial over every includer), then the merge itself: 8 units still on own views (begincrouch, beginupdate, ctor, draw, vec_add, vec_sub, fastvec, player), RTTI on, reverse image order (ruling 13), weak copies (y)/(ab), the file's .rodata/.data/.sbss/.bss and the GelziabarStone stub.
- **Sources:** scratch/loop10/mD/notes.md, scratch/loop7/mA/notes.md, research/plans/last-five.md.

(86 RenderSystem landed as its own fragment on 12-13.)

---

## Mechanisms -> rows -> bytes

A row can appear on several lines. The bytes on each line are the sizes of every row that line's finding would reach.

| Finding that would reopen rows | Rows | Bytes |
| --- | --- | ---: |
| Maintainer rulings (second inline body, by-value operator=, ctor-cast / identity Copy, nested placement new, tier A Q1-Q3, two inline bodies, identity value inline, padding arrays) | 67, 89, 90, 76, 50, 71, 23, 26, 45, 5 | 9,180 |
| A local, copy or constant that survives IR propagation into codegen (const, address, pointer copy, dead temp-to-temp copy, shared constant vreg) | 73, 92, 51, 74, 37, 84, 46 | 7,416 |
| What the IR dead-code pass keeps (round-1 timer adds) | 82 | 800 |
| Temp creation order / index (right operand first, codegen vs IR temps, Dot temp order) | 22, 66, 71, 23, 46 | 5,916 |
| Stale degree from a natural coalesced copy (placement new, argument copies, entry copies) | 18, 31, 76, 26 | 6,120 |
| SROA field-web rank; spill-sweep simulator | 30 | 2,296 |
| Pre-RA scheduler picks and the 100-pcode block split | 6, 86, 45, 74, 37 | 11,204 |
| Frame-slot creation and layout (dead backend-removed arrays, inline-region slots, argument-block order) | 5, 85, 89, 50 | 6,156 |
| FPR web splitting | 32 | 3,856 |
| Non-CTR 32-bit counted loop | 84 | 1,260 |
| Whole-file merges (compartment.cpp, row 60 landed 12-07, player.cpp, particlesystem.cpp with row 27) | 4, 91, 86 | 6,880 |
| Ordinary reconstruction (swap block) | 65 | 1,820 |

Rows by primary section:

| Section | Rows | Bytes |
| --- | --- | ---: |
| A rulings | 67, 89, 90, 76, 50, 71, 23, 26 | 6,364 |
| B propagated values | 73, 92, 51, 82 | 4,272 |
| C scheduling | 74, 37, 6, 45, 86 | 11,204 |
| D creation order | 22, 66, 46 | 4,740 |
| E stale degree / rank | 18, 31, 30 | 6,064 |
| F frame layout | 5, 85 | 4,276 |
| G structure | 32, 65, 84 | 6,936 |
| H merges | 4, 91 | 2,348 |
| Total | 30 rows | 46,204 |

## Unharvested drafts (better than research/drafts/, rescored 2026-12-05)

| Row | research/drafts score | Better draft | Score | Form status |
| --- | ---: | --- | ---: | --- |
| 18 CreateDestructable | 0 | src/game/objcreate_createplayer.cpp | 0 | LANDED 12-13 (loop15 mAN) |
| 76 CreateDumpObject | 0 | src/game/objcreate_dump.cpp | 0 | LANDED 12-13 (loop15 mAN) |
| 66 FindIntersection | 266 | src/game/capsule_plane.cpp | 0 | LANDED 12-07 (loop13 mS2); research/notes/findintersection-row66.md |
| 85 BSFileReadClass | 209 | scratch/loop7/dC/BEST187.cpp | 187 | interim form only |
| 32 CCDBVolBox::TestCollision | 449 | scratch/loop4/sweep/hc/r32_best.cpp | 445 | PROMOTED 12-06 (mB) |
| 45 CVolBox::TestCollision(capsule) | 102 | scratch/loop3/opswap/it/.../r1/...best.cpp | 100 | not promoted (statement split); research/drafts now 86 (12-06, mB) |
| 65 _unpack_skel_frame | 155 | scratch/loop3/split2/dsr/_unpack_skel_frame__FP11CharFrame_tP20An.cpp | 154 | LANDED 12-13 (loop15 mAK) |
| 90 DoTargetCheck | 96 | (landed 12-12 mAI2, bsbifunc_targetsearch; pending forms removed) | 0 | landed |

Queue scores that are stale: 73 (18 in the queue, 16 now), 65 (157 in the queue, 155 now).

## Tier B rows (added at the 2026-12-05 tier B run end)

Worked by bA-bD and tF (research/plans/tierBC-agents.md); notes in scratch/loop9/NAME/notes.md. Scores are real lines.

| Row | Function | Size | Score | Best draft | Blocker / what would reopen it |
| --- | --- | ---: | ---: | --- | --- |
| 71 | CStaticMesh::DrawNode | 800 | 0 | src/game/staticmesh_mshnode_copy.cpp | LANDED 12-06 (rA2) after ruling 4 (dead initialiser accepted) |
| 62/63 | random / iSNDrandom | 680 | 0/0 | src/ea/random.cpp, src/ea/srandom.c | LANDED 12-06 (mA): step 1 `c = a + 1; c = b + c - 1;` (no-op pair in one statement) |
| 18 | CreateDestructable | 2,028 | 2 | research/drafts/CreateDestructable.8003c93c.cpp | `cmplwi; mr` vs `mr.`: box live across worldBox's null check; reopens on a natural source of coalesced argument copies |
| 44 | YUV_WriteRow | 620 | 0 | src/game/swvideodisplaylist.cpp | LANDED 12-07 (loop13 mR2): Put writes the packed word through an out-reference to the caller's reused `a`; research/notes/yuv-writerow-row44.md |
| 29 | GetClosestWaypointByType | 784 | 0 | src/game/AIFilter_visit.cpp | LANDED 12-12 (loop14 mAI) into unit AIFilter_visit: the type-5 scans as their own inlines (AIFilter_astar's walk shape) fix the parameter ranks; one trigger variable for scan and result; research/notes/getclosestwaypointbytype-row29.md |
| 59 | aim_cb | 2,264 | 0 | src/game/anim_callback_aim.cpp | LANDED 12-07 (loop13 mAE) as unit anim_callback_aim: both weight loops walk a named float pointer (preheader order + user-local colours); research/notes/aim-cb-row59.md |
| 41 | CQuaternion::Multiply | 164 | 0 | src/game/quaternion.cpp | LANDED 12-12 (loop14 mAH) into unit quaternion: accumulated cross terms, local copies in psim order, scalar store early; research/notes/quaternion-multiply-row41.md |
| 60 | CCompartment::DrawNode | 1,704 | 0 | src/game/compartment_draw.cpp | LANDED 12-07 (loop13 mX2): reused r/d split webs in IsOutside; research/notes/drawnode-row60.md |
| 43 | CVolBox::GetExtents | 280 | 35 | scratch/loop8/tE/r43/best_2.cpp | nodes need numbers below every user local |
| 75 | SNDVOICEI_alloc | 1,700 | 0 | src/ea/salloc.c | LANDED 12-13 (loop15 mAL) into unit salloc; research/notes/sndvoicei-alloc-row75.md |
| 27 | CParticleSystem::UpdateBoundingBox | 2,948 | 47 | research/drafts/UpdateBoundingBox.8007fbe8.cpp | degree/graph change needed (beam 97/99); form question (Q3) |
| 79 | CPathNodeList ctor | 1,916 | 0 | src/game/PathNodeList_closest.cpp | LANDED 12-13 (loop15 mAQ) into unit PathNodeList_closest; research/notes/pathnodelist-ctor-row79.md |
| 28 | PATHI_seeknextnode | 908 | 0 | src/ea/path_restore.cpp | LANDED 12-13 (loop15 mAJ) into unit path_restore; research/notes/path-seeknextnode-row28.md |
| 77 | PROFILE_UPDATE | 980 | 0 | src/game/debug_prof.cpp | LANDED 12-07 (loop13 mAC) into unit debug_prof; research/notes/profile-update-row77.md |
