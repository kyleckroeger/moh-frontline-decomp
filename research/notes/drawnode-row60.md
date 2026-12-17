# CCompartment::DrawNode (row 60, 0x80075024)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

LANDED 2026-12-07 (loop13 mX2) into unit compartment_draw (src/game/compartment_draw.cpp, after Draw; one_unit
VERIFIED, full reconstruct identical). The original copy is weak, so the definition (and the class view's
declaration) is `inline`; Draw's call comes first, so it is not inlined. Ported from the draft's own views to the
shared headers: CPTFile.h's CPTNode (the axes as right/forward/up with the extents in d.v[3], the centre; the runtime
words named: m_numChunks, m_flags, m_lights, m_numLights; CPTChunk/CPTTexSwap m_next), CLightPool.h (the entry's
m_link/m_light; Alloc stays a file-local inline: a member in the header renumbers compartment_shadowbins' labels),
CLight.h (GetPosition, m_range), CPlane.h (g_pFrustum's planes). Every header includer VERIFIED (header_change.py,
12 units). The bins' +0x68 is the draw list (m_items; Draw tests it). compartment.cpp keeps its earlier draft as
the file duplicate (decision (ch)). The draft history follows.

## mX2, loop13 2026-12-07: 6 -> 0 (code-exact draft)

- `r = row1 dot; f1 = fabs(r);` (r reused for row 1's dot, then assigned the radius): r now has two webs; the first
  keeps r's name, so row 1's dot is numbered in the named-local band (the replay's ask), and the radius web is split
  off under a new, late name (index 32, coloured last). 6 -> 5: every dot colour right; only the radius and the
  distance swapped (f4/f5). A fresh variable for the dot is copy-propagated (one definition) or, assigned twice,
  splits the dot off instead (6-41); d for row 1 is 42.
- `d = (float)f2; r = (float)f0 * e0 + (float)f1 * e1 + d * e2;`: d's first web (row 2's frsp, any slot in the
  named band is right per the replay) makes the distance a split web too, named after the radius's, so it is
  coloured after it. 5 -> 0. The replay (scratch/loop13/mX2/im2.py: d's index below the radius's, plus one more node
  into the named band) listed the candidates: row 2's frsp or fabs, the distance's own partial sums, the fneg.
  `d = ...; d -= plane->d;` (partial sums) coalesces into one node (5); `d = (float)f2 * e2` breaks the sum (393);
  `e2 * d` 1.
- Dry on the way: declaration orders of nz/nx/d/ny/r (all 5 at 5), d declared anywhere (5), dead initialisers on any
  of them (removed, 5), d's first web from a copy (`d = plane->n[i]; nx = d;`: propagated, 5), the radius as an
  expression at both uses (39, rescheduled), a Radius inline (11), a separate rr local (6-11).
- Probes: scratch/loop13/mX2/ (v.py template harness over tmpl.cpp, g1.py reuse sweep, im2.py two-move replay,
  t/*.v forms).

## mX, loop13 2026-12-07: 34 -> 6

- Touches: `(float)ifabs(a)` (inline returning `__fabs(x)` as double, mT row 32) splits each fabs from its frsp, as in
  the original (nmap MIX=1 showed dx's fabs/frsp mapping to f0 and f7). dx and dz use it; dy goes through a named
  double `fy = fabs(ay); dy = (float)fy;` (named, so it numbers below dx: ay's fabs then colours before dx's frsp,
  f0 as in the original). Declaration climb after that: ax, ay, az, dx, radius, dz, dy, e1, dist, e0, fy, e2, p
  (11 -> 6; Touches exact).
- IsOutside: the three |row . n| as named doubles `double f2, f1, f0;` computed f2, f1, f0 with plain fabs gives the
  original's product operand order (frsp result first: `fmuls f7,f10,f1`) and schedule (34 -> 11). Unnamed
  `(float)fabs(...)` / ifabs / inline Proj helpers keep the extent first (source order of the operands is inert).
  Sweep of statement order x {fabs, AbsInPlace, ifabs} per row x declaration order x a dead initialiser on one of
  them: nothing below this form (scratch/loop13/mX/gen1.py, gen2.py).
- Left (6 lines, all IsOutside FPR colours): row 1's dot (fmadds at 45) and its fabs want f13 (ours f10), row 2's
  second fmadds f10 (ours f11), the lfs 40(r29) f11 (ours f12). nmap: feasible, 4 mismatching nodes; the exact replay
  (scratch/loop13/mX/imove.py on nmap DUMP=) wants row 1's dot result numbered in the inline's named-local band (a
  user web), i.e. below row 2's temps.
  - `AbsInPlace(f1)` (row 71's accepted helper) makes that dot a user web and gives row 1's f13 exactly, but every
    other IsOutside colour shifts by one (40-41). On that graph the replay wants ny numbered below everything and
    nx/nz in the temp band; no declaration order does it (8! replay), and dropping the nx/ny/nz locals for
    `plane->n[i]` loads (any subset) is 36-42.
  - Named `d1 = dot; f1 = fabs(d1)` (float or double, every declaration position): copy-propagated, 6. Dot3 inline
    helpers per row: inert, 6. r term order: only operand swaps matter (12-13).
- Probes: scratch/loop13/mX/ (notes.md, dd.py side-by-side differ, climb2.py tagged-block declaration climb,
  imove.py/greedy.py/perm.py index-move replays on nmap DUMP json).
