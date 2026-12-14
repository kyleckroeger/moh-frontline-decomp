# Row 6 TestCDBBranchNodeCollision<CLine3> (2,696 B): code-exact, waiting for a ruling (2026-12-13, loop15 mAR)

Not landed. `research/drafts/pending/TestCDBBranchNodeCollision_6CLine3_.timer.cpp` is the row's draft, i.e. cdbobject_line.cpp on older local views plus the template:
0 lines, also with SCORE_REGS=1 (the draft is 1, really 5).
one_unit on cdbobject_line with it, extended to 0x80070d88 (restored again): cdbobject_line: VERIFIED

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

**Question:** docs/Remaining.md declines one-element local arrays that only steer registers. Is this one different? For: it is the
only form found that explains the original's dead instruction, the frame has room for it, and the function does call OSGetTick
in pairs with unused results. Against: it is a one-element array filled by a one-pass loop, and nothing reads it. `int t[2]` with
both passes of a loop compiles the same.

To land: move the template and its views onto today's cdbobject_line.cpp (it has CCSGVolume.h and SProfileBin.h; the pending file
still declares its own), and redraft the manifest with port_unit.py (--pool .sdata2, --weak-duplicate for the destructors of
CCDBVolBox, CPlane and CLine3). The unit then also holds push_back, the two destructors and the constructor now placed by
cdbobject_fastvec_push and cdbobject_fastvec_frame, so those two units go.

Ruled out (about 60 forms): scalar timers of every integer type and float, long long, unions, structs, constant indexes, pointers,
start/stop inlines, zeroing loops. Scalars go in the IR; struct and pointer timers leave real stores.

Row 82 SweepAllExtents has three dead `neg` in the original; one such timer loop per timer makes them appear (scratch/loop15/mAR/r82,
220 instructions against 200, so not a solution by itself).
