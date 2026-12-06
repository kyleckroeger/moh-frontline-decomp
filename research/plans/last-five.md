# The last ~5% (plan, 2026-11-30)

State at 95.44% (1,350,096 / 1,414,572): 46 queue rows left, 64.3 KB. The maintainer saved this plan for the
next session (2026-11-30). Multiplayer is fully unlocked from 2026-11-30 on (it is only DrawFragCount and
InitMultiplayer); it is no longer held for the end.

Yields of the last runs: 1.6% (11-29), 1.4% (11-30), 0.3% (11-24). Every row left has survived 3-4 passes.

## Tiers (by current score in research/plans/matching_queue.tsv)

| Tier | Rows | Size | Approach |
| --- | --- | --- | --- |
| A | score <= 25: 6, 5, 50, 37, 71, 51, 74, 18, 39, 21, 73, 22, 40, 23, 26, 92 DrawFragCount, plus 62/63 random/iSNDrandom (no-op pair now accepted, 23/24 under GC 1.3) | ~17 KB | Constructive: pin the original's numbering/order with perm.py (scratch/loop7/dA2), sim3.py (scratch/loop7/mB, exact spill replay), ixfit.py/ixclimb.py (scratch/loop7/dB2), fitF, then write the source form that gives it. Newly accepted forms (docs/Remaining.md 2026-11-30): assignment inside an expression into a reused named local, inline_max_size pragmas. |
| B | score 25-100: 41, 43, 89 (declined), 44, 75, 76 (declined form), 27, 59, 60, 28, 77, 29, 90 (declined), 79 | ~17 KB | Capped pass (~60 min per row); keep only what moves. |
| C | score > 100: 45, 46, 65, 30, 31, 82, 85, 84, 66, 32, 86 | ~28 KB | No broad sweeps. Write a "known unmatched" list with the reason per row; reopen a row only when a new compiler finding reaches it (e.g. RenderSystem's 100-pcode pre-RA block split, rule in matching-rules.md). |
| MP | 91 InitMultiplayer | 1.2 KB | player.cpp whole-file merge (18 units, 74 classes to unify, BeginUpdate's out-of-line helpers; best 140 with inline_max_size). Plan and questions in scratch/loop7/mA/notes.md; the pragma and the GelziabarStone RTTI stub are accepted. Big job for 1.2 KB: after tier A/B. |

Expected: tier A to about 96% (maybe 96.5%), tier B a few tenths more. 100% is unlikely: three rows need
declined forms (67, 89, 90) and tier C differences look like compiler internals.

## Next session

1. Tier A with 3-4 agents, protocol as research/plans/deep-agents.md (new run dir scratch/loop8/). Refresh stale
   queue scores first (62/63 best 23/24, 85 best 187, 86 best 543, 19 landed).
2. DONE 2026-12-05 (218/218 header users kept). Housekeeping from the 11-30 rulings: header trial moving UpdateAnimation's free `operator*(float, const CVector3&)`
   and `SetNegative` into include/game/CVector3.h (dE2's worktree method, scratch/loop7/dE2).
3. Tier B capped pass, then the tier C list, then the player.cpp merge.
   The tier C list is done (2026-12-05): research/notes/known-unmatched.md, which covers tier C, the parked tier A rows, the
   decision rows, `__sinit_compartment_cpp` and InitMultiplayer.
