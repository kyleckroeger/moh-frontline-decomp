# Matching rules found in the matching-plan run (2026-11-17)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

Compiler behaviours that closed a queue row; each was tried on the other rows of its group.

- **An empty member destructor changes a constructor's registers.** A class member whose type has
  `~T() {}` (even empty and inlined) makes CW build the constructor's code differently: in
  RCMP::DECODER's constructor the vtable address and the shared zero got one register (r5, the
  vtable stored before `li r5,0`) only once CODEC_IDATA had its destructor; without it the zero was
  hoisted above the vtable store into r5 and the vtable went to r6. Check other units' weak copies
  (here avplayer's `__dt__Q24RCMP11CODEC_IDATAFv`) for destructors a class view is missing.
- **A weak inline function lands where its first referencing function is emitted.** CW emits a
  referenced inline/weak function right after the function that first references it (queued in
  reference order); a reference made only by `__sinit` puts it after `__sinit`. If the original has
  the weak copy before `__sinit` and no kept function references it, a stripped function did: use
  an accepted gap function (`--linker-stripped`). A `delete p` through a virtual destructor counts
  as a reference. Such a gap function also makes its class's vtable and RTTI emit at that point;
  with `-inline auto` that put RCMP_SYSTEM's records before DECODER's, and `-inline deferred,auto`
  (source last to first) gave the original's order (rcmpbase.cpp).
- **A `.bss` destructor-chain record numbered far below the file's first extab label** (`@106` vs
  `@173`) means the global was defined near the top of the file.
- **A class `operator new` that returns through a named local puts the new-expression's result in
  the highest callee register.** `void* p = alloc(...); return p;` instead of `return alloc(...);`
  (same code wherever the result is only returned): in RCMP::MOHFL_VD_create the GCHW_VD pointer
  moved from r29 to r31 and the constructor's inlined parameters fell into the original's order
  (17 -> 0, with the frame height declared before the width). swvideodisplaylist_dtor's
  GCSW_VD_create, which shares VIDEO_DRIVER's operator new, is unchanged by it. Of the other near
  rows only MOHFL had a class operator new.
- **A constructor inlined into its only caller can still be a linker-stripped function.** If a
  weak copy (VIDEO_DRIVER's destructor) sits between the previous function and the caller, define
  the constructor out of line just before the caller: it emits there, pulls the weak copy after
  it, and `strip_unused` drops it (accepted gap function; hwvideodisplaylist.cpp).
- **Register priority comes from Chaitin sweep levels, not only declaration order** (regA,
  BIFunc_GetInitialBuddyOrders). CW's allocator (described in the mwcc-debugger README,
  github.com/cadmic/mwcc-debugger): phase 1 sweeps the variables repeatedly and removes any with
  at most 28 remaining neighbours (r0/r3-r12 count as neighbours for values live across calls;
  coalesced copies stay in the graph as neighbours); a variable removed in a later sweep gets a
  higher priority than every variable of an earlier sweep. Phase 2 assigns by priority: the lowest
  numbered callee register already in use that no assigned neighbour holds, else a new one below
  (calibrated: `int a = g(); int b = g(); h(); k(a, b); int c = g(); ...` gives a r31, b r30, c r30).
  Declaration order therefore ranks locals only inside one sweep; a busy caller can push some of an
  inline's locals into a later sweep and invert their rank. Lever: put the loop body in an inline
  with parameters (the entry and slot) and declare the locals inside it; GI's ready-list dump went
  from the soldier ranked above the node (any of 900+ declaration orders, a 23k-iteration permuter)
  to the original order. Re-sweep the float declaration orders of the other inline blocks after it.
  Same lever closed CPlayerObject::SetFinishedLevelData (regA3): `this` ranked above the loop
  index (lifted into a later sweep); writing the loop in the caller with its body in a free inline
  `SaveWeaponEntry(CWeapon* weapon, int i, int mission, int stage)` gave the original i r29 > this r28
  (the same body inside a member loop inline stayed 11 lines off).
- **Same final code, different pre-RA graph: try the loop form of an unrolled search** (regrules,
  AnimStProcess). An if/else chain that CW could also have produced by fully unrolling a small
  constant-count loop ('int last = 3; if (!s[3]) { last = 2; if (!s[2]) ... }') compiles to the same
  instructions as 'for (last = 3; last >= 0; last--) if (s[last]) break;', but the allocator sees a
  different graph (more values alive with the loop's induction variable before unrolling), which
  changes which values are still blocked in the first simplify sweep. Here it moved owner above the
  strength-reduced slot pointer (r31/r30, 23 -> 0). Try it whenever a long-lived value ranks one
  place too low and the code contains a hand-unrolled compare chain.
- **The allocator, read from the compiler binary** (mwcceppc.exe 1.3.2, x86; Coloring.c strings
  locate it): colorinstructions 0x5077b0 builds the graph (0x579cf0), simplifies (0x507b50) and
  colours (0x507a30). Simplify sweeps the virtual registers in INDEX order and removes every node
  with degree < K at once (neighbours decremented immediately), repeating sweeps; when a sweep
  removes nothing it pushes the node with the smallest cost/degree and sweeps again. Colouring pops
  the last pushed first and takes the lowest-numbered register among the volatiles and the
  nonvolatiles already obtained that no coloured neighbour holds; otherwise it obtains the next
  nonvolatile (r31 down). Measured index order (highest index is coloured first when nothing is
  blocked): optimizer temps (IV pointers/offsets, hoisted constants and addresses) > inline-expanded
  variables > outer locals (first declared highest) > outer params (LAST param highest); inline
  params rank first-param-highest (in3(k(1),k(2),k(3)): x r31 > y r30 > z r29). Probes and the
  replay tool (scratch/loop4/regrules/sim.py, calib.py: 1139 of 1396 landed functions with DWARF
  reproduced at K=28) are in scratch/loop4/regrules.
- **Value-returning inline arguments are evaluated into temporaries right to left** (regA3,
  CInputManager::Update). A plain expression argument of an inline is forwarded to its use, so
  the inline's body order decides the instruction and register order. Wrapping the arguments in
  small value-returning inlines (`Both(b, Lo(input), Hi(input))`, `Hi(v) { return v >> 8; }`) makes
  CW compute them as temporaries at the call, last argument first: the original's high button
  number computed first (r6) and the low one tested first. Local copies, parameter types, parameter
  orders and body orders (70+ forms) were inert. Try it when the original computes an operand
  earlier than its first use.
- **The loop form of an unrolled chain also fixes volatile registers** (regA3, AnimStStartState).
  _AnimStGetUnusedStateID's four `if ((u16)id == slots[k].state)` compares (state in r0, id in r3
  for every spelling, operand orders and helper forms) match as a fully unrolled pointer loop
  `for (int j = 0; j < 4; j++, slot++) if (slot->state == (u16)id) { ...; break; }` (state r3,
  id r0); the indexed loop `slots[j]` is not unrolled (231 lines off).
  Also closed _find_aim_blend_values (regA3): one of four TriangleBlend expansions had two volatile
  FPRs swapped (orig -y below bx - x); a second copy for that call writing the negations as
  `Neg(x)`, `Neg(y)` (value-returning inline) matches, while Neg in the shared copy breaks the others.
  Also closed AddAmo (regA4): to make the original evaluate a call's arguments in a different order
  (here the int argument loaded before the bool's compare), route the call through an inline wrapper
  whose parameters are in the opposite order and pass value-returning inlines (an accessor
  `GetType()` instead of the plain field `m_type`): the last argument is computed first. Plain
  field arguments are forwarded to their uses and did nothing (21 forms before).
- **A statement moved into a small entry inline recolours a shared inline it calls** (on2,
  TLT_LoadFromRepository 13 -> 0). The shared DwiHashMap find (fixed body) coloured p/end/data
  r7/r9/r8 in every caller spelling with a named iterator; 'static inline bool InRepository(char*
  data) { iterator it = g_Repository.find(data); return it != g_Repository.end(); }' gives the
  original's r9/r8/r7. Passing find's result as a value-returning ARGUMENT ('end() != find(data)')
  also fixes the colours but makes the found iterator operator!='s argument, which swaps the two
  subf operands: the original compares 'it != end'. Same lever family as the loop-body entry
  inlines (BIFunc_GetInitialBuddyOrders, SetFinishedLevelData).

- (pnew, CreateRootHierObject 2 -> 0) Placement new where the original compares on the copy ('mr. rB,r3')
  but stores the vtables through r3: that is the DIRECT form 'box = new (alloc()) T' (the box web IS the
  new-expression's temporary; copy forms build through box, 'void* m' forms give 'cmplwi r3; mr', 'if (box)'
  forms keep a redundant beq). When the temporary ranks too high, don't fight it: make the variables that
  must rank ABOVE it compiler temporaries created earlier. A single-use inline that returns through a
  NAMED LOCAL ('T* t = call(); return t;', not 'return call();') turns the caller's variable into one, and
  a class operator new written the same way does it for a 'new T' result. Temporaries rank above all user
  locals, first-created highest.
- **A copy made inside an expression keeps a variable that a copy statement loses** (on3,
  CBulletDecalManager::Init__NotTheVirtualOne). `resource = call(); m_resource = resource;` lets
  CW fold `resource` into the call's result temporary (the DWARF lists the variable in r0): the
  value is then numbered as a temporary and ranks below the loop counter. Writing the member copy
  inside the first use, `if ((m_resource = resource)->data->m_count > 13)`, gives the same
  instructions but keeps `resource` a user variable, which stays blocked in the first simplify
  sweep and takes r31 as in the original. Check DWARF (research/tools/varmap.py) for a variable in
  r0 whenever a call result is copied into a local and a member. Same row: an `(unsigned int)`
  cast on part of an array index, `(unsigned int)(i * 6) + 5`, gave that offset its own induction
  variable created first (the preheader's first `li`); other cast placements kept or broke it.
- **Fold an index into its address, name a reloaded pointer** (on4, SND::decodexac 28 -> 0). Two
  opposite uses of the folded-local lever in one loop. A `float* table = &tab[k * 16]` local ranked
  as a user variable and took the wrong register; an `int ix = k * 16` index used as
  `(&tab[ix])[b >> 4]` is folded by CW into the address temporary (varmap shows `ix` in r0), which
  takes the original's register. The other way round, the per-statement reload of `packet->out`
  coloured before the loop's byte load as a temporary; `float* out = packet->out; out[0] = ..;
  out = packet->out; out[1] = ..;` (same loads) makes it a user variable and swaps the two
  volatile registers to the original's. Also: `*p->in++` used inside an expression increments
  before the load; the original's `lbz` then `addi rX,rX,1` (same register) is the increment as
  its own statement after the reads.
- **Struct-promoted fields rank below every inline local** (ba, BIFunc_AddBuddy 3 -> 0). MWCC numbers
  register candidates (0x435c60): params, user locals, then '@' compiler locals in list order; the
  fields of a struct local that CW splits into registers (a `BuddyInfo info` filled field by field)
  are '@' locals created AFTER inlining, so they come after every inline-expanded local and are
  coloured after them. To put a value below the caller's promoted fields, read it through a struct
  copy that is promoted the same way (`BuddyInfo b = buddies[i]; soldier = b.soldier;` or a
  function-scope `BuddyInfo b; ... b = *node;` declared before the iterator); to put a value above
  all of them, give it an inline's named local. Compiler truth: scratch/loop4/ba/tr.py (ptrace on an
  int3-patched mwcceppc: per function, every vreg's index, '@' name, degree and the colouring stack;
  cl.py prints BA's callee-saved webs in colour order). The colour rule then explains each register:
  a node takes the lowest obtained callee register no coloured neighbour holds, else the next new one.
- **Colour a CSE temp LATER by making it a user local declared last** (tr3, SNDI_precalcaztospkrvol
  4 -> 0). The tracer showed the original's sum register (r30, while ours r31) means the sum was coloured
  after the third branch's b had obtained r30 (lowest free obtained callee wins). A CSE sum is an '@'
  temp (high index, pushed late in sweep 1, popped first); written as a user local `int s = e + d;`
  declared AFTER the locals that must colour before it (d, e, and a, b moved to function scope so
  they are declared first) it gets the lowest index, is pushed first and coloured last. User locals
  index in reverse declaration order, so "declare it after X" = "colour it after X". Declaring s
  before d/e coloured it before them and it took a free volatile (7).
- **Move a user local above an IV by making it an inline local** (tr3, CSoldierObject::Draw 8 -> 0).
  The original's RemoveWeapons weapon pointer (a loop-optimizer '@' temp) shares mesh's r24, so it is
  coloured after mesh; ours ranked mesh (a plain user local, low index) below it. Moving the block that
  declares mesh into a single-use inline member (DrawAttached) makes mesh an inline '@' local created at
  expansion, numbered above the loop optimizer's later temps: it is pushed after the IV, popped and
  coloured before it, and the IV takes the lowest obtained register no neighbour holds (r24).
- **Push an inline's locals later by nesting them one level deeper** (tr1, quick_sort_ 6 -> 0). The tracer
  showed CW creates the '@' locals of the inlines a function calls directly before the locals of the
  inlines THOSE call (depth 1 in source order, then depth 2): the two insertion_sorts' backward-loop
  locals (i, prev) were created before the final loop's unguarded_linear_insert (last, next), so they
  had higher indices, coloured first and took r28/r27, and the final loop's next took the lowest
  obtained register r27 instead of the original's r29 (free once first is dead). Moving the backward
  pass into its own inline (backward_pass, called from insertion_sort) makes its locals depth 2, created
  after the final ULI: next now colours right after first and reuses r29. Writing the swap out inside
  backward_pass (instead of iter_swap at depth 3) keeps the swap temporaries' stack-slot order. Try it
  wherever an inline local that the original colours early is out-ranked by sibling inlines' locals.
- **A block keeps its pre-allocation schedule unless the allocator edits it** (sched, structural
  run 2026-11-24, CCoverPoint::GetPeekLocation 3 -> 0). MWCC schedules each block twice: before
  allocation (virtual registers) and after, but the second pass skips blocks the first one did
  unless a pcode was inserted or deleted there in between; deleting a coalesced copy counts. After
  allocation the real registers add anti/output dependences and the block can come out in another
  order (here `or r5,r5,r4` moved above `lwz r3` because it frees the `and r4` that reuses r4). So
  when the original equals our pre-allocation order (research/tools/alloc/sched.py prints both
  passes and the deleted copies), remove the copy from that block: here
  `CoverPointTypes types = GetTypes();` copied the inline's result into the caller's variable;
  an out parameter assigned at field level, `out.m_bits = types.m_bits & mask.m_bits;
  types.m_bits = out.m_bits;` with `CoverPointTypes types; GetTypes(types);`, defines the
  variable directly (`out = types & mask` through operator= still copies). CoverPoint_modified's
  GetAvailablePeekPosition was respelled the same way (still exact) so every fragment shares one
  GetTypes body.
- **A dead instruction deleted before allocation also triggers the post-allocation reschedule**
  (cB2, coalescing sweep 2026-11-29, PopUpMessage::Scroll 6 -> 0). The edit that clears a block's
  scheduled flag need not be a coalesced copy: 0x579ee5 deletes dead pcode (an EXTSH, RLWINM or LI
  whose result nobody reads) between the passes, which counts too. Scroll's inlined Reset block was
  scheduled only once in ours; replaying the post-allocation pass on it (research/tools/alloc/blk.py)
  gave the original's order exactly. `screenLocY = (int)(12.0f * g_screen.scale)` (an unsigned
  short member through int) leaves an int-to-short `rlwinm ..,0,16,31` that the halfword store
  makes dead; it is deleted, the block is rescheduled, and the code is otherwise identical. Test
  first: if the post-RA replay of our block (real registers) gives the original, look for any
  edit you can add to that block (a temp copy, or a narrowing cast whose mask a store makes dead);
  if it doesn't (GetExtents: the original's order is not reachable by any post-RA input order,
  research/tools/alloc/inv.py), the block was not rescheduled and the difference is elsewhere.
- **A dead instruction can steal an issue slot from the one the original issued** (sched,
  SFILTER_rsf 5 -> 0). Before allocation a ready instruction that makes a successor ready (its
  only remaining predecessor) beats one that does not. `state->position &= 0xffffLL` on an unsigned
  position builds a dead high-word pair `li rH,0; and rX,rH,rH`; the li made the and ready, so it
  took cycle 1's second slot and the mask's `addi` slipped behind the fraction's `srwi`, which
  changed the allocation (fraction r0 instead of r4). `state->position = (int)state->position &
  0xffffLL` makes the high word a `srawi` of the position (still dead), so the li no longer frees
  anything and the addi issues in cycle 1 as in the original. research/tools/alloc/ssim.py replays
  the choice; read the picks in a sched.py dump before trying spellings.
- **A constant initialisation chain stores the last target first** (big, structural run
  2026-11-24, CProfileInitClass's constructor 202 -> 0). `a = b = c = 0;` (accepted: constant
  initialisation chain) stores c, b, a and, in a store-heavy initialiser, also changes how the
  constants are materialised: CProfileInitClass's 31 inline `Set` calls got the original's
  stores 16, 12, 8 and its li/addi grouping (stmw r23, 48-byte frame) only with
  `m_field08 = m_field0c = m_field10 = 0;`; three separate `= 0` statements in that order stored
  the same but spread the constants over more callee registers (stmw r17, 80-byte frame). Try it
  when a run of zero stores is right but the function saves too many registers.
- **Loop-invariant code motion skips expressions of variables assigned inside the loop** (big,
  structural run 2026-11-24, MemoryCardBootUpPortCheck 958 -> 269, draft). MWCC hoists an invariant
  expression such as `(int)top` or `line + 22.0f` to the loop preheader (and then shares it between
  branches) when its operands are set before the loop. The original converted `top` again in each
  branch and added 22 inside the loop: with `float top = 50.0f * scale;` written inside the do-loop
  the multiply is still hoisted (computed once before the loop, as in the original) but the
  dependent conversions stay; `float y = line; ...; y += 22.0f;` inside the loop likewise stays
  where `float y = line + 22.0f;` was hoisted. Symptom: one fctiwz/fadds at our function head
  against several in the original's loop body.
- **Stack layout of user and inline locals** (big3, MemoryCardBootUpPortCheck 269 -> 197, 2026-11-24).
  Aggregate locals (arrays, class objects) are laid out from the bottom of the local area up in
  REVERSE declaration order (the last declared lowest); locals of inline-expanded functions come
  below every user local, and of two inlines the later-expanded one is lower. So an array the
  original keeps lowest but that sits in the middle of the function can be the local of a
  single-use inline helper. A uniform 4-byte shift of every buffer is a wrong class size (CFont is
  40 bytes: CRenderBin 32 + m_data + m_texture).
- **A pointer local gives an argument a height-2 ADDI** (same function). `fmt = "..."; sprintf(buf,
  fmt, c);` compiles to the same instructions as the literal argument, but pre-RA the string address is
  `ADDI vX` + `MR r4,vX` (coalesced away later), height 2 instead of 1, so the scheduler issues it
  first. Use it when the original computes one string/address argument ahead of the other argument
  set-up. Drafts of a file with a block header can `#include "../src/game/<File>_block.h"` (include
  dirs are relative to include/) to get the file's pool order.
