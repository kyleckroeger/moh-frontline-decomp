# Row 82 CScene::SweepAllExtents (scene.cpp, 0x800d8bac, 800 B): LANDED 2026-12-14 into unit scene_sweepall

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

Found by loop15 mAQ (2026-12-13), 185 -> 0; the maintainer accepted the one-pass timer loops on 2026-12-14. The loops are
`for (int k = 0; k < 1; k++) t0 -= OSGetTick();`. They give exactly the original's three dead `neg`s in r29-r31 and its 32-byte
frame, so the draft's invented `volatile long pad[4]` is gone.

The unit uses the shared headers. ISceneNode.h's SExtentData got `value` at +8 (the sort key) and DwiContainers.h a declared
`list<T>::sort()` and `list_iter::operator--`; the unit defines the sort and SExtent's `operator<`. All 231 users of the two
headers stayed VERIFIED (header_change.py).

## What the score needs
- **Timers:** three `long` locals declared t0, t2, t1. The loops are needed on the three second-half starts (`-=`) only. On
  the first three starts alone they do nothing (193). Leaving out any one of the three gives 186 to 196. Any loop that runs
  once works, also inside an inline helper; `if (1)` and a helper without a loop do not (193).
- **list::sort, which uses no disputed form:** the first pass walks an iterator, the second a node pointer with an iterator
  `q` stepped by `--q`, and `head = &m_head` is a named local. With the timers solved, this took 54 to 0. It does not help
  the 185 draft on its own (187).

## Ruled out
- About 700 array, zeroing-loop and helper timer forms: they give the three `neg`s but store the timers to the stack.
- 2,016 self-assignment forms (four types, scalar and array): no `neg` at all.
- One loop over two axes, with the two lists and the two pair vectors as arrays (12 forms): the compiler does not unroll it.
