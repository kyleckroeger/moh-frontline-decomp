# FindIntersection(const CLine3&, const CVolCapsule&, float*) (row 66, 0x800c5cb4)

## mN3, loop12 2026-12-07: 194 -> 137 (not landed)

Blind diff 0 at 194: colours only. Probes in scratch/loop12/mN3/fi, fu, fk, fp, fw, fx (scorer d.py from mN2;
fitFg.py = fitF_greedy.py with `RI=<record>` and the real-check guarded; this unit's FPR record is 4).
- nmap on 194: STUCK with one conflicting edge (275 -- @359 both f0): the vertical branch's
  `kP.x*kP.x + kP.y*kP.y` squares kP.y first in the original. Written y first: same 194, the edge is gone.
- fitF_greedy step 0 (+25): kU.x (@360) must be numbered as a user local just above fInvDLength. A named
  `float fUx` assigned in both branches and copied into kU after them (`kU.d.v[0] = fUx;`): 167. fUy / fUz the
  same way: 174-199; the declaration position of fUx/fx/fy/fInvLength/kU: no effect.
- Next step (+11): kP.z (@357) must sit between fA and fB. `fPz = kW.Dot(kDiff)` stays the inline's return
  temp (no user node, 167); the dot spelled out (or an out-reference DotTo) with fPz declared between fA and
  fB, every later kP.z use reading fPz: 137 (declared after fB: 171).
- kP.x / kP.y as named locals the same way: 141 (single) or 521 (both: +4 instructions). Full scalar kP: 521.
- Greedy on 137 (scratch/loop12/mN3/fi/k6a_greedy.txt): only small steps left (fabs(kD.z) temp 270 -> 119.5 +3,
  the kW.x load 174 -> 32.5 +6). Named copies of kW.x (any declaration place) are propagated away: 137.
- Still STUCK at 137: the late blocks' constant loads (orig f3/f4) need f0 held by fB, which the original
  keeps in f0 from its first product (it takes kP.x's register); ours f3. fB/fC/fT map to several original
  registers (`orig ?`), so nmap cannot place them; the kU block's fy/fx/kW.x load and fUx colours are left too.