- **Vreg numbers follow codegen requests, so a named temporary local moves a value's number** (fitA2,
  structural run 2026-11-24, CheckLineCollision 6 -> 0). GetTypes' `CoverPointTypes mask =
  CoverPointTypes(1) | 2 | 4; out.m_bits = types.m_bits & mask.m_bits;` numbered the masked types
  (`types &= 0xff`) before the mask's `| 4` result; writing the mask as a temporary in the and,
  `out.m_bits = types.m_bits & (CoverPointTypes(1) | 2 | 4).m_bits;`, numbers it after, so simplify
  pops it first and the two volatile registers swap (r4/r5) as in the original. The same body left
  GetPeekLocation's and GetAvailablePeekPosition's code unchanged (only compiler-local @N names in
  .sdata renumbered): when an inline body is shared, test each respelling on every user (fit.py names
  the node; scratch/loop5/fitA2/body.py scores all users at once).
- **Copy coalescing joins a named local only with a physical register** (sched2, structural run
  2026-11-24, BIFunc_MechFollowPath 83 -> 0; InterferenceGraph.c 0x57a1f0). A copy `MR vA,vB` is
  deleted only when the two webs don't interfere AND (one side is already a physical register, or BOTH
  vregs are numbered after the snapshot 0x4cf3b0 takes once params, register vars and NAMED locals are
  numbered, i.e. both are compiler temps: '@'/'$' names such as inline return temps, or optimizer
  temps). Copies are visited block by block in order, so `named = temp` in an early block survives even
  if `named` is merged with an argument register in a later block. Symptom: the original computes a
  value straight into its argument register (`srwi r6,...`) where ours computes into a temp and copies
  (`mr r6,r5`). Fix: make it not a named local (a single-use typed-read inline like
  `inline bool BoolArg(int* arg) { return *arg; }`); keep it named where the original keeps the copy.
- **Add stale degree with returning inlines chained into a call** (cC, coalescing sweep 2026-11-29,
  CExplosion::CheckForObstructions 25 -> 0; same lever as cD's Init in scratch/loop6/TRICKS.md). A
  value one degree short of staying in simplify sweep 1 (sim2 shows it at K-1 at its visit) colours
  too late. Each coalesced copy live across it adds +1 stale degree and changes no code: route a
  value through small returning inlines whose result feeds the next one, `WorldVolume(World())->
  TestCollision(..)` with `World() { return g_scene.m_world; }` and `WorldVolume(w) { return
  w->GetWorldBoundingVolume(0); }`. A single inline was not enough here, and inlines returning a
  constant (`False()`) are folded before allocation (no copy, no stale degree).
- **Number a loop counter above another group by moving the loop into an inline, and the group
  below it through a wrapper inline** (cC, coalescing sweep 2026-11-29, CShellMenu::ShellInit
  135 -> 0). fit.py named the plain function-scope `i` (lowest index, coloured last) as the node to
  renumber above the start file's temporaries (r27 vs the original's r28/r27 swap). Writing the
  loop as `static inline void BootPolys(CSprite*, _spritepolyvert*) { for (int i = 0; ...) }` made
  i an inline local above the user locals; the start file's inline-return temps still ranked above
  it until StartScreen was called through a one-line wrapper (`StartFile(name) { return
  StartScreen(name); }`), which creates its temps one depth later and numbers them below i
  (inline locals: created later = lower index). Also: a named `unsigned long value = 14; if (..)
  value = 35;` coloured after the volatile argument set-up; the ternary `screen = c ? 35 : 14`
  (a temp) coloured first as in the original.
- **A float local reassigned in place is not propagated into the call** (same function): `float yaw =
  *(float*)p; yaw = k2 * (k1 * yaw);` computes the rate at the declaration and adds an FMR into the
  argument register (deleted later), raising the chain's pre-RA height by the copy; the same expression
  written in the call (or as a fresh `float y = ...` local) is propagated to the call's argument order.
  The original's register reuse showed that only "yaw/pitch chain +copy" orders were colourable
  (research/tools/alloc/post.py).
- **Pcode dead-code removal after allocation is block-local** (0x579e50): it walks each block backward
  from the block's live-out set computed BEFORE the pass, so deleting a dead ADD does not make the NEG
  that feeds it dead when the NEG sits in an earlier block (every call ends a block). This is how
  SweepAllExtents keeps `neg r31,r3` of a start tick whose `add` vanished; what keeps the add alive
  through the IR optimizer is still unknown (row 82).
- **A statement split renumbers a hoisted temp into the first simplify sweep** (cA, coalescing sweep
  2026-11-29, SNDtimeremaining 3 -> 0). sim2 showed the loop-hoisted `&sndgs` base (optimizer temp 45)
  at degree 33 at the start of sweep 1 and 29 at its visit (K = 29): only its lower-index neighbours
  pushed before it lower the count, so it fell to sweep 2 and, as the highest index there, coloured
  first (r31) above the user locals voice and result. Writing `time = ((time << 12) / p << 12) / q;`
  as two statements (`time = (time << 12) / p; time = (time << 12) / q;`) gives the same instructions
  but numbers one more vreg before the base (45 -> 46), so one more neighbour is pushed ahead of it:
  degree 28, pushed in sweep 1, coloured after voice/result (r29). Then the user locals' reverse
  declaration order decides voice r31 > result r30. When a temp is one degree short of sweep 1
  (sim2 prints the degree at sweep start), look for a respelling that moves its number up by one.
  Same lever the other way (UpdateProximityTriggerStatus 9 -> 0): a user pointer one degree short of
  being stuck (28 at its sweep-1 visit) coloured late into r29; `axis = !axis;` for
  `axis = axis == false;` inside the inline it spans compiles the same but adds one degree to every web
  live across it, so it is pushed in sweep 2 and takes r31. Respellings of a boolean toggle are a cheap
  degree knob; check sim2's visit degrees (research/tools/alloc/simadd.py prints them) before and after.
- **Supply missing stale degree to a whole loop with temp->temp copies** (cD, coalesce sweep 2026-11-29,
  CStaticObjectFactory::Init 138 -> 21, draft). fit.py found no single fix, but +4 degree on ALL six webs of
  the variant loop (i, the resource, three IVs, count) gave 350 of 353 nodes: the original's loop kept more
  coalesced copies. Two constructs add one deleted temp->temp copy each with unchanged instructions: a
  branchy returning inline's result passed as an inline parameter (`inline void Unlit(CStaticMesh* m)
  { m->EnableLighting(false); }`, `Unlit(t.GetMesh())` instead of `t.GetMesh()->EnableLighting(false)`),
  and a placement-new result used as the call's object (`(new (mesh) CStaticMesh)->Init(data, flag);`
  instead of `new (mesh) CStaticMesh; mesh->Init(data, flag);`). A plain field-reading inline or a
  constant argument is propagated and adds nothing. Search degree on node groups (all locals of one loop
  or region), not single nodes, when fit.py's single changes gain little.
- **Backend strength reduction numbers IVs in reverse order of their basic IVs' updates** (cD2, coalesce sweep
  2026-11-29, CStaticObjectFactory::Init 21 -> 0; StrengthReduction.c 0x56ff80: 0x571500 finds basic IVs
  block by block and 0x571640 PREPENDS each to the loop's list; 0x570140 walks the list and 0x570670 gives each
  distinct multiplier of a BIV one new vreg from the counter, inits it right after the BIV's init (0x570b00,
  `li` folded) and updates it right after each BIV update (0x570a40)). So the BIV updated LAST in the loop is
  reduced FIRST (lower vreg), and a backend IV is always numbered above every IR-made IV ('@NNN' temps). The IR
  loop optimizer folds `a[i*3]` with an 8-byte element into an i*24 IV itself, but keeps `i*3 + 7` (and
  `(int)(i * 3)`) as an int IV J whose `*8` the backend reduces. When the original's colours need an offset IV
  numbered after another backend IV, index through a cast `(int)(i * 3) + k` so the IR keeps a 3i IV whose update
  precedes the other's; `(unsigned)i * 3` leaves the multiply on i itself (reduced first, its update after i++).
  Check: the preheader init order and the latch increment order of the original show which BIV each IV came from.
- **Constants computed before an if's first test come from a one-trip loop** (cC2, coalescing sweep
  2026-11-29, MIX_audioslice 20 -> 0). The original loaded `0.0f`, materialised the `0` later stored
  to a flag (kept in a callee register across a call) and computed a buffer address in the block
  ahead of `if (m->effects && voice->wet ...)`; ours computed them inside the if. Writing the block as
  a loop over one effect send, `for (i = 0; i < 1; i++) { if (..) { ..; sndfx.active = 0; } }`, gives
  the same instructions with those invariants hoisted into the (removed) loop's preheader. Look for it
  when a constant or address appears in the original before a branch that guards its only use. Same
  row: a float tested as `if (x)` orders `fcmpu` (x, 0.0f); `x != 0.0f` and `0.0f != x` both gave
  (0.0f, x) there.
- **Store a later pointer in a dead parameter to take a node off a list** (cC2, coalescing sweep
  2026-11-29, BIFunc_AIStartCoverPointWalkToStored 7 -> 0). A parameter is vreg 32 or so, visited first
  in simplify sweep 1, so its visit degree is its whole adjacency list (stale entries from coalesced
  copies included): at K (29) it is stuck to sweep 2 and colours before the user locals. Respelling the
  copies away does not lower it; a neighbour has to disappear. `object = ((ISceneNode*)object)->
  GetAIDoodad();` then `((AIDoodadView*)object)->filter->object->Call(flag)` keeps the doodad in the
  parameter's register web instead of a temp of its own: same instructions, list 29 -> 28, stack r30 /
  flag r31 as the original.
- **Which side of an inline comparison a temporary sits on renumbers the inline temps** (pe, coalesce sweep
  2026-11-29, CPublisher::PublishEvent 46 -> 0). With the callback named in loop 2 (the original's load order),
  loop 2's iterator web (find_next's return temporary, coalesced with the iterator; index 60) had exactly K = 29
  neighbours left at its sweep-1 visit (simadd.py), so it stayed for sweep 2 and coloured first (r31 for the
  original's r29). `while (end() != it)` (end()'s temporary as the operator's object) numbers it one higher,
  past the loop condition's end pointer: degree 28 at its visit, pushed in sweep 1, colours after the subject and
  the event as in the original, but the compare reads `cmplw end,it`. A mirrored member called on the temporary,
  `bool Differs(const iterator& o) const { return o.m_p != m_p; }` with `while (m_map.end().Differs(it))`, keeps
  the original's operand order and the new numbering. For a node one degree over K whose higher-index
  neighbours include an inline call's temporaries, try swapping the object and argument of that inline.
- **An inlined sqrtf leaves a coalesced copy (CORRECTED by agent sq, 2026-11-29: the hand-written form does NOT remove
  it; sched.py on the landed source still shows both sqrtf FMRs deleted by coalescing, since the copy is inside
  msl_sqrtf's `return x;`. The rewrite closed OnCollision by shifting vreg numbering by one, not by losing the copy.
  The method below (deletion test, wrapper for volatile slot order) still stands; the explanation does not)**
  (sm, coalesce sweep 2026-11-29, CStaticObject::OnCollision 3 -> 0). msl_sqrtf's `return x;` copies the
  argument into the inline's two-definition return temp (`FMR ret,sum`), which coalescing deletes, leaving +1
  stale degree on every FPR web live across it. CVector3::Normalize() keeps it; `float length = v.Length();
  if (length != 0.0f) { float scale = 1.0f / length; v.x *= scale; ... }` written in the function (a NAMED
  user local) compiles to the same instructions without it. Test before editing: delete the merged node's id
  from every adjacency list of the tracer JSON and rerun fitF.py; here only the second of two Normalizes had
  to lose it. Volatile stack slots of inlines follow expansion depth: after the rewrite the two sqrtf
  volatiles swapped (motion's sqrtf one level shallower than away.Normalize()'s); a one-line wrapper,
  `static inline float MotionLength(const CVector3& v) { return v.Length(); }`, restored the order.
- **When every node is far from K, the colour order is index order: place each web by its kind** (bg, coalescing
  sweep 2026-11-29, CScene::Draw 18 -> 0). simadd.py showed all callee webs pushed in sweep 1 (visit degrees
  14-21), so pops run from the highest vreg down and each takes the lowest obtained callee register no
  coloured neighbour holds. Reading the original's colours back gives the required index order (here: two
  camera reloads > the hoisted &m_tm192 temp > the draw loop's node > the first camera load > the light loop's
  node). The three index bands are fixed: inline-expanded locals (created at expansion) > optimizer '@' temps
  (later-created = lower) > user locals (reverse declaration order) > params. So: reloads that must colour first
  become locals of member inlines holding their statements (SetupView, SetupFog); a value that must colour
  below a user local becomes a user local (`vr.p = &(camera = m_camera)->m_tm192;` made the first load the
  named camera while the promoted field vr stays a temp and keeps the hoist); user locals are ordered by
  declaring them up front (`ISceneNode* node2; CCamera* camera;`). nmap.py printed STUCK here, but its
  solver was wrong: hand-checking the pop order against the rule showed the original's colours were feasible.
- **A compound assignment keeps one vreg; an inline's return value gives the result a new one** (bg, coalescing
  sweep 2026-11-29, UserInterface::DrawBulletStats 37 -> 0). The original's `fmadds f4,f30,f8,f5` wrote the
  centre into a register other than the product it adds (f5), where `centerY += viewHeight * sum;` (named local,
  in place) reused it. A second named local (`float cy = centerY + ...`, `base`) is forward-substituted into its
  single use and moves the int->float conversions (stack slots and schedule change); `centerY = AddScaled(centerY,
  viewHeight, sum)` with `static inline float AddScaled(float b, float e, float s) { return b + e * s; }` keeps the
  statement order and gives the sum its own vreg. Two related shapes in the same block: a local whose only job is
  to be stored and re-read (`top`) can be dropped by reading the stored element back (`TempVerts[1].y + h`, the
  store is forwarded: same code, the value becomes a late codegen vreg), and `sum = 0.5f * (sum + b)` numbers
  the constant before what follows where `sum += b; sum *= 0.5f;` did not. fitF_greedy.py names which node's
  number is wrong; when it asks for a named local "numbered last", the value should not be a named local at all.
- **An order difference in a block with deleted copies is a post-RA colour question** (bg2, coalescing sweep
  2026-11-29, CShellMenu::MemoryCardBootUpPortCheck 16 -> 0). The original's `extsb r5,r16; addi r4,fmt; addi r16,erase`
  looked like a pre-RA tie lost on input order, but sched.py showed the block rescheduled after allocation (two
  argument copies deleted by 57a596 there). In that pass the extsb is chosen first only because erase reuses ok's
  register r16: the WAR edge to `addi r16` gives the extsb a successor it makes ready. So fix the colour, not the
  statement order: erase's split web (an '@' temp) was numbered below another inline's char temp in the same simplify
  sweep and took r15; writing that branch's string as a promoted struct field (`struct Er { const char* p; } er;
  er.p = "..."`) renumbered it and gave r16. When an order difference sits in a block sched.py lists under 57a596,
  replay it with the original's registers (blk.py) before searching source orders. For simplify on records sim2.py
  does not reproduce (spill sweeps), big3's pessimistic pick min(uses/degree) (scratch/loop6/bg2/s4.py) did, up to the
  last few top nodes.
- **Codegen vregs follow generation order; LICM hoists invariants in loop order** (same function). Volatile swaps
  between short codegen webs (`li r0,0` vs `or r5`) are index order: move the statement whose value must colour last
  earlier (`formatted = false;` before `char letter = ...`). A constant that must be numbered before a preheader
  computation (`step = (int)spacing;` before the loop) can be moved into the loop at its uses (`line += (int)spacing;`):
  LICM hoists it after the invariants that come earlier in the body (the loop's `50.0f * scale`), same instructions.
  A float reload `float s = g_screen.m_scaleY;` keeps its load first and its own vreg if its multiply `50.0f * s`
  comes after another statement (or as the first statement of the following loop, hoisted back); adjacent, the IR
  substitutes it and its constant-first canonical form loads 50.0f first. A float named local that must colour above
  an inline's '@' temps becomes a promoted struct field (`struct Scale { float y; } scale;`).

- **An assignment inside an expression keeps an int local that a statement would fold into a CSE temp** (dA, deep-dive
  run 2026-11-30, BIFunc_GetObjInfo 16 -> 0). A value used at the top and again in later cases (the ARG(2) byte offset
  `(count - 2) << 2`) becomes an IR CSE temp; CSE temps are numbered in the order their re-use is found, so it sat
  above a variable's late split web (filter, `@419`, created after CSE) and popped first. Named forms written as
  statements (`off = (count - 2) * 4;`, `off = count - 2; off *= 4;`, a promoted struct field, `int off = ...`) are all
  forward-substituted and CSE'd again (identical graph). Writing the assignment inside its first use, `ReadObject((int*)
  ((char*)*stack - (off = (count - 2) * sizeof(int))))`, keeps `off` a user local (user band, below every '@'), with
  the same instructions; the later reads use `(char*)*stack - off`. Same family as on3's in-expression copy. When
  fit.py asks for a CSE temp to be numbered just above the user locals, try this before struct wrappers (promoted
  fields are created after the late split webs and were substituted here too).

## Compiler facts from the coalescing sweep (2026-11-29, no landing of their own)

- **li -> mr comes from backend value numbering, temps only** (cp; 0x508140 passes 2/3, eligibility 0x508d80). IR
  propagation (0x46f6b0) replaces any variable with a single reaching constant definition (only a two-path merge
  keeps a copy), and backend const-prop (0x574460/0x574510) rewrites `MR d,s` with a single reaching `LI s,k` as
  `LI d,k`. Afterwards value numbering replaces an `li`/`lis` with `mr` from an earlier register holding the same
  constant in the same extended basic block, only if BOTH are compiler temps (numbered >= the 0x4cf3b0 snapshot and
  below the pre-strength-reduction count: inline locals/params, IR temps, a split variable's later ranges). Named
  locals and backend SR IVs never take part. A dead init turned into `mr` is removed (DCE 0x569780 reruns).
  Constants merged this way keep the number of the first `li` made in codegen (nb): to swap two constants'
  colours, create the other one first in source order.
- **Value numbering never replaces an instruction whose destination is one of its sources** (vn; `addi rR,rR,1`).
  random/iSNDrandom keep two adds (`addi r0,r3,1; addi r3,r3,1`) only with `result` a named local computed in
  place and the increments inside an if that rejoins before one `return result;`.
- **`addi rX,rY,0` outside the SDK means GC 1.3, not 1.3.2** (coord, 2026-11-29; SNDPKTPLAY_start 2 -> 0). In 1.3.2
  the backend const prop 0x574510 (runs on every block, unconditionally, from 0x4ff740/0x4ffaf0 at -O3/-O4) turns
  every plain `ADDI v,x,0` (imm kind 2, no flag 0x80 / record flag) into MR, and nothing later makes a new one (the
  array->register pass 0x571a00 emits MR/RLWINM/EXTSH/FMR; the post-RA byte-swap store rewrite 0x501eb0 keeps a
  nonzero offset; the MR -> `addi rD,rS,0` handler 0x503030 is `-proc 603e` only, which is where the Dolphin SDK's
  come from). Strength reduction does create one: a pointer IV's start `ADDI t,base_index,i0*stride` with i0 = 0
  (pd.py: present after SR, MR after CONSTPROP). GC 1.3 keeps it. So when the original has `addi rX,rY,0` and the
  1.3.2 build has the same code with the zero folded, rebuild under 1.3 (research tools: change compiler_version in
  the template). The EA sound library is mixed per file: spktplay.c builds under 1.3 (its other functions are the
  same under both), while a few 1.3.2-matched units (pathxSND, path_stop, ssysreal, seffect, saemsmbf) break
  under 1.3. random/iSNDrandom (62/63) score the same under both versions with their current drafts: their
  `addi r7,r4,0` (first carry-in 0) needs a source whose zero reaches the backend as an ADDI, still open.
  Disassembly diff of the two CP workers (1.3 0x573850 vs 1.3.2 0x574510): 1.3.2 added only the ADDI case's
  "imm kind 2" check and "imm 0 -> MR"; ADD + LI 0 -> MR is in both. Under 1.3 the front end still folds every
  carry-in-0 spelling tried (literal, typed locals, x-x, arrays, pointers, casts, pointer-typed `+ 0`, inline
  step bodies, one-trip loops with index or pointer IVs; scratch/addi0/genr*.py, kern*.cpp), and stored
  `t = s + 1; u = t - 1` stays two ADDIs (56a590 does not merge them). So random's zero most likely comes from
  a backend IV (strength reduction) or another pass that only runs on a shape not found yet.
  Pragmas (opt_propagation, peephole, optimization_level 1-3, ...) never leave one under 1.3.2.
- **Frame slots** (one; assign_locals_to_memory 0x4f8e60): after the IR optimizer, a local gets a slot only if the
  final IR references it and it is not in a register; slots go in size passes (<=1, <=2, <=4, <=8 ... <=512, rest),
  list order within a pass, rising from the frame bottom. A dead slot is an object the final IR references whose
  code the backend removes; best candidate is the backend array->register pass (0x571a00, O4: int/float/enum
  arrays of 1-8 elements, constant offsets, floats only as lfd/stfd), which runs after slot assignment.
- **A spilled stack-object address is rematerialised before each use** (one; SpillCode.c 0x57b570 case 3): an
  `addi rX,r1,obj` issued late may be a spilled shared &obj, not a leaf address.
- **A named local redefined from itself is not forward-substituted** (nb): `x = expr; x = f(x);` keeps x's number
  (user band) on the first web and numbers the second web lowest of all; an inline whose parameter is reassigned
  does the same. A single assignment, an assignment inside an expression or a copy-out is substituted.
- **The post-RA reschedule check finds only what it covers** (rs): research/tools/alloc/rt.py over all 61 drafts
  found Scroll's case only; it cannot see blocks whose order already matches.
- **Local label numbers give the emission order, and a literal that sits between two functions' literals came
  from a function emitted between them** (dE, toilet.cpp): MWCC numbers `@N` objects (string literals,
  extab/extabindex records) as each function is code-generated, a function's literals just before its extab
  record, so the original's label numbers read off the ELF show which function first used a pooled literal.
  toilet.cpp's `"data/%d/%d_%d/%s"` (@512) follows TLT_LoadFromRepository's records (@504/@505) and comes
  long before TLT_LoadLevelContentsFile's (@651..@656), while its only kept user is TLT_Init (emitted last):
  a stripped helper (accepted gap function) emitted between the two placed it; TLT_Init inlines it. Even a
  local's stack slot order (LLC's name/path pair) followed once the literal was right.
- **CW splits straight-line code into pre-RA scheduling blocks by a generation-time pcode count** (dB2,
  RenderSystem, 2026-11-30). Before generating each IR statement (mwcceppc 1.3.2 0x433695 and six sibling
  sites, `cmp word [block+0x28],100; jle`), when the current pcode block already holds MORE THAN 100
  pcodes, CW starts a new block (branch_label(makepclabel())). The count is taken at generation time:
  it includes every rematerialised constant (lis/addi of a multiplier, the int->float magic lfd, lis
  0x4330), every load later CSE'd or hoisted, so the final block is much shorter (62-70 instructions in
  RenderSystem). The split lands only on IR statement boundaries, which include the statements of
  expanded inlines (`g = ...; return g & 0x7fff;` gives a boundary after the seed store). Tool:
  scratch/loop7/dB2/gencnt.py (+ gc.sh) prints the count at every statement boundary. When the
  original's block ends earlier/later inside a long loop body, the source needs more/fewer generated
  pcodes before that point (e.g. a `short` return type adds an extsh per call that is later removed).
- **A reference local to an array element can drop a long-lived CSE address under K** (dE2,
  GenerateTestSplinePath, 2026-11-30). `CAISplinePathSegment& end = m_segments[last]; end.Set(..., tangents[last],
  points[last])` left the CSE'd &tangents[last] at degree 28 at its sweep-1 visit, so it was pushed with the
  short temps and coloured r9 after the segment loop's IVs; `m_segments[last].Set(...)` gives it degree 29, a
  second-sweep push, and r3 as the original (IVs r6-r8 follow). Likewise a `float* g = &gamma[last]` pointer
  made gamma[last]'s address a separate late-coloured web; indexing gamma[last] twice let it CSE as the original.
  When a value live across a whole loop is coloured after the loop's IVs, look for a reference/pointer local
  that changes its degree.
- **Statement order of independent vector updates sets FPR colours, not just the schedule** (dE2): finishing b
  (`b.Sub; b *= 3; t.Scale; t += d1; b -= t`) before a (`a.Sub; a *= 2; a += d0; a += d1`) matched the
  original; swapping only `b -= t` and `a += d1` fixed the instruction order but moved every colour.
- **Reading a vector through a reference local keeps its loads out of CSE with direct accesses** (dA3, deep-dive run
  2026-11-30, CSoldierObject::UpdateAnimation 5 -> 0). A written-out dot product `flat.x * front.x + ...` CSEs flat's
  loads with the later `flat += ...` (operator+='s `this->x`), while the member `flat.Dot(front)` keeps them reloaded
  as the original does; a non-const `Dot` CSEs them too, and so does a cast `((const CVector3&)flat).x`. A local
  `const CVector3& cf = flat;` with `cf.x * ...` keeps flat reloaded like the member call, which frees the written-out
  form for an in-expression user local: `cf.x * (fx = front.x) + cf.y * front.y + cf.z * front.z` puts front.x in the
  user band (dA's GetObjInfo rule) where a CSE temp found at operator*'s constructor arguments was numbered too early.
  Free inlines with float parameters (`DotS(a, bx, by, bz)`) break the whole-dot CSE (each call's parameter copies
  differ until propagation) and leave the last product unfused (fmuls + fadds).
- **Rescore with the landed body of every shared helper before treating a knot as colouring** (tA, tier A 2026-12-02,
  CVolBox::TestCollision(CVolSphere) 13 -> 0). The row's draft carried its own spelling of box.cpp's Sign
  (int casts, a named float result); five agents treated the 3-register FPR rotation as index order. The landed
  body (box_dtor, unsigned-int bits, `x = *(float*)&r`) gives the same instructions but a different CSE number for
  the loaded result, which was exactly the one node ixclimb named. Same lesson as FlagAsOccupied's GetTypes (dD).
- **Pre-RA scheduling sees pcodes the later peephole merges, so an operand's spelling can move a live range** (tC,
  LLCharObjCompositeMorph, 2026-12-02). `(unsigned int)(us >> 6)` on an `unsigned short` generated `clrlwi t = us; srawi
  hi = t, 6` in one copy of an unrolled loop (one rlwinm only after the peephole), one cycle longer to hi's store, so
  the pre-RA scheduler put the next `addi` before the store and hi interfered with it (nmap: STUCK on an edge both ends
  of which share one original register). `((unsigned int)us >> 6)` gives the single rlwinm before scheduling. When
  nmap says STUCK on an edge between two short temps, dump the block with sched.py and look for a pre-RA pcode pair
  that the final code shows as one instruction.

## Tier A run (2026-12-02, scratch/loop8)

- Compound add operand order (tB): `s += b` always emits `add s,s,b`. `s += X + Y` is reassociated to `X + (Y + s)` and
  emitted with the other operand first; a constant Y moves after the add (`s += b - 1` gives `add s,b,s; addi s,s,-1`).
- Promoted struct field for a global's address (tB, SNDMIXI_volramp 20 -> 13): `struct { T* p; } m; m.p = &global;`
  keeps one long-lived register for the address across an if and into a loop; a named pointer local is
  copy-propagated or kept as a separate `mr`.
- IR vreg numbering (tB, from the pcode dump scratch/loop6/ad/pd.py): the tracer's node index is the IR vreg; IR temps
  are numbered in reverse creation order: promoted fields, then loop IVs, then hoisted invariants, then merged CSEs.
- Address-assigned locals (tD, DrawFragCount): codegen aliases `vp = &g_viewport` to the address temp (the `mr` is
  dead at once; not a backend pass). The local stays a separate variable only when assigned on two converging paths
  or also passed by value. Inliner-substituted constants (ResetShell's 1) never exist as a variable.
- After swapping in a landed helper body, redo the order search before judging it (tE: GetExtents 55 with the old
  order, 35 after a re-climb). Most parked drafts already use landed bodies; the shared CVector3.h made own-class
  drafts worse (27, 59, 74).
- ixfit.py in scratch/loop7/dB2 skipped unnamed codegen nodes; fixed copies: scratch/loop8/tA/rot/ixfit.py,
  scratch/loop8/tC/ixfit.py.

## Tier B run (2026-12-05, scratch/loop9)

- **A reused variable's later web is a late '@' temp: use it to number a value after the IR loop IVs or after
  every inline local** (bA, SNDMIXI_volramp 13 -> 0, landed; random/iSNDrandom 21 -> 1). When a variable is
  assigned on two separate webs, the first web keeps the variable's number and every later web gets a new '@'
  temp created after the IR optimizer's IVs, hoists and inline locals (lower index, so it colours after them and
  before the user locals). volramp: the struct-field wrapper `m.p = &sndmix` was a promoted '@' created before the
  pan loop's IVs (colour r29, original r27); also setting `m.p = &sndmix` on the early-return path (the first loop's
  bound `m.p->outputs`) made the post-decode `m.p = &sndmix` a later web, numbered after the IVs: 0. iSNDrandom:
  reusing the carry-in parameter as the sum (`c = (unsigned char)c; c += b + a;`) made each step's sum a late temp
  in program order, which is the order the fit asked for (sum1 after carry2 and a2, before sum2). The first web must
  be real (a constant-propagated first value, e.g. a parameter that is 0, leaves the variable's own number). Look
  for it when a fit says a value must be numbered below temps created later in the IR (IVs, hoists, another
  inline's locals) but above the user locals.
- **GC 1.3 allocator tracer** (bA): research/tools/alloc/tr13.py and nmap13.py are tr.py / nmap.py for the 1.3
  compiler (colour entry 0x506f50, numbering 0x4fcba0, globals = 1.3.2's less 0x2000 / 0x2008). gfit.py is a greedy
  multi-change fit.py (index moves + degree adds). The 1.3.2 colouring model (index order, lowest free volatile)
  reproduces 1.3's colours exactly on random/iSNDrandom.
- Two webs whose values meet in one add (`addi t,a,0; add s,b,t`) cannot share a register when t's lowest free
  colour is lower (iSNDrandom step 1: the ADDI web always takes r6); the original's `addi r7,r4,0; add r7,r3,r7` is
  one web, and `c += b` gives `add c,c,b`. No spelling found for one web with b first (scratch/loop9/bA/notes.md).
- **CW substitutes only the x member of a scalarised vector temp into a first-statement use** (bD, aim_cb and
  UpdateBoundingBox, 2026-12-05). With `CVector3 cf = c * forward; forward.x = cf.x + su.x; forward.y = ...`, cf.x's
  product (and its forward.x load) sinks below su in the pre-RA input order, while cf.y / cf.z never do, even when their
  statement comes first. A member written as a second definition of itself (`cf.x = c; cf.x *= forward.x`, or a
  broadcast vector times a componentwise `MulV`) is never substituted and keeps the original's IR order (aim_cb 48 ->
  44, UpdateBoundingBox's t2*sa products interleave as the original). Check the pre-RA dump (sched.py) for a
  component computed at its use rather than at its definition.
- **A vector temp via the header's Sub / *= / -= colours differently from named floats** (bD, aim_cb 44 -> 18):
  `CVector3 b; b.Sub(forward, su); b *= t; up -= b;` in place of three named bx/by/bz fixed every FPR of both pitch
  blocks. **Fresh vregs from returning inlines keep a value volatile** (UpdateBoundingBox): t and age as
  `Sec(ticks) { return d / 60.0f; }` plus the block in an inline took t/t2 out of callee-saved FPRs (frame exact).
- **Several late split webs are numbered in the order of their variables' FIRST definition** (tF, CStaticMesh::DrawNode
  5 -> code-exact draft, 2026-12-05). The accepted in-place helper `inline void AbsInPlace(double& x) { x = fabs(x); }`
  builds the same graph as a two-definition local: the value after the fabs is a late '@' web. With two such variables
  (f2 and f1, each `f = dot; AbsInPlace(f);`), the late webs follow the order the variables were first defined. That
  order is not the declaration order, not the order of the second definitions and not the use order. DrawNode needs
  f1's late web numbered first, but the dot statements must stay in order 2,1,0 for the schedule. A dead initialiser
  (`double f0, f1 = 0.0, f2;`) gives f1 the first definition with no code and no pool constant, and the draft becomes
  code-exact. It landed: a dead initialiser that emits nothing is accepted (docs/SourceForms.md).
  Declaring the locals apart from their statements (`double f0, f1, f2;` then the assignments) keeps the statement
  order for the schedule and lets the declaration order set the user-local numbers.
- **Reused variables put later webs above every named local** (bC, SNDVOICEI_alloc 53 -> 44, 2026-12-05). One variable
  reused as the bubble sort's flag and the return value, or one counter reused by several loops, splits into webs whose
  later ones get '@' temp indices above all named locals (popped first). Separate variables (a `sorted` flag, a counter
  per loop) give each a named, reverse-declaration index; declaring `list` and the SNDstop loop's `k` before `result`
  gave the original's list r30 / k r29 / result r28.
- **Write a long-lived load after the expression it spans** (bC, CCompartment::DrawNode 38 -> 34). WHY=1 showed the
  center copy's second lfd (live across the whole |row|*e sum) must pop before every temp of the sum, i.e. be numbered
  after them. `CVector3 center = node.m_center;` written after `r = ...` numbers its vregs late, and the pre-RA scheduler
  still hoists both lfd's to the top, as in the original.
- **Named dot locals before the fabs** (bC, DrawNode's Touches block 58 -> 38): `ax = dot0; az = dot2; ay = dot1;
  dx = (float)fabs(ax); ...` gives the original's instruction order and almost every colour where
  `dx = (float)fabs(dot0)` per line did not. Not where the three |dot| feed one sum (IsOutside: named dots raise FPR
  pressure to f31).
- **nmap.py SDA fix**: research/tools/alloc/nmap.py now maps the original's `addi rX,r13,d` to our relocated
  `li rX,0`. Earlier nmap verdicts on functions whose locals hold an SDA address (e.g. a `short* list = sdaArray`)
  may have been spurious STUCKs.

## Loop 10 (2026-12-06, scratch/loop10)
- **`c = b + c - K` after `c = a + K` gives `addi c,a,0; add c,b,c`** (one, random/iSNDrandom, GC 1.3): the
  reassociated `(b + c) - K` is emitted ADD c,b,c ... with the constant moved next to the earlier `+K`, the backend
  merges the pair into `ADDI c,a,0` (kept under GC 1.3) and the add keeps the source's b-first operand order.
  `c -= K; c += b` gives `add c,c,b`; `c += b - K`, `c -= K - b`, `c = c - K + b`, `c = b - K + c` all keep three
  instructions (the constant goes after the add).
- **A user-declared copy constructor changes by-value temporaries** (aim_cb on CVector3.h): `CVector3 su = s * up`
  (free operator* building a named `r` and returning it) adds a stack copy per use; the header's original `Scale` has
  none. `CVector3 diff = target;` (copy-init through the header's copy ctor) and `CVector3 diff; diff = target;`
  (operator=, a cast copy) give the same lfd/stfd pair but different CSE numbering of the later diff.x/y/z loads.

- **An inline-returned vector takes the "call result" operand rank** (mB, row 45 CVolBox::TestCollision(CVolCapsule),
  2026-12-06, 102 -> 96): the original's `(h*ax) * n` puts n where only a call result goes (leaf < tree < call
  result). `fabs(Dot3(MulS(h, axis), n))` with `CVector3 n(nx, ny, nz)` (MulS returns a fresh CVector3) gives the
  same code as the declined identity `Val(nx)`; n itself from a returning inline is much worse (329).
- **Scaled vectors through Scale, not hand-written products** (mB, CVolBox::GetExtents, 2026-12-06, landed): the
  nine `half * axis.c` terms written out sat at 35 lines for every order; `CVector3 hx; hx.Scale(m_basisX,
  m_halfWidth);` (the header's original Scale, k * o.x) per axis took it to 4 and a statement-order climb to 0. A
  copy-returning `half * axis` (free operator*) adds stack copies. The same Scale-in-place form gives row 45's
  projection its 86.
- **Deferred inlining has a per-caller budget that halves the max callee size** (mD, player.cpp BeginUpdate,
  2026-12-07): under `-inline auto,deferred` (or `#pragma inline_bottom_up on`) `#pragma inline_max_total_size(N)`
  makes a big caller keep calls to its larger inline callees: callees flip in power-of-two size buckets (every site
  of a callee together), sizes being the `inline_max_size` flip points (an empty member ctor ~7.5 per member,
  CVector3 copy 11, CLine3::GetEnd 19, CVector3(x,y,z) 28 (via an inline Set 38), operator= 22 by reference / 34 by
  value, Add 33, Scale 42, Sub 49, CMatrix(int=0) 47 and copy 40 with CVector3 rows (9/10 with POD rows), CLine3(V,V)
  183, Normalize 172, Length 124). Plain top-down `-inline auto` ignores the total budget. In deferred mode the pragma
  state at the end of the file applies (push/pop around one function has no effect). With the budget at 6000 the
  32-bucket cut gives BeginUpdate's original out-of-line set exactly (fragment probe
  research/probes/player_beginupdate_budget.cpp scores 0) when CMatrix's constructors cost <= 32 and CVector3(x,y,z)
  and operator= cost > 32; on the CVector3.h/CMatrix.h of that time they did not (decision (al) changed that).
  Every other player.cpp fragment stays exact under auto,deferred, RTTI on and the 6000 budget.
