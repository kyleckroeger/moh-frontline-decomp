# Row 84 DMMorphBlendDisplayLists (1,260 B): LANDED 2026-12-14 (loop16 nA) into unit dmmorph_buffers (now dmmorph, the whole file) (since the same day part of the whole-file unit dmmorph)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

## What closed the last two lines

The draft had the meaning of the count wrong. The gathering adds the base shape (index 0, weight 1) after the morph weights and counts it:

    weights[count].weight = 1.0f;
    count++;
    return count;

The caller tests `count == 0` and blends `j < count - 1`: the base shape is last and its vertex is already copied. The `addic. r0,r9,1`
the draft spelled `count + 1 == 0` is that `count++`.

Why there is no CTR loop (compiler trace, scratch/loop16/nA/lp.py): with `count++` as its own statement the IR doesn't fold `count - 1`. The
back end turns it into `addi t,count_before_the_step,0` in the loop's test block. The compare is then not the first instruction there, so
the loop pass refuses the loop; a later pass removes the `addi`.

| Form (same loop, `j < count - 1`) | Lines |
| --- | ---: |
| `count++; return count;` or `count += 1; return count;` | 0 |
| `return count + 1;`, `return ++count;` | 222, CTR |
| `n = count + 1; return n;` | 223, CTR |
| base entry stored through `weights[count++]` | 234-235, CTR |
| exact return, but the bound signed, or in a local | 217, CTR |
| exact return, `j <= count - 2` / `j + 1 < count` | 46 / 275, extra code |

The 64-bit cast (declined 2026-12-14) is not needed. The sections below are history: the draft's way from 222 to 2, and the cast.

## The draft: 222 -> 2 (2026-12-13, loop15 mAK)

What closed it, in order (structure first, then the allocator replay):

1. Weight gathering in an inline `GetWeights` that returns the count (the first loop's `mr` preheader), `mesh` declared first.
2. `end = base->data + size * 32` before `prim = base->data` (data read twice).
3. Each sum adds `(short)(delta * weight)`, not `(int)`. Blind order 170 -> 4.
4. `weights[j]` instead of a walked pointer (193 -> 185), the weight passed by value to a vector inline (173).
5. `Append<char>(buffer, 0)`: a `const T&` helper gives the padding store's operand order (172). The literal bound to the reference is the
   original's 1-byte object @497 in .sdata; mAK's `""[0]` put it in .sdata2, which the pool check refuses (corrected by mAS).
6. Degree replay: the first sum's conversion needed a lower number. `AddScaled(vertex.pos, mesh->positions[index->pos], ..)` with the pointer
   computed at each call gives it (38); `vertex.attr` stored first (24).
7. `morph` and `next` are caller locals, `next` (declared first) passed by reference; `morph->weights[i]` unnamed; the first fabs kept in a
   double (2).

Left: the weight loop. The original is `cmplw j,count; blt` without a CTR. Ours is `count != j` (`cmplw count,j; bne`), which the CTR
conversion skips because the compare's first operand is not the counter. It behaves the same (count is at most 4).

Tried for the loop, all CTR or extra code: `j < count` in every integer type pair; index, pointer, reference and iterator-class bodies; the
body, step, test or bound in inlines (single-return, two-return, with side effects); goto, while, for(;;) and do-while; `total = count + 1` with
`j < total - 1` in 7 x 4 types. `j + 1 < total` is not converted but keeps one addi (68 lines). The conversion's conditions are in
matching-rules.md, "Counted-loop (CTR) conversion".

## An exact form, waiting for a ruling (2026-12-13, loop15 mAS)

`for (unsigned long j = 0; (unsigned long)(unsigned long long)j < count; j++)` scores 0, and units dmmorph_buffers and dmmorph are VERIFIED
with it: research/drafts/pending/DMMorphBlendDisplayLists.u64cast.cpp (landing steps in its head). Not landed.

Why it works: the IR keeps the round trip through 64 bits, code generation turns it into `mr t,j`, so the compare's operand is not the
stepped register and the loop pass doesn't convert the loop. Copy propagation then removes the `mr`. No code or storage is added.
`(long long)` does the same, and so does an inline `Less(unsigned long long a, unsigned long n) { return (unsigned long)a < n; }`.

**Question for the maintainer:** is a no-op cast through 64 bits acceptable?
- For: no code, no storage, same behaviour; close to the accepted no-op int cast in an index.
- Against: it only steers the compiler, and nobody would write it for a reason of their own. The original's loop was something else.

Also tried (about 130 spellings): every other cast, wrapper, class or declaration form is converted to CTR or adds code; `&&`/`||` forms
that test twice leave one branch more; an `unsigned long long j` gives 7 lines or more. A survey of the game's code found no other
call-free, single-exit counted loop left as `cmplw; blt`, so there is no landed sibling to copy (scratch/loop15/mAS/survey.txt).
