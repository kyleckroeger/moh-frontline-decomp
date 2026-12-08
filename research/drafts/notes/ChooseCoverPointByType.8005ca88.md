# ChooseCoverPointByType (row 22): mL, loop11, 2026-12-07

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
