# particlesystem_render.cpp (CParticleSystem::RenderSystem, row 86)

## loop12 mM, 2026-12-07: 543 -> 455

Scorer: scratch/loop12/mM/sc.sh FILE [q|sbs] (mJ's d.py plus an `INC` include override); gen-time pcode counts
per statement: scratch/loop12/mM/gcs.sh FILE REGEX N and gencnt.py (dB2's, with `INC`; `GENALL=1` dumps every
generated pcode). Probes and logs: scratch/loop12/mM/.

- Shared headers. The draft is now on CVector3.h (d.v[i]), CMatrix.h (rows right/front/up/pos), CColor.h,
  CRenderBin.h/CUcodeRenderBin.h and src/game/particlesystem.cpp's declarations and statics; the header port alone
  scores the same as the old draft (534 with the GXColor change below). Three spellings carry over from the old
  draft's own CVector3:
  - `((float*)&v)[i]` where the old draft wrote `v[i]`: the original keeps every vector local in memory (a, b,
    centre, size, color, vel, spawn, the Sub results, all on the stack). The header's `operator[]` (`d.v[i]`) lets
    CW keep them in registers (frame 1168 vs 1504, 896 lines). Policy question: the original's operator[] may have
    been the address-taking `(&x)[i]` form; a header change would need the every-includer check.
  - CColor's default constructor in the original sets (0, 0, 0, 0x80) (16 stb at 136..154); the header's is empty,
    so the draft writes `CColor c0(0, 0, 0, 0x80)` with the header's 4-argument constructor.
  - CParticleSystem is a local copy of the header with GetRenderType returning int (the original compares r3 with
    cmpw, no clrlwi) and RenderSystem returning bool (li r3,1 on both returns). The header has unsigned char and void.
- 543 -> 534: `GXColor4u8(color.x, color.y, color.z, color.w)` at all four vertices. The original's conversion
  temps (stfd 864/856/848/840 ...) are allocated in argument evaluation order: plain member arguments evaluate left to
  right, operator[] arguments right to left and before the plain ones.
- 534 -> 542 but blind 463 -> 391: setup in the original's store order. The first setup block's stores read the
  source order: growth -= 1, sizeLow.y/sizeHigh.y *= 0.7, sizeRange/spawnRange/velRange Sub, rotLow/rotHigh *= spin,
  rotRange, birth[0..3], birthRange.Sub(CVector3(c1.r, c1.g, c1.b), birth) (spin first).
- 542 -> 462: the setup's first block ends inside `CVector3(c1.r, c1.g, c1.b)`: the arguments are separate
  statements evaluated right to left, and the original's block holds c1.b and c1.g but not c1.r (CW's 100-pcode
  block split, dB2's rule). Ours was 2 pcodes over (102 after c1.b). Gen-time ADDIs for +4/+8 field addresses cost
  one each; `sizeLow.d.c.y *= 0.7f` (in place of d.v[1]) and the loop's `((float*)&spawnLow)[1..2]` (or velLow's,
  or sizeLow's) remove them: 99 after c1.b, the block now ends where the original's does and lines 300-375 match.
- 462 -> 455: hill climb of the second setup block's order (scratch/loop12/mM/hc_s.py):
  d1, d0, br3, d2, dr3, d3, dr, el, age, sec, sst, ast, emt, ems (a search result, not a principled order).

## What was left after mM (455)

- Setup block 2 (375-460, ~50 lines): store order differs (orig 324, 312, 296..308, 292, 316, 320, 288, 280, 284).
- Inner loop (600-870, ~230): dB2's block-split constraints still hold: the first loop block needs +8..13 gen pcodes
  by the 5th seed store, the second +10..18 by color[1]'s store, the third about 4 fewer. Accesses inside the loop
  go through hoisted address registers (1 pcode each), so cast or d.v spellings do not move these counts.
- Quad emission (960-1065, ~140): the original computes all 12 corner coordinates in the first join block (v4.x's
  fsubs sits between v1's colour stbs) and its last block starts at v2's colour c3 (the loop's addi r23 sits between
  v2.c3's stfd and lwz). So the original computes the corners before emitting, and block A needs about +14..20 gen
  pcodes over `CVector3 pK(...)` corners (scratch/loop12/mM/gen_j.py F2). CW forward-substitutes the
  (c +- a) - b corners into their uses in every spelling tried (float locals, CVector3 locals, vertex- or
  component-major); in-place `CVector3 p(centre); p -= a; ...` adds stack copies (1182 instructions). Operand order:
  `CVector3 l(c - a ...)` then `l.x + b.x` gives the original's (c-a)-first fadds (scratch/loop12/mM/v/qD.cpp).

## loop12 mM2, 2026-12-07: 455 -> 417

Tools in scratch/loop12/mM2/: ev.sh NAME (build p/NAME.cpp from a quad variant p/NAME.txt with gq.py, score, and
print the quad block split: index of the first WGPIPE store in the second block, original 15), sched.py (research's
sched.py with an `INC` include override), blk.sh (compact pre-RA block dump), hc_q.py (spelling climb), perm.py.
The `INC` override is no longer needed: decision (dd) landed (0305b9c8), and the draft includes the header.

- (dd) landed: CParticleSystem.h GetRenderType returns int, RenderSystem bool (header_change: 29 VERIFIED, plus
  particlesystem_create with its override; particlesystem_property declares its own class and is unchanged).
  The draft's local copy of the header is gone.
- 455 -> 449: quad emission through two inlines, `Vert(x, y, z, const CVector3& c, s, t)` (GXPosition3f32,
  GXColor4u8, GXTexCoord2f32) and `Quad(x0, y0, z0, .. z3, c, zero, one)` (four Verts). Inline arguments are
  evaluated right to left into temporaries before the body, so v4's and v3's corners are computed ahead of the first
  GX write (v1's and v2's are substituted at their uses), all in the first join block, as in the original. Float
  locals, CVector3 locals and component orders all had CW sink the corners (mM).
- 449 -> 434 -> 417: the block split. The original's second block starts at v2's c3 lwz (store index 15); ours
  started at 17. Spelling v1's corner with `.d.v[i]` while the others use `((float*)&v)[i]` defeats the front end's
  common-subexpression merge for those loads, which adds gen-time pcodes (removed again later) ahead of the split:
  split 15, 434. A bit-flip climb over each operand's spelling (hc_q.py) then gave 417 (final spellings in the draft).
- Tried, worse or equal: Quad params component-major or reversed (perm.py over 24 x 6 x 2 orders: the vertex-major
  order is best), colour as four float or u8 params, CVector3 corners by value (1074 lines) or by const reference
  (450), `l`/`r` CVector3 locals for c -+ a (operand order of the fadds becomes the original's (c-a)+b, but 439 after
  the same climb), Quad(l, r, b) computing corners inside (456); z-first component order (pz) climbed to 429;
  l/r through the header's Sub/operator+/-= adds stack copies (1143+ lines). A single-flip climb over all 183
  spelling sites in the function (hc_all.py) finds nothing below 417.

## What is left (417)

- Quad block A (961-1032, ~45 lines): the fadds take b first (`fadds d, b, c-a`; the original has c-a first) and
  the input order differs (preorder.py: 25 positions, no single move fixes it). l/r locals fix the operand order but
  lose elsewhere.
- Setup block 2 (375-460) and the inner loop (600-870) as mM left them.

## loop13 mQ, 2026-12-07: 417 -> 379

Tools in scratch/loop13/mQ/: sc.sh FILE [q|sbs] (score), splits.py (counts at the 5th seed store and color[0..1] and
the loop's block ids, from a gencnt dump), tryrf.sh NAME RANDOM RANDOMFLOAT (variant of Random/RandomFloat: score plus
splits), fsc.sh SRC FORCE (forced-split build and score), hc_all.py (mM2's spelling climb), hc_o.py (setup block 2
statement-order climb). Forced-split probe: research/tools/alloc/gcforce.py.

- Forced splits (gcforce.py) on the 417 draft: block 1 ending after the 5th seed STW and block 2 after color[1]'s store
  give 379; one statement earlier or later costs 7-32 lines; the third block's split (before or after the `if
  (!rotate)` compare) changes nothing.
- What a source change needs, with p extra gen pcodes in each Random's seed-update statement and q in its return and
  conversion: block 1 `5p + 4q` in 8..13 (and `4p + 4q` <= 13 at vel.x's store), block 2 `3p + 4q` in 10..18.
  So p + q = 3 with p <= 1. Per-site changes cannot do it (the loop's member accesses go through hoisted address
  registers; inline value arguments and float temps are copy-propagated before generation: Fade(...) colour helper
  and `float rN = RandomFloat()` locals are byte-identical; a RandomVec(CVector3&, ...) helper loses the hoisting, 878).
- 417 -> 379: `float r = (short)((unsigned short)Random() & 0x7fff);` in RandomFloat (q = 3: clrlwi 16, the mask
  and an extsh at generation, folded later; no code). Other forms with the right splits: Random returning
  `(unsigned)(g_CurrentSeed << 17) >> 17` with `(short)(Random() & 0x7fff)` 383, `(short)((unsigned)(Random() << 17)
  >> 17)` 383, `(short)g_CurrentSeed & 0x7fff` with `(short)(Random() & 0x7fff)` 393. q = 2 forms (`(short)(Random()
  & 0x7fff)`, `(unsigned short)Random() & 0x7fff`) split block 1 right but leave color[1] at 99: 386.
- On 379: the spelling climb (all 183 sites, single flips) and the setup block-2 order climb find nothing; the l/r
  CVector3 corner locals (original fadds operand order) climb to 401 only.

## What is left (379)

- Inner loop (660-900, ~170 lines): the blocks now split where the original's do; what remains is the order of the
  seed stores and conversions inside block 1/2 (the original's 2nd Random computes its seed in r0, ours in r4) and FPR
  colouring.
- Setup block 2 (375-460) and the quad (900-1065) as mM2 left them. preorder.py cannot match setup block 2's nodes:
  its live-in registers differ (f15/f16), so symbolic matching fails for 5 nodes.