- **Correction (mE, 2026-12-07): the budget is not tied to deferred mode.** On GC 1.3.2 `-inline auto` already
  inlines bottom-up: `#pragma inline_bottom_up off` switches the budget off (the player probe goes 0 -> 948 under
  auto and auto,deferred), and with no pragma or `on` the probe is 0 at 6300 under plain `-inline auto` too. A
  global budget is consistent with the whole project: with `#pragma inline_max_total_size(N)` prepended to every
  reconstructed_game .cpp unit, N in [6220, 6380] changes no unit's code except player_beginupdate (whose landed
  own-view source is written for no budget), and the BeginUpdate probe is 0 for 6000..6380. Below 6220 cdbgeom's
  6920-byte TestCollision(CVolCapsule) out-lines helpers; at 3000 twelve units change; at 10000 none. So the
  original build plausibly set one project-wide budget in that window (scratch/loop10/mE/gbud.py re-checks it).
  No draft's call set depends on it: the 40 drafts call only global functions (and weak DebugMsg), and their scores
  do not move under any budget or inline mode.

## Loop 11 (2026-12-07, scratch/loop11)

- **Whole-file tails: one TU compiles its fragments' code unchanged once the views agree** (mG, bsbifunc.cpp
  0x800307dc-0x80034d2c, 20 units -> 1, 17,744 B). Each fragment's own CAIObject/BSValueView/CCoverPoint/CAIDoodad
  views became one file-local view (members at their offsets, one name per slot, the header classes where they
  exist); the same inline helper written in several fragments is kept once (the bodies were identical). One
  rename was not free: an overlay cast `((View*)ai)->m_status[var]` for a member array changed AISetStatusVar's
  code (separate base, `stwx` instead of `addi`+`stw`), the member array itself (`int m_status[23]` at +0x1b4,
  ending where the next named member starts) compiles as the fragment did. An array's declared bound doesn't
  matter to the code.
