# YUV_WriteRow (row 44, 0x801083dc, 620 B): landed 2026-12-07 (loop13 mR2)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

Lands into unit swvideodisplaylist (src/game/swvideodisplaylist.cpp; .text now 0x801080c8..0x80108648, extab and
extabindex grown by one record each; YUV_WriteRow is file-local, binding 0, no longer a local external).

History: parked 2026-10-14 (260 raw); tier B 2026-12-05 (bB) 45 -> 6 by a statement-order climb of the two
four-word groups (scratch/loop9/bB/climb44b.py). The last 6 lines were one register pair in the prefix loop's Put:
the y0 load in r6 and the packed word in r7, the original the other way round. nmap called it STUCK.

Closing form (scratch/loop13/mR2/yv/p_a.cpp): Put writes the packed word through `unsigned int& p`, passed the
caller's `a` (a, b, c, d declared at function level instead of inside the group block). The prefix loop's word
becomes a web of the reused variable, numbered after the y0 load, so it is coloured first and takes r6. `d` also
gives 0; `b`/`c` 75-91; giving the y0 byte to the out-reference instead 19-104. Rule: matching-rules.md, "An
inline's loop counter as an out-reference..." (the result-word paragraph).
