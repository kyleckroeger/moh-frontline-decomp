# Register-allocator tracing for MWCC GC 1.3.2 (matching run 2026-11-17/18)

These tools read the compiler's real register allocation instead of guessing from the output.
They were written in scratch/loop4/ during the run and copied here unchanged; paths inside still
point at scratch/ for the patched compilers, so recreate those first.

## Patched compiler copies (not committed; make them from build/compiler/GC/1.3.2/mwcceppc.exe)

- `scratch/loop4/regrules2/nosched/mwcceppc.exe`: the post-allocation scheduler call NOPed
  (5 bytes at file offset 0x3337e, VA 0x433f7e, set to 0x90). Same registers and instructions as
  the real compiler, emitted in allocation order. For analysis only, never for scoring.
- `scratch/loop4/ba/trace/mwcceppc.exe`: the nosched copy with int3 (0xcc) at file offsets
  0xfca80 (VA 0x507a30, the colouring entry) and 0x106e30 (VA 0x4fd680, vreg numbering).
  Copy the DLL and the other exes of the same directory next to each.

## Tools

- `tr.py <src> <unit> <out.json>`: runs the trace copy under ptrace (about 2 s per compile; the object goes
  to last.o next to out.json, or $TR_LAST) and
  dumps every virtual register's number and name and the colouring stack with neighbours and
  final registers. Known issues: FPR name lists can carry names from earlier functions in the same file.
- `cl.py`, `pdump.py`: print the dump (callee-saved webs in colour order; any function).
- `nmap.py <src> <func> [F|R]`: maps every allocator node to its operands and to the original's
  registers, then says STUCK (the original's colours are impossible on our graph: a structural or
  pre-allocation order difference) or feasible (only index order differs; `WHY=1` lists what must
  be coloured first). Simulators ORDER, PERM, ISIM.
- `sim.py`: replays simplify on a tracer graph (K varies 23-28 per function; approximate; superseded).
- `sim2.py` (2026-11-24, read from simplify at 0x507b50): EXACT simplify replay. Degree starts at the
  adjacency-list length, a removed node lowers only its own list's degrees, K = 29 for GPRs, and
  copies deleted by coalescing leave +1 'stale' degree on every web live across them (named locals,
  reference locals and single-use returning inlines add none). Reproduces the real push order on
  all 18 records tried.
- `fit.py <tracer json> <nmap output>`: runs sim2, scores colours against nmap's map of the
  original, and tries every node at every index / extra degree: names the variable whose numbering
  is wrong and what it must be (param, late user local, temp). About 2 min per run.
- `hdrtest.py`: checks whether a shared-header edit renumbers compiler-local names in other units.

The rules these established are in research/notes/matching-rules.md; the per-row triage of the 54
open rows on 2026-11-18 is research/notes/matching-triage-2026-11-18.tsv.

## Scheduler probe (structural run 2026-11-24)

- `sched.py <src> <unit> [out] [-f substr]`: compiles under ptrace with an int3-patched copy of the
  real compiler (made on first use in `$SCHED_CC`, default `scratch/sched_cc`; seven breakpoints,
  no other change). For each block of both scheduler passes (`scheduleinstructions` 0x506e10, pass
  0 before allocation, 1 after) it prints every node in input order (latency, slack, height,
  unscheduled predecessors, successor edges with latency), then every pick with its cycle. It also
  prints each pcode the allocator inserts or deletes between the passes, with the caller (0x57a596 =
  copy coalescing).
- Scheduler.c, read from the binary: 0x506f20 builds the dependency graph from the last
  instruction up (0x507230; edges carry the producer's latency, so height = longest latency path
  to the block end) and list-schedules top-down, issue width and unit checks from the machine
  table. The selector 0x5070f0 takes the first ready node in input order; a later ready node
  replaces it if it is urgent (cycle >= slack) and the current one is not, else if it makes more
  successors ready (predecessor count 1), else if its height is greater, else (when 0x5e86a0 is
  set) by an opcode-class byte. Post-allocation, register reuse adds anti and output edges, so the
  "makes more ready" test often decides there.
- Operands print as `=` for a definition, objects by name; `!` after an opcode marks pcode flag 4.
  `SCHED_MACHINE=1` prints the machine table and the 0x5e86a0 flag. The last line (`optab`) lists
  each opcode's machine-table bytes (unit class, latency, stage cycles) and its class byte.
