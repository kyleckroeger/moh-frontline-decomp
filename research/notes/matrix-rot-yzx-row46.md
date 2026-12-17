# Row 46 _matrix_rot_yzx (1,016 B): landed 2026-12-13 (loop15 mAL)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

62 -> 0, in unit dmcluster (it is the first function of dmcluster.cpp; static). The row had
been blind 0 with nmap STUCK since loop13: right instructions, wrong float registers.

1. The form climber (research/tools/alloc/fclimb.py, guided by unmet colour requirements, not lines) took the draft from
   62 to 20 in about 25 minutes of two processes: the component arithmetic went from vector temporaries to named floats.
2. degfit.py with IDX=1 on the 20-line form said that two index moves were left: the load of front.x to the bottom of the
   user band, the newUp.z sum a little earlier. The climber had no move that did the first.
3. front.x was a codegen temp, whatever local it was given to. The compiler rereads a member at offset 0 and drops the
   local. `((float*)&front)[0]` keeps it in the named local, which then has an index of its own.
4. Float locals are numbered in declaration order, and a local declared with its initialiser counts where it stands. To
   rank fx below all of them, declare the others first. 28 lines, 2 requirements left, and the climber finished in 80 s.
5. Moving to the shared CVector3/CMatrix headers changed the scaling and the last sum, so those are written out.

Five floats (ux, rx, uz, fy, fz) hold a second value after the first is used up. Giving four of those second values
their own name breaks the match (4 to 110 lines at every declaration position tried on the private-view form).

# Earlier draft notes (loop13, mAA and mAA2; history)

## mAA (loop13) notes, 2026-12-07: rows 46, 82

Tools here: s46.sh (real score), tsc.sh T SRC (compile with a sched.py copy whose pcode-count split threshold is T
instead of 100: dirs t100/t102-t105; dump SRC.tT.sched, object SRC.tT.o), tr.sh (T=100 score + first-body-block
size), scobj.py OBJ KEY [all], preo.py (preorder.py with OBJ= and OFF= for a patched-compiler object / a prologue
offset), gc.sh (gcforce.py counts), fsc.sh (gcforce FORCE + score), climb.py (dependency-safe statement-order climb,
real score), mix.py (d.c / d.v spelling mixes), ird.py (mAB's IR-log compilers with any config), dc/ (row 82 probes).

### Row 46 _matrix_rot_yzx: 109 -> 68 (blind 77 -> 0), draft replaced
- The blind 77 was the pre-RA block split. CW splits the body's first block when the generation-time pcode count
  passes 100 (matching-rules "CW splits straight-line code..."). The original's first body block (instructions
  87-161) ends after the `newRight *= cx` stores AND holds the three sx*front products; `newRight += t4` starts the
  next block. Ours split one statement later, with the products substituted into the += statements.
- Products kept as their own IR statements only with a COMPOUND assignment on the temp: `t4.x = front.x; t4.x *= sx;`
  (u3) or `t4.x = sx; t4.x *= front.x;` (v4). Plain `t4.x = sx * t4.x`, `t4.x = sx * front.x`, an operator*= through
  `this`, a reused temp (t3 as t4), `newRight += front * sx` are all substituted into the += (no change / worse).
