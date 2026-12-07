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

## What is left (455)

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
