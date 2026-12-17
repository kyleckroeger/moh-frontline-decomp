# Row 59 aim_cb (0x8005e9ec, 2,264 B): landed 2026-12-07 (loop13 mAE) as unit anim_callback_aim

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

History (queue row 59 has the full list): 18 -> 8 (mA, shared CVector3.h) -> 2 (mD, Q14 reference local `tr`) -> 0 (mAE).

## loop13 mAE, 2026-12-07: 2 -> 0, landed (probes scratch/loop13/mAE/, notes.md there)

- What closed it: both weight loops walk a named float pointer, `for (i = 0, w = weights; i < 5; i++, w++)`
  reading `*w` (event 0) and the same with `v` (event 2); `float* w;` declared after `weights`, before `i`;
  `float* v;` declared just before `memory`. No added code.
- Why. The IR dump (ird2.py) shows the case-0 preheader as `i = 0; @234 = index; @235 = memory; @236 = weights`:
  the IR appends IV initialisers in creation order (body order), and the '@' band numbers later-created temps
  lower, so an IR weights IV is either inserted first or numbered below index's, never both. A user statement
  `w = weights` before the loop puts w's ADDI first in the block (the pre-RA picks MR, ADDI w, ADDI index, LI: the
  original's order). gmove.py replays on the nmap DUMPs then said: w must sit above i in the user band (declared
  before i; the reverse-declaration order puts it at 42.5) and case 2's weights pointer must also be a user local
  between memory and filter (43-47.5), else case 2's three IV colours shift by one (r25.. instead of r24..).
- Not taken: the shared CMatrix.h (by-value GetRight/GetFront/GetUp) gives 489, so the unit keeps its own CMatrix,
  ISceneNode and AI views. Two loop counters (IR merges j into i), reordered bodies (c1 11, colours rotate).


## loop12 mP, 2026-12-07: no gain (probes scratch/loop12/mP/, notes.md there)

Left: the preheader `addi r24/r30` pair (block 37: pre-RA input LI i / ADDI index / MR slot / ADDI weights,
picks MR, ADDI index, ADDI weights, LI; the block is not rescheduled after allocation in our build).

- The out-reference loop counter (BSFileReadClass lever): the case-0 loop in an inline taking the function's `i`
  as `int&` (`for (i = 0; ..)` or `i = 0; for (; ..)`): 2, inert.
- Pointer-increment forms in that inline create weights' IV first (preheader order right) but rotate the three
  callee colours: `*weights++` 11, `*index++` 10, both 15, slot array by value 8-9.
- nmap + fit on the `*weights++` form: colours feasible; the only single change that fixes all three is the FIRST
  FindAim call's loop counter (`li r4,0` at 0x168, temp @111) numbered after the second call's counter (index
  67.5-91.5). Out-reference counters on the function's `i`, a new `unsigned int j` (calls 0, 0-3, 0-3 + centre,
  1-3) and the unused `event` parameter: 17-50. No int variable is live before the first call, so the counter
  cannot be a later web of a reused variable here.
