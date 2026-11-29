# Lane agents for the copy-coalescing sweep (2026-11-29)

The maintainer's plan for this session (matching.md State, 2026-11-24): sweep the copy-coalescing
rule over every parked register/order/near/structural row of research/plans/matching_queue.tsv,
with four agents. Coordinator launches each with:

> Read research/plans/coalesce-agents.md and follow it as agent NAME on lane LANE.

**Everything in research/plans/matching-agents.md applies** (brief, claims, shared-checkout
protocol, memory rules, landing steps, stop conditions, never deciding policy), with these changes:

- Run directory `scratch/loop6/`: your directory `scratch/loop6/NAME/`, `scratch/loop6/CLAIMS.txt`,
  `scratch/loop6/TRICKS.md`. Also read `scratch/loop5/TRICKS.md` and `scratch/loop4/TRICKS.md`, and
  grep `scratch/loop5/*/notes.md` and `scratch/loop4/*/notes.md` for your functions (most rows have
  a best draft and a simulator verdict there: start from the best draft, not research/drafts/, if
  it scores better).
- Commit log lines use `[match NAME]`.
- Read `research/notes/matching-rules.md` in full (the rule is the "Copy coalescing joins a named
  local only with a physical register" entry, plus the two after it) and
  `research/tools/alloc/README.md`.

## The rule

InterferenceGraph.c 0x57a1f0: a copy `MR vA,vB` (or `FMR`) is deleted only if the two webs don't
interfere AND (one side is already a physical register, OR both vregs are compiler temps, numbered
after the snapshot 0x4cf3b0 takes once params, register vars and NAMED locals are numbered).
Copies are visited block by block in order. Consequences to look for in each row's diff:

1. **Ours keeps a copy the original doesn't** (`mr rX,rY` / `fmr` present only in ours, or the
   original computes straight into an argument/return register): the source of the copy is a
   named local where the original had a temp. Fix: turn it into an expression or a single-use
   typed-read inline (`inline bool BoolArg(int* a) { return *a; }`), inline return value, or move
   the computation into the call.
2. **The original keeps a copy ours deletes**: the original had a named local (or a param / register
   var) there; ours has a temp. Fix: name it.
3. **Registers differ with no visible copy**: a coalesce happened in one and not the other, so a web
   merged with a physical register changed colour. `sched.py` prints every pcode the allocator
   deletes between the scheduler passes with caller 0x57a596 (= copy coalescing): compare our list
   against what the original's code implies. sim2.py counts each deleted copy as +1 stale degree on
   webs live across it (named locals, reference locals, single-use returning inlines add none), so a
   coalesce difference also shows up as a simplify-order difference in `fit.py`.

Per row: (a) 10-15 min triage: diff, `sched.py` coalesce list, decide whether any copy differs. If
none does and the row's park reason is not register/order, note "rule n/a" and move on. (b) If one
does, apply the fix and rescore; then go on with the usual levers for up to ~60 min if the score
moved. A row that closes lands at once (landing steps in matching-agents.md).

Write every confirmed instance (row, copy, fix, score change) in `scratch/loop6/TRICKS.md` so the
other lanes can spot the same shape.

## Lanes (parked rows, in this order)

| NAME | Lane | Rows |
| --- | --- | --- |
| cA | register, smaller first | 5, 9, 6, 15, 18, 19, 20, 21, 22, 23, 26, 27, 28, 29 |
| cB | big register + order | 30, 31, 32, 37, 38, 39, 40, 41, 43, 44, 45, 46 |
| cC | near | 48, 49, 50, 51, 52, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66 |
| cD | structural | 68 + 81 (land together), 69, 71, 73, 74, 75, 76, 77, 79, 80, 82, 84, 85, 87, 86 |

Decision rows (33, 47, 67, 88-90), multiplayer (91-94) and not_code rows are no one's lane.
A lane that runs dry stops; the coordinator decides what it does next.

## Stop conditions

As matching-agents.md (about 3 hours, 6 landings, or an hour with no landing and no improved
draft). Your final message lists: landings (hash, bytes), per-row verdict (rule applies / n.a.,
score before -> after), best WIP paths, parks, new rules, policy questions.