- `ssim.py <dump> [line]`: replays the scheduler on a sched.py dump with the gekko (750) machine
  model (table 0x5d3a18: width 2; can_issue 0x578ec0, issue 0x578e30, advance 0x578aa0: a six-entry
  completion queue retiring two a cycle, two integer units with a same-cycle dependence check, a
  two-stage load/store and a three-stage FP pipeline) and checks every block against the real
  picks (313 of 313 blocks in five functions). The class-byte tie-break applies only before
  allocation (0x5e86a0 is set while virtual registers exist). `schedule(nodes, optab, prera=)` is
  usable on a generated graph to search source orders without compiling (see the GetExtents
  generator in scratch/loop5/sched/geo.py).
- A block scheduled before allocation gets flag 8 and is skipped after allocation unless a pcode
  insertion or deletion clears it (0x4dc1b0 / 0x4dc1f0 / 0x4dc230), e.g. a coalesced copy or spill
  code. The rule this gives is in research/notes/matching-rules.md (GetPeekLocation).
- `fitF.py`, `fitF_greedy.py` (fitA, 2026-11-24): fit.py for FPRs (FPR record, K=32, volatiles
  f0-f13); the greedy one applies the best single change repeatedly to find multi-node fits.
  fitF_greedy takes `RI=<record>` (env; default 0) for jsons whose FPR record is not the first (loop13 mS,
  from mN3's fitFg.py; FindIntersection's is 4).
  They may carry private scratch paths; check before use.
- nmap.py (fitB, 2026-11-24) also normalises lis / addi rX,rLIS / d(rLIS) halves of absolute
  addresses, so section bases and globals map (CPathNodeList: 226 nodes vs 134). NTMP sets its
  temp dir; give each parallel user its own.
- `geo.py` (GetExtents, 2026-11-24): generates a block's pre-allocation dependency graph for a source
  statement order (RAW = producer latency, WAR/WAW 0, store/load pairs = producer latency) and runs
  `ssim.schedule` on it, so statement orders can be searched without compiling (validate the generator
  edge-for-edge against one sched.py dump first).
- `post.py <dump> <line>` / `post.graph(ins)` (sched2, 2026-11-24): builds the dependency graph of an
  instruction list with REAL registers the way the post-allocation pass does (RAW from every earlier def,
  WAR/WAW 0, stack-slot store/load overlap by object and byte range, `r0` base of an `@` symbol is not a
  use); validated edge-for-edge on a dump. Use it with the original's registers to test whether a
  pre-allocation order is consistent with the original's colouring: two values sharing an original
  register must have disjoint live ranges in the pre-allocation order (MechFollowPath: this showed that
  no argument order could work and that yaw/pitch needed an extra copy node, i.e. non-propagated locals).
- `simadd.py <tracer json> <record> [name=+n ...]` (cA, 2026-11-29): sim2 with each callee node's degree
  printed AT ITS VISIT in every sweep (sim2 prints sweep-start degrees), optionally with extra degree on
  named nodes; prints the callee push order. A node at exactly K = 29 at its visit is one respelling away
  from the other sweep (SNDtimeremaining, UpdateProximityTriggerStatus). The record index is the tracer
  record of the function (list them from the JSON; `max` in sim2 can pick another function of the file).
