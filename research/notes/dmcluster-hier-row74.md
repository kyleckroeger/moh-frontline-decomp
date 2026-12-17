# Row 74 DMClusterSkelTraverseHeirarchy (dmcluster.cpp, 0x800f53c0, 604 B)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

**LANDED 2026-12-14 into unit dmcluster_init** (since the same day the whole file, unit dmcluster, compiled `-inline auto,deferred`; the guess is still needed there) with the guarded step of "Second session" below (`if (depth--) depth = 0;`), which the
maintainer accepted as one marked guess. The pending files are deleted; the rest is history.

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

## Run 9 (loop16 nB, 2026-12-14): still 6, what the original must and can't be

No form landed. The pending unrolled form was checked for the first time beyond the scratch scorer: linked at 0x800f53c0 with the
original's symbol addresses, all 604 bytes are identical (scratch/loop16/nB/bytes.py; not one_unit). The draft differs in 7 words.
So the constants (0.0f at 80351190, 7f7fffff at 80351194, ff7fffff at 80351198), their order and every other relocation are right.

**The file was compiled `-inline auto,deferred`, source in reverse order.** The `@N` label gaps say so. Under `auto` a trivial function
costs 3 labels more; deferred, DMClusterShutdown, DMClusterInit and the static initialiser give the original's gaps exactly
(2, 3, 2; `auto` gives 5, 7, 2). It changes no code here: 1,302 older variants of this row score the same both ways. It matters for
a whole-file merge. Tool: research/tools/labels.py.

**The label count measures the source.** Original gaps: DMClusterSkelTraverse 22, this function 59, SynthesizeMatrices 43.
- SkelTraverse: the landed body gives 19. With the stack calls as nested CMatrixStack inlines (`_dmeshStack->RotateY(0.0f)`, whose
  body is `Current().RotateY(angle)`, likewise PreTranslate, RotateX, RotateZ) it gives 22 with the same code.
- SynthesizeMatrices: the landed body gives 21, so about 22 labels of inlines are missing from it. Not looked at.
- This function: draft 57; draft with one fill helper per bound 59; pending form 67, or 59 with `low.d.v[i]` in the bounds test.
  The count alone therefore neither proves nor excludes the two-pass loop.
- Costs measured (deferred): inline call 1, `if` 1, `if/else` 2, loop 2, unrolled two-pass loop 8, by-value CVector3-like copy 3,
  an inline returning a constant 0.

**`low`, `high` and `pos` are three separate 16-byte objects.** assign_locals_to_memory (0x4f8e60) gives slots in strict size
passes, so a 32-byte bounds object always lies above the 16-byte `pos`; the original has `pos` above both. One 48-byte object with
`pos` in it fails too: an address at an offset inside an aggregate is hoisted out of the loop (7 spellings, 139-144), and the
original recomputes `addi r4,r1,80` in the loop. So `v--`, `v[j]` or a walk over one array or struct can't be the defined form.

**Nor did the original step a pointer with `v = &high`** (the 8 forms). The pointer survives the loop, which puts `low` and `high` in
the alias set of `*minimum`; every final load then gets an edge to every store (scheduler dump), and the original's
`lfs x; lfs y; stfs x; lfs z; ...` is impossible. The bounds were accessed directly.

**What is left.** The second `lfs` must not be ready before the first four stores. Two ways:
1. One register for both constants. Straight-line variables are always split or propagated (self-casts, unions, embedded
   assignments, one-pass loops, conditionals that fold: about 155 forms, best 6).
2. A block boundary between the two fills that the pre-allocation merge (0x4ffe20) refuses and that leaves no code. With the
   peephole off, two plain loops `for (i = 3; i >= 0; i--) low.d.v[i] = FLT_MAX;` do this, but the prologue then differs. The merge refuses
   on: more than one edge into or out of the block, an instruction flagged 0x100 or 8 (inline asm, some intrinsics, calls), a block flagged
   0x8000 (asm label), more than 100 instructions. 841 pairs of fill shapes and 98 dead-branch shapes never produced it.

New leads: none of the searches used the reversed whole file as context beyond the label counts, and SynthesizeMatrices' missing labels
may show a helper that this function shares.

## Second session (loop16 nB, 2026-12-14): a defined form at 0, held for a ruling

**Result.** research/drafts/pending/DMClusterSkelTraverseHeirarchy.deadtest.cpp is the main draft with two changes: `depth` starts at 0,
and `if (depth--) depth = 0;` stands between the two fills. Score 0, 59 labels like the original, all 604 bytes identical, and one_unit
VERIFIED on a trial that appends it to dmcluster_init (5 functions, 1,924 bytes, `--pool .sdata2`; restored afterwards). It is ordinary
defined C++ and behaves as the original.

**Mechanism** (way 2 above: an invisible block boundary).
1. A step whose value is used (`depth--` in a condition) is not propagated in the IR, so the test of a known value reaches the back end.
2. The branch keeps the two fills in separate blocks when the pre-allocation scheduler runs. The second `lfs` can't move up.
3. After allocation the test is folded, the guarded statement is deleted as dead, then the compare (the scheduler dump shows both
   deletions, from 0x501de7). Nothing of it is left in the code.
The guarded statement must touch registers only: a store, a call or a constant load stays in the output (score 124 and up).

**What is known and what is guessed.** Some test of this kind explains the original's load order with defined code, and no other defined
form found so far does. What it tested and guarded can't be read from the code: `int n = 0; if (n++) count = 0;` and several others also score 0
(60 of 1,312 forms). So the statement in the pending form is a placeholder, and the real one may be a counter, a check or a macro.

**Question for the maintainer:** is a test that is always false, with a placeholder body and no code or storage of its own, acceptable here?
For: defined, exact, fits the label count, and like the accepted dead timers it stands for something the original had. Against: unlike the
timers nothing in the original names it (there the OSGetTick call remains), and Remaining.md declines invented dead logic.

**The missing labels of the landed functions.**
- DMClusterSkelTraverse now has the nested CMatrixStack inlines (22 labels, same code). Their bodies are IStudioFuncs.cpp's, which had
  been landed independently of this count.
- DMClusterSynthesizeMatrices is not settled. Inlines over all three angles at once (read the triple, take the differences, wrap them,
  blend) keep it exact with anything from 21 to 41 labels, one helper per angle for the whole step breaks it, and a loop over the angles
  scores 77-89. Many helper sets could reach 43, so the count can't choose one. The source was left alone.
- None of these helpers moves row 74: 1,152 combinations of fill, bounds, copy, unpack and stack helpers stay at 6 or worse. Also dry:
  1,008 loop shapes with a stepped counter and 400 forms that choose the fill value by a counter.

**Coordinator, 2026-12-14:** fill loops whose last step is itself a false test were the natural candidates (`i = 3; do v[i] = K; while (i--);`,
`for (i = 4; i--;)`, `while (i < 4) v[i++] = K;` and 12 more, every pair of two fills, four counter types, shared, in an inline, or on
`depth`, `.d.v[i]` and `[i]`): 3,292 forms, none below 6. Script: scratch/loop16/coord/c1.py (not committed).
