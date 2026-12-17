# Row 41 CQuaternion::Multiply (0x8009174c, 164 B): landed 2026-12-12 (loop14 mAH)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

Landed into unit quaternion (since 2026-12-14 the whole file). The last draft
(26 lines, statement climb over member reads and named products) had the wrong operand order in the three final
adds and an nmap STUCK colouring. Steps, each checked with scratch/loop13/mU/sd.py:

1. The original's final adds are `fadds d, (n+a), b` with b a product: by the leaf-first rule (mQ3) n+a is a named
   variable, so the vector part accumulates: `nx += ax; ... nx += bx; x = nx;` (one variable carries all three
   values, which is also what puts the result in nx's register; a separate `x = nx + bx` sum was STUCK).
2. `float bx = q.x * w;` is substituted into its add (emitted there); through the draft's Mul helper
   (`Mul(q.x, w)`) the product is emitted at its statement (preorder.py GREEDY named the moves): from here on the
   instructions, operand orders and schedule are the original's and only FPR colours differ (29).
3. nmap: the member and q loads were CSE webs (colour order wrong); copying them into locals (x1 y1 z1 x2 y2 w1,
   z2 = q.z, w2 = q.w) makes them user locals, and ax (x1 * w2, original f10) too with `ax = x1; ax *= w2;`
   (through Mul it is a web, 22). psim.py's declaration climb: x1 y1 nz z1 x2 y2 z2 ax nx ny w1 w2 -> 9 lines
   (plain temps only).
4. The remaining temps: nw is single-use, so its expression is generated at `w = nw` and its temps are numbered
   there (after every cross product when the store is last). fullperm/tperm (scratch/loop14/mAH) showed y1*x2
   (nz's product) must be the last temp and nw's before nx's/ny's: storing w right after computing it, before the
   cross terms, gives 0.
