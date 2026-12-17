# Row 67 CFont::DrawTextCentered (416 B): 8 -> 0, landed 2026-12-13 (loop15 mAS)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

The old exact form needed an inlined DrawText that declares scaleY first; the standalone DrawText and DrawTextCenteredF need
scaleX first. The body was never wrong: the caller was.

- On the allocator graph (colobj.py, degfit.py with IDX=1) the landed body gives scaleX f29, scaleY f28 as soon as the viewport
  reads and the width product are popped before the inlined DrawText's locals. User locals always pop after them (120 declaration
  orders: best 8-9), locals of an inline expanded earlier pop before them.
- So the viewport centre is computed in an inline, `ViewCenter(screen)`: 8 -> 5, and 2 with `center` declared, then `width`, then the
  viewport values.
- Left was the width product's operand order. `(float)w * viewWidth` puts the variable first; a value-returning `Mul` gives the order
  but renumbers the product (5). An out-reference helper, `Product(a, b, r) { r = a; r *= b; }`, gives it without a new number: 0.
- The result must go through `center` (`center = ..; return center;`); returning the expression is 106 lines.
- DrawTextCenteredF takes Product too (in place of its `Mul`) and stays exact. It does not take ViewCenter (9 lines).
