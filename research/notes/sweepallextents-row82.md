# Row 82 CScene::SweepAllExtents (scene.cpp, 0x800d8bac, 800 B): a 0 form, not landed

2026-12-13, loop15 mAQ. 185 -> 0 in the harness (200 of 200 instructions). The source is
research/drafts/pending/SweepAllExtents.onepass.cpp. The draft in research/drafts stays at 185. It has not been compiled
inside a unit.

**Question for the maintainer:** are one-pass loops (`for (int k = 0; k < 1; k++) t0 -= OSGetTick();`) around a profiling
timer acceptable? It is the same question as for TestCDBBranchNodeCollision (testcdb-line-row6.md).

- For: they give exactly the original's three dead `neg`s in r29-r31 and its 32-byte frame, so the draft's invented
  `volatile long pad[4]` goes away. A timer macro with a loop in it would expand like this.
- Against: the loops do nothing, nothing reads the timers, and no symbol or string points to such a macro.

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
