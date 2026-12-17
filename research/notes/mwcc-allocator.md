# MWCC GC 1.3.2: how the register allocator and the scheduler work

Read from the compiler binary and checked by replay during the matching work (2026-11-17 to 12-13). It explains why two
sources that compute the same thing get different registers or another instruction order. The source forms that follow from it are in
[`matching-rules.md`](matching-rules.md).

The tools that traced the compiler and replayed these passes are no longer in the tree. They and their manual can be read in the
tag: `git show pre-cleanup-2026-12-16:research/tools/alloc/README.md`.

## Register allocation

- **Simplify** (0x507b50). Each virtual register starts with the length of its adjacency list as its degree. Removing a
  node lowers only the degrees in that node's own list. K is 29 for general registers and 32 for floating-point registers.
  The sweeps visit nodes in index order and push those below K; a node at exactly K at its visit waits for the next sweep.
- **Stale degree.** A copy that coalescing deletes leaves one extra degree on every register that is live across it. Named locals,
  reference locals and single-use inlines that return a value leave none.
- **Colouring** (entry 0x507a30) pops the stack. A general register gets the lowest free of r0 and r3 to r12, then the lowest
  callee-saved register already in use, else the next below r31. Floating-point registers have f0 to f13 as volatile ones.
- **Numbering** (0x4fd680) sets the index order: parameters, the user's locals and the compiler's temporaries each have their own band, so the order of
  declarations matters.

Replaying these rules gave the compiler's real push order on every record tried without spills. It did not for functions that
spill (sweeps with spill candidates are not modelled).

## Scheduling

- The scheduler runs before and after allocation (`scheduleinstructions`, 0x506e10; call to the second pass at 0x433f7e).
- It builds the dependency graph from the last instruction up (0x506f20, 0x507230). An edge carries the latency of the producer, so a
  node's height is its longest latency path to the end of the block. Then it schedules from the top, with issue width and units
  from the machine table.
- **The choice between ready instructions** (0x5070f0): the first one in input order, unless a later one
  1. is urgent (the cycle has reached its slack) while the current one is not, or else
  2. makes more successors ready, or else
  3. has a greater height, or else
  4. wins on a class byte of its opcode. This last rule applies only before allocation (flag 0x5e86a0).
- **The machine model** is the Gekko (table 0x5d3a18): two issues a cycle, a completion queue of six that retires two a cycle,
  two integer units, a load/store unit of two stages and a floating-point pipeline of three (0x578ec0 can issue, 0x578e30 issue,
  0x578aa0 advance). Replayed, it gave the compiler's picks in 313 of 313 blocks.
- **The second pass skips a block** that the first pass scheduled (flag 8), unless an instruction was inserted or deleted in it since
  (0x4dc1b0, 0x4dc1f0, 0x4dc230): a coalesced copy (0x57a596), spill code or a deleted dead instruction. After allocation, the reuse of registers adds
  edges, so a block that is scheduled twice can look quite different.
- **Long blocks are split.** The code generator starts a new block at the first statement boundary after more than 100
  generated instructions. Code on the two sides is never mixed, so an expression that generates a few more or fewer instructions
  early in a function can move the order of everything behind it.

## GC 1.3

The same allocator at other addresses: colouring 0x506f50, numbering 0x4fcba0, tables per register class at 0x5e6778, 0x5e67d0 and
0x5e6a7c, class byte 0x5e7317. Units compiled with it have `compiler_version` 1.3 in their manifest.
