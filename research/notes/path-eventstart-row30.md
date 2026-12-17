# Row 30 PATHI_eventstart (2,296 B): landed 2026-12-13 (loop15 mAJ)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

160 -> 0, in unit path_restore. How it closed (each step blind 0):

1. Row 28's forms first: getnode as the `#define`, choosebranch's landed declaration order, and both enter calls through
   the same `entertracknode(track, node)` helper. The line score rose (160 -> 187), but every promoted field of `saved`
   took the original's register (r31/r30/r29, r25, r21, r20, r17-r15): the two coalesced copies change the spill picks.
   The old reading ("the field webs rank differently, STUCK") was a missing pair of copies, not a ranking rule.
2. The user locals then followed plain declaration order (first declared pops first): `moving, queued, result, track,
   event, restore, direction`. 187 -> 42.
3. choosebranch's volatiles: the replay wanted +1 degree on the shifted counter word. `short count = track->counter;`
   gives it. 42 -> 4; PATHI_seeknextnode and PATHI_enternode stay exact with the same body.
4. The matrix cell. The original adds the event product (r3) to the track product (r0) without factoring `rows` out. CW
   factors `event * rows + rows * (slot * cols)` to `rows * (event + ...)` when both products are int; with an unsigned
   slot it doesn't. `cell += beat` (two definitions) keeps the sum ahead of the leader search. 4 -> 0.

findleader is declared `track` then `j` (34 lines off the other way); path_service.c takes the same body and stays exact.

Ruled out earlier (loop12 mO2, loop13 mAC2): moving the struct copy (177-551), the body as an inline (not inlined), copy
helpers for `saved` (160-560), field read order (160).
