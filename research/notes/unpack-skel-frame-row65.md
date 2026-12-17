# Row 65 _unpack_skel_frame (1,820 B): landed 2026-12-13 (loop15 mAK)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

149 -> 0, in unit skelblend (prepended at 0x80069c80). How it closed:

1. **Local types.** The five flag locals (`noangle`, `noposition`, `noheight`, `hasbend`, `mirrored`) are `unsigned char`, not
   `unsigned int`. With the height swapped right after the position and the angle read after `rotation.EndianSwap()`, this
   fixed the prologue's pre-allocation schedule and the callee register count (stmw r15).
2. **Statement order**: header, flags, count, ref, the five flag tests, the count store, the three copies, then the swaps.
   This raised the line score (59 -> 160), because the allocator fell into another sweep order.
3. **Degree replay.** On that graph, +1 degree on every web live across the prologue, with the spill picked by uses/degree,
   gave the original's colours (182 of 184 nodes): one compiler copy was missing. Storing the bone count through a small
   returning helper (`count = SetBoneCount(frame, header->count)`) supplies it. 160 -> 0 (9 left when `j` is
   block-scoped: it must be declared at function scope before `g`).

Ruled out for the copy: a second `bones` local split from `count` (64 int/long/unsigned type pairs), flag tests respelled at
each use, value-returning swap helpers, other ChangeEndian bodies, out-reference copies of the parameters.
