# loop7 tricks (2026-11-30)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

## dB (particles, 2026-11-30)
- **Literal float arguments of a store inline are re-loaded at every use; named locals are hoisted.** RenderSystem's
  `GXTexCoord2f32(0.0f, 1.0f)` (inline FIFO stores) loads the pool constant before each store inside the loop
  (8 lfs); the original keeps 0.0f/1.0f in callee FPRs across both loops. `float zero = 0.0f, one = 1.0f;` before
  the loop and `GXTexCoord2f32(zero, one)` gives the original (and shares `one` with the other 1.0f uses): 738 -> 619.
  Look for it when the original has a constant in a callee register that ours reloads with `lfs rX,@k(r2)`.
- **`x * K` with a constant K canonicalises to `fmuls d,K,x`; a compound assignment keeps `fmuls d,x,K`.**
  `float r = Random(); r *= 1.0f / 32767.0f; return r;` gave the original's operand order (and the K/magic
  colours); `(float)Random() * K`, `K * (float)Random()`, named-local K and static const K all gave K first.
- **The shared-header CVector3 copy constructor (`: CVector3Base(o)`) folds a global's +8 into the base register**
  where the draft's `*(double*)&z = *(const double*)&o.z` copy kept `addi rX,base,off` address temps (3 extra addi).
- **Big straight-line loop bodies are split into several pre-RA blocks** (sched.py; not at statement boundaries:
  inside inlines, around 62-70 pcodes): the original's first loop block ends earlier (after the 5th Random's seed
  store) than ours. Helper inlines (RandomRange(low, range)) moved the split only a few pcodes. Rule not found.
- Stores through `float&` (operator[]) keep source order in the schedule: the original's stack-store order in a loop
  body is its source statement order (RenderSystem 619 -> 582).
- (dD, rows 62/63 random/iSNDrandom, GC 1.3) An unfolded `+K` / `-K` pair on a variable gives the
  original's `addi rX,rY,0` under GC 1.3: `unsigned long sum = a + 1; sum -= 1; sum += b;` (compound
  assignments are not forward-substituted, so the IR keeps `ADDI s,a,1; ADDI s,s,-1`, the backend
  merges them into `ADDI s,a,0`, and 1.3's const prop keeps it; 1.3.2 folds it). A plain `x = b + x`
  after it forward-substitutes and reassociates to `(t + b) - 1`. Score 79 -> 23 / 80 -> 24, not
  landed (form question; operand order of the following add left).
- (dD, row 33) Before treating a row as "different inline bodies per fragment", score it with the
  landed siblings' exact bodies: FlagAsOccupied was exact at once with CoverPoint_peek's GetTypes.
- (dD, row 88) A string another function of the file creates between two of yours shifts base+offset
  immediates (`addi r3,r31,K` off one ...rodata.0 base); pooling cannot fix those, only having the
  creating function in the same unit (whole-file merge) can.

