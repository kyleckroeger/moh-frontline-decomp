# CCompartment::DrawNode (row 60, 0x80075024)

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