- **A function compiled early that uses only .rodata swaps a later function's .rodata/.bss base registers**
  (bsbifunc.cpp's block header). BsbifuncBlockStrings (string uses only) placed before the built-ins made
  BSInitBIFuncs take the .bss base in r29 and the .rodata base in r30 (original: the reverse); placed just before
  BSInitBIFuncs it didn't. The same strings as unreferenced `static const char[]` objects at the top keep the
  registers and keep the .rodata order (objects are laid out in definition order with the literals; string
  literals pool with an identical earlier literal under `-str reuse`, arrays don't, so a string that a merged
  function compiles is dropped from the header).
- **Deferred mode's .data order is codegen order** (mF2, compartment.cpp tail, research/drafts/compartment_tail.cpp).
  Under `-inline auto,deferred -RTTI on` functions are compiled in reverse source order (= text order), and a table
  is emitted, with the RTTI base lists of its classes not yet listed, (a) when its key function is compiled, but
  only for the first key function compiled, (b) for a weak table, when compiled code first requests it (an inlined
  constructor or destructor storing the vtable pointer), or (c) at the end, keyed tables in compile order of their key
  functions. A weak table's own weak functions (dtor, inline overrides) are compiled right after the table; the
  key-function table's ones right before the key function. RTTI `@N` labels number in that same order. Probe: a
  function `{ CUcodeRenderBin u; CVolBox b; }` placed just before ~CCompartment requests IVolume's and then
  CUcodeRenderBin's table (destructors run in reverse) and reproduces compartment.cpp's .data object order exactly.
- **A base's weak destructor right after a derived class's member = that class's OUT-OF-LINE constructor, stripped**
  (mK, compartment.cpp; same form as staticmesh.cpp's CMSHMatBin(int) and hwvideodisplaylist.cpp above). Under
  `-Cpp_exceptions on` a non-inline constructor defined in the TU gets an exception clean-up for each base it has
  constructed, which references the bases' destructors AS FUNCTIONS, so the weak base destructors (nearest base
  first: ~CPTMaterial, then ~CRenderBin) are emitted right after that constructor. Deferred mode still inlines the
  constructor into its callers and the original linker strips the unused copy, so in the image the weak base
  destructors follow the function compiled just before it (the one defined just after it in source). Nothing else
  requests them early: neither the derived class's own weak destructor (which inlines the bases' and stores their
  vtables), nor its keyed or weak table, nor an in-class inline constructor (that requests them only at its inlined
  call sites, e.g. CCompartment::Init). Tell-tale: the base destructor sits apart from its table's other weak
  functions (compartment.cpp's ~CUcodeRenderBin at 0x80074304, its Link__15CUcodeRenderBin with the end-of-TU
  tables at 0x80076e14). The early request also orders the end-of-TU weak tables (reverse order of first reference),
  so compartment.cpp's .data needs it: `CCPTMatBin::CCPTMatBin(int)` defined just above `CCPTMatBin::Render` and
  `CCptShadowBin::CCptShadowBin(CRenderBin*)` just above `CCptShadowBin::Render` put ~CPTMaterial/~CRenderBin
  and ~CUcodeRenderBin at the original positions, give the original .data object order (ISceneNode, IVolume,
  CUcodeRenderBin, CRenderBin, CPTMaterial, then the keyed bins) and a byte-exact `__sinit_compartment_cpp` with
  every other tail function unchanged (scratch/loop11/mK/k1.cpp = mI2's t4.cpp plus those two definitions; the
  two constructors are linker-stripped functions of the unit). Probe scratch/loop11/mK/p/c1.cpp vs c2.cpp: `D(int)`
  out of line puts ~M, ~B after `__ct__1DFi`; in class they come after the caller that inlines it. Image survey:
  20 weak destructors sit right after another class's function; MSHMaterial after CMSHMatBin::Render is the
  same case (landed), the fast_vec/list ones are ordinary first-reference copies.
