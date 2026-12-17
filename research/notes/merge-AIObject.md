# AIObject.cpp: 14 units -> 2, and what stops 1 (cleanup cC, 2026-12-14)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

Landed as `AIObject` (everything but the constructor and destructor) and `AIObject_ctor`. The drafts named below are in
scratch/cleanup/cC/ (not committed); everything needed to resume is stated here.

Landing draft AIObject.cpp (14 units -> 2; everything but AIObject_ctor): code exact, .rodata/.data/.sbss the same as the
image, .sdata2 pooled. aio3.cpp is the whole file in one unit (regenerate: mk_aio.py vt, then aio2/aio3 edits: the
IsObjectInLineOfSight(CAIObject*) overload replaced by CanSee). What still stops 14 -> 1 (SPAN 0x800478a8-0x8004f16c):
(AIObject.cpp is newer than aio3: the target-dropping blocks are SetTarget(0), and IsObjectInLineOfSightFromEye sits after
IsObjectInLineOfSight, which gives the original order of the height arrays.)
1. ~CAIObject expands RemoveFromGlobalList (424 B, original 324 B with a bl). Measured 2026-12-16 (cleanup dA): the compiler expands a
   function of fewer than 30 statements by itself; this one has 18 and stays a call from 30 on (12 no-op statements more make the whole
   file exact: 84 functions, 0 differ). Every form tried has 13 to 19 statements: while, for, do, for(;;), goto, switch, a pointer to the
   link, the removal inside the loop, braces and separate initialisations, a static local. The definition's place (before or after
   the destructor, at the end), an explicit inline, and the call inside up to 6 nested inline helpers change nothing; 8 nested helpers
   keep the call (the compiler's depth limit). An `inline` destructor expands it too. Twelve statements that leave no code would be invented, so it stays two units.
2. .sdata2: 0.08726646f (5 degrees, @6128) sits between UpdateTargetPosition's and TestGrenadeShot's constants but only the
   constructor uses it. INFERRED: a function standing there was stripped by the linker. FINAL (ruling 2026-12-16, docs/Remaining.md):
   no function is invented for it; the constant stays taken from the original.
UpdateTargetPosition needs a vector without a user default constructor (CAIFilterTrackVector, the fragment's old view).
