# Row 86 CParticleSystem::RenderSystem (0x8007d704, 4,532 B): landed 2026-12-13 (loop15 mAM)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

191 -> 0, as the fragment unit particlesystem_render. The earlier history (854 -> 191) is in this note's second part.

**The method that closed it.** The three open blocks are all scheduled a second time after allocation, so the line score
and preorder.py say nothing about them. research/tools/alloc/blockreplay.py puts the original's registers on our pre-RA
order and replays the second pass. `clash 0 bad 0` means the order is right and only colours are left. Climbing on that
number, not on lines, solved all three orders. A right step often raised the line score (quad 48 -> 70, setup 75 -> 80).
Then colclimb.c (exact FPR simplify and colour replay) said which webs had to move, and the spelling followed.

1. **Quad (48 -> 0).** Order: c - a and c + a are named, and each corner accumulates (`x0 = l; x0 += b`). A compound
   assignment is never substituted into its use, so all twelve corners stay ahead of the block split. Colours: the corners
   must be numbered above the '@' temps and the edges below them. So the corners are Quad's by-value parameters and
   `x0 += b.d.v[0]` happens inside it. The right edge is declared before the left (7 -> 0). Quad is over the default
   inline limit, hence `#pragma inline_max_size(2000)` (an accepted form).
2. **Rotate (63 -> 0).** Order: s*x, s*y, s*z as named products up front; after that the natural row or column order of
   the matrix gives 0/0 (the old draft's climbed order was wrong). Colours: right[0] and up[0] as named locals (offset-0
   reads are otherwise separate late temps), `tx = t; tx *= axis.x` as in the landed CMatrix::BuildRot, declaration order
   rx ux w c sx sy sz h. With tx a named leaf, `tx * y` gives the original's operand order.
3. **Setup block 2 (75 + 5 -> 0).** Order: both end colours are built as vectors first (birthEnd, the deathBase stores in
   order 0 1 2 3, deathEnd), then the two Subs. The old draft built them inside the Sub calls. Colours: a2 copied
   into a named local (65 -> 7), and `now` read straight from the manager's member and declared after `life`
   (7 -> 0). Through the GetCurrentTicks inline it is a return temp, which is numbered above every user local.

RandomFloat's redundant mask in the old draft is gone: Random returns a short from an unsigned short expression and
RandomFloat keeps it in an unsigned short. Only these type conversions, which emit no code, give the inner loop's block
splits. 480 combinations of types were tried (scratch/loop15/mAM/rf.py); `return r *= k` is still needed (25 without it).

The file's .bss is defined as constructor-free views (pooled), like particlesystem_active. The note that this row could
only land with the whole file was wrong. Mixed `((float*)&v)[i]` and `v.d.v[i]` spellings are still search results.

---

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

## loop13 mQ2, 2026-12-07: 379 -> 199

