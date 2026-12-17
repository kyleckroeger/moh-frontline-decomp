# CVolBox::TestCollision(const CVolCapsule&, CCollision&, bool) (row 45, 0x800c290c)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

## mZ, loop13 2026-12-07: 46 -> 45 (not landed)

Probes in scratch/loop13/mZ/p (scorer scratch/loop13/mR/sc.sh; d.py `rng A B` prints both sides of a line range).
- cmpwi r30,2 fixed: `result = collision.m_result = code;` in the max update (`if (code > collision.m_result)`),
  then `if (result == 2)`. The `== 2` use is now reached by two definitions of result, so IR keeps `result = code`
  and the compare reads the copy (r30) as the original does; no code added (the second copy is not emitted).
  `{ collision.m_result = code; result = code; }` gives the same 45; `result = result;` there, or the same
  re-assignment with `if (code == 2)`, stays 46; `result = Compare(..)` without `code` 46.
- Block 2 (lines 30-56) still has no carrier. Dry (all 46, blk2 12): (eh) self-assignments of every subset of
  AxisSeparates' parameters (inert: the arguments are computed straight into the parameters); dd/ds/half as caller
  locals with C1/C4's parameter re-definitions (51-60, no copy in block 2: each re-definition is a new web); OSGetTick
  results kept as `int result = OSGetTick()` (also narrowed), `if (OSGetTick()) {}`, `t = t;`, `t -= t;`, bool
  (all removed in IR; `OSGetTick() & 0` drops the call); r as a one-trip loop / do-while / `r = eps + r` /
  `r += eps` (53); branchy header Extent(i) / Extent(i, h) for the half-extents (folded, no copy); GetAxis(0) (565);
  fabs spellings (float/double-returning FAbs, out-ref FAbsTo, named eps, Eps()). A coalescable copy needs a temp
  destination with two reaching definitions; AxisSeparates' parameters have no use after a join.
- Tail: (eh) self-assignments of b0/b1/b2 in BoxPoint are inert (variable arguments). Corner written into x/y/z
  (Fa/Fb) 95; with mN3's late separation web + cx dead-inits 55; mN3's qRD on this base 52 (tail 40, nmap feasible,
  22 nodes: chains @317-319 orig f9-f11, Evaluate products cx/cy/cz, b1/b2 loads @297/@298).

## mN, loop12 2026-12-07: 86 -> 84 on the shared headers (not landed)

