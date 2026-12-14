# Row 74 DMClusterSkelTraverseHeirarchy (dmcluster.cpp, 0x800f53c0, 604 B)

loop15 mAQ, 2026-12-13: 6 -> 0 in the scratch harness. **Not landed: the form needs a ruling.** The form is research/drafts/pending/DMClusterSkelTraverseHeirarchy.unrolled.cpp; the main draft stays at 6.

## What the original shows

`lfs f0; stfs x4; lfs f0; stfs x4`: both bound constants are in one virtual register. In straight-line code the compiler
gives each constant its own, so the second load moves up beside the first (the old 6 lines; fitA2's proof holds there).

## What closed it

1. One float variable set in a two-pass loop that the compiler unrolls completely: `bound = K; for (j = 1; j >= 0; j--) {
   fill; next vector; bound = -K; }`. Both loads then write the same register. `bound = -bound` leaves an `fneg`.
2. That alone gives 3: `addi r24,r24,1` (`depth++`) sinks below the argument copy of TransformPoint. In the four builds
   dumped, it stays in place only when depth's virtual register has the same NUMBER as one of the two floating-point
   temporaries of that copy (43 and 42/43), and sinks otherwise (45 or 43 against 38/39). The register class seems not to
   be checked. The loop removes four float temporaries; `minimum->Set(low...)` and `maximum->Set(high...)` add them back.

## Why it is a question

The form at 0 moves from `low` to `high` with `v--`. They are two separate locals, so this is undefined behaviour and only
works because the frame puts `high` just below `low`. A build with another compiler (the port) could write elsewhere.

Defined spellings, all with the same loop:

| Form | Score | What is left |
|---|---|---|
| `v = &high` at the end of the pass (also `next`/`swap` pointers, `float*`, references, about 300 spellings) | 8 | the loads of the two final copies move above the stores |
| `CVector3 bounds[2]` or `struct { high; low; }` with `v--` or `v[j]` | 37 | registers exact; only frame offsets: `pos` lands below the bounds, in any declaration order |
| the same with `pos` as a third member | 138 | colours |
| `j ? &low : &high`, a table of two pointers | 124+ | not unrolled the same way |

A defined form would need the array's register result with the original's frame, or `v = &high` without the moved loads.
