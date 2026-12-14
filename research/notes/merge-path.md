# path.c: 11 units -> 1 (2026-12-14, cleanup cB)

The whole file compiles with `-inline auto -str reuse,readonly`, source in image order, with one set of types. Code, .bss, .sdata and
.sbss are the file's own; `.sdata2` is still matched through the pool.

## Open: one constant in .sdata2

The original's pool has a `0.0f` (0x803513e8, label @1953) between PATH_fade's constants (@1225, @1227) and the "%x%s" string of
PATH_createtrackfrombuf (@2075). In our object the first `0.0f` is created much later, in PATHI_crossfadetracks, so it comes after
the string and everything behind it shifts. No linked function between PATH_fade and PATH_createtrackfrombuf loads a 0.0f, and all of them
are exact. Inferred, not proven: the original file had a function there that the linker dropped as unused; its constant stayed.

Question: may a function that isn't in the image be written to create such a constant? Without a ruling it is not done.

## Findings

- PATHFINDNODE's bitfields are two 32-bit runs, at +2 and at +6. A run is counted from its first byte, and a field that would cross 32 bits
  starts a new unit: with `map` as a plain byte, `fadeout` moved from +8 to +10.
- PATH_event landed behind PATH_control in the object while its record was declared at the top and assigned in the loop; declared with its
  initialiser (`PATHTRANS record = ...;`) the order is right. The code is the same both ways.
- PATH_addmapfile's self-assignment (`pfstates[slot].id = pfstates[slot].id;`) is not needed with the shared types.
- `#pragma auto_inline off` around PATH_pause is still needed: PATH_event is 248 lines off without it, 148 with `-inline on`.