- **The original linker zero-filled two weak duplicate tables in place** in compartment.cpp's .data: 0x80183b04..
  0x80183c2c (0x128 bytes, no symbol) = __vt__10ISceneNode (0xdc) + __vt__7IVolume (0x4c), between ISceneNode's
  base lists and CUcodeRenderBin's. Elsewhere (staticmesh's CUcodeRenderBin) it removed them. data_strip can only
  remove a stripped object, so a unit owning this .data block needs a tools change (zero-filled weak duplicates),
  or pools .data. It also means compartment.cpp emitted IVolume's table, i.e. IVolume::Create (or whichever was
  the key) was not a declared-only key function in that TU (compare include/game/IVolume.h).
- **compartment.cpp row 4 status**: the sinit compiles byte-exact apart from the four .data immediates (+584/+640/
  +696/+760 from ...data.0) once the tail's 13 fragments are one TU named compartment.cpp, the bins' key functions
  (Link, declared first) and CCPTMatBin's (Render) are compiled as file duplicates, CLightPool has a constructor
  clearing its five words and the texture cache's constructor clears +4, +0, +8 in that order. Every real tail
  function stays exact under the original profile. The requests for IVolume's and CUcodeRenderBin's tables come
  from code outside the tail (the original's ~ISceneNode/~IDestructible weak copies are in the head, so the head
  had requested ISceneNode's table first), so only the whole-file merge (row 60 DrawNode) reproduces the order
  without a probe; the weak fast_vec<CLight*> copies of the tail span are likewise instantiated only by head code
  (`template class` emits none of a class's in-class inline members).
  LANDED (mK, 2026-12-07): unit `compartment` (src/game/compartment.cpp; the old 192-byte `compartment` unit is now
  `compartment_shadows`) places the sinit, the file's .data (ISceneNode's and IVolume's tables as zero_fills.json
  entries) and its .bss; .rodata/.sbss/.sdata2 pooled. Every other compiled function is a file duplicate (the head
  code: DrawNode draft, IntersectNode, DrawNodeShadows, the bins) or a weak duplicate; the two out-of-line bin
  constructors and fast_vec<int>'s destructor are linker-stripped. port_unit left five things to fix by hand: the
  file statics that only file-duplicate code uses (g_CurrState, g_SharedCompartmentSize, g_pRenderList, g_pScreen,
  g_pFrustum and the static IntersectNode) go in externals + local_externals at the file record's addresses (and
  the SDA ones in sda_externals), not undefined_in_discarded_code; a draft's invented global name in discarded code
  (g_pFrustumDN) must become the original's name, since every SDA21 external needs an original definition.
- **Deferred mode: the order of the end-of-TU tables and RTTI records** (mH/mH2, player.cpp 0x8009c6fc-0x800a7970,
  30 units -> 1). Weak (on-demand) virtual tables are emitted after all code, in REVERSE order of their first
  reference during code generation (which runs in image order): moving the constructor to first codegen moved
  BSGO_Basic/ISceneNode/IMovingSceneNode/CPlayerObject ahead of CFadeOut, and the stub GelziabarStone (first codegen)
  puts dwi::IVisitor's table last. A class whose key function is defined in the TU (CPlayerObject, key = its
  destructor) gets a GLOBAL table emitted after those weak ones, so its type-name string comes last, as in the
  original. Making the class's tables weak instead (declaring an inline-defined override first, mH's trial) gives
  a weak table at its first-reference position (wrong order, and the original's `__vt__13CPlayerObject` is global).
  Check the table's binding in the original before changing a class's key function.
- **A template's weak attribute must be on its first declaration**: a fragment's plain `template <class T> T
  MathFunClamp(T, T, T);` before the `__declspec(weak)` definition made the explicit instance global (the binding
  check in one_unit caught it; the code compare doesn't).
- **One inline budget for the game's C++ units** (mI/mI2, decisions (ap)/(cg), landed after the player.cpp merge): every
  reconstructed_game C++ unit on GC 1.3.2 carries `-pragma "inline_max_total_size(6300)"` in its config's
  compiler_flags (after `-pragma "cats off"`), and player.cpp's own `#pragma inline_max_total_size(6300)` is gone.
  Measured with scratch/loop11/mI/gbud2.py (re-run by mI2 at 7d027ed9: 751 units, only UISStack.c differs) (each unit compiled as the build does, -ir source root and leading
  filler included; whole object bytes compared, configured vs flag-plus-pragma-removed): over all 760
  reconstructed_game units, N = 6220, 6300 and 6380 change no object except UISStack.c. The C++ window is now
  [6217, 6503]: below 6217 cdbgeom's TestCollision(CVolCapsule) out-lines helpers, above 6503 the merged player.cpp
  changes (BeginUpdate takes helpers back in). UISStack.c (C, `-inline deferred,auto`) needs N >= 6634, so the game's
  C files were not compiled under the same budget (no C unit is in scope; they keep the compiler default). The
  window is consistent with a C++-only project setting in the original build (a C++ prefix or C++ build flags).
  New C++ units get the flag through port_unit's reference flags; drafts through compile_settings_from.
- **A struct copy's lfd/stfd temps are numbered at the copy statement; move the copy to reorder colouring** (mJ,
  UpdateBoundingBox row 27, 47 -> 0, 630ce7b2). FPR graphs here stay below K, so simplify pushes in ascending index
  and pops highest index first: the last-numbered temps get the lowest colours. A value computed AFTER a named copy
  gets higher indices than the copy's temps (coloured first); computed before, lower. nmap's index order shows which
  temps must move: UpdateBoundingBox's lo/hi copies had popped early; `Kin(start, vel); <copies>; End(end)` (one
  single-purpose inline split in two around the copies, decision (cl)) put them in place, then uniform forms for the
  repeated updates (`CVector3 at(t * t, t * t, t * t)`; all six min/max as plain conditionals) took it to 0. No
  storage, slots or code are added. Check with nmap whether only index order differs (feasible) before searching.
  mJ2 (same day) tried it on the other near rows: none of them is a copy-order case. aim_cb (2) and death_cb (5)
  are loop preheader IV order (pre-RA scheduling, colours exact), DoTargetCheck (2) needs the kept temporary (R),
  CreateDestructable (2) is GPR degree (dF), and Rotate (21) needs four or more index moves including two codegen
  temps (the 1.0f constant and the substituted axis.x); a 3,000-step climb over BuildRot's decl/statement/product
  forms (BuildRot kept exact) stays on a flat 21 (scratch/loop11/mJ2/notes.md).

- **A named product local is substituted into its add; a product written into the result variable first is not**
  (mN, loop12, row 45 CVolBox::TestCollision(CVolCapsule), 86 -> 84, 2026-12-07). `float sx = t * d.x; x = s.x +
  sx;` emits the product at the add (the leaf load first), so a block whose original computes all products before
  any add keeps a different input order. `x = t * d.x; y = ..; z = ..; x = s.x + x; ...` (the out-reference
  redefined from itself) emits the products at their statements. Find such cases with
  research/tools/alloc/preorder.py (sched.py dump + the original's order: replays the pre-RA pass for our input
  order or searches the node moves that reach the original's order). Also on the shared CVector3 (base-copy
  constructor, by-value operator=): `CVector3 v; v = f();` from a temporary keeps an extra 16-byte stack copy;
  copy-init has none. A vector passed BY VALUE as an inline parameter is copied at the call, before the body's own
  copies (Evaluate(line, line.GetDirection(), t, ..): direction loaded first, start keeps the lower slot).

