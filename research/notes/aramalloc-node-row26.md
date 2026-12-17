# Row 26 ARAM_alloc_node (712 B): landed 2026-12-13 (loop15 mAP)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

25 (56 with the landed helper bodies) -> 0. aramalloc.cpp is now one whole-file unit that also owns its .data strings; aramalloc_alloc is
gone. Three steps, each read from the allocator replay:

1. **`size` is the parameter itself**: `size = size + (align - 1) & ~(align - 1);` written out, as in ARAM_NEW_pool. With
   an AramAlign() inline the rounded value is the inline's return temp, numbered above both `pool` locals; the original
   pops pool before size. The line score rose (56 -> 64), `order` fell (8 -> 7), and the replay with -1 degree on the first
   loop's &sentinel gave every callee-saved register.
2. **The missing -1 is the list pop's return**: one `return node;` after an if/else, not an early `return 0;`. Two returns
   make a return temp whose copy stays in the degree of everything live there. 64 -> 5.
3. That body alone breaks ARAM_NEW_pool (11): there the node is popped last, i.e. it is a variable of an enclosing inline.
   Taking and filling the range node in one returning helper (AramNewFreeRange) gives 0.

Last 5 lines: the two sentinel inserts number the neighbour before the list head; the used-list append numbers them the other
way round. So the sentinel inserts are their own pair of helpers (they also set the size, after the list-head
address), and AramListAppend keeps its landed body.

Why earlier runs missed it: the 2026-11-17 grid of pop and append bodies was scored by lines with the AramAlign inline in
place, and demanded that ARAM_NEW_pool keep its source.