The draft now includes the shared CVector3.h, CLine3.h, SClsnContact.h, CCollision.h, CVolBox.h and CVolCapsule.h
(m_basisX/Y/Z and m_halfWidth/Depth/Height for the old m_axes[k]/m_half[k], m_line, Unitize for the old
Normalize, the contact's m_normal/m_position/m_depth/m_tri). BoxPoint is a file-local inline taking the box
(CVolBox is shared, so it can't be a member). The old proof mark (m1_opening@3add1c49) is gone: the file changed.

Steps (each scored with d.py on box_dispatch.json):
- Plain respell: 197 (+4 instructions, frame +32). Bisected to the header's base-copy constructor: Evaluate's
  `CVector3 s, d; d = line.GetDirection(); s = line.GetStart();` (operator= from a temporary) keeps two extra
  16-byte copies. Copy-init (`CVector3 d = line.GetDirection(); CVector3 s = line.GetStart();`): 87 (slots
  swapped: dir at 96, start at 112); start first: 88 (slots right, dir loaded after start).
- Evaluate(const CLine3&, CVector3 d, float t, ...) called as `Evaluate(line, line.GetDirection(), t, ...)`, start
  copied inside: dir loaded first, start at 96 and dir at 112 as in the original: 86 on the shared headers. Other
  splits (both by value, start by value) 87-88.
- research/tools/alloc/preorder.py on the tail block (0x80c..0x8c8, rows 433-500): with sched.py's real pre-RA
  graph, two input-order changes give the original's order exactly: bx.z's load before the centre's x load
  (BoxPoint's products before the adds) and Evaluate's x add after its y/z parts (products first). Our named
  product locals (`float sx = t * d.x; x = s.x + sx;`) are substituted into the adds; the original wasn't.
- Products into the out-references, then the add on the same variable (`x = t * d.x; y = ..; z = ..; x = s.x + x;
  ...`) keeps them apart: Evaluate in that form = 84 (this draft). BoxPoint in the same form too
  (scratch/loop12/mN/p/eRbR.cpp) = 86, but the tail's instruction order then equals the original exactly
  (only colours differ). Scale/Add vector forms in either helper: 86-90; a copy of m_center: 198+.
- On top of eRbR, the q/r sums as compound adds (`x += qx; y += qy; z += qz; x += rx; ...`,
  scratch/loop12/mN/q/q1.cpp) put each of X/Y/Z in one register as the original does (and the operand order
  `X + rx`); score 95, but nmap finds no conflicting edge any more (all FPR colours feasible on our graph): only
  index/degree order is left. nmap WHY=1 on q1: the separation temp (@202) has to colour after the three Evaluate
  sums (orig f3; theirs f0-f2), and the X/Y/Z chains late (orig f9-f11). Reusing `len` for the separation: same.
  `x += qx + rx`: 99; compound forms on this draft (eRb0): 96.
- Separation spelled in the function (`sqrtf(SegmentBoxSqrDistance(..)) - radius`, several forms): 116-142.
- Evaluate returning a CVector3 (by-value result into a named local): 205.

Left in this draft: first-block pair swaps (rows 30-56, dF's c8 pick), projection colours (311-321), compare
colours and the `cmpwi r30,2` on the result copy (412-431), tail colours. Next lever: the q1 form is
colour-feasible; fitF_greedy.py on its tracer record (scratch/loop12/mN/q1_tr.json, q1.nmap) to name the index
moves, then look for a source form that renumbers the separation temp below the Evaluate sums.

## mN2, loop12 2026-12-07: 84 -> 50 (not landed)

Probes in scratch/loop12/mN2/ (s/, pp/, t/, b/, k/, w/, x/; scorer d.py/sc.sh copied from mN).
- Separation through an out-reference (`inline void SegmentBoxDistance(.., const float& radius, float& sep)`,
  `float separation; SegmentBoxDistance(.., separation);`, family (cy)/(db)): the separation is a user local
  (index 38) instead of SegmentBoxDistance's return temp (@202): fsubs/fcmpo/stfs colours exact. 84 -> 69; with
  mN's eRbR BoxPoint (products into the out-references, then the centre adds): 60 (eAbR 64, eRbA 66, others 69-88).
  Declaration placement of separation/cx/bx has no effect in any form.
- Projection: the three dots first, the fabs after, in 0,1,2 order (`a2 = s2.Dot(n); a1 = ..; a0 = ..;
  a0 = (float)fabs(a0); a1 = ..; a2 = ..;`): the fabs values become later webs and colour after the dot temps: the
  projection block (311-321) is exact: 50. Other fabs orders 50-88; the six orders of the s2/s1/s0 blocks 60-88
  (210 stays); fabs in the proj sum 71.
- Left at 50: first-block pair swaps (c8 pick, unchanged), `cmpwi r30,2` (CompareR out-ref, result/code
  splits: 50-170), the tail's X/Y/Z chains (nmap STUCK: 54@318/55@317 need one register; orig X + rx operand order).
- The q1 compound adds on this base: 95 (feasible on our graph; the separation user local now colours too early).
  fitF_greedy on that record (scratch/loop12/mN2/tq1_greedy.txt): the separation's index must sit at 51.5-52.5,
  i.e. a late web numbered after the Evaluate sums (@314-316) and before BoxPoint's X web (@317): +29 nodes, then
  all but ~20 colours. No natural carrier found: reusing len/lenSq/inv/a0/a2/h0 (declarations hoisted) adds 3-8
  instructions (271-553); a struct-field wrapper (`struct { float d; } sep`) 76/85; writing into contact.m_depth 157.
  Lead: a form whose variable's FIRST definition lies between Evaluate and BoxPoint and whose later web holds the
  separation (as DrawNode's dead initialiser, which still waits on its policy question).
- 50 -> 46: BoxPoint takes two sets of out-references, the corner (`tx = b0 * X.x; ..; tx = c.x + tx;`, caller
  locals tx/ty/tz) and the point (`x = tx + qx; x += rx;` per axis, scratch/loop12/mN2/z/T4.cpp): each chain in one
  register with the original's `X + rx` operand order, separation colour kept (T1 interleaved 47; `x = tx + qx + rx`
  53; corner accumulated with += then `x = tx + rx` 87; products as inline locals (Pi/Pc) 59-70, schedule moves).
  nmap on T4: STUCK, 22 nodes: the corner's late webs (@317/@318, orig f9/f10) need f8 held by a neighbour our
  graph lacks. Other probes: CompareR out-ref / result-code splits for `cmpwi r30` 50-170; fabs orders 50-88.

## mN3, loop12 2026-12-07: 46 kept (no improvement)

Probes in scratch/loop12/mN3/ (a/, s/, r/, e/, g/, rz/).
- Dead initialisers (dq) alone do nothing for the separation: `float separation = 0.0f;` (and cx/cy/cz dead-initialised
  before it) leave it a single-web user local (index 38): a dead first definition only reorders variables that
  already have two real webs. `sep = sqrtf(sq); sep -= rr;` is copy-propagated into one web too.
- A real first web: `sep = radius; sep = sqrtf(sq) - sep;` in SegmentBoxDistance makes the separation a late web
  (q1 base: 95 -> 85). With cx/cy/cz dead-initialised just before `float separation;` (their first definitions now
  precede the separation's) the separation's late web is numbered between the Evaluate sums and BoxPoint's X web,
  as fitF_greedy asked: q1 95 -> 53 (scratch/loop12/mN3/r/qRD.cpp; compare colours exact, nmap feasible, 22 nodes
  left: the Evaluate products, the X/Y/Z chains, the normal's LengthSq temps). Dead-init orders: xyz 53, others
  57-65; subsets 64-77. On the 46 form (bRD) and every mN2 probe the same pair gives 46-50 (nmap still STUCK on the
  corner webs).
- fitF_greedy on qRD (scratch/loop12/mN3/qRD_greedy.txt): only +3..+8 steps (Unitize's squares 319/320 next to 317,
  which are header code; o.Scale's product 313 -> 32.5; 307 -> 32.5). bx/by/bz dead-initialised (95-116), BoxPoint
  before Evaluate (78), interleaved q/r adds (56): no gain.

## mR, loop13 2026-12-07: 46 kept (no improvement); first block diagnosed

- First block (lines 30-56, 12 of the 46): research/tools/alloc/postreplay.py (box_dispatch, block 2, start 20) replays a
  post-allocation schedule of our block 2 and gives the original's order exactly (12 -> 0). So the original's first
  block was rescheduled after allocation (some pcode inserted or deleted there between the passes) and ours is not:
  our block 2 has no MR/FMR and nothing deleted. The pre-RA order is already right, which is why dF's c8 search found
  no single change. Needed: an edit that puts a coalesced temp->temp copy or a backend-dead pcode into block 2 and adds
  no code. Tried without effect (blk2 stays 12 or code breaks): r spelled per call or inside AxisSeparates, a radius
  inline, `r = eps + r`; dead inits of result/sep (removed in IR); OSGetTick's result through inlines, named or
  narrowed; `ds += dd`, `half = -half`, a named fabs local in AxisSeparates; dots in caller locals or before the dir
  copy; start/dir as references or temps; diff through a returning inline or a struct copy (memory copies, 559-568);
  box_line's Clip form AxisSeparates(axis, offset, dir, ...) by value (565-604) or by reference (88); line declared
  first or unnamed; mixed d.c/d.v or Dot(x, y, z) spellings of one dot (IR still CSEs the basis loads).
- cmpwi r30,2: `if (result == 2)` with or without `code` still compares Compare's return temp: IR propagates
  `result = code` through the two-predecessor block; the original's cmpwi reads the copy. Not solved.
- Probes and scorer (blk2/mid/tail split) in scratch/loop13/mR/ (not committed).

## mAL, loop15 2026-12-13: 45 -> 12, tail solved

Tools: research/tools/alloc/colobj.py, fclimb.py, idxclimb.py, degfit.py. Scores below are lines; `order` is colobj's.
- The climber took the inline BoxPoint form from 45 to 29 and stopped there with every seed. idxclimb.py: b1 * Y.z has to rank
  below the corner's webs, which a local of an inline cannot. So the box point is written in the function. Evaluate stays an
  inline, because its by-value direction and its start copy have the right stack slots only there.
- t and b2 have to rank low too. `float w2 = b2;` is dropped; `float w2 = ((float*)&b2)[0];` gives the float its own web.
- At 28 lines one web wanted f10 with f8 free and no neighbour in f8 that could block it. The original's y value after the
  first sum is in f10 too, next to f8: the two are ONE variable. With `by`/`bz` (then `bx`) accumulated from the first
  product to the last sum: order 11 -> 5.
- `separation` declared after cx, cy, cz (order 3 -> 2) and the products of cy and cz in inline locals: 12, all colours
  exact.
- Block 2 is all that is left. No form tried puts a copy or a dead pcode there: 64 ways to use or drop OSGetTick()'s
  result and 26 more through empty inlines and profiler-like classes; its declared type (9); start, dir, diff and line
  access (about 30); the radius sum (18, with helpers that change their parameter); fabs helpers (about 40);
  AxisSeparates' parameters by value, reference or const (81) and as double (48); its result type (12); 1,680
  combinations that change dd, ds and half in its branches; 960 with the dots in shared locals, as arguments or
  through helpers. Scripts: scratch/loop15/mAL/t45b.py to t45J.py (not committed).

## Landed 2026-12-14 into unit box_dispatch (12 -> 0)

Row 6's dead timer closes the first block: `int ticks[1]; for (int k = 0; k < 1; k++) ticks[k] = OSGetTick();` at the top and
`ticks[0] = -ticks[0];` after the radius sum. The array outlives the IR optimizer and leaves a dead instruction in block 2, which
the pass after allocation deletes; the block is then scheduled again, as postreplay.py had said. The second step is a guess, since
the original calls the clock once; a zeroed timer with `-=` stays at 12. The maintainer accepted dead timers on 2026-12-14
(docs/Remaining.md). research/notes/testcdb-line-row6.md explains the mechanism.