- **Inline depth sets slot order; a callee spelled out as a macro keeps its temps at the caller-inline's depth**
  (mO2, loop12, row 85 BSFileReadClass 110 -> 19, 6f8c5581). Moving a run of swaps into a helper inline
  (SwapHeader/SwapArgs/SwapParams) fixes GPR colours, but every ChangeEndian called inside drops one depth level and its
  bytes[] slot moves. Keep the depths: call the next-lower overload explicitly (`ChangeEndian(*reinterpret_cast<long*>(&p))`
  for a pointer field) and write the depth-1 short swap out as a macro (its bytes[] is then the helper's own local).
  Pass a helper's count as the EXPRESSION (`SwapParams(p, op->m_numParams)`), not a caller local also used elsewhere:
  the by-value copy of a live local is kept (`mr`, +1 instruction). User addressed locals (SwapInPlace on a local)
  take slots from the top of the user region in DECLARATION order, so the order of all of them (here parent, lists,
  two version temps, count) can place a user local below others; this replaced a dangling-reference form (question 18).
- **An inline's loop counter as an out-reference to the caller's reused variable** (mO3, BSFileReadClass 19 -> 0,
  landed). When fit.py wants an inline's loop variable numbered below the IR loop IVs (an "IR-phase temp" index),
  pass a function-level variable that earlier loops already use as `T& j` and write `for (j = 0; ...)` inside the
  inline: that web is a later web of a reused variable, so it becomes a late '@' temp (rule bA) with no added code
  or storage. Keep the inline's other locals (here `base = parent->m_states`) inside the inline as before.
  Same lever for an inline's result word (mR2 loop13, YUV_WriteRow 6 -> 0, landed): Put's packed word `p` (an
  inline local, numbered before the y0 load, so coloured after it) became `unsigned int& p`, the caller's own `a`
  (the eight-pixel groups' first word, declared at function level); the prefix loop's word is then numbered after
  the y0 load and the r6/r7 pair swaps to the original's. Try each caller variable of the right type: here `a`/`d`
  gave 0, `b`/`c` 75-91. nmap had said STUCK (y0 "needs r4 blocked"): it does not see the parameter register r4
  that the u IV keeps, so treat STUCK verdicts near physical-register webs as unproven.
- **nmap's `orig ?` / several original registers can be an artifact** (mS loop13, FindIntersection; candidate).
  An original instruction like `fneg f3,f0` pairs one node with both of its operand registers, so nmap reports
  `orig ?` (or f0/f3) for a node that has one register. Read the node's colour from the asm and pass it to the
  replays as an override (`node=colour` in scratch/loop13/mS/dg.py, dgi.py; scratch/loop13/mS2/pair.py).
- **Colour a variable later by taking its name away or declaring the others first** (mS loop13, FindIntersection
  137 -> 63; candidate). User locals take indices in declaration order, and higher indices are coloured first. So
  a value that must be coloured after fB/fC either goes in the declaration list after them, or stops being a
  named local: its expression written at each use is CSE'd into one late temp (fA, decision (dy)).
- **Index bands seen in one function** (mS/mS2 loop13, FindIntersection; observed only here). From the lowest
  index up: params and user locals (in declaration order), optimizer '@' temps (IR CSE and promoted struct fields,
  created later = lower, ~41-121), inline-expanded locals (~122-137), then codegen temps in code order. Before you
  pick a source construct, find which band the replay wants the node in.
- **One spelling can decide whether a member reload is IR-CSE'd** (mS2 loop13, FindIntersection 63 -> 56, with
  the next rule). After the join, `kW.d.v[2]` in one cross-product term and `kW.d.c.z` in the others left the kW.z
  reload as a codegen temp. Spelling every use `d.c.z` made it an IR '@' temp, which puts it in the 41-94 band. If a
  member reload should be an '@' node, spell every access the same way. mS's 512-spelling sweep had missed this
  because the fix scores only together with a second change (here fUx becoming an inline local).
- **msl sqrtf spill slots follow inline depth, breadth first** (mS2 loop13, FindIntersection 56 -> 43). Each
  inlined sqrtf spills to its own stack slot, and the slots are handed out by depth first, then source order. A
  helper inline that deepens some sqrtfs (here BasisU) moves their slots. Fix it with a one-line
  `Sqrt(x) { return sqrtf(x); }` wrapper on the others, including inside Normalize, so that relative depths match
  the original again.
- **A double-returning abs helper keeps fabs and frsp in one vreg** (mS2 loop13, FindIntersection 43 -> 26). The
  original's `fabs f30,f9; ... frsp f30,f30` (both f30) came from `(float)FAbs(x)` with
  `static inline double FAbs(float v) { return fabs(v); }`. The same helper for `fy`/`fx` coloured the kW.x load
  after them. A float-returning FAbs or a named local did not reproduce it.
- **An out-reference helper numbers a load above another inline's temps** (mS2, same function, 43 -> 32).
  `SquareTo(fRadiusSqr, capsule.m_radius)` with `void SquareTo(float& o, float x) { o = x * x; }` turned the radius
  load from an IR CSE '@' (`r * r`) into an inline parameter numbered above the fabs node, and fRadiusSqr stayed
  a user local. A returning `Sqr(r)` made the product an inline return temp, which coloured first and cost 180.
- **Fold a product and its sum into one inline local through a propagated named copy** (mS2 loop13,
  FindIntersection 11 -> 0, landed). The original's `fmuls f10,x,x; fmadds f10,y,y,f10` keeps both values in ONE
  register. A replay that merged the two nodes coloured everything right, but only for an index above the CSE band.
  `fA = LengthSqXY(kD);` with `static inline float LengthSqXY(const CVector3& v) { float f = v.x * v.x; f += v.y *
  v.y; return f; }` does it: the named fA is copy-propagated into the inline's accumulating local, which is the one
  vreg at an inline-local index. The forms that failed: the plain sum (two vregs), a named fA with `+=` (a user local,
  coloured last: 43-47), and the helper written at each use (+2 instructions, not CSE'd).
- **Port a draft's own view to the shared headers by spelling and file-local helpers** (mS2, same landing). The
  draft scored 0 on its own CVector3 view but 376 on CVector3.h. Spelling every access d.v[i], like the header's
  Dot, gave 138: mixed d.c/d.v spellings stop member reloads from being CSE'd and add loads. A file-local
  NormalizeLength in the view's form, in place of the header's Normalize, gave 55. A declaration hill-climb then
  gave 0. The header was not changed.
- **A self-assigned by-value inline parameter keeps a loaded argument as an inline temp** (mV loop13,
  ChooseCoverPointByType 8 -> 0, draft only; policy question). `static inline void Sub(float& out, float a, float b)
  { b = b; out = a - b; }` emits no code. Without `b = b;` the load argument is substituted at its use; with it, the
  argument becomes an inline temp. Kept parameters are created in declaration order, and a later one gets a lower index, so it is coloured
  later. Their initialisers are emitted at the call in reverse argument order. To number a value below another
  while loading it after the other, nest two inlines: the outer one keeps the first values (Delta's ey/ex/ez) and
  each inner call keeps the later value (Sub's b). `x = +x;` and `x = (float)x;` work the same; `(void)x;` and
  `x *= 1.0f;` do not. With a variable argument (row 29's parameters) the self-assignment is inert: the copy is
  propagated. The pre-RA scheduler takes equal-height loads in input order and others by height. Only the order
  within a pair had to come from the input, which is why the enemy load had to precede its origin load.
- **`return r *= k` gives the product its own virtual register after the conversion** (mQ2 loop13, row 86
  RandomFloat 379 -> 335). `float r = conv; return r *= k;` generates the conversion first and the product into a
  new register. In-place `r *= k; return r;` puts both in the local's register. `return r * k` gives the product
  its own register but generates k first.
- **Check side-effect order on statement-order climbs** (mQ2 loop13, row 86). An unconstrained climb can reorder
  calls with side effects (Random) and score better while feeding values to the wrong uses: the 236 order put
  size.y before size.x, which swaps which Random goes where. Before accepting a climbed order, check the
  original's data flow (which conversion slot feeds which store) and keep calls in that order (hc_lines.py CONS).
- **Commutative float ops put a lone leaf operand first** (mQ3 loop13, row 86 quad; probes in scratch/loop13/mQ3/t1-t4.cpp).
  `(c - a) + b`, `b + (c - a)` and `(c - a) + (b - 0.0f)` all emit `fadds d, b, c-a` (also for fmuls). A CSE'd
  subexpression or a value-returning inline's result still counts as an expression. Two leaves keep source order:
  with a named local `float t = c - a;` (single use or not), `t + b` emits `fadds d, t, b` and `b + t` emits
  `fadds d, b, t`. So an original `fadds d, (c-a), b` means c - a was a named variable.
- **A pointer local used only through constant-offset indirection gets no register of its own** (mAB loop13, row 92
  DrawFragCount; candidate). The IR keeps `vp = &g_viewport` and `vp->width` (IR dump: neither is propagated), but the
  backend binds vp to the vreg the ADDI writes (a codegen temp, numbered in code order; vp's own node has no pcode).
  Casts, other pointer types, more uses, a use in a loop or a def at function top don't change it. A value use (vp
  passed as an argument; row 31's `array`, indexed by a variable inside FindTransition) gives the local its own
  register at its user index, with the `mr` from the ADDI temp kept. When an original holds a global's address in a
  callee-saved register at a user index, look for a value use.
- **An out-reference copy of a parameter at entry is kept where a named copy is propagated** (mAB loop13, row 31
  _AnimTranDoTransition 185 -> 146, draft). `void* userInfo; SetInfo(userInfo, info);` with
  `static inline void SetInfo(void*& o, void* c) { o = c; }` adds no instruction and changes the colour order of
  the parameters. `void* userInfo = info;` is copy-propagated (no change). Sweep every parameter (and the
  declaration point) when a fit asks for extra degree or a different rank on parameters at entry.
- **IR dump tool** (mAB loop13): scratch/loop13/mAB/ird.py, ird2.py. A copy of mwcceppc 1.3.2 with the byte at file
  offset 0x2d17f set to 1 (VA 0x42dd79 `mov byte [0x5e9409],0`) writes IrOptimizer's log (propagation, dead
  assignments, loops) next to the source as probe.log. Also NOP the `je` at file offset 0x53805 (VA 0x454405) to dump
  the whole IR after every IRO pass (about 290k lines per unit). Make the copies from build/compiler/GC/1.3.2.
- **Commutative product operand order follows numbering** (mX loop13, row 60 IsOutside; candidate). With the three
  |row . n| as named doubles (`double f2, f1, f0; f2 = fabs(...)`), `(float)f1 * e1` emits `fmuls f7,f10,f1` (the
  conversion first), as the original; unnamed `(float)fabs(...)`, an ifabs helper or an inline Proj keep the extent
  first, and the source order of the two operands is inert. Which operand comes first is decided by the operands'
  numbering, not by how they are written.
- **A named double between fabs and frsp** (mX loop13, row 60 Touches; decision (el)). `fy = fabs(ay); dy =
  (float)fy;` keeps the fabs and its frsp in separate virtual registers, and the named fy is numbered below the
  unnamed ones, so ay's fabs is coloured before dx's frsp. `(float)ifabs(a)` (an inline returning `__fabs(x)` as
  double) does the same split for unnamed ones.
- **nmap needs the mangled name and a private NTMP** (mX loop13). `research/tools/alloc/nmap.py SRC FUNC` with a bare
  name (`DrawNode`) finds no instructions: every node reads "no operand" and the run reports a false "0 mismatching".
  Pass the index.tsv function name, and set NTMP to a directory of your own when agents share the checkout.
- **Reuse a named local to split its webs on purpose** (mX2 loop13, row 60 IsOutside 6 -> 0). A local assigned twice
  with disjoint live ranges becomes two webs: the first keeps the local's name (its index in the named-local band,
  by declaration order), the later one gets a new name created after every other, i.e. the lowest index, coloured
  last. A one-definition named copy of an expression is propagated instead, and `d = a; d -= b;` coalesces into one
  node. So: to number a temp (row 1's dot) in the named band, assign it to a local that is assigned again later
  (`r = dot; f1 = fabs(r); ... r = radius`). To colour a value after another split web, give its local a first web
  too (`d = (float)f2;` used in the radius, then `d = distance`); the distance's split name came after the radius's
  (d is declared before r, so probably in the order of the later definitions; not tested further). A replay (imove with two moves: the value below the split web, plus one more
  node into the named band) lists which existing values can serve as that first web.
- **Number locals above the IR induction temps by moving them into an inline** (mAC loop13, PROFILE_UPDATE 80 -> 0,
  landed). When a replay wants user locals coloured BEFORE '@' temps (here the two IR IV bases of the outer loop,
  hist r12 and bins r31, popped after j and five pointers r6..r11), no declaration order can do it: user locals
  are numbered below the '@' band. Inline-expanded locals are numbered just above it (below the codegen temps), so
  moving the code that owns those locals into an inline (the k-loop scan as `ScanHistory(hist)`) puts them there;
  their order inside the inline still follows declaration (here reversed: max3 .. max1, j). Naming the IV bases
  as user pointers (`hist++`) instead gets the colours but keeps `mr` copies (named = temp). GPR replay for nmap
  DUMPs: research/tools/alloc/gmove.py (K 29, volatile r0,r3..r12, then the lowest callee register already
  obtained, else the next below r31; exact on 141/141 nodes; SET=node:index, MOVE=, GREEDY=n).
- **Drop named pointer/field locals that the original reads through the base expression** (mAB2, loop13, row 31
  _AnimTranDoTransition 146 -> 30, plain source). A named local (`prev = &channels[i]`, `prevAnim = prev->anim`)
  is a low-index user node, so it pops early and takes the lowest free volatile; written as
  `channels[i].anim` the CSE temp is high-index and pops where the original's register says. Each removal
  shifted a whole inline region (here FindTransition's r3..r12 by one). Also: an inline's `int best` assigned
  from an `unsigned short` keeps the zero-extended copy (`mr rX,r4`), `unsigned short best` takes the raw call
  result (`mr rX,r3`); `x * 0.5f` and `x / 2.0f` give the same instructions but different FPR operand order.
  A fix elsewhere can make an earlier copy device unnecessary: re-test accepted devices (here the userInfo
  out-reference copy) after each step. Spill picks on ~150-degree callee nodes follow min(reference cost / degree),
  not sim2's min(1/degree); an exact colour replay from the tracer's real pop order is scratch/loop13/mAB2/col.py.
- **A pre-RA block split shows as a large blind count; measure it with a threshold-patched compiler copy** (mAA
  loop13, row 46 _matrix_rot_yzx, 109 -> 68 with blind 77 -> 0). When a straight-line body scores with a big blind
  count but the instructions look alike, compare the first-body-block size (sched.py dump, `--- block` pick counts)
  with the original's: CW's generation-time split (`pcodeCount > 100`, rule above) can land one statement early or
  late. To see what the source needs, compile with a COPY of the sched.py compiler whose seven `cmp word
  [block+0x28],100` immediates (file offsets 207513, 207669, 207765, 207861, 208088, 208229, 208345 of mwcceppc 1.3.2;
  byte 0x64) hold another threshold (scratch/loop13/mAA/tsc.sh T SRC; t102-t105): if the form is block-exact under
  103, it generates three pcodes too many before the split. gcforce.py prints the count at every statement boundary.
- **Compound assignments are never substituted into their use** (mAA loop13). `t.x = a * b;` used once by `n.x += t.x`
  is copy-propagated into the += (the product is generated with the add, after a block split), but `t.x = b; t.x *=
  a;` keeps the product as its own IR statement where it stands. Operand order follows the compound: `t.x = sx; t.x
  *= f.x` gives `fmuls t, sx, f.x` (one fmr more at generation), `t.x = f.x; t.x *= sx` gives `fmuls t, f.x, sx`.
- **Offset-0 field reads are reloaded at every read before CSE** (mAA loop13). The IR CSEs `v.d.c.y` / `v.d.c.z`
  (indirections at +4/+8) into one temp, but `v.d.c.x` (offset 0) is a direct object reference: each read generates
  its own lfs, which the backend later merges. The final code is the same, but every such read counts in the
  generation-time block size. `d.v[0]`, `(&v)->d.c.x`, a reference local and a returning inline all fold to the same
  direct read.
- **The IR dead-assignment pass loops to a fixpoint** (mAA loop13, row 82 SweepAllExtents; IR log via mAB's ird.py).
  One chain level is removed per round (a 10-deep chain of dead copies went entirely), so an original that keeps
  stores which look dead must have read them in its IR (something the backend dropped later), not a pass limit.
- **A single-use spelling of a vector component skips the address CSE and its addi** (mAA2 loop13, row 46). Every
  component access at +4/+8 spelled the same way (`n.d.c.z`, or the same through an inline's `this`) shares one IR
  CSE temp for the ADDRESS: an `addi rX,r1,n+8` is generated at the first use (stores go through rX; the backend
  folds it back to `stfs f,n+8(r1)`, so the final code is identical). A spelling used only once is not CSE'd and
  generates no addi. In row 46 the first body block was one pcode over the split threshold: `n.d.v[2] = cz * u.z;`
  and `((float*)&n)[2] += t.z;` (two distinct single-use spellings for n.z's two block-1 accesses, the operators in
  block 2 keep `d.c.z`) moved n.z's addi into block 2. `(&n.d.c.x)[2]`, `*(&n.d.c.y + 1)` and `n[2]` (operator[]
  returning d.v[i]) fold to d.c / d.v and are shared. Comma expressions are split into separate statements.
- **The cost of the LAST statement before a split does not count** (mAA2 loop13): the threshold is tested before
  each statement, so a block holds `count before its last statement <= 100`. Moving an expensive independent
  statement (a 4-5 pcode `n.z += t.z`) to the end of the block lets one more cheap statement in; it also moves its
  instructions to the end of the pre-RA input order (row 46: block-exact count but 63 with the schedule changed).
- **IR induction temps are inserted in creation order: walk with a named pointer to put one first** (mAE loop13,
  row 59 aim_cb 2 -> 0, landed). The IR appends each loop's IV initialisers to the preheader in the order it
  creates them (body order), and later-created '@' temps get lower indices, so an IR IV is either first in the
  preheader or coloured late, never both. A pointer the source walks itself (`for (i = 0, w = weights; ..;
  i++, w++)` reading `*w`) is a user statement before the IR's inits (its ADDI comes first in the block, same
  code) and a user local, placed in the user band by its declaration point (here after `weights`, before `i`).
  Check with gmove.py: another loop's IV colours can shift when the new local takes a callee register earlier;
  there the same device in the second loop, declared at the place the replay asks for, fixed it.
- **Counted-loop (CTR) conversion in the backend** (mAD loop13, row 84; read from mwcceppc 1.3.2, tracer
  scratch/loop13/mAD/lp.py). Order in 0x4ffaf0: code motion, strength reduction, LOOP TRANSFORMS (0x5717f0 ->
  0x5721c0 per loop, inner loops first), then DCE, copy propagation, constant propagation, peephole 2, value
  numbering 2 (whatever these remove leaves no trace of what blocked the conversion). A loop is NOT converted when:
  it has a call-like pcode (0x4d) or uses CTR / contains a converted inner loop (0x4e); the header's compare is not
  first in its block (only li/lis(+addi) of the bound may precede it); the compare's first operand (the IV) has
  more than one def in the loop or a def that is not `addi iv,iv,imm`; the increment sits in a child loop or a
  block outside set +0x2c; the bound has a def inside the loop; or branch sense and step sign disagree
  (0x56b9f0). Analysis 0x56b260, flags at 0x56af30, variable-count emitter 0x572290 (mtctr preheader), constant
  count 0x572e70. Example: a register step (`j += one`, two reaching `li 1`) keeps a 32-bit `cmplw j,n; blt`
  loop non-CTR. The IR propagates every simple copy/wrapper/self-assignment before the backend sees it, so
  spellings of the condition or the increment don't change the result (row 84, about 60 forms).
- **Write one call of an inline out in the caller to number its locals in the user band** (mAB3 loop13, row 31
  _AnimTranDoTransition 30 -> 23, draft; candidate, the form is a question for the coordinator). Inline-expanded
  locals number above the IR '@' temps, user locals below them. When a replay wants an inline's values coloured
  AFTER a later inline's '@' temps (here StrongestChannel's state/best/i/count after the first FindTransition's
  nextAnim block), writing that call's loop out in the caller with plain locals does it (needs a local for the
  re-read argument, `state = slot->state`, or the call reloads it; `dest = (int)best` keeps the inline's int-return
  clrlwi). The other call can stay the inline; re-run the inline's declaration search afterwards (here
  `unsigned short count; unsigned short i;` declared, count assigned after: 28 -> 23).
- **Exact pop-order solver** (mAB3 loop13): scratch/loop13/mAB3/dfs2.py finds a pop order giving the original
  colours on our graph by DFS with pruning (a callee target needs every lower obtained register held by a
  neighbour that is coloured or targeted to it). nmap's STUCK is its greedy's verdict: on row 31 the order exists.
  Then sim.py (exact sweep simplify, recorded spill picks) + t2.py `node@index` / `node+-deg` hypotheses tell which
  index/degree changes realise it; a node's sweep-1 degree = adjacency minus lower-index neighbours already removed,
  so a value moves into sweep 1 only by a higher index (above its loop's codegen temps) or fewer neighbours.

## Loop14 rules (2026-12-12)

- How a walk is split into inlines changes parameter ranks (mAI, row 29 landed with it). Small single-purpose inlines
  that take only the values they use (pointer, type) number the caller's parameters differently from one big inline
  that passes every parameter through; an extra pass-through wrapper level does nothing. Copy a landed sibling's
  inline structure before searching spellings. Spellings inside such helpers (an `end` local, a result variable,
  `return 0` vs `trigger = 0`) normalise to the same code.
- CW fuses `mr.` only when the CMPLI tests the destination of the last MR in the block's copy chain (mAF, row 18). A
  placement new's compare is on its result temp; a user variable copied from the placement temp gets an MR of height 1
  and the urgent CMPLI is scheduled ahead of it.
- A pointer copy written without a named source keeps two compiler temps in the IR, but the backend merges them
  unless the source is redefined while the copy is live (mAG, row 51).
- A dead copy the original keeps (stores, never read): a named local filled by a single-use out-reference inline that
  writes through a float pointer ((cy) + (de)) keeps the stores without touching a shared constructor (mAI2, row 90
  landed; research/notes/dotargetcheck-row90.md). Same mechanism as row 29's indexed point local.
- **A single-use local's expression is generated at its use, and its plain temps are numbered there** (mAH loop14,
  row 41 CQuaternion::Multiply, landed). `nw = a * b - (...); ...; w = nw;` numbers nw's fmuls/fmadds temps after
  every temp of the statements in between; moving the store `w = nw;` up (when nothing later reads the member)
  moves them earlier. Plain-temp colour order = numbering order, so this is the lever when nmap is feasible but the
  f0-f3 temps are permuted. Companion: member/parameter loads used several times are CSE webs (numbered above user
  locals); copying them into locals declared in the needed order makes their colours a declaration-order problem
  (psim.py). Tools: scratch/loop14/mAH/fullperm.py, tperm.py (which temp orders reach the target colours).

## Loop15 rules (2026-12-13)

- **Search degree hypotheses per group of webs before searching spellings** (mAJ, row 28 PATHI_seeknextnode, landed).
  Replay an nmap DUMP with -1/+1 degree on groups with the same live range (a block's temps, the function-long
  webs): the smallest set that gives the original's colours says where a coalesced copy is missing or extra. A right
  step can raise the line score (62 -> 94 here), so judge it by the replay, not by lines. An extra copy can come from
  a `long` local where the value is used as `int` elsewhere (the IR keeps the converted value); a missing one from a
  call made through a small returning helper. research/notes/path-seeknextnode-row28.md.
- **Spill-sweep rows: fix the missing copies first, then read the user locals as declaration order** (mAJ, row 30
  PATHI_eventstart, 160 -> 0, landed). Two calls written through a small returning helper changed which webs spill first and put all
  promoted struct fields in place; the named locals left over followed declaration order (first declared pops first).
- **CW factors a common int operand out of a sum of products** (same row): `e * rows + rows * (s * cols)` becomes
  `rows * (e + s * cols)`. If the original keeps two products, make one side unsigned (`unsigned int slot = track->index;`).
  A sum used once is also moved to its use; keep it in place with a second definition (`cell += beat;`).
- **Flag tests kept in byte locals change the schedule, not the instructions** (mAK, row 65 _unpack_skel_frame, landed).
  `unsigned char noangle = flags & 2;` compiles to the same rlwinm as `unsigned int`, but the prologue block's schedule and
  the number of callee registers differ. Try each scalar local as char/short/int by the blind (register-masked) order of the
  block before climbing statement orders. Row 84's blend sums are the same kind of case: `+= (short)(x * w)`, not `(int)`.
- **A whole prologue one degree short = one value stored through a returning helper** (same row). `count = SetBoneCount(frame,
  header->count)` (`frame->m_count = count; return count;`) adds +1 to every web live across the prologue without an
  instruction; `frame->m_count = count;` and a second named local do not. In the replay, pick spills by uses/degree.
  research/notes/unpack-skel-frame-row65.md.
- **Climb a rescheduled block on the post-RA replay, not on lines** (mAM, row 86 RenderSystem, 191 -> 0, landed). When a
  block is scheduled again after allocation, wrong colours scramble its order and the line score hides a right source
  order. research/tools/alloc/blockreplay.py puts the original's registers on our pre-RA order and replays the second
  pass: `clash` must be 0 (else our order is impossible for the original) and `bad` 0. It solved three blocks of 64-85
  instructions that line-score climbs had called dry; the right step raised the line score twice.
- **By-value inline parameters that accumulate** (same row): `Quad(l, r, ..) { x0 += b.x; .. }` keeps each sum as its own
  statement (no substitution at the use, so nothing slides past a block split) and numbers it in the inline band: above
  the '@' temps, below the codegen temps. The plain arguments `l`, `r` stay user locals below that band.
- **Offset-0 member reads are separate codegen temps; a named copy makes them one user local** (same row). right[0] and
  up[0] needed `rx = right[0];` while the +4 and +8 reads were already one '@' temp each.
- **An inline getter's result is a return temp numbered above every user local** (same row). `now = m.GetTicks();` is
  propagated from that temp; `now = m.m_ticks;` gives the user local itself, which then follows declaration order.
- **Build temporaries before the calls that use them** (same row): `V e(c1..); ...; r.Sub(e, b);` against
  `r.Sub(V(c1..), b)` moves the stores of everything written in between. If a climb over whole statements is dry, split
  the constructor from the call.
- **A hoisted global field's band depends on how the global is declared** (mAL, row 75 SNDVOICEI_alloc, landed). A field
  read through `*(T*)(array + off)` inside a loop with stores is hoisted by the backend (codegen temp, coloured first).
  The same field of a struct-typed global can be hoisted by the IR when the loop's stores go to a named object
  (`table[i] = x`, not `*out++ = x`), which puts it below the later webs. Neither change alone did it here.
- **Index a named table pointer instead of walking one** (same row). `t = global.table; for (...) t[i].f` keeps `t` as a
  user local (several uses, not propagated) and the compiler makes the moving pointer itself.
- **`li rA,k; mr rB,rA` against two `li` elsewhere tells which locals are shared** (same row): the `mr` needs both values
  to be compiler temps, so both variables were already defined earlier in the function (or live in an inline).
- **A helper with two returns, whose result a second helper reassigns, leaves two coalesced copies** (mAN, row 76
  CreateDumpObject, 30 -> 0, landed). `Find()` (`if (i == 25) return 0; return node;`) called by `Allocate()` (`if (!node)
  node = oldest; return node;`) changes no instruction and adds +2 stale degree on everything live there. The same
  statements written out, or in one single-return helper, add none. If the caller itself tests the result, the copy
  survives as a `mr`: move the test into the helper. research/notes/createdumpobject-row76.md.
- **`x / 2.0f` loads x first, `x * 0.5f` loads the constant first** in either operand order (same row). score.py masks
  relocated loads, so a swapped pair only shows in port_unit ("Compiled code refers to X where the original ...").
- **Blind 0 with hundreds of register lines: score forms on the graph, not on lines** (mAO, row 32 box against triangle,
  437 -> 0, landed). Count per web, in our pop order, the registers its original colour needs held first (`order`), and
  the webs the original keeps in two registers (`mix`). Make `mix` 0 before anything else, even when the frame gets
  smaller and the line score doubles; then follow `order` down. A draft that holds the frame by leaving one web unsplit
  is wrong. research/notes/volbox-triangle-row32.md.
- **One reused CVector3 local is not the same as one local per use** (same row, 436 -> 8). The reused one gives the fields
  that are set early user-band numbers; a fresh local per use leaves them codegen temps, propagated into the Dot.
- **A repeated block has one statement order** (same row): solve it on one axis by enumerating the valid orders on `order`
  (6 to 630 each), and every other axis takes the same one. A single-use value before an inline call (`float r6 = ..;
  separate(r6, ..)`) moves its number below the call's other parameters without changing the code.
- **An allocation helper that names the element with its own type before the placement new leaves one coalesced copy**
  (mAN, row 18 CreateDestructable, landed). `T* p = (T*)pool.GetFreeElement(true); return new (p) T;` inlined adds +1 stale
  degree on everything live there; `return new (pool.GetFreeElement(true)) T;` and a `void*` local add none. Standalone
  code is the same. Use one body in every fragment that compiles the helper.
- **Replay the plain form, not only the best-scoring draft** (same row): the 2-line draft's parameter copies needed two
  separate moves, the 57-line plain form needed one copy anywhere. research/notes/createdestructable-row18.md.
- **Old helper-body grids are worth rerunning after one structural fix** (mAP, row 26 ARAM_alloc_node, 56 -> 0, landed). The
  right list pop had been tried in 2026-11 and rejected, because a rounding inline elsewhere hid its effect and because it
  broke a landed neighbour. Score grids on `order`, and when a body is right for one user, respell the other user too.
- **A single-return helper removes a stale degree that a two-return one leaves** (same row): the reverse of row 76's rule.
- **A rounded parameter assigned from an inline is numbered as the inline's result, not as the parameter** (same row): write
  `size = size + (a - 1) & ~(a - 1);` out when the original colours it like a parameter. research/notes/aramalloc-node-row26.md.
- **Member reads at offset 0: cast to keep the named local** (mAL, row 46 _matrix_rot_yzx, landed). `fx = front.d.c.x;` with
  two uses was dropped and loaded into a codegen temp; `fx = ((float*)&front)[0];` gives the named local its own index.
- **Locals declared with an initialiser in mid-block are numbered there** (same row). A chain of `float t = ...;` is a
  declaration order like any other: to rank a value below the late ones, declare those at the top without initialisers.
- **nmap STUCK with blind 0 is not final** (same row, STUCK since loop13). It judges the draft's own graph; moving
  component arithmetic from vector temporaries to named floats gave a feasible one.
- **A small member that modifies its own pointer parameter and returns it leaves a coalesced copy per use** (mAN, row 79
  CPathNodeList ctor, 52 -> 7). `p = Next(p);` for a hash probe step instead of the same test written out: same code, +1
  stale degree per use on everything live in the loop. research/notes/pathnodelist-ctor-row79.md.
- **A caller local passed by reference to an inline keeps a user-band number** (mAK, row 84 DMMorphBlendDisplayLists, draft 222 -> 2).
  `DMBlendWeight* next;` declared in the caller and filled by `GetWeights(morph, weights, next)` numbers below the compiler's
  moving pointers; declared inside the inline it numbers above them. Same code, different colours.
- **Compute an inline's pointer argument at the call to number its loads earlier** (same row, 170 -> 38). `AddScaled(pos,
  mesh->positions[i->pos], w); AddScaled(nrm, mesh->normals[i->nrm], w);` generates the first sum's temps before the second pointer's;
  naming both pointers first does the opposite. The scheduler hides the difference, the colours do not.
- **`a[j]` in the body, not a walked pointer, when the pointer colours with the compiler temps** (same row, 193 -> 185).
- **The value of a postfix `++` is a temp that constant propagation skips** (mAP, row 73 ResetShell, code-exact, waits for a
  ruling). `x = n++` with a constant `n` keeps the constant in its own low-numbered temp; `++n`, `n += 1` and
  `t = n; n = 0` are all folded to the use. A probe for "which value needs an early number", whether or not it can land.
  It does nothing for a pointer to a global (row 92). research/notes/resetshell-row73.md.
- **When the replay has a spill sweep, pick the spill by the smallest refs/degree** (same run): with that, sim and compiler
  agreed on every node of row 92, so index and degree hypotheses are exact there.
- **A dead `li i,0` in a counted loop's preheader: reuse one counter variable across the passes** (mAR, row 37 death_cb, 5 -> 0,
  landed). Pass after pass over one list written `for (i = 0, kept = 0; i < count; i++) ...; count = kept;` makes index and counter
  later webs of named locals; value numbering then merges their two zeros and the dead index init disappears before
  scheduling. With a fresh counter variable per pass it stays and takes a schedule slot. The index must be zeroed first.
  research/notes/death-cb-row37.md.
- **A web that skips a free register is a variable shared with a later web** (mAL, row 45 box TestCollision, 45 -> 12). The
  original kept ty in f10 although f8 was free among its neighbours, and the next value of the chain, also in f10, did have
  a neighbour in f8. One accumulated variable for the whole chain gave both. Look for this whenever a wrong web's `unmet`
  list names registers that none of its neighbours has.
- **Locals of an inline can't rank below the caller's locals** (same row). If the replay wants a helper's value under a
  caller local, the code was not in that helper: write it in the function.
- **A member read through a getter into a named local is kept; read directly it is propagated** (mAQ, row 79
  CPathNodeList ctor, 7 -> 0, landed). `T* data = Data();`, then passed by value to a small stepping helper, numbers the
  pointer with the inline's locals; `T* data = m_data;` is replaced by one late CSE temp. Use it when the replay wants a
  CSE'd member load at an index among the inlined locals. Same instructions. research/notes/pathnodelist-ctor-row79.md.
- **When an inlined body colours differently in two callers, move the caller's own values into an inline** (mAS, row 67
  DrawTextCentered, landed). Locals of an inline expanded earlier pop before a later inline's locals; the caller's user locals
  pop after them, whatever their declaration order. The inlined DrawText had been blamed, and a second body tried, since
  2026-10. research/notes/drawtextcentered-row67.md.
- **Operand order of a product without a new number: an out-reference helper** `r = a; r *= b;` (same row). The value-returning
  `Mul` gives the same order but its result is an inline temp, which moved the colours.
- **A pointer copy that must survive while the pointer moves on** (mAR, row 51, 0 lines, pending a ruling). The IR rewrites any visible
  advance as copy + offset and drops the copy. Only an advance hidden in a loop that is unrolled later (`for (k = 2; k > 0; k--) p++;`,
  not a loop counting up) kept it. research/notes/displayhint-row51.md.
- **An argument block that looks one instruction longer than it is: look for a deleted instruction** (mAR, row 6, 0 lines, pending a
  ruling). Instructions deleted after allocation still took a slot when the block was scheduled. Find the one that explains the
  order, then the source whose dead arithmetic gets past the IR. research/notes/testcdb-line-row6.md.
- **A loop written twice in the caller instead of an inline called twice** (mAS, row 31 _AnimTranDoTransition 30 -> 0, landed).
  When a replay wants a helper's values coloured after a LATER inline's, the helper was probably not one: write both uses out with the
  same text and the same locals. Both must be written out; one of each is the declined two-bodies form.
- **`int count = f(); i < (unsigned short)count`** (same row, 23 -> 13): the conversion is a compiler temp hoisted out of the loop, with
  a late number, so it pops last. `unsigned short count` gives the same code but a user local that pops early.
- **Two fields of one record read for a call: pass the record to a small helper** (same row, 4 -> 0): swaps the scratch registers of the
  element's address and its first field.
- **A round trip through a 64-bit type leaves a copy the IR doesn't propagate** (mAS, row 84, question, not landed):
  `(unsigned long)(unsigned long long)j` becomes `mr t,j` at code generation. Loop passes see a different register (no CTR
  conversion); backend copy propagation removes the `mr` later. Every other copy or wrapper is gone before the loop pass.
- **A literal bound to a `const T&` parameter is an object of T's size in .sdata** (same row: the 1-byte @497); a string's
  character (`""[0]`) lands in .sdata2 instead.
- **Two constants loaded into one register: one variable in a small unrolled loop** (mAQ, row 74 DMClusterSkelTraverseHeirarchy,
  6 -> 0, pending a ruling). `f = A; for (j = 1; j >= 0; j--) { ...f...; f = B; }` keeps one vreg for both loads after unrolling;
  straight-line assignments never do. In the same row a `depth++` before a call kept its place only when its vreg number equalled
  that of a float temp in the block, so changing the number of float temps elsewhere moved it. research/notes/dmcluster-hier-row74.md.
- **"This temp needs another number" can mean its neighbours do** (mAT, row 92 DrawFragCount 23 -> 0, landed). Keep the suspect node fixed and
  move every other callee web, one to three at a time, to the temp band in the replay. Both nodes blamed since 2026-11 were right; three
  named or cast values around them were wrong. research/notes/drawfragcount-row92.md.
- **`n *= f();` on an int gives other numbers than `n = (int)((float)n * f());`** (same row, 15 -> 0). Same instructions; the variable's first
  web moves above the codegen temps made before it. Try the compound form wherever a draft spells out both conversions.
- **A value use of a pointer to a global always leaves the `mr`** (same row). If the original has no `mr` after the `addi`, the pointer is a
  plain local bound to the address temp: stop looking for a use that keeps it.
- **Blind 0 with `mix` above 0 hides a commuted sum** (same row): `a + b + 48` and `b + a + 48` mask to the same text.
- **A cast self-assignment keeps a constant as a variable, on a local too** (mAQ, row 23 CMatrix::Rotate, 15 -> 0, landed).
  `one = 1.0f; one = (float)one;` emits no code; the constant's load becomes a web that ranks by its declaration, where a
  propagated constant is a codegen temp above every IR value. Nested inlines rank: outer locals, outer kept parameters,
  inner locals, inner kept parameters, late CSE temps. Put each value at the level its colour needs, then climb
  declaration and statement order only. research/notes/rotate-row23.md.
- **Stack slots pair up per statement; if that breaks the load order, read the inputs into locals first** (mAQ, row 89
  BIFunc_PlayerScreenFlash, 39 -> 0, landed). Two by-value setter calls gave the original's slots but had been dropped for their
  schedule. All loads before the first store, when the store may alias them, means the source had read them all into
  locals. Combine half-right forms before giving either up. research/notes/screenflash-row89.md.
- **Dead scalar timers: a one-pass loop on the later use keeps the earlier dead store** (mAQ, row 82 SweepAllExtents, 185 -> 0
  in the harness, not landed, form awaiting a ruling). The loop goes on the second half's `t -= OSGetTick()`, not on the
  `t = -OSGetTick()` whose `neg` survives. research/notes/sweepallextents-row82.md.
- **An unused gap right before a local array whose address is hoisted: the array starts inside a larger object** (nD, row 5
  SFILTER_unpackxalf, 1 -> 0, pending a ruling). Here the address of a whole local array was recomputed at its use; a constant offset into
  one (`&a[2]`, a member that isn't first) was hoisted out of the loop. If the draft needs a named pointer to get the hoist, test the offset
  before looking for a dead object. research/notes/unpackxalf-row5.md.
- **An increment whose value is used is not expression-propagated** (loop16 nC, row 51 DisplayHint 6 -> 0, landed). `p += n` and a statement
  `p++;` are plain assignments when IRO_ExpressionPropagation runs, so they fold into later uses as `p + n` and take any copy of p with
  them. `q = p++`, `*p++` and `*++p` stay EPOSTINC/EPREINC nodes: p really moves and a copy taken before survives. Use it where the
  original has `mr rA,rB; ... addi rB,rB,n`. research/notes/displayhint-row51.md.
- **A loop that should be CTR but isn't: check what its bound means** (loop16 nA, row 84 DMMorphBlendDisplayLists, 2 -> 0, landed). A count
  stepped in its own statement (`count++; return count;`) and a bound of `count - 1` leave `addi t,count,0` in the test block: no CTR, and
  the `addi` is removed later, so the test reads like a plain `j < count`. `return count + 1` folds in the IR and gives a CTR loop. The sign in
  the draft was an odd test (`count + 1 == 0`). research/notes/dmmorph-blend-row84.md.
- **`@N` label gaps tell the inline mode and measure the source** (loop16 nB, row 74). One counter numbers pooled constants, extab and
  extabindex records, and each inline expansion, branch, loop and by-value copy advances it. A trivial function's gap is 2 under
  `-inline auto,deferred` and 5 under `auto`, so the original's symbols show which a file used; dmcluster.cpp is deferred. A matched function with
  a smaller gap than the original's is missing inline calls. research/tools/labels.py, research/notes/dmcluster-hier-row74.md.
- **A test that only the back end can fold leaves a block boundary and no code** (loop16 nB, row 74, 6 -> 0, pending a ruling). `n = 0; ...
  if (n--) <registers only>;`: the value-used step keeps the test out of the IR's reach; it splits the block for the pre-allocation
  scheduler and is deleted after allocation. Look for it when a load stays below stores that it doesn't depend on, and one register
  serves two unrelated constants. research/notes/dmcluster-hier-row74.md.
- **A fragment that needs another compiler version may only have a wrong inline decision** (Gecko_ExceptionPPC.cp, "needs 1.3 and 1.3.2").
  ExPPC_UnwindStack differed by 604 lines under 1.3.2 because ExPPC_PopStackFrame, with its copy loops in inline helpers, was
  auto-inlined there. With the loops written out (`[j]` beside `i`) it is too large for that, and the whole file is exact under 1.3.2.
- **`#pragma exceptions` is taken from the end of the file in deferred mode**, not from where the function stands.
- **Exception action 0x8e (terminate) is `#pragma exception_terminate`** inside the function or the inline function; a `throw()`
  specification gives 0x8f and extra code.

## Whole-file merges (2026-12-14, cleanup run 1)

- **Where an inline function is defined decides whether template members in it are expanded** (compartment.cpp, 2026-12-16; deferred mode):
  defined *after* its first caller in the source, it calls every class-template member it uses, even one-line members defined in the
  class, and their copies go to the end of the object. Defined before the caller, it expands them. So when one function calls
  small template members that its neighbours expand, and is weak itself, move its definition below its first caller.
- In deferred mode function-template instances come out in the reverse order of their first use in the source, so a helper's
  place in the source (before or after the function that calls it) moves its instances. A class template's members come in declaration order; members that
  call another inline member of the class come in a later pass, after all other instances.
- Under `-inline auto,deferred` (source in reverse image order) an out-of-line copy of an **inline** function, template member or
  not, comes right after the first function in image order that uses it; `__declspec(weak)` without `inline` puts a template member
  at the end of the object instead. publisher.cpp: `dwi::hash_map::erase` as a plain `inline` member lands after PublishEvent, as in the
  original, and CancelSubscription/RemoveObserver are then no longer auto-inlined, which fixed ~IObserver and SetSubject too.
- A function template's plain instance (MathFunClamp, input.cpp) comes at the end, before the static initialiser.
- The original's file-local template instances stand in front of their first user; no source form is known for that. An explicit weak
  instance written right after the user in the (reversed) source puts our copy there (`IObserver::SetSubject<ISubject>`).
- The number order of `.sdata2` constants and RTTI strings tells the mode: RTTI strings numbered before the first function's constants
  mean deferred (hwvideodisplaylist, swvideodisplaylist, decal, debug_prof). In that mode the merged files' pools came out in the
  original's order without further work, so try them unpooled first.
- A class view whose override has another return type than the base's virtual (int for bool) silently gets a new slot; the code still
  matches, the table doesn't (decal.cpp).
- **A constant numbered ahead of its user's neighbours marks a dropped ordinary function** (cleanup dB, 2026-12-16). An ordinary (not `inline`)
  function is compiled at its own place, expanded in its users by `-inline auto`, and dropped by the linker; only its constants' place and labels
  are left. Make the inline helper or the repeated block that uses the constant an ordinary function there. research/notes/unowned-data.md.
- **A plain function template's instance isn't expanded by `-inline auto`**; with `__declspec(weak)` and an explicit instance it is. MathFunClamp needs
  no pragma as a plain template (input, fader, player).
- **Auto-inlining counts statements** (about 30). `T x; x = v;` is one more than `T x = v;`, a macro's statements count in the user, an
  inline function's call counts as one (UISUtils.c's PUSH).
- **Form recheck, 2026-12-16 (cleanup dB).** Removed: auto_inline pragmas in world_volume, UISUtils and fader, SetUpperLocation's ordered locals,
  assignments inside an expression in Soldier_object, ObstacleAvoidance and decal. Tried again and still needed: dmcluster's `if (depth--)` (68 more
  forms; closest: an inline that fills both bounds and tests a pointer to one, 2 off, the test stays), staticobjfactory's `(int)(i * 3)` and
  decal's casts (a typed record array gives 18 and 33), PublishEvent's `Differs` (1), buddy's `Check`, ShellMenu's `er` struct, `language++` and `self`,
  scene's dead timers and `VRef`, bsbifunc's three selector copies and GetObjInfo's offset, pumhandler's chain and case 8 statement, cdbobject's `Sq`,
  static_obj's MotionLength, ~CCollision's own loop, the dont_inline pragmas of Moh2, MemoryCardGC and staticmesh, particlesystem's inline_max_size.