## dC (rows 32, 85)
- BSFileReadClass: an inline's by-value PARAMETER that is swapped in memory (SwapInPlace(count)) is laid out in
  the inline region in expansion order (slot 100 like the original's third depth-1 ChangeEndian bytes), where the
  same variable as a user local goes to the user region and shifts every inline slot. Inline-region slot order
  also follows call depth: a template ChangeEndian<T> (depth +1) vs a direct ChangeEndian(int&) moves a slot.
- Struct-field wrapper on a loop pointer (`struct { BSArg* p; } arg;`) colours it before the ChangeEndian byte
  temps: BSFileReadClass -12 lines (199 -> 187; 209 -> 197 on the plain draft).
- An inline that returns int from two paths (`return 5` in a loop, `return 0` after a call) leaves `li r0,0` +
  `mr r3,r0`: the return temp is live with the call result in r3 and cannot coalesce. A direct `li r3,0` in the
  original means the return is in the function itself.
- (dE) Label numbers place literals: MWCC names @N objects at code generation (a function's strings just
  before its extab record), so the original ELF's @-numbers show which emitted function first used a pooled
  literal. toilet.cpp's "data/%d/%d_%d/%s" (@512) sits right after TLT_LoadFromRepository's records although
  only TLT_Init (emitted last) keeps it: a stripped gap function emitted between them made it (landed 57437ef4).
- (dE) CVector3 copies that come out lfd,lfd,stfd,stfd from heap to heap are the original's union-copy __as__
  (`d = other.d`); the shared header's pair-cast operator= gives lfd/stfd/lfd/stfd there (GenerateTestSplinePath).
## dB2 (particles, 2026-11-30)
- **Pre-RA block split = generation-time pcode count > 100 before an IR statement** (mwcceppc 1.3.2 0x433695 and six
  sibling sites: `cmp word [pclastblock+0x28],100; jle; branch_label(makepclabel())`). Counted when the pcodes are
  generated (each use rematerialises constants: lis/addi multipliers, the int->float lfd magic + lis 0x4330; loads later
  CSE'd or hoisted), so final blocks are 60-70 instructions. Splits only at IR statement boundaries, which include those
  of expanded inlines. Tool: dB2/gencnt.py (GENALL=1 dumps every generated pcode) and dB2/gc.sh. To move a split
  earlier, the source must generate more pcodes before it (a `short` return adds an extsh per call, removed later).
  Patched-threshold compilers (dB2/cc_t/<T>) let you measure what a split is worth before hunting a form (RenderSystem:
  ~20 lines).
- **FPR colouring with no node near K=32 is pure index order**: dB2/ixfit.py replays simplify+colour exactly with
  re-keyed vreg indices (FPR, uses nmap's orig colours), ixclimb.py greedily searches index moves. Use it to learn
  WHICH values must rank above which before trying spellings.
- (dA) An assignment INSIDE an expression keeps an int local that every statement form folds back into a CSE temp:
  `ReadObject((int*)((char*)*stack - (off = (count - 2) * sizeof(int))))`, later reads `(char*)*stack - off`. The
  local lands in the user band (below every '@'), so it pops after late split webs. Closed GetObjInfo (16 -> 0).
  Struct-field and `x = e; x *= k;` forms were all substituted. Rule in matching-rules.md.
- (dA) CSE load temps are numbered in the order their RE-USE is found, statements in order, each expression walked
  right operand first (Cross(a,b) gives b.z, a.z, b.x, a.y, b.y, a.x). A value-returning inline for one component
  (`Det(a,b,c,d) { return a*b - c*d; }`) changes that numbering without changing code (UpdateAnimation 16 -> 13).
- (dE2) Header experiments without disturbing the checkout: `git worktree add --detach scratch/.../wt HEAD`, symlink
  orig/, copy build/compiler + build/tools; `python3 tools/reconstruct.py` runs there, and
  TRY_HEADER_ROOT=<wt> with try_header.verify checks every unit in parallel (scratch/loop7/dE2/verall.py).
  A header edit that only renumbers compiler-local @N names breaks units with stripped label lists; remap.py
  renames them by section+offset.
- (dE2) A reference local (`T& end = arr[last]`) or pointer local (`float* g = &gamma[last]`) changes the degree of
  the CSE'd address webs; dropping them fixed every GPR of GenerateTestSplinePath (424 -> 130 fast).
- (dE2) Swapping two independent statements can fix the op order but scramble colours: try moving whole
  per-variable chains (all of b, then all of a), not single statements.
- (mA) CW 1.3.2 knows `#pragma inline_max_size(n)` and `#pragma inline_max_total_size(n)`. On BeginUpdate (beginupdate fragment with
  the CVector3 helpers inline) inline_max_size 39..41 brings 923 -> 140 (only ctor(fff)/Add still inlined); total_size cuts all inlining
  after a point. `#pragma auto_inline off` did NOT stop auto-inlining of weak non-inline helpers defined before the function (923);
  only the `-inline on` flag did. Not an accepted form yet (see mA/notes.md question 1).
- [dG] CVector3 whole-union operator= (`d = o.d`, header since 8cbfddd1) vs pair-wise `d.pair[0]=..;d.pair[1]=..`:
  when assigning from a by-value temp (`v = m.GetRight();`) the whole-union body lets the compiler drop the temp
  copy (_matrix_rot_yzx: -26 instructions, 109 -> 253). If a private view's pair-wise operator= scores better, keep it.
  Rescore of all parked rows after 8cbfddd1: no row changed (scratch/loop7/dG/notes.md).
## dA2 (2026-11-30)
- (dA2, UpdateAnimation 13 -> 5) **A CSE load temp that must colour before every other temp of its block can be an
  inline's named local**: perm.py (all index permutations of a node set through fitF's exact simplify+colour) showed
  right.x must be created before dir.z, which no statement order of the written-out Cross gives (each component is
  used twice, so second-use order is fixed by the statement it sits in); mv.py showed any index from just above dir.z
  up to the codegen band works, i.e. the inline-local band. `static inline void UpCross(up, right, dir) { up.x = ...;
  float rx = right.x; up.y = ... - rx * dir.z; up.z = rx * dir.y - ...; }` closes the block. Declared at the top it
  swaps the first two loads (schedule), in-expression `(rx = right.x)` swaps an fmuls operand order.
  Before trying spellings, run perm.py on the block's temps: the set of valid orders often has a single forced
  relation (here: right.x first; block A: dir.x above front.x).
- (dA2) Inline helpers change the reuse-discovery order inside one statement: `Mul(rx,dy) - ry*dx` discovers Mul's
  operands first (b then a), `Det(a,b,c,d){a*b-c*d}` discovers a, d, c, b; `Det3(a,b,cd)` a, b, then cd right-first.
- (dA2, _AnimTranDoTransition) Moving a whole function body into a `static inline` called with the params (needs
  `#pragma inline_max_size(10000)`; `always_inline` does not inline a big body) turns the params into inline locals
  ranked above the optimizer's IVs and hoisted addresses, but also turns named locals into temps: their kept copies
  (`mr` after a call into `transition`) coalesce away.
## mB (MP built-ins, 2026-11-30)
- A built-in whose result the original keeps in a stack slot (`stw r0,8(r1)` right after the `clrlwi.` of a bool
  call result, `lwz` back before the `**sp` store, one callee register fewer): `int added = f(); ...
  **sp = *(int*)&added;` (the house `*(int*)&value` return form, on an int). BIFunc_MPAddPlayerHealth 66 -> 0.
- Plain inline-call arguments evaluate right to left (GetText(weapon) before GetText(766)); the original fetched the
  first one first: a named local for it (`char* msg = umTable.GetText(766); sprintf(.., msg, name(), GetText(w))`).
- An extern class with no data members (`class CShellMenu { void f(); }; extern CShellMenu g_Shell;`) is addressed
  through r13 (size 1 = small data); the original's lis/addi needs its size. Check `li r3,0` vs `addi r3,rX,lo`.
- sim2 with the spill picks taken from the recorded stack (scratch/loop7/mB/sim3.py) reproduces our colours exactly
  where fit.py's sim2 did not (DrawFragCount: 90 vs 99 of 105); use it for index/degree searches.

## dA3 (2026-11-30)
- (dA3, UpdateAnimation 5 -> 0, landed 06b39691) **A reference local keeps a vector's loads out of CSE**: a written-out
  dot on `flat` CSEs flat's loads with the later `flat += ...` (452), but through `const CVector3& cf = flat;` they
  stay reloaded as with the member Dot. That frees the written-out form for an in-expression user local
  (`cf.x * (fx = front.x) + ...`), which moved front.x from a too-early CSE temp to the user band. Free inlines with
  float parameters break whole-expression CSE (per-call parameter copies) and leave a product unfused.
