# ChooseCoverPointByType (row 22): mL, loop11, 2026-12-07

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

Best form found: **20 -> 8**. Decision (cy) accepted the out-reference form; loop13 mV moved the draft to it (8, blind 0).
The form was scratch/loop11/mL/c22_best8.cpp.

- Loop cluster (12 lines, fully fixed): the in-loop squared distance written through a single-use inline that
  takes an out-reference:
  `static inline void GetDistanceSquared(float& out, const V& a, const V& b) { float dx = a.x - b.x; ... out = dx*dx + dy*dy + dz*dz; }`
  called as `GetDistanceSquared(distance, origin, position);`. The inline's dx/dy/dz become compiler temps, which
  get coloured before the CSE'd position/origin loads (what nmap asked for). `distance` stays a named web (f30), so
  threatDistance keeps f31.
  The value-returning `distance = DistanceSquared(origin, position)` (the draft's own helper) fixes the same 12
  lines, but distance is then copy-propagated into the return temp and swaps f30/f31 with threatDistance: 33.
  Neither a dead initialiser nor declaring it in the loop keeps it named. Declaration orders (720) are inert.
- Top cluster (8 lines, open): the dy/dx/dz loads. The original numbers each origin load (r29) below the enemy
  load (r30) of the same pair, so the enemy load is coloured first (f0/f2) and the origin load takes f3. Ours
  numbers them in program order, enemy first. fitF: moving the origin.y load below index 70 gains 2.
  These had no effect: named float copies (propagated), `enemy.y + -origin.y` (folded), compound `dy -= `,
  by-value or reference Sub()/GetDelta() helpers (out-ref or returning), struct-member dx/dy/dz (DirectionView,
  anonymous struct, Delta ctor), and xyz/yzx statement orders. These added code: struct copies of origin or enemy
  (stack copy), `-origin.y + enemy.y` and `-(a - b)` (fneg), and returning helpers into named locals (fmr).

## loop13 mV, 2026-12-07: 8 -> 0 (code_exact; not landed: new form, policy question)

The draft took mL's 8-line form first (956ef14e, decision (cy)). The top dy/dx/dz pairs then went to 0 with
`Delta(dx, dy, dz, enemy.y, enemy.x, enemy.z, origin)`: two inlines whose by-value float parameters are
self-assigned (`ey = ey;` in Delta, `b = b;` in Sub). The self-assignment emits no code. It keeps each parameter as an
inline temp, where it would otherwise be substituted at its use.
- What the allocator needed (nmap): each origin load coloured after its enemy partner and after the next pair's
  enemy load, so every origin load must have a lower index than every enemy load. The pre-RA input must still put
  each enemy load before its origin load: equal heights inside a pair, so the scheduler takes them in input order.
  The heights alone put the pairs in y, x, z order.
- How the form gives this: inline parameters are created in declaration order, and a later one gets a lower index. The
  initialisers of kept parameters are emitted at the call in reverse argument order. Delta's three enemy temps are created
  first and loaded first. Each Sub call creates its origin temp later (lower index) and loads it just before the
  subtraction. Delta's parameter order must start with ey: yxz/yzx/zxy/zyx give 0, xyz/xzy give 8.
- Every self-assignment is needed: without Sub's 9, without all of Delta's 9, without ey's 2, without ex's 8,
  without ez's 4. `x = +x;` and `x = (float)x;` also give 0. `(void)x;` and `x *= 1.0f;` are inert, so the form needs
  a real assignment.
- Forms that failed (scratch/loop13/mV/c22*.py):
  - A reused caller variable for the origin load (`threatDistance = origin.y; dy = enemy.y - threatDistance;`) gives
    the right numbering: the first web keeps threatDistance's index, and later webs are '@' temps below the enemy
    loads. But the origin load comes first in the input order, so the score is 7.
  - distance and closest as that variable are substituted (8 or worse).
  - Embedded assignments and comma forms: either substituted, or the side-effect operand is evaluated first (7).
  - Dead second uses of origin.y to force an IR CSE temp: removed before CSE.
  - One-level inlines with a kept parameter: the kept parameter loads first (9).
  - An inline returning the difference into the named locals: an fmr copy each.

## LANDED 12-07 (loop13 mV2)

Landed into unit AIFilter_runaway (src/game/AIFilter_runaway.cpp, one_unit VERIFIED) after the coordinator accepted
the self-assigned parameters in decision (eh); the source comments mark them as no-ops that keep the arguments as inline
temps. Ported onto the shared headers: the cover-point walk is AIFilter_astar's (BPDRecords.h, TriggerObject_struct.h,
PropBSP.h), the AI object's team is a member at +0x14 of the unit's CAIObject view. The unit's .sdata2 is now pooled
(--pool .sdata2) and the switch table adds a .data section.
