# Row 89 BIFunc_PlayerScreenFlash (bsbifunc.cpp, 0x80030658, 388 B): landed 2026-12-13

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

39 -> 0 (loop15 mAQ), appended to unit bsbifunc_death. No by-value `operator=` (that form stays declined and is not needed).

The original builds the `from` colour first, at 16(r1) with a copy at 20(r1), then `to` at 8 and 12. One `Set(to, from, time)`
call can't do that: arguments are built right to left, but the first argument gets the highest slot. Two setters were known
to give the slots, and were given up because their load order was wrong (83 lines).

**What was missing:** all nine script arguments are read into locals first. The original loads every argument before its first
store, because stores to the fade object may alias the script stack. Then:

    g_screenflash.m_time = 0.0f;
    g_screenflash.SetFrom(CColor(fromR, fromG, fromB, fromA));
    g_screenflash.SetTo(CColor(toR, toG, toB, toA));
    g_screenflash.m_duration = duration;

CFaderControl.h already had `SetFrom(CColor)` by value, inferred from Moh2.cpp; `SetTo` (inferred) is its counterpart. With
`m_to = CColor(...)` instead, 87 lines differ. 2,848 spellings of the single-call form never went below 39.
