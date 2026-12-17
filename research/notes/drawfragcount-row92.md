# Row 92 UserInterface::DrawFragCount (2,212 B): 23 -> 0, landed 2026-12-13 (loop15 mAT)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

Merged into unit UserInterface_score, which now compiles with `-inline auto,deferred` and holds its functions in reverse order
(DrawScore, DrawViewportEdge, DrawFragCount): that gives the original's text order and its order of function statics in .data, with
DrawViewportEdge's unused `static char buffer[255]` (`buffer$836` in the original's symbols) between DrawScore's and this function's.

Every earlier run read `&g_viewport` (GPR) and the first name loop's int-to-float constant (FPR) as "codegen temps that need a
user-local number". Both were already right. The webs numbered around them were wrong, because the draft named or cast values the
original did not. Found by moving the OTHER nodes in the replay (sim3.py), one to three at a time, with the two suspects fixed.

1. **FPR, 23 -> 15:** give `halfW` a codegen number and the constant gets f29. So the half sums are not locals:
   `x = (int)(originX * screen->GetWidth() + (viewWidth * screen->GetWidth() - (..)) / 2.0f)`, and the same for y. The background block
   then follows from the declaration order of the float locals.
2. **GPR, 15 -> 0:** nameWidth and scoreWidth had to be numbered above the address temp. `nameWidth *= screen->GetWidthScale();` instead of
   `nameWidth = (int)((float)nameWidth * screen->GetWidthScale());`, for both, does it. The sum is `nameWidth + scoreWidth + 48`: with
   `scoreWidth + nameWidth + 48` the score was 15 with a hidden swap (`mix` 2 in objective.py; the registers of the two sums disagreed).

`ViewportView* viewport = &g_viewport;` stays a plain pointer local, bound to its ADDI temp. A value use of it (`vp ? vp : vp`, an argument)
also gives the right colours but always leaves an `mr` the original doesn't have, so it was never a user-numbered local.
The `(int)`/`(float)` casts in the two maxima aren't needed either (`nameWidth = nameWidth < w ? w : nameWidth`).
Unexplained: the three discarded calls (GetWidth, GetWidth, GetHeight) after the pointer. The original makes them.
