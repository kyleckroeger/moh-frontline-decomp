# The explosion's copy of its hit block is the same block (for the PC port)

Found while comparing the original with the PC port update by update (the parity trace, `docs/Emulator.md`), 2026-12-19.

`CExplosion::Visit` (`explosion.cpp`) takes a 24-byte script event block (`BSEventGetEventMemoryBlock(24)`) and fills
it with the hit (`BS_STRUCT_HitByBulletInfo_struct`). For a moving node in range it raises event 176 with it. When no
handler takes event 176, `BSObjectTriggerEvent` frees the block. Visit then takes a block for a copy, does
`*copy = *info`, sets the copy's type and part and raises event 43 with it.

The blocks come from `g_pMemBlockAllocator`, a `BSUtilObjectInstanceMemoryAllocator`. Its free list is last in, first
out, and neither `FreeElement` nor `GetFreeElement` touches an element's data. So the copy is the block Visit just
freed, `*copy = *info` copies the block onto itself, and the hit survives only because nothing clears it. The type and
part come out right only because the hit is still there: the part is 10 or 9 from the hit's side.

Scripts also keep an event's block pointer after the event and read it later: in `route_5_4` an object's script reads
the damage (`LM 1` on a pointer it stored in a global) at update 3500 from a block the explosion of update 3499 filled
(damage 25, side 1, a shooter). It compares the damage with 20 and plays particles and sounds from it.

## What the port does

The port's `GetFreeElement` cleared each element it handed out, for 64-bit padding in other pools. That cleared the hit
before the copy, so the copy had no damage, no shooter and side 0 (part 9), and the script took its other branch. The
rand draws of the particle systems then came one update late (`route_5_4`, first difference at update 3510). The port
no longer clears the event blocks; they hold only 32-bit fields.