- With the products kept, the statement order needs up.x and up.y loaded before right.y: preorder.py GREEDY (on a
  threshold-103 compile so the block holds the original's 75 nodes) named two load moves; the order nR.x, nU.x,
  nU.y, nR.y, nR.z, nU.z (w4) gives the original's block order exactly (preo mismatch 0) and the six sin/cos colours.
- Count: v4 (sx first, the original's operand order) costs 7 pcodes (3 fmr + reloaded front.x), one too many: the
  split lands before newRight.z's *= (block 73). u3 (front.x first, 6 pcodes) placed before `newRight *= cx` gives the
  original's split (block 75), real 68, blind 0, len equal. Left: (a) u3's products are fx*sx (orig sx*fx: lines
  147-149); (b) FPR colours: nmap.py says STUCK (u3.nmap; partly polluted by the 3 swapped operands).
- To get v4's order at u3's count, the block needs one generated pcode less before the split. Inert for the count:
  every t3/c/t4 statement order (z1-z5), newRight *= cx component order (o_*), t4 placement anywhere in c/t3 (p1-p7),
  d.v[] spellings (512-mask mix: all raise the count), d.v[0] only on the two front.x reads (q1, no CSE), a
  componentwise operator*=(const CVector3&) (len +5). front.x is reloaded for every read (no IR CSE of the
  offset-0 direct field), the copies cost 8 pcodes per row, cx's call result 2 FMRs.
- Statement-order climbs (real compiler): from x1 (v4 before *=) 109 -> 86 (block 74), from u3 no gain in ~300 steps.

### Row 46, mAA2 (loop13, 2026-12-07): 68 -> 62, blind 0, sx-first products; colours left
Scratch: scratch/loop13/mAA2/ (notes.md, tools, candidates).
- sx-first products at the original's split: dv7.cpp (67, blind 0). The count fix: newUp.z's two block-7 accesses
  spelled with two distinct single-use spellings (`newUp.d.v[2] = cz * up.d.c.z;` and `((float*)&newUp)[2] +=
  t2.d.c.z;`), so the address CSE temp (&newUp+8, an addi at generation) is first used in block 8: one pcode less.
  `(&newUp.d.c.x)[2]`, `*(&newUp.d.c.y + 1)`, `newUp[2]` (operator[] -> d.v[i]) fold onto d.c / d.v (no gain).
- Other ways to get the count (all checked): newUp.z += t2.z moved last in the block (cost of the last statement is
  not counted; e5: 63 but schedule changed), const local fx = front.x (g3: block-exact, sx-first, 99: fx is named,
  imove wants it at a codegen-temp index), out-ref Load2 (g4, 99). Named non-const fx, comma statements, const
  sin/cos, `CVector3 right = m.GetRight()` (drops the @6 stores), plain products before *= (substituted, len 250).
- `newFront += CVector3(sy * newUp.x, ...)` or `newFront += newUp * sy` (t5 as a ctor/operator form: y/z products
  become the ctor's parameter temps in the @ band): 68 -> 63 on u3 (c00010), kept.
- Statement climb (climb2.py, real score) from dv7: 62 (td1.cpp, blind 3); blind-weighted climbs (W=5): 63 blind 0
  (w3b.cpp from dv7, w4b.cpp from td1). c as three named floats: -1 (tf1 61).
- nmap STUCK on every variant; ig.py greedy index moves keep asking for the newUp += t2 fadds generated right after
  the cz products (before newRight -= t1), the t1.x product at the lowest index, the t2.z / t3.x products in the @
  band. Moving the whole t2 group before t1 adds a callee register (len 258); the climb's partial version (newUp.x +=
  early) is td1.
- Inert / worse: Scale-style natural form (sc1, block split moves, len 250), ctor/operator forms for t1/t2/t3
  (fm/, ct/), block-8 forms (b8/: t5/t6/newFront/newUp *= spellings), declaration order of named locals (psim: no
  gain), t4 declaration position.

### Row 82 CScene::SweepAllExtents: no change (185)
- IR log (mAB's ircc with scene_findif flags): the IR dead-assignment pass loops to a fixpoint, one chain level per
  round (draft: round-2 adds, round-2 resumes, round-1 adds, round-1 starts; a 10-deep chain in a probe went too).
  So the original's round-1 adds were not dead in the IR at all; something the backend drops must have read them.
- Probes (dc/, counting neg/add/subf in the object): long/ul/short/char/float/double/long long arrays, a struct
  array and struct fields, self-assignment `t = t;` after round 1 (both arrays and scalars, with or without round
  2), `(void)&t`, an empty inline taking `long*`, a two-iteration loop over both rounds (CW does not unroll it; the
  array stays in memory): every form drops all negs or keeps everything with stack stores (`long* p = t;` unused).
- extab for 800d8bac is the no-action form (200a0000 00000000): no destructible timer object.
