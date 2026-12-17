# Row 28 PATHI_seeknextnode (908 B): landed 2026-12-13 (loop15 mAJ)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

64 -> 0, in unit path_restore. How it closed:

1. The original colours the nine words of the saved track's tail (codegen temps) before `pfstate->nodeindex` and
   `nodes` (IR temps). Both groups are in simplify sweep 2 only when the IR temps are one degree lower than in the old
   draft, where nodeindex/nodes sat at 29 (K = 29) at their visit and fell to sweep 3.
2. With getnode as the accepted `#define`, `long next` made the IR keep a converted copy of `track->play.node`, live
   from before the copy to the choose-branch test. `int next` removes it: the whole tail region is one degree lower and
   the function is blind 0. The line score got WORSE (62 -> 94), because track and direction then left sweep 3 early.
3. A simulated +1 degree on exactly track, direction and the saved fields gave 101 of 110 nodes. One coalesced copy at a
   point where only those are live does it: the enter call through a small returning helper,
   `entertracknode(track, node)`. 94 -> 20.
4. The last 20 lines were choosebranch's declaration order: rec, branches, track, next, i (assignments after). 30
   orders give 0, and PATHI_enternode stays exact with them.

Landed with it: getnode is the same `#define` in path_fadevolume, path_queuenode and path_serviceproject, choosebranch
has one body in both users, and PATHI_enternode is declared `int` everywhere (same code as `short`).
Tools: scratch/loop15/mAJ/sim.py (degree and index hypotheses on an nmap DUMP), tq.py (visit degrees per source).
