# Row 6 TestCDBBranchNodeCollision<CLine3> (2,696 B): LANDED 2026-12-14 into unit cdbobject_line

Form found by loop15 mAR (2026-12-13); the maintainer accepted the dead timer on 2026-12-14. The unit uses the shared CPlane.h and
CCDBVolBox.h, and replaces cdbobject_fastvec_push and cdbobject_fastvec_frame (the weak members are emitted with the template).

The difference was the order in the `__construct_array` argument block. In the original one more instruction, the copy of
OSGetTick()'s result, stood in that block when it was scheduled, with a user that was dead. It held back the first write of r3;
the dead-code pass after allocation then deleted it. So the function's first and last OSGetTick() were a timer whose arithmetic
outlived the IR optimizer:

    int t[1];
    for (int k = 0; k < 1; k++) t[k] = -OSGetTick();
    ...
    t[0] += OSGetTick();

The loop is unrolled after the IR has split arrays into scalars, so the timer stays until the back end turns the array into
registers. The slot it leaves (8 to 16) is unused in the original's frame too.

Ruled out (about 60 forms): scalar timers of every integer type and float, long long, unions, structs, constant indexes, pointers,
start/stop inlines, zeroing loops. Scalars go in the IR; struct and pointer timers leave real stores.