- **A `nop` in an inlined asm block changes the whole function around it, even in a dead branch** (matrix.cpp, cleanup dA, 2026-12-16).
  CMatrix's constructor has `if (identity) Ident();`, and Ident ends in `nop`. With Ident's definition visible, a function with a local CMatrix
  no longer shares equal products: `a - s * y` and `a + s * y` become fnmsubs and fmadds instead of one fmuls with fsubs and fadds. Name
  the product to get the original's code, and test such functions with Ident's definition in the same file.
- **Form recheck in src/ea, 2026-12-16 (cleanup dB).** random and iSNDrandom: the pair `c = a + 1; c = b + c - 1;` is needed (a plain sum, or the
  carry-in added in any order, loses the `addi rX,rY,0`: 9 off), and so is reading `a` at the call (8). The unused carry parameter, the
  `b = c` copy, the split `carry` assignment and the unused add0 helper were not needed and are gone. MIX_audioslice: the two one-pass
  loops over the sends are needed (one written out 38 and 20 off, both 103, indexed by `i` throughout 84); its struct-field wrapper is gone already.

## Carried over from removed notes (2026-12-16, cleanup eB)

Facts that only removed notes held (game-code.md, loop-audit-2026-11-12.md, undefined-survey-2026-11-13.md, known-unmatched.md and the archive
of the November loop).

