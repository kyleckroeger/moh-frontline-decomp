# Row 31 _AnimTranDoTransition (1,740 B): 30 -> 0 (2026-12-13, loop15 mAS)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

Landed in unit animtran_quickscan, which it follows directly (0x8006862c), now `_AnimTranQuickScan` and `_AnimTranDoTransition`.

What closed it, in order:

1. The channel scan is not an inline. Both scans ("heaviest running channel of a state") are written out in the caller with the same text
   and the same locals; as an inline's, the locals take numbers above the first FindTransition's and pop before it (30). One scan in the
   caller and one through the inline (23) is the declined "two bodies of one inline" form; with both written out there is no inline, so
   no second body. `state = slot->state` is a local, or the second call reloads it.
2. `int count` and `i < (unsigned short)count`: the count's conversion is hoisted by the compiler and gets a late number, so the two
   counts pop last (23 -> 13). With `unsigned short count` they take r17 too early and everything after shifts.
3. `hold` declared before `frames` in StartTransition (13 -> 4).
4. The transitions at the old channel's position go through a helper that takes the channel (FindChannelTransition): its `anim` and
   `position` are then read in the original's registers (4 -> 0).

`unsigned short i;` has to come first among the locals; most other orders are exact (search: scratch/loop15/mAS/i31.py, j31.py).

One FindTransition body serves both functions: it takes the number of the file the `from` animation is in (`key = file | 0x8000`);
_AnimTranQuickScan passes 0, and its own body had that folded. `AnimChannel_t::anim` is `short` (read with lha here; the other files only
store it), changed in AnimRuntime.h.

Inferred, not original: AnimTranData_t, FindTransition, FindChannelTransition and StartTransition.

Ruled out on the way: prev/next named locals with their fields (+13 to +300), `int`/`unsigned long` counts or masks in the inline form
(38 or more), int frames/hold (51 or more), a helper taking `next` (no change).
