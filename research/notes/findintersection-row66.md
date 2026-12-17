# FindIntersection(const CLine3&, const CVolCapsule&, float*) (row 66, 0x800c5cb4), landed

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

## mS2, loop13 2026-12-07: LANDED (0) into unit capsule_plane

The draft's 11 closed with `fA = LengthSqXY(kD)` (named fA, the helper `float f = x * x; f += y * y; return f;`):
fA is copy-propagated into the inline's local, so the x*x product and the sum are one vreg numbered as the original
wants (replay: a merged product+sum node at index 130-305 colours everything right). Every declaration position of
fA and both placements give 0. Then the port to the unit's shared headers (CVector3.h etc.; scratch/loop13/mS2):
- all component accesses spelled d.v[i] like the header's Dot (mixed d.c/d.v spellings stop the kW.y/kW.z
  reloads being CSE'd: 376, +2 instructions);
- the header Normalize (Length() and one scale) colours differently: a file-local NormalizeLength with the draft
  view's form (Sqrt(LengthSq()), three `*= 1.0f / length`) gives 55; declaration order fInv, fA, fB, fPz, ... 0.
The function is file-local again (static; the forward declaration before TestCollision(CLine3) is static too).

## mS2, loop13 2026-12-07: 63 -> 11 (blind 0, not landed)

Probes in scratch/loop13/mS2/p (notes.md there; nm.sh = nmap of a probe, pair.py = two-node index-move search over
dgi's replay, dgi3.py = dgi with FIX=node:index). Each step below was only worth something with the ones before it.
- 56: the kU block in `BasisU(CVector3& kU, const CVector3& kW, float& fInvLength)` (fy, fx, fUx its locals, so fUx
  is an inline local numbered above the kV/kD fields) AND kV.x spelling kW.z as `kW.d.c.z` (with `v[2]` the post-join
  kW.z reload stays a codegen temp; with `c.z` it becomes an IR CSE '@' temp, index 94). Either alone: 63-213.
- 43: msl sqrtf's spill slots (36..8 in the frame) follow inline depth, breadth first: the four fRoot sqrtfs and the
  basis ones must sit at one depth, both Normalize ones one deeper. `static inline float Sqrt(float x) { return
  sqrtf(x); }` for the four roots and inside Normalize restores the original's slot order with BasisU.
- 32: fabs(kD.z) must be ONE vreg (fabs and frsp both f30), numbered below the m_radius load, which must be above it
  (pair.py). `(float)FAbs(kD.z)` with `static inline double FAbs(float v) { return fabs(v); }` and
  `SquareTo(fRadiusSqr, capsule.m_radius)` (`static inline void SquareTo(float& fOut, float fX) { fOut = fX * fX; }`).
- 26: the same FAbs for fy/fx (the kW.x load is then coloured after fy/fx).
- 11: `fB = kP.y * kD.y + kP.x * kD.x` and the fA sum `kD.y * kD.y + kD.x * kD.x` at its three uses (the compiler
  emits the right-hand product first; fC's order makes no difference).
- Left (11 lines, colours only): kP.x f0 (ours f10), kP.y f4 (ours f6), fA's first product f10 (ours f0). With
  overrides fB=0 fC=3 (nmap `orig ?`) pair.py wants fA's first product numbered in the '@' band (<= 105) with fC's
  first product below fB's: as if fA's product and sum were one '@' vreg. Dry: named fA (acc/sum, every decl
  position: 46-47), LenSqXY inline (11; accumulating form 251), fB/fC statement swaps, float decl hill-climb (11).
- Dry on the way: kV through a 3-arg ctor or `Cross` by value (+11 instructions), named kV components, SetX
  inline / kU.x direct (138-151), unnamed fabs in BasisU (x evaluated first), kW.x spellings (16), fRadiusSqr
  placement, `bool` condition (mfcr), FAbs returning float (111), named fAbsDz (46).

## mS, loop13 2026-12-07: 137 -> 63 (blind 0, not landed)

Probes in scratch/loop13/mS/p (scorer scratch/loop13/mS/d.py, `all` mode prints both sides; nmap jsons in
scratch/loop13/mS/ntmp). nmap's `orig ?` on fB/fC was an artifact (fneg f3,f0 maps fB to both f0 and f3); read from
the asm the original has fB = f0, fC = f3, general-branch fA = f10 throughout. scratch/loop13/mS/dg.py (degree
deltas) and dgi.py (index moves) are fitF-style replays that take `node=colour` overrides for such nodes.
- `fB -= fWLength * kD.z` (original operand order f1,f9; was kD.z * fWLength): same score, operands exact.
- FPR nodes above K are coloured in index order (higher first). fB/fC must be coloured before fA. Declaration
  order fInv, fB, fPz, fC, fA, ...: 82, but only with the vertical branch on other names (fDiscr = R^2 - ..;
  fRoot = sqrtf(fDiscr)); with fA/fB there it is 171. Insertion hill-climb over the list: 82 is a local minimum.
- fA must then be a TEMP (index ~280-310, dgi): no named fA; `kD.x*kD.x + kD.y*kD.y` written at its three uses
  (fDiscr, fInv, fT = -fB / ..) is CSE'd into one late temp: 63. Vertical names must then be fDiscr + any (fA/fB/
  fC/fT/fInv/fTmp/fRoot there: 267-296). `fRoot = sqrtf(fDiscr)` gives the same code as the recomputed argument.
- No effect (63): kW access spellings c.x/v[0] in kV and fPz (512 combos), decl order of kU/fInvLength/fy/fx/fUx
  (120), moving fRadiusSqr/kDiff/cOrigin/float list, a named fWz (kW.z) in any subset of kV/kD/fPz (fully used:
  231/435). Worse: fA/fB/fC y-term first (same 82: the compiler orders the products itself), basis in an inline
  GenerateBasis(kU[, kV], kW) (98/153), kU.x without fUx (85), kP/kD by member assignment (87-98), named fAbsDz (66).
- Left (sim with overrides 38=0 36=3 67=8 on c63): +9 needs BOTH the kW.z reload in kV (node 218, lfs 64(r1))
  numbered 41-94 (a named-local / struct-member index; it is coloured first now and takes f0) AND fUx numbered
  122-256 (a temp; it must be popped first to take f0, then kP.x and fB chain on f0). Then +3: fabs(kD.z) temp
  (269) numbered 226-255 (after fInvDLength, before the cOrigin copy); +3 the kW.x load (173) at ~41.5.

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
