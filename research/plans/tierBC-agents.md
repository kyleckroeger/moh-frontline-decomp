# Tier B/C agents (2026-12-05)

Tier B and tier C of research/plans/last-five.md. The maintainer (2026-12-05): "use your recommendations and start
tier b and c". Start 95.64% (1,352,840 / 1,414,572). Coordinator launches each agent with:

> Read research/plans/tierBC-agents.md and follow it as agent NAME on lane LANE.

**Everything in research/plans/matching-agents.md, research/plans/deep-agents.md and research/plans/tierA-agents.md
applies** (brief, claims, shared-checkout protocol, memory rules, landing steps, lever list, accepted/declined forms,
never deciding policy), with these changes:

- Run directory `scratch/loop9/`: your directory `scratch/loop9/NAME/`, `scratch/loop9/CLAIMS.txt`,
  `scratch/loop9/TRICKS.md`. Read `scratch/loop{4,5,6,7,8}/TRICKS.md` and grep `scratch/loop{4,5,6,7,8}/*/notes.md`
  for each of your functions. Start from the best-scoring draft; don't repeat what is recorded as tried (the 12-02
  tE helper-body sweep already covered rows 41, 44, 27, 59, 60, 28, 77, 29, 79, 75 with no gain).
- Commit log lines use `[match NAME]`.
- **Clock**: time every box with `date +%H:%M` (write start/end times in notes.md). The 12-02 run misreported
  14 minutes as 2.5 hours.
- **Tier B time box: ~60 min per row**, extended only while the score keeps moving. Keep only what moves: a draft
  that improves the score is copied back to research/drafts/ with its queue row updated (score + one-line note), in
  the same commit as the notes. Park after 60 min with no improvement. Small rows first inside a lane.
- Method: pin WHAT the original's numbering/order must be with the exact tools first (perm.py scratch/loop7/dA2,
  sim3.py scratch/loop7/mB, ixfit.py/ixclimb.py scratch/loop7/dB2, fitF*, research/tools/alloc/), then search for the
  source form. Blind permuting only after that.
- Decision rows (76, 89, 90, 67) and rows whose only known form is declined (26) are NOT worked.

## Lanes

| NAME | Lane | Rows (queue `n`, size, score) |
| --- | --- | --- |
| bA | colour-only rows (instructions match, registers differ) | 40 SNDMIXI_volramp (408, 13; best scratch/loop8/tB/volramp_best13.c), 62/63 random / iSNDrandom (340+340, 21, GC 1.3), 41 CQuaternion::Multiply (164, 27), 43 CVolBox::GetExtents (280, 35; best scratch/loop8/tE/r43/best_2.cpp, coordinator ruling in tierA-agents.md allows box.cpp's inline fabs) |
| bB | mid rows | 44 YUV_WriteRow (620, 45), 28 PATHI_seeknextnode (908, 63), 77 PROFILE_UPDATE (980, 82), 29 GetClosestWaypointByType (784, 88) |
| bC | big rows 1 | 75 SNDVOICEI_alloc (1,700, 53), 60 CCompartment::DrawNode (1,704, 58), 79 CPathNodeList ctor (1,916, 99) |
| bD | big rows 2 | 59 aim_cb (2,264, 57), 27 CParticleSystem::UpdateBoundingBox (2,948, 56) |
| cL | tier C "known unmatched" list (documentation, no matching sweeps) | see below |

### cL: the known-unmatched list

Write `research/notes/known-unmatched.md`: one entry per row that is not landed after tier A, covering tier C
(45, 46, 65, 30, 31, 82, 85, 84, 66, 32, 86), the parked tier A rows (5, 6, 18, 22, 23, 26, 37, 50, 51, 71, 73, 74,
92), the decision rows (67, 76, 89, 90), 4 `__sinit_compartment_cpp` and 91 InitMultiplayer. Per entry: queue row,
function, size, best score and best draft path (check scratch/loop4-8 notes for a better draft than research/drafts/),
the reason it does not match in one or two sentences (the mechanism found, e.g. "pre-RA 100-pcode block split",
"needs declined form X", "IR const-prop folds the local"), and **what finding would reopen it**. Sources: queue notes,
scratch/loop{4..8}/*/notes.md, research/notes/matching-rules.md, docs/Remaining.md, research/log/autopilot.md. Group
entries by blocking mechanism so one compiler finding shows every row it could reach; end with a short table of
mechanisms -> rows -> bytes. You may re-score a best draft to confirm its number (cheap), but do not start matching
work. Link the file from docs/Remaining.md and last-five.md. Commit as `[match cL]`. Stop when the list is done.

When a tier B lane runs dry its agent stops; it is not relaunched without a new lead.

## Stop conditions

As matching-agents.md (about 3 hours, 6 landings, or an hour with no landing and no improved draft). Final message
lists: landings (hash, bytes), per-row score before -> after (with times), best WIP paths, parks, new rules, policy
questions for the maintainer.

## State

- 2026-12-05: run started at 95.64% (1,352,840).
- 2026-12-05 22:40 RUN END: 95.64% -> 95.66% (1,353,248). Landed SNDMIXI_volramp 408 B (f20a7854, bA: struct-field
  wrapper assigned on both paths). Drafts improved: 62/63 21 -> 1, 44 45 -> 6, 29 88 -> 16, 77 82 -> 80, 59 57 -> 18,
  27 56 -> 47, 75 53 -> 44, 60 58 -> 34, 71 5 -> 1 (code-exact, dead-initialiser question), 18 11 -> 2 (copied back).
  No gain: 41, 43, 28 (re-based 63 -> 73), 79. cL wrote research/notes/known-unmatched.md (a8a3541e). Policy questions
  moved to research/plans/port-first.md "Questions". Then the maintainer's pivot: no new matching lanes
  (research/plans/port-first.md).

## Questions for the maintainer (2026-12-05 run)
- (tF) CStaticMesh::DrawNode (row 71, 800 B, draft code-exact): may it land with a dead initialiser `double f0, f1 = 0.0,
  f2;`? It emits no code and no data. Its only effect is to make f1 the first-defined variable, so that f1's in-place
  web (the accepted AbsInPlace helper) is numbered before f2's. It is not "redundant zeroing" (that form needs
  instructions in the original), and it adds no code or storage. Another spelling that is also exact: a dead
  constant chain `f2 = f1 = 0.0;` (the accepted chain family, but dead here). Without it the draft scores 5.
