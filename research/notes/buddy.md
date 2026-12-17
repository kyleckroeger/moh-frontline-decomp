# buddy.cpp merge notes (2026-10-21)

> Written during the matching work, which ended on 2026-12-14. Tools, drafts and plans named here that are no longer in the tree can be read
> in the tag `pre-cleanup-2026-12-16` (`git show pre-cleanup-2026-12-16:PATH`); files under `scratch/` were never committed. Unit names are
> those of the time, and "row N" is a place in the old work queue.

Target unit: one merged unit 0x80056728 (buddy_head) .. 0x80058508, owning buddy.cpp .rodata (base 0x8016fdd0, dwi_prime_list first) and
.bss 0x801c6c20 (g_attached_buddies vector @? , g_ready_buddies list (count, cap, pool, free @+0x34?, head @0x801c6c58 prev/next), g_buddy_path_base).
Weak templates inside the range: vector<BuddyInfo>::end/begin (0x80056b6c/84), vec_iter<BuddyInfo>::~vec_iter (0x80056b90): folded into buddy_head (2026-11-11), which now covers 0x80056728..0x80057164.
Inline helpers seen in every BIFunc (all inlined):
- GetObjectInfo(obj): pos = (*(obj+8))->+4 node: floats +0x10/+0x14/+0x18, short +0x38 path id; defaults _988 (0.0?) / 0; then obj+0xc->+0xc vtbl+0xc call -> object with +0x5c field. Used for "[%3d @(%4d,%4d,%4d) %4d]" debug prints.
- GiveBuddyOrders(BuddyInfo* b): "Attempting GiveBuddyOrders"; if b->progress(+4) < g_player_checkpoint { if (!b->moving(+0xc)) { BSObjectTriggerEvent(b->soldier->vf60(), 0xd3, b->path(+8)+b->progress+1, g_pBSObject, 0); b->moving=1; print advancing } else "Already moving" } else { "Stopping buddy"; b->moving=0 }
- DumpAttachedList / DumpReadyList (debug prints).
BuddyInfo (20 bytes): soldier*, progress, path, moving, bool active(+0x10).
Ready list node: prev,next, BuddyInfo data (+8..+0x18).
BIFunc stack idiom: as buddy_head (firstArgument/argumentCount).
Decompiles: re-run Ghidra decompile on 0x800567e8, 0x80056bd4, 0x80057164, 0x80057640, 0x80057b30, 0x80057eac, 0x8005823c.

## 2026-10-21 (late) full-file draft: scratch/buddy/buddy_full.cpp (score: python3 scratch/buddy/cmpall.py config/GMFE69/buddy_head.json <src> [fn]; V=N shows diffs)
- EMISSION ORDER SOLVED: begin/end, reserve, list dtor, range ctor (in-class member template), copy (static inline) all defined INLINE
  (in-class or 'inline') -> CW emits each weak instance right after its first user, exactly the original order 0x80056728..0x800590ec.
  Out-of-line non-inline template defs go to the end of the file instead.
- dwi_prime_list (header static, 27 primes) must lead .rodata (string offsets +108).
- BuddyInfo has a USER COPY CTOR: ': soldier(o.soldier), progress(o.progress) { moving = o.moving; active = o.active; path = o.path; }'
  (node copies 0,4,12,16,8; operator= stays implicit layout order). Range ctor = init list incl. m_head(&m_head,&m_head,T()) + inline insert(end(), first, last).
- Matching now: SetBuddyPathGroup, Checkpoints, Destroy, all reserves/dtors/begin/end (0). Left: Progress 113, Died 16, GetInitial 27,
  BIFunc_AddBuddy 217, AddBuddy 22, Create 81, list reserve 7 (r4/r5 swap), range ctor 81, sinit 31.
