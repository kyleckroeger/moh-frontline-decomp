# aim_cb (row 59, 2 lines): notes

## loop12 mP, 2026-12-07: no gain (probes scratch/loop12/mP/, notes.md there)

Left: the preheader `addi r24/r30` pair (block 37: pre-RA input LI i / ADDI index / MR slot / ADDI weights,
picks MR, ADDI index, ADDI weights, LI; the block is not rescheduled after allocation in our build).

- The out-reference loop counter (BSFileReadClass lever): the case-0 loop in an inline taking the function's `i`
  as `int&` (`for (i = 0; ..)` or `i = 0; for (; ..)`): 2, inert.
- Pointer-increment forms in that inline create weights' IV first (preheader order right) but rotate the three
  callee colours: `*weights++` 11, `*index++` 10, both 15, slot array by value 8-9.
- nmap + fit on the `*weights++` form: colours feasible; the only single change that fixes all three is the FIRST
  FindAim call's loop counter (`li r4,0` at 0x168, temp @111) numbered after the second call's counter (index
  67.5-91.5). Out-reference counters on the function's `i`, a new `unsigned int j` (calls 0, 0-3, 0-3 + centre,
  1-3) and the unused `event` parameter: 17-50. No int variable is live before the first call, so the counter
  cannot be a later web of a reused variable here.