- `postsim.py`, `blk.py`, `inv.py` (cB2, 2026-11-29): post-allocation replay of a block that was scheduled
  only before allocation. `blk.py <func-substr> <src> <dump> <block line> <asm index>` takes the block's
  pre-RA picks, puts our real registers on them (register edges rebuilt as the post-RA pass does, memory
  edges copied from the pre-RA graph; FP edges checked on 874 dump pairs), and runs ssim with prera=False:
  if the result is the original's order, the original's block had an allocator edit (ORIG=1 also replays
  the original's order; SRCORD=1 uses the source order as input). `inv.py <func> <dump> <line> <seed>
  <iters>` searches input orders valid under the ORIGINAL's registers whose post-RA schedule is the
  original's order (needs blind 0); the post-RA graph is the same for every valid order, so a strict
  pick (urgency) that differs means no such order exists (GetExtents).

## Threshold, region and reschedule triage (coalescing sweep 2026-11-29)

- `sk.py <json> <rec|max|cls=N> <K>`: sim2 per sweep; lists nodes whose degree AT THEIR VISIT is within 2 of K
  (GPR K=29, FPR K=32) and whether sim2 reproduces the real push order (it doesn't on records with spill sweeps).
- `thrfit.py <json> <rec> <K> <nmap>`: tries -2..+2 degree on every node within one of K at its visit (and +-1 on
  pairs), scored against nmap. fit.py only tries wrongly coloured nodes; a node at the threshold is often right itself.
- `regfit.py <json> <rec> <K> <nmap>`: +k stale degree on every node live with a chosen anchor set, i.e. models
  coalesced copies placed in one region; says where extra copies must go before trying spellings.
- `rt.py <func> <src> [unit]`: post-RA reschedule triage: replays the post-allocation pass on every block our build
  scheduled only before allocation and says whether that gives the original's order (`== ORIG (exact)`).

## GC 1.3 (tier B run 2026-12-05, bA)

- `tr13.py`, `nmap13.py`: tr.py / nmap.py for compiler_version 1.3 units (random, iSNDrandom, spktplay). The int3
  copy of build/compiler/GC/1.3 is made in `$TR13_CC` (default scratch/tr13cc) on first use; addresses: colour entry
  0x506f50, vreg numbering 0x4fcba0, per-class tables 0x5e6778 / 0x5e67d0 / 0x5e6a7c, class byte 0x5e7317. No
  nosched patch (the real scheduler). nmap13 needs UNIT/REC like nmap.py; give it a 1.3 template only through the
  tracer (it always runs the 1.3 compiler with the unit's flags).
- `gfit.py <json> <nmap> [steps]`: greedy fit.py (GPR, K=29): applies the best index move or degree add each step and
  prints the remaining wrong nodes.
- `preorder.py DUMP BLOCKLINE SRC LO HI` (mN, loop12): for one block that our build does not reschedule after
  allocation, matches our instructions to the original's by symbolic value and replays the pre-RA pass (ssim) for
  our input order or an ORDER list; GREEDY=1 searches single node moves that give the original's order. KEY=
  function-name substring. Tells whether a block's order difference is codegen order (a source change) or colours.

## Forced block-split probe (loop13 mQ, 2026-12-07)

- `gcforce.py <src> <unit> [out]` with `FORCE='N=V,...'` and `SCHED_OBJ=obj`: dB2's gencnt.py (CodeGen's
  per-statement `pcodeCount > 100` block split) that makes the N-th check see V (101 = split here, small = no split),
  then restores the real count. Score the object to learn what a split is worth before hunting a spelling for it.
- `psim.py DUMP [SEED ITERS]` (mT loop13, 2026-12-07): exact FPR simplify+colour replay (K=32) on an nmap.py DUMP=
  graph with the user locals' declaration order permuted; checks the replay (446/446 on row 32) and random-climbs the
  order in simulation. ADD=node:n,.. / IDX=node:i,.. (mAO loop15) replays with extra degree or another index on nodes
  and prints the misses. nmap.py gained POSMAP=1 (positional instruction map when the frame differs), MIX=1 (nodes
  that map to several original registers = the original had separate virtual registers), NB= and DUMP=.
- `postreplay.py UNIT FUNC ADDR SIZE SRC SCHED BLOCK START` (mR loop13, 2026-12-07): would a post-allocation
  reschedule of one block give the original? Compiles SRC, takes pre-RA block BLOCK from SCHED (a sched.py dump of
  SRC) and our final instructions from index START (the block's first non-branch instruction; the block must not be
  rescheduled after allocation in ours), rebuilds the post-allocation graph (pre-RA data/memory edges plus anti/output
  edges on the real registers), replays ssim.schedule(prera=False) with the pre-RA pick order as input order, and
  compares with the original. "postRA == orig": look for an edit that inserts or deletes pcode in that block between
  the passes (matching-rules, "A dead instruction deleted before allocation..."). Row 45 block 2: 12 lines -> 0.
- `gmove.py DUMP [K]` (mAC loop13, 2026-12-07): GPR simplify+colour replay of an nmap.py DUMP= graph (K 29; volatile
  r0,r3..r12, then the lowest callee register already obtained, else the next below r31), exact on 141/141 nodes of
  PROFILE_UPDATE. SET=node:index,... scores a renumbering (e.g. user locals moved above the '@' band = inline locals,
  matching-rules "Number locals above the IR induction temps"); MOVE=n,..|all tries single-node moves; GREEDY=n climbs.
- `blockreplay.py KEY ORIG_START SRC [v]` (mAM loop15, 2026-12-13): for a block the compiler schedules again after
  allocation, replays that pass on our pre-RA order with the original's registers. clash 0 / bad 0 = the source order is
  right and only colours are left; climb on this, not on lines. Then lists the block's FPR webs, ours against the
  original's, and with `CLIMB=a-b,c/d-e COLCLIMB=<binary>` anneals index orders with `colclimb.c` (an exact C replay of
  the FPR simplify and colouring). It needs the row in drafts/index.tsv and the traced compiler copies above.
  research/notes/rendersystem-row86.md.

## Source-form climber on the traced allocator (loop15 mAL, 2026-12-13)

For rows with blind at or near 0 (right instructions, wrong registers). One traced compile takes 0.01-0.04 s, so a climb
can judge every candidate by the allocator's own graph instead of by lines.

- `ctrace.py`: one real compile under ptrace that also returns the allocator's nodes, neighbours, colours and pcode. The
  compiler copy (made in `$CTRACE_CC`, default scratch/ctrace_cc, on first use) is the real 1.3.2 with one int3 at the
  colouring entry; the objects were byte-identical to the unpatched compiler's on the three sources compared.
- `colobj.py SRC FUNC`: the score. lines (as score.py), blind (registers masked), wrong (nodes not in the original's
  register), `order` (colour requirements of the original that our colouring order does not meet yet; one early mistake
  does not cascade into it), mix (nodes the original keeps in several registers = separate webs), conf (neighbours with
  one original register = impossible on this graph). FUNC is looked up in drafts/index.tsv, or give ADR, SIZE, UNIT in
  the environment. SUFFIX=c for C sources. Lists the wrong nodes with the registers that must be taken first.
- `sbs.py SRC FUNC [FROM TO]`: the two listings side by side, `!!` on lines that differ.
- `degfit.py SRC FUNC [F|R] [STEPS]`: replays simplify and colouring with +-1 degree on live-range groups (a missing or
  extra coalesced copy); IDX=1 also moves single nodes in the index order. Says what must change, not how to spell it.
- `idxclimb.py SRC FUNC BLOCK[,BLOCK] [SEEDS ITERS TEMP]`: anneals the index order of all FPR webs of those pcode blocks with
  colclimb.c (`COLCLIMB=` its binary) and prints the order that fits best: which webs must rank lower or higher.
- `fclimb.py SRC FUNC [SECONDS] [SEED] [OUT]`: the climber. Mark the regions that may vary in a copy of the source:
      //@ climb live=x,y,z vec=up,right noalias=up,right   (straight-line float code; live = read after the region)
      //@ lines      (lines in any order, e.g. declarations)
      //@ alt / //@ or      (whole alternatives)
      //@ end
  `srcforms.py` parses a climb region and rewrites it (statement and declaration order, operand order, split and join
  of expressions, named loads, compound assignment, reuse of locals, field spellings, `helper=Mul:a*b`). Each form's
  symbolic result must equal the start's, apart from the operand order of a single + or *, or it is not compiled.
  `vec=` names objects whose components are tracked, `noalias=` those no store in the region can change: both are your
  claim, so check them. Copies, unrelated reuse and cast spellings cost extra. OUT keeps the marks, so it can be climbed
  again. Env: WEIGHTS (lines,blind,wrong,order,mix,conf; default .5,3,.5,1,3,4), TEMP, CYCLE, POOL (a directory shared
  by parallel seeds), TIDY=1 (start from 0 lines and look for the simplest source that stays there).

What it has done, so nobody expects more: from row 41's draft before mAH's work (26 lines; solved by hand at 0) it reached 8 lines in 79 s
and not 0 in 6 minutes. Row 46: 62 -> 20 alone, then stuck; degfit named the two nodes left, a hand-found spelling fixed
one, and the climber went from there to 0 in 80 s. Row 45: 45 -> 29 with the inline form; hand changes took it to 12, all in a block it cannot change. Row 75 was solved
with the replay (index hypotheses), not with the climber. It does not change control flow, types, inline structure or
aliasing. When seeds meet at one score, read degfit's answer and change the form by hand. Results are machine-written:
rename, undo what is not needed and check every form against docs/SourceForms.md before landing.
