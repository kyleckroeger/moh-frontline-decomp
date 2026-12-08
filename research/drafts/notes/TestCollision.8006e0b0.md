# CCDBVolBox::TestCollision(const CTriangle&, CCollision&, bool) (row 32, 0x8006e0b0)

## mT, loop13 2026-12-07: 438 -> 437; the b-terms are split in the original

- The original keeps each b-term's fabs result and its frsp in DIFFERENT registers (b2e0 f18 -> f11, b1e1 f18 -> f31,
  b2e1 f13 -> f1, b1e2 f5 -> f6, b2e2 f0 -> f5, b0e1 f13 -> f4, b0e0 f13 -> f10): separate virtual registers.
  `b = (float)fabs(a)` gives one (FABS =fN / FRSP =fN,fN); `b = (float)ifabs(a)` (the draft's inline returning
  double) gives two. nmap.py MIX=1 shows every b-term mapping to two original registers until split.
- Splitting b2e1 drops the frame to 17 callee FPRs (960 instructions): our colouring then needs one register fewer
  than the original's. FPR pressure per instruction and the physical def-use webs are identical to the original's
  (scratch/loop13/mT/live.py, webs.py), so what is left is node structure and colour order.
- Draft: every b-term split except b2e1, b1e1 declared before dx and best after gz: b1e1 f31 and dx..gz f30..f22
  as in the original; best f21 (original f19).
- CVector3::Dot results coalesce into the inline's temp and keep its (high) index, so a?e?/a?n/a?d/nd/c?? colour by
  inline order, not declaration order. A single-use out-reference DotOut(float&, a, b) ((cy) family) makes them
  user-indexed (453-473 unclimbed, scratch/loop13/mT/p/do*.cpp).
- research/tools/alloc/psim.py replays simplify+colour exactly (446/446 FPR nodes) with the declaration order
  permuted. On the DotOut + all-split graph the best order reaches ~190 of 401 original colours: declaration order
  alone cannot give the original's colouring. In the original the axis-6 temps (lfs 16(r3)/24(r3), the CSE'd -a0n)
  colour after dx..gz (f21, f20, f15..f18), so they were pushed in an earlier simplify sweep than dx..gz; ours share
  the last sweep with higher index and pop first. Next: find what gives the original those sweeps (which copies or
  temps change the long-lived webs' degree), with psim.py on hypothetical graphs. Probes: scratch/loop13/mT/.

## mN2, loop12 2026-12-07: 445 -> 438 on the shared headers

- Structure: already aligned with the original block by block (same length 964, blind diff 0); every differing line
  is a register colour. nmap (FPR): STUCK, 271 mismatching nodes, no single conflicting edge.
- Respelled onto CCDBVolBox.h (CVolBox.h members m_halfWidth/Depth/Height, m_basisX/Y/Z); CTriangle stays a local
  class (no shared header defines its body yet). Same code: 445.
- Callee-saved FPRs: the original holds dx..gz in f30..f22 in natural order (dx f30, dy f29, dz f28, fx f27, fy f26,
  fz f25, gx f24, gy f23, gz f22), best in f19, a late fabs value (frsp at 461, likely a b-term) in f31, member
  loads hoisted into f14-f17/f20/f21. Named float locals colour in declaration order (first declared -> f31).
  Declaring dx..gz in natural order: 452-473; with best declared before dx (taking f31) and b1e1 last: 438, dx..gz
  exact. best still f31 (orig f19); moving best after gz with a b-term before dx: 440-444. Single-move climb over the
  39 declarations from 438 (scratch/loop12/mN2/climb32.py): no improvement.
- Left: best's colour (f19) and the f31 b-term, the hoisted member-load temps (f14-f21), and the volatile colours
  that follow them. Probes: scratch/loop12/mN2/r32/.
