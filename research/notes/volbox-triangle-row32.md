# Row 32 CCDBVolBox::TestCollision(CTriangle) (0x8006e0b0, 3,856 B): landed 2026-12-13 (loop15 mAO)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

437 -> 0, in unit cdbgeom_volbox_line (prepended). Every draft since loop12 was blind 0 (right instructions, wrong
float registers), so the line score said nothing. What closed it was scoring each form on the compiler's own graph:
for every web, in our pop order, count the registers the original's colour needs taken first that aren't (`order`),
and the webs the original keeps in two registers (`mix`). Both come from mAL's objective.py on ctrace.py (0.02 s a form).

| Step | lines | order | mix |
| --- | ---: | ---: | ---: |
| old draft (one b-term with a plain fabs to keep the frame) | 437 | 211 | 8 |
| every absolute value split: fabs in one web, frsp in another | 953 | 130 | 6 |
| `diff/e0/e1.Sub(..)` instead of nine named floats copied into the vectors | 470 | 148 | 6 |
| the normal's three absolute values named before the sum | 470 | 148 | 0 |
| all of them through `inline float Abs(float x) { return (float)fabs(x); }` (return temps, numbered by statement) | 475 | 115 | 0 |
| one statement order on every axis: e1, e0, diff dots; cross, dot, b2, b1 (exhaustive per segment) | 436 | 76 | 0 |
| a CVector3 local per cross product instead of one reused `c` | 8 | 1 | 0 |
| the box radius in a named local before each `separate` call | 0 | 0 | 0 |

1. **The old draft's plain fabs was a trap.** It kept the frame at 18 callee registers by giving one web two values. The
   right split lost a register (953 lines), so it was rejected twice, while every other measure improved.
2. **A reused struct local is several webs, and the fields assigned early get low, user-band numbers.** With one `c` for
   six cross products, axis 6's x and y were numbered near 35; they must be codegen temps near 350. The replay showed
   two webs (f0, f1) missing in front of the whole order; one CVector3 per product makes x, y and z plain temps.
3. The inlines are the landed ones: `separate` and Classify as in cdbgeom_volbox_ctor (the file's static overloads),
   the one-projection overload of cdbgeom_triangle_line. mT2's "blocked pass" and the axis-7 copy were symptoms of 2.

The local names are invented; the statement order is what the compiler needs. Cases that don't matter: the order of the
normal's absolute values, where the floats are declared, `c01 - c00` named or not. Ruled out: the axis-6 radius as an
argument expression (8 lines), a named -a0n (an extra copy), `c = Cross(..)` by value (177 blind).

---

# History (the draft's notes)

# CCDBVolBox::TestCollision(const CTriangle&, CCollision&, bool) (row 32, 0x8006e0b0)

## mT2, loop13 2026-12-07: draft stays 437; why the axis-6 temps need a blocked pass; na0n probe (aligned 410, +1 copy)

- Original order in which callee registers are first taken (f31 down): b1e1, dx, dy, dz, fx, fy, fz, gx, gy, gz, then
  the CSE'd m_basisX.x load of Cross(m_basisX, e1) (or its fmsubs), the CSE'd m_basisX.z load (or the CSE'd -a0n),
  then best (f19), then the 0.0f / 12(r3) / 8(r3) loads. Ours: b1e1, dx..gz, best (f21), 0.0f, 12(r3), 8(r3), ...
  (MARK probes: the axis-6 "temps" are CSE temps: basisX.x/y/z loads used twice inside Cross, -a0n used by axes 6/7.)
- Why declaration order cannot do it (sim2 rules, psim): within one simplify sweep nodes go in index order, users
  (best lowest) before temps, so a temp pushed in best's sweep pops before b1e1. best must therefore be pushed in an
  EARLIER sweep than gz. But gz's neighbours are a subset of best's (gz has none best lacks, best has 38 more) and
  stale degree from coalesced copies hits best too, so best's degree is never below gz's: best can only go first by
  a BLOCKED pass (no node under K = 32; the highest-degree node, best, is pushed optimistically). Our graph takes three
  sweeps with no blocked pass; the original's late graph must be denser. psim: no declaration order lifts the target
  hits (115/358 on the 437 graph); uniform +5..+8 on the final group (dx..gz, b-terms, a-terms) does not give the order.
- The b2e1 frame (17 when split): the callee count is just how many colours overflow the volatiles. The original
  spends callee registers on the axis-6 CSE temps; ours gives them volatiles (f8-f10) and spends callee registers on
  later temps. Splitting b2e1 adds a volatile holder to the last pop group, one of those later temps then fits a
  volatile, and the frame drops by one. Same cause as the axis-6 lead, not a second problem.
- `float na0n; ... na0n = -a0n;` (named local for the CSE'd -a0n, passed to axes 6 and 7; same code) makes that node
  user-indexed. Alone: frame 17 (961). With b2e1 split too: frame 18, aligned registers 437 -> 410 after a
  declaration-order climb, but the axis-7 p1 copy (`fmr f9,f20`) stays uncoalesced (965 instructions; the original
  coalesces p1 into -a0n's register there). Every na0n position (120 orders), a const local at the use, an
  assignment inside the call, and an out-reference Neg() keep the copy; na0n in one axis only breaks the code.
  Lead: find why p1 <- na0n is not coalesced when b2e1 is split (it is without the split): coalescing order/indices.
- best's initialisation position (8 places from before dx to the first Separate) changes nothing.
- Probes and scripts (sweep numbers, psim with degree/index overrides, callee-order climbs, MARK node lookup):
  scratch/loop13/mT2/ (notes.md, climb_na1s.cpp = the aligned-410 form).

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
