# Row 76 CreateDumpObject (1,640 B): landed 2026-12-13 (loop15 mAN)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

30 -> 0, appended to unit objcreate_dump. The nested placement new (declined 2026-11-29) is not used.

1. With `node`, `kind`, `extra` declared first and plain direct calls (the 77-line form), every colour follows from +2
   stale degree on object, type and value. The replay (site.py: +k on every web live at one point, for every point)
   shows that any two coalesced copies in object's live range give 114 of 114 nodes, so the spheres were never special.
2. The copies are in the list-node search. Written out in the function it has none. As helpers:
   - `FindFreeDumpNode()`: `if (i == 25) return 0; return node;`. Two returns = a two-definition return temporary.
   - `AllocateDumpNode()`: takes that result, replaces it with the oldest node when it is 0, and returns it.
   `node = AllocateDumpNode();` is code-exact. One helper holding both steps adds no copy with a single return
   (77) and both copies with `return node;` in each branch (exact too).
   The search helper alone fails (164): its result is tested and kept, so the copy survives as `mr`.
3. `g_fDumpObjectCollisionRadius / 2.0f`, not `* 0.5f`: CW loads the constant first for the product, in either operand
   order, and the variable first for the quotient. score.py cannot see it (relocated loads are masked); port_unit does.

Landed with it: BSGO_Dummy.h's proximity record is its real four words (CreateDumpObject builds one on the stack and
zeroes them), so CWeapon, CThrownObject and CThrownBullet no longer carry its last three words as their own members.
All 42 users VERIFIED (header_change.py).

Inert or worse: AllocateSphereVolume() for either sphere (303 for the first), sphere locals declared null at the top,
inline accessors on the script, player, weapon and mesh reads, `void*` locals for the elements.
