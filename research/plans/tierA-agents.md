# Tier A agents (2026-12-02)

Tier A of research/plans/last-five.md: queue rows with score <= 25 plus random/iSNDrandom (23/24 under
GC 1.3 with the accepted no-op pair). Start 95.44%. Coordinator launches each agent with:

> Read research/plans/tierA-agents.md and follow it as agent NAME on lane LANE.

**Everything in research/plans/matching-agents.md and research/plans/deep-agents.md applies** (brief,
claims, shared-checkout protocol, memory rules, landing steps, lever list, never deciding policy), with
these changes:

- Run directory `scratch/loop8/`: your directory `scratch/loop8/NAME/`, `scratch/loop8/CLAIMS.txt`,
  `scratch/loop8/TRICKS.md`. Also read `scratch/loop{4,5,6,7}/TRICKS.md`, and grep
  `scratch/loop{4,5,6,7}/*/notes.md` for each of your functions: every row has earlier attempts and a
  best draft. Start from the best-scoring draft; don't repeat what is recorded as tried.
- Commit log lines use `[match NAME]`.
- Read `docs/Remaining.md` for the 2026-11-30 rulings. Newly ACCEPTED forms: assignment inside an
  expression into a reused named local; `#pragma inline_max_size(n)`; the no-op pair
  `sum = a + 1; sum -= 1;`; per-function helper rewrites like UpdateAnimation's UpCross. Declined
  forms stay declined.
- Method (constructive, not blind): first pin WHAT the original's numbering/order must be with the
  exact tools — perm.py (scratch/loop7/dA2), sim3.py (scratch/loop7/mB, exact spill replay),
  ixfit.py / ixclimb.py (scratch/loop7/dB2), fitF*, and research/tools/alloc/ — then search for a
  source form that produces it. Blind permuting only after that.
- Time box: ~90 min per row; up to ~2.5 h while the score keeps moving. Park after an hour with no
  improvement. Small rows first inside a lane.

## Lanes

| NAME | Lane | Rows (queue `n`, size, score) |
| --- | --- | --- |
| tA | collision + AI | 23 CMatrix::Rotate (376, 21), 39 CVolBox/CVolSphere TestCollision (1,472, 13), 22 ChooseCoverPointByType (1,632, 20), 6 TestCDBBranchNodeCollision<CLine3> (2,696, 1) |
| tB | sound + small | 5 SFILTER_unpackxalf (508, 1), 40 SNDMIXI_volramp (408, 20), 26 ARAM_alloc_node (712, 25), 62/63 random / iSNDrandom (340+340, 23/24, GC 1.3), 51 DisplayHint (400, 6), 37 death_cb (1,064, 5) |
| tC | anim + render | 74 DMClusterSkelTraverseHeirarchy (604, 6), 71 CStaticMesh::DrawNode (800, 5), 21 LLCharObjCompositeMorph (1,272, 18), 50 CPartBin::Link (1,492, 4) |
| tD | objects + UI | 73 CShellMenu::ResetShell (860, 18), 18 CreateDestructable (2,028, 11), 92 UserInterface::DrawFragCount (2,212, 25; lead: g_viewport as a named local CW const-props away, scratch/loop7/mB) |

When a lane runs dry its agent stops; the coordinator may give a fresh agent the lane's parked rows
(only with a new lead) or tier B rows (last-five.md), capped at ~60 min per row.

## Stop conditions

As matching-agents.md (about 3 hours, 6 landings, or an hour with no landing and no improved draft).
Final message lists: landings (hash, bytes), per-row score before -> after, best WIP paths, parks, new
rules, policy questions for the maintainer.

## State

- 2026-12-02: run started at 95.44%. Queue scores refreshed (62/63 -> 23/24, 85 -> 187).
- 2026-12-02 RUN END: 95.44% -> 95.64% (1,352,840). Landed 2 functions, 2,744 B: CVolBox::TestCollision(CVolSphere)
  1,472 (c0a28bc2, tA: landed sibling helper bodies), LLCharObjCompositeMorph 1,272 (9dc5eaf6, tC: cast before shift,
  pre-RA scheduler pair rule). Drafts improved: 40 volramp 20 -> 13, 62/63 random/iSNDrandom 23/24 -> 21, 43 GetExtents
  37 -> 35. No gain: 23, 22, 6, 74, 71, 50, 5, 51, 37, 73, 18, 92 and tier B 41, 44, 27, 59, 60, 28, 77, 29, 79, 75
  (helper-body sweep, tE). 26 ARAM_alloc_node: real baseline 56 (25 needed the declined two-bodies form). Agents ran
  14-35 min each and stopped on lead exhaustion. Rules: research/notes/matching-rules.md "Tier A run".
- Coordinator ruling: GetExtents (43) may use box.cpp's landed `#undef fabs; inline double fabs` helper (same original
  file, landed body).

## Questions for the maintainer (2026-12-02 run; all moot until the row reaches 0) - ANSWERED 2026-12-05, see docs/Remaining.md "Rulings (maintainer, 2026-12-05)"

1. Rotate (23): it lands only with a BuildRot copy in matrix_rotate. Must it be the landed body, or is a per-function
   rewrite (like UpCross) accepted?
2. CPartBin::Link (50): any acceptable form for a three-copy chain whose first copy is created before the copy it feeds
   (explicit-temporary / tmp-chain forms are declined)?
3. CStaticMesh::DrawNode (71): would a helper that applies fabs in place to one double be acceptable?
