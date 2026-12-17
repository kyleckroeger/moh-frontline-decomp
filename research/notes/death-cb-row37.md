# Row 37 CAnimCallbacks::death_cb (1,064 B): landed 2026-12-13 (loop15 mAR)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

5 -> 0, put in front of turn_cb in unit anim_callback_init. The colours were always right; two filter-loop preheaders had
their instructions in another order.

1. Cause: our preheaders held a dead `LI i,0` (the index is replaced by the count register and a moving pointer) that takes
   a place in the pre-allocation schedule and is deleted after allocation. In the original it is gone before scheduling.
2. What removes it: backend value numbering turns a second `LI x,0` in the block into a copy of the first one, and the
   dead-code pass that follows deletes it if its value is not used. Both must be compiler temps, i.e. not the FIRST web of a named local:
   the index and the counter must both have been used in an earlier loop (loop6/cp points 3 to 5 read this, but its tests
   gave only one of the two loops an earlier web of the counter). The index must also be zeroed first (`i = 0, kept = 0`).
3. Source: one counter for all passes, copied to the bound after each:
       for (i = 0, kept = 0; i < list->count; i++) ...
       count = kept;
       for (i = 0, kept = 0; i < count; i++) ...
       count = kept;
   The copies are coalesced, so nothing else changes. The old draft used count, kept, located, kept in turn, which makes `kept`
   and `located` first webs. A random grid over both loops (about 7,000 forms) found it: the location loop came right
   whenever its counter was `count`, which has a web in the bullet loops.

Either half alone: with the index first in only one of the two loops, only that loop comes right (2 or 3 lines left).
