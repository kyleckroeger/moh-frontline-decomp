# Row 18 CreateDestructable (2,028 B): landed 2026-12-13 (loop15 mAN)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

2 (6 with SCORE_REGS=1) -> 0, appended to unit objcreate_createplayer.

1. The old draft got its ranks from two const copies of the parameters (`c_param`, `c_trigger`) and lost the direct
   placement-new form (`box = new (alloc) CVolBox`, `mr.` then stores through r3). Without the copies and with the
   direct form the line score is 57, but the replay then needs only one coalesced copy (+1 or +2 stale degree) at
   nearly any point where trigger, param, core and script are live: 48 of 48. A draft's devices can hide how close the
   plain form is, so replay the plain form too.
2. The copy is in the file's own AllocateBoxVolume (0x8003c254), used for the world box as in CreateRootHierObject:
       CVolBox* box = (CVolBox*)g_pVolumeAllocator.GetFreeElement(true);
       return new (box) CVolBox;
   The typed element leaves one coalesced copy when inlined. `return new (alloc) CVolBox;`, a `void* memory` local and
   a named result all leave none (57).
3. AllocateBoxVolume has this one body in all three fragments that compile it (objcreate_volumes, where it is placed,
   objcreate_swap and objcreate_createplayer); all stay byte-exact (accepted 2026-11-29: respelling an inline body
   when every user takes it).

Inert on the plain form: destructable allocation and list-link helpers (5 forms), box helpers returning the new
expression directly or through a result local. Worse: helpers with a null test on the element (153-389).
