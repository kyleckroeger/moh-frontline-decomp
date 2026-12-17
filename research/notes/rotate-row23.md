# Row 23 CMatrix::Rotate (matrix.cpp, 0x800904e8, 376 B): landed 2026-12-13

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

15 -> 0 (loop15 mAQ), appended to unit matrix_rotate, which ends where Rotate starts. Only FPR colours were open; about
67,000 earlier steps on the line score had given nothing.

1. **What the colours need** (mV2, loop13): `s` is coloured first, then t*y and s*z, then 1.0f, then y, the x products, x, z.
   The 1.0f was a codegen temp, which is always numbered above every IR value, so no order could place it.
2. **A cast self-assignment keeps a constant as a variable.** `one = 1.0f; one = (float)one;` emits no code, and the one load
   becomes a web of its own. It works on an inline's parameter and on a local; the local then ranks by its DECLARATION
   position. Plain `one = one` on a local is propagated. Same class as MemoryCardGC.cpp's `result = (int)result;` (approved 10-23).
3. **Numbering of nested inlines** (higher colours first): locals of the outer inline, its kept parameters, locals of the
   inner inline, its kept parameters, then the late CSE temps. So `s` is kept as a parameter of the outer RotSin, the
   products are locals of RotRows, and axis.x is RotRows' kept parameter. A value that is also used outside the helper
   is not kept.
4. With that, the body is ordinary: every product named, assigned once, used as named. A short climb over declaration and
   statement order alone (2,297 steps) went from order 2 to 0.

Way there: the scores rose before they fell (15, 26, 12, 9, 5, 10, 0 lines) while `order` went 23, 26, 17, 10, 5, 2, 0.
CMatrix::BuildRot (matrix_translate) is unchanged; Rotate has its own copy, per the 2026-12-05 ruling.