- UNSOLVED KEY: the original keeps the BuddyInfo() temporary's BODY-assigned fields (moving/active/path) in stack memory (dead stores in
  list()/range ctor; reloaded after end() in Create) while soldier/progress (init list) are constants. Every probe (scratch/buddy/probe/*.cpp:
  this->, Reset(), static Clear(ptr), nested struct, unions, by-value/default-arg, iterator temp) either SROAs all five or stores all five.

## 2026-11-11 (loop scripting) UpdateBuddyProgress matched
- 'Already past there' first: 'if (it->progress >= checkpoint) { msg } else { msg; ...; result = it->moving; } found = true; break;'
  (result is a bool assigned straight from the int field: 'srwi r0; mr r25,r0').
- Ready-list loops through dwi::list_iter (begin()/end() inline) instead of raw node pointers; DumpReadyBuddies with its locals
  declared at the top (node, soldier, object, x, y, z, index, i, state).
- FP colouring of the inlined GiveBuddyOrders: the "Haven't reached yet" updates sit in an inline taking the vector iterator BY
  REFERENCE ('SetBuddyProgress(dwi::vec_iter<BuddyInfo>& it, int checkpoint)'); a BuddyInfo* parameter or direct code mirrors x/z.
- Rule seen in every buddy BIFunc: the FIRST object-info block of a function has x in f31, every later one x in f29.
  BuddyDied (12) has exactly that left: its DumpAttached/DumpReady blocks come out x=f31.
- BuddyDied matched (2026-11-11): the attached-list dump body takes the vector as a parameter
  ('DumpBuddyVector(dwi::vector<BuddyInfo>&)', called by DumpAttachedBuddies): one more inline level flips its FPRs to x=f29.
  GiveBuddyOrders has an iterator overload ('GiveBuddyOrders(dwi::vec_iter<BuddyInfo>&)') used by every loop, and its
  BuddyInfo* parameter is 'BuddyInfo* const' (GetInitialBuddyOrders 18 -> 7; the rest stay 0).
- GetInitialBuddyOrders (scratch/loop3/scripting/chk/g28/const.cpp): 7 lines left, DumpReadyBuddies' node/soldier registers
  swapped (orig node r30 = the dead function-level soldier's register, soldier r26). DumpReady decl orders (multi-function
  climb), const locals, raw node pointer, generic list parameter: no gain.

## 2026-11-13 (loop buddy) BuddyInfo knot solved
- BuddyInfo = { CBuddySoldier* soldier; int progress; BuddyState state; } (BuddyState POD: path, moving, active, typed
  operator= in layout order); ctor ': soldier(0), progress(0) { BuddyState unused = state; state.moving = 0;
  state.active = false; state.path = 0; }' (the dead copy is inferred: it keeps only the state region in memory).
  See research/notes/loop3-tricks-2026-11-12.md. Range ctor + ~list now in buddy_list_reserve (reserve's unit).

## 2026-11-13 (loop buddy3) x,y,z GiveBuddyOrders body vs the landed users: no all-zero form, nothing landed
Tools and the full write-up: scratch/loop3/buddy3 (ms.py scores a file and per-function aliases NAME_ZZtag in one
compile; big.py builds one file per shared config with ~430 context aliases). Scores are line diffs (about 2x cmpall).
- Model (empirical): each x/y/z block's FPRs and its GPRs (path/index, soldier/index) follow its declaration order,
  mirrored by the block's colouring order in the function. Inline depth sets that order (deeper = coloured later,
  the function's own code last). Every context lever found (wrapper depth, iterator overload, DumpAttached depth)
  flips FPR and GPR order TOGETHER; the original needs them flipped separately between UpdateBuddyCheckpoints and AddBuddy.
- GiveBuddyOrders body (12 x/y/z forms; 720 hoisted orders of path/object/x/y/z/index): only xyz gives AddBuddy 0,
  only zyx gives UBC/UBP 0, an exact mirror; GPR order only moves with 'index first'.
- Shared-config grids (680 configs x per-function aliases): landed world (GBO zyx, DBV zyx, DumpReady xyz) =
  UBC 0, UBP 0, Died 0, GI 14, AddBuddy 14. Best xyz world (GBO xyz, DBV xyz, DumpReady zyx): UBP 0, Died 0 (both
  with one more DumpReady level), AddBuddy 0, BA 32, GI 28, UBC 26 (GBO deeper than DBV: FPRs right, GBO path/index
  and DBV soldier/index GPRs swapped; GPR decl sweeps then break Died). Hoisted float decls = nested (inert).
- AddBuddy, landed world: UsingBuddy block in an inline helper + GBO one level deeper + argument
  'g_attached_buddies.m_data + i' leaves ONLY the GBO 'buddy' pointer register (ours r25, orig r29; 26 lines).
  Slot locals, hoisting, vector/int/ref wrappers: no gain. Next lever to try there: what colours that pointer first.

## 2026-11-17 (match regA) GetInitialBuddyOrders landed in buddy_head
- DumpReady node/soldier knot: GI-only DumpReadyGI whose loop body is DumpReadyEntry(BuddyInfo& info, int i)
  (decls z,y,x, index, object, soldier = info.soldier, state) + GiveBuddyOrdersGI declaring x,y,z. Probes and the
  register-priority model: scratch/loop4/regA/notes.md, research/notes/matching-rules.md.
- BIFunc_AddBuddy (13): the same entry form fixes its node/soldier (r29/r26) but shifts i/index and the attached
  dump; the top-level info.soldier/progress r26/r27 (orig r27/r28) shift comes from the attached-list dump alone
  (without DumpAttached they are right).

## 2026-11-18 (match ba) buddy.cpp complete: one unit `buddy`
- BIFunc_AddBuddy 3 -> 0 and the whole-file merge: buddy_head + the template/sinit units are now src/game/buddy.cpp
  (unit `buddy`, 0x80056728..0x800590ec). The containers and g_bInitialized/g_player_checkpoint are defined between
  BIFunc_AddBuddy and AddBuddy; vector::reserve and copy are defined inline before CreateBuddyDataStructures.
- BA's colouring, read with the tracer (scratch/loop4/ba/tr.py, cl.py): orig colour order base, stack, attached
  vec/index/i, info.soldier, info.progress, attached soldier (new r26), ready dump... Getting info's fields between
  the attached dump's i and soldier needed the dump soldiers to be promoted struct fields (BuddyInfo copies) and
  progress as a plain expression (an ArgOf inline's named local outranks everything).