Tools in scratch/loop13/mQ2/: d.py (mM's scorer plus an `all` mode: `RNG=a-b python3 d.py RenderSystem FILE all`
prints both columns with `*` on differing lines), tryrf.sh NAME RANDOM RANDOMFLOAT (Random/RandomFloat variant: score
and splits), fm.sh SRC (pre-RA FSUBS/FMULS operands of loop block 1), hc_lines.py IN OUT FIRST N (move-one climb over N
consecutive lines; `CONS='a<b,...'` keeps dependencies), decl.py (moves `float X;` declarations), perm6.py (pre-loop
statement permutations), hc_mx.py (rotation-matrix spelling climb), hc_all.py (mM2's spelling climb).

- 379 -> 335: RandomFloat `float r = (short)((unsigned short)Random() & 0x7fff); return r *= 1.0f / 32767.0f;`.
  The original's fsubs (conversion) and fmuls (scale) results are in different registers (681 fsubs f2 then 691 fmuls
  f8,f2,f31), so they are separate virtual registers; in-place `r *= k; return r;` makes them one (the local's).
  `return r * k` (and `return conv * k`, 351) gives the product its own register but generates k first (fmuls f8,f30,f2,
  and the hoisted constants swap f30/f31). `return r *= k` (or a `float k` local, `return r * k`) has both: conversion
  first, product new.
- 335 -> 328: `float youth;` declared before `float seconds;` (assigned in the loop). The callee-saved FPRs were youth
  f23, scale f24, growth f25, seconds f26; the original has youth f26, seconds f25, growth f24, scale f23. Any position
  before `float seconds` gives 328; moving the declarations of now/life/a0..a2/rotLow does nothing or worse.
- 328 -> 323: rotation matrix statement order m10, m01, m02, m11, m12, m21, m20, m00, m22 (hc_lines.py; a search result).
  Spelling the matrix with named sx/sy/sz/kx/ky/kz locals is the same code (CSE); per-statement operand orders change
  nothing (hc_mx.py).
- 323 -> 297: pre-loop `force.Scale(drift, seconds2)` before `offset.Scale(pull, emitTime)` (perm6.py over the 7
  statements: every top order has force first). Block 600-646 matches.
- 297 -> 239 -> 199: loop statement order size.x, size.y, angle, then centre[0..2] (hc_lines.py over the 18 loop
  statements with the Random order and data dependencies fixed). Lines 650-850 (the whole Random part of the loop)
  now match. NB: the unconstrained climb found 236 with size.y before size.x, which swaps which Random goes where; the
  original's 9th Random (conversion slot 800) feeds size.x (stfs 152), so that order is wrong despite the score.
- 199 -> 191: in the `!rotate` branch `float h;` declared before `float w = ...` (w f7, h f6 as in the original).
  Declaration positions of s, c, k, w, h in the rotate branch (or moved to function/loop scope) change nothing.
- Dry on 191: spelling climb (hc_all.py, all 183 sites); statement-order climbs over setup block 1 (spin ..
  birthRange.Sub), setup block 2 (all 720 orders of d0..d3/br3/dr3), the setup tail (elapsed .. zero/one, calls kept
  in order), the loop head (emit2 .. youth) and the rotation matrix (random restarts, pair-structured orders: 193+);
  declaration positions of every float local (decl.py); all float locals declared at the top of the function (234,
  climbed to 230 only); l/r quad corner locals (228, spelling climb 213; forcing the original's quad block split on
  that form gives 221); gcforce.py probes of every statement boundary in the setup blocks and the rotate block (no
  forced split beats 191: the splits there are right).
- fitF.py (nmap POSMAP=1 on 191, record 3) on the now/life swap: only moving `now` (node 112) to an index above ~670
  (a late codegen temp, not a user local) gains (+2 nodes). `elapsed = GetCurrentTicks(); elapsed -= m_emitTicks;`
  scores 193.

## What is left (191)

- Setup block 2 (375-460, ~76 lines): the a0 / c0.g-conversion colours (f13/f14) and now/life (f16/f15) are swapped
  coming in, then the block's order differs (it is rescheduled after allocation: the spilled secondsStep..emitStep
  stores are appended, so preorder.py cannot replay it).
- Rotate block (889-960, ~65): c f19, s*axis.x f18, s*axis.y f17, w f20 in the original (ours c f5); the block is
  rescheduled after allocation (size.y spill). nmap's per-node map there is ambiguous.
- Quad (961-1060, ~50): the corner fadds take b first (`fadds d, b, c-a`, original c-a first) and the colours follow.

## loop13 mQ3, 2026-12-07: 191 flat

Tools in scratch/loop13/mQ3/ (notes.md there): sym.py (symbolic value flow of both columns of a d.py `all` dump:
maps each original def to our register when a block is rescheduled after allocation), fixmap.py (rewrites nmap's
ambiguous `orig fA/fB` lines in one block with sym.py's single register so fitF can score them), fitF_q.py (top 40
index moves and degree adds), secs.sh (mismatches per section), cc.py (compile and disassemble a probe file).

- Rotate block (889-960): the value flow is identical to the original's (sym.py maps every def one-to-one), so only
  the colours and the post-allocation order differ. fitF on the fixed map (182 of 319 nodes right): the only big
  single change is m[1][1]'s value (node 488) at index 527-528 (+14 nodes). One slot either side loses nodes, so no
  source change follows from it. A +1 degree on node 500 (the up.y load) or node 553 gives +6.
- Quad (961-1065): commutative float ops put a lone leaf operand first (matching-rules.md). So the original's
  `fadds d, (c-a), b` means c-a and c+a were named variables. With named float l/r (231), CVector3 l/r (230) or
  every b spelled as a cast (228), the 1-op corner arguments are substituted at their uses: the vertex 3/4 corners
  land after the quad block split, where the original computes all twelve in block 1. All 720 l/r statement orders
  stay at 231, and a spelling climb over the 24 l/r sites gives 218. In the base form, an all-cast spelling of the
  Quad arguments keeps every corner as an early inline temp (223). Component-major, reversed or y/z/x Quad
  parameter orders give 197 or more.
- Inert or worse on 191: a BuildRot(CMatrix33&, axis, s, c) inline (193, blind 174 but regs 97; climbing its
  statement order is flat), angle inside the inline (198), sin/cos as call arguments (cos is called first: 355),
  an XRows vector-matrix inline for a/b (191/193), named copies of s, c or k at every position (inert),
  `(1.0f - c)` without the k name (inert), SinCos/Cos/Sin out-reference inlines (inert), Sinf/Cosf value inlines
  (196), w/h hoisted above `if (!rotate)` (609), climbs over the a/b row order, alone and together with the matrix
  statements (flat). For `now`: out-reference, pointer-out, split declaration and value-returning inline are all
  inert.
