# score.py --regs rescore (loop13 mW, 2026-12-07)

`score.py`'s `eq()` accepts a relocated `lis`/`addi` (`lis rN,0`, `addi rN,rM,0` in the unlinked object) whenever
the line matches after masking every number, so register differences on those lines are not counted (mU, row 6:
scored 1 with 5 lines really different). Opt-in `SCORE_REGS=1` (or `score_draft.py --regs`) masks only the
immediate. Default output is byte-identical to the old scorer (checked on rows 6, 22, 23, 41, 73, 92).

Every open row of `research/plans/matching_queue.tsv`, draft scored both ways (scratch/loop13/mW/rescore.py).
Rows whose count changes:

| row | function | default | --regs |
| --- | --- | --- | --- |
| 6 | TestCDBBranchNodeCollision<CLine3> | 1 | 5 |
| 18 | CreateDestructable | 2 | 6 |
| 77 | PROFILE_UPDATE | 80 | 82 |
| 79 | CPathNodeList ctor | 52 | 56 |
| 84 | DMMorphBlendDisplayLists | 222 | 226 |
| 92 | UserInterface::DrawFragCount | 25 | 26 |

All other open rows (5, 22, 23, 26, 28-32, 37, 41, 45, 46, 51, 59, 60, 65-67, 73-76, 82, 86, 89, 90) are unchanged.
Queue score columns were left alone. Row 28's draft scores 63 standalone (queue 73 is the 12-05 re-base against
the landed path_fadevolume body; not a scorer change).
