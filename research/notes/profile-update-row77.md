# Row 77 PROFILE_UPDATE (0x800f3578, 980 B): landed 2026-12-07 (loop13 mAC) into unit debug_prof

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

History: 196 (index) -> 113 -> 88 (harvest1, unfused cube) -> 82 (knots2, hoisted locals) -> 80 (bB, `/ 128.0f`,
pointer setup order) -> 80 (mZ, scratch/loop13/mZ/p/pu_L1.cpp: the six `hist->m_valueN = g_HistoryCursor;` stores
direct, the pointer assignments inside the k loop so the IR hoists them into the original's preheader order) -> 0.

What closed it (mAC, scratch/loop13/mAC/): with L1 every remaining difference was colour. An exact GPR replay of
the tracer graph (scratch/loop13/mAC/gmove.py: mX's imove.py with K = 29, volatile r0,r3..r12, then callee
registers taken lowest-obtained first; 141/141 nodes) with nmap's ambiguous IV bases fixed from the asm (@117 hist
-> r12, @118 bins -> r31) said the original pops j and the five short pointers BEFORE the two IR induction temps:
their indices must sit above the '@' band (49..60, below the first codegen temps), which no user local can reach.
Inline-expanded locals sit exactly there. So the k-loop scan is an inline `ScanHistory(SProfHistBin* hist)` whose
locals are declared max3, min3, max2, min2, max1, j (the reverse order; the forward order gives 29). Draft 80 -> 0,
and 0 in the unit (deferred inlining, RTTI on).

Dead ends on the way (same session): naming hist/bins as explicit pointer locals with `hist++`/`bin++` gets the
colours (indices in the user band below j and the pointers) but keeps `mr` copies from the address temps (a named
local is coalesced only with a physical register) and a named `&hist->m_bins[j]` keeps its +12 apart.

Port notes: written on the shared SProfileBin.h fields (m_time, m_field0c, m_field10, m_count, m_parent); the
original compares the three counters signed (cmpw), so `value` is an `int*` over the unsigned fields with `(int)`
reads. The unit's .sdata2 pool gained PROFILE_UPDATE's constants (port_unit --pool .sdata2 redrafted the manifest).