- **`int`, `unsigned int` and `unsigned long` locals are coloured differently**, though all are 32 bits wide. When only register numbers differ, try
  the other types early (CheckIfValidPassword's last 36 lines were one `unsigned int` parameter).
- **Stack slots:** an inline helper's locals take slots in source order, lower address first; a function's own locals take them in reverse
  declaration order. This tells which of the two the original had.
- **A loop counter in the register of `this`** (or of another long-lived value): the original's loop is in a small inline member with its own `int i`
  (the CShellMenu constructor, 330 lines off to 0).
- **An extern object needs a declared size near its real one.** Declared too small, it is reached through r13 instead of `lis`/`addi`
  (CDualConfig, CShellMenu).
- **The compiler unswitches loops:** values computed ahead of an `if` that picks one of two loop copies mean one loop in the source with the `if` inside.
  The unroll factor follows the size of the body.
- **objdump misreads the second saved FPR:** `stfd f31` followed by `xscmpgtdp` is `psq_st f31`, the normal prologue, not paired-single code.
- **Compiler release:** GC 1.3 to 2.7 gave the same code for bsmachin.cpp; 3.0 did not.
- **Helpers that looked redundant and are needed** (each removed in a copy, 2026-11-12; the unit then no longer matched): WriteSwapVCD beside WriteVCD
  in CCompartment::Init, and DumpBuddyVector's vector parameter in BIFunc_BuddyDied.
- **Names the source mentions and the original lacks** come from functions the linker dropped: `C_VECDotProduct`, `C_VECNormalize`, `PSVECCrossProduct` and
  `PSVECNormalize` (mtx.c), `__CARDIsWritable` (CARDFastDeleteAsync), `__double_max` and `nextafter` (`__dec2num`). `_eti_init_info` is written by the linker.
- **A function can be emitted later than it stands.** In a file compiled with plain `-inline auto`, the compiler postpones some function definitions until
  the next inline definition or the end of the file (PATHX_queuefile and PATHX_createtrack in pathxSND). An inline definition right
  after the function restores the order.
- **Placement new is always null-checked**, with a global or a class `operator new`, with or without `throw()`, and for a reference argument.
- **The template of a local array in an inline** (`char path[20] = ""`) is created once, at the inline's definition, and all its expansions share it.
  A function's own identical array never shares it.
- **An `mr.` is formed only when the compare is on the copy:** `b = (T*)m; if (b)` gives `mr. rB,rM`, while `if (m)` gives a compare and a separate move.
- **A local structure is either wholly in memory or wholly in registers.** It stays in memory if its address is taken or if it has no user-written copy
  constructor (it is then copied as a block). A named pointer or reference bound to it is enough to keep it there.
- **A large inline stays a call:** GC 1.3.2 does not expand a 6 KB inline function, so GetObjInfo (bsbifunc.cpp) is not split as in Rising Sun.
- **By-value structure arguments** are built from right to left, and the first argument gets the highest stack slot.
- **CPartBin::Link's chain of named copies** (dmesh.cpp): the original stores three copies of the light position to the slots 72, 56 and 88.
  Only the chain of named copies makes the first read's copy before the others.
