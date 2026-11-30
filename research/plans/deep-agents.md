# Deep-dive agents (2026-11-30)

The maintainer's plan for this session (2026-11-30, unattended): go through every option of the
2026-11-29 report: (1) deep dives on the six biggest parked rows, (2) the addi-0 lead on
random/iSNDrandom, (3) a fresh look at the six `decision` rows, then (4) multiplayer, which the
maintainer unlocked FOR THIS SESSION ONLY, once 1-3 are done. Coordinator launches each agent with:

> Read research/plans/deep-agents.md and follow it as agent NAME on lane LANE.

**Everything in research/plans/matching-agents.md applies** (brief, claims, shared-checkout
protocol, memory rules, landing steps, stop conditions, never deciding policy), with these changes:

- Run directory `scratch/loop7/`: your directory `scratch/loop7/NAME/`, `scratch/loop7/CLAIMS.txt`,
  `scratch/loop7/TRICKS.md`. Also read `scratch/loop6/TRICKS.md`, `scratch/loop5/TRICKS.md`,
  `scratch/loop4/TRICKS.md`, and grep `scratch/loop{4,5,6}/*/notes.md` for your functions: every
  row has earlier attempts and a best draft there. Start from the best-scoring draft, and don't
  repeat what is recorded as tried.
- Commit log lines use `[match NAME]`.
- Read `research/notes/matching-rules.md` in full and `research/tools/alloc/README.md`. The exact
  allocator / scheduler / simplify tools (sched.py, ssim.py, post.py, sim2.py, fit.py, fitF*.py,
  simadd.py, regfit.py, rt.py, nmap.py) are the lever: find WHAT the original's numbering or
  ordering must be first, then search for a source form that gives it.
- Lever list to try on every row (2026-11-29 rules): copy coalescing (temps vs named locals),
  degree at visit vs K, inline-local numbering above `@` temps, reverse declaration order of user
  locals, promoted struct-field wrappers (`struct { T* p; } r;`, accepted), returning inlines for a
  fresh vreg, LICM hoist order, strength-reduction IV order and `(int)(i * 3)` casts (accepted),
  post-RA reschedule via a dead instruction, compiler_version 1.3 when the original has
  `addi rX,rY,0`.
- Time box: the big rows get up to ~2.5 hours each when the score keeps moving; park after a full
  hour with no improvement.

## Lanes (phase A)

| NAME | Lane | Rows (queue `n`) |
| --- | --- | --- |
| dA | big register | 20 BIFunc_GetObjInfo (6,224), then 19 CSoldierObject::UpdateAnimation (3,828) |
| dB | particles | 86 CParticleSystem::RenderSystem (4,532; lead: split into inlines; Ghidra drops the GX FIFO writes, read the disassembly), then 27 UpdateBoundingBox (2,948) |
| dC | collision + BS | 32 CCDBVolBox::TestCollision(CTriangle) (3,856; lead: the IR dead-code pass), then 85 BSFileReadClass (3,768, best 209) |
| dD | addi-0 + decision rows | 62/63 random / iSNDrandom (find a shape that makes the zero a backend IV start: strength-reduced loops, pointer IVs; try GC 1.3), then the decision rows 33, 67, 88, 89, 90, 47 (below) |

### Decision rows (dD)

Declined forms stay declined (docs/Remaining.md "Declined"): never land one. For each of 33
FlagAsOccupied, 67 DrawTextCentered, 88 TLT_LoadLevelContentsFile, 89 BIFunc_PlayerScreenFlash,
90 DoTargetCheck: spend up to ~45 min looking for an ACCEPTABLE form that gives the same code
(the 11-29 levers did not exist when they were parked). Land it if found. If not, write in your
notes a short case for the maintainer: what the declined form is, why nothing else works, bytes
gained. Row 47 GenerateTestSplinePath (2,944, draft unfinished) is now allowed: finish the draft
(logic first, check_draft.py), then match it.

When a lane runs dry, its agent stops; the coordinator gives the next-largest parked rows
(`sort -t$'\t' -k4 -rn` on `parked` rows of matching_queue.tsv) to a fresh agent.

## Phase B: multiplayer (this session only)

Starts when phase A lanes are done. Rows 91 InitMultiplayer (form accepted D2, needs the
player.cpp merge), 92 DrawFragCount, 93 BIFunc_MPAddPlayerHealth, 94 BIFunc_UpdateFragCount.
Drafts first where missing (logic, check_draft.py), then matching and landing as usual. Lanes are
set by the coordinator when phase B starts:

| NAME | Lane | Rows |
| --- | --- | --- |
| mA | player.cpp | 91 InitMultiplayer: its accepted form reaches strings at +0x274 from player.cpp's shared `.rodata` base, so it lands only through a player.cpp whole-file merge (docs/Remaining.md). Plan the merge from the file map, keep every merged function exact, VERIFIED before landing. |
| mB | MP built-ins + UI | 94 BIFunc_UpdateFragCount, 93 BIFunc_MPAddPlayerHealth (research/drafts/bsbifunc_multiplayer.cpp), 92 UserInterface::DrawFragCount (research/drafts/DrawFragCount.800bd864.cpp) |

## Stop conditions

As matching-agents.md (about 3 hours, 6 landings, or an hour with no landing and no improved
draft). Final message lists: landings (hash, bytes), per-row score before -> after, best WIP
paths, parks, new rules, policy questions for the maintainer.

## State

- 2026-11-30: phase A started at 94.07%. Landed: FlagAsOccupied 6de8ed03, GetObjInfo d3d800ae, toilet.cpp merge
  (TLT_LoadLevelContentsFile) 57437ef4 -> 94.61%+. Drafts improved: RenderSystem 854 -> 543 (841228a1), BSFileReadClass
  209 -> 187, UpdateAnimation 16 -> 13, random/iSNDrandom 80 -> 24 (GC 1.3 + no-op pair, a question). Rows 6, 18, 27,
  30, 32, 45, 67, 89, 90 no gain. Phase B started while dA2 (UpdateAnimation) and dE2 (CVector3 copy + row 47) run.
- 2026-11-30 RUN END: deep-dive run (research/plans/deep-agents.md, 13 agents, run state scratch/loop7/): 94.07% ->
  95.44% (1,350,096). Landed 7 functions, 19,504 B: GetObjInfo 6,224 (d3d800ae), UpdateFragCount 3,936 +
  MPAddPlayerHealth 1,032 (e25c5a9d, multiplayer, unlocked this session only), UpdateAnimation 3,828 (06b39691),
  GenerateTestSplinePath 2,944 (ed9d6c30), TLT_LoadLevelContentsFile 1,060 via the toilet.cpp whole-file merge (57437ef4),
  FlagAsOccupied 480 (6de8ed03). Shared CVector3 operator= now the original whole-union copy (8cbfddd1, image identical).
  Drafts improved: RenderSystem 854 -> 543 (841228a1, pre-RA 100-pcode block split rule), BSFileReadClass 209 -> 187,
  random/iSNDrandom 80 -> 24 (GC 1.3 + no-op pair). No gain: rows 6, 18, 27, 30, 31, 32, 45, 67, 89, 90, 92; 91 blocked.
  Maintainer questions: research/plans/deep-agents.md "Questions".

## Questions for the maintainer (2026-11-30 run) - ANSWERED 2026-11-30: "go with your suggestions", see docs/Remaining.md

1. random/iSNDrandom: accept the no-op pair `sum = a + 1; sum -= 1;` (reproduces the original's `addi rX,rY,0`
   under GC 1.3)? Rows still 23/24 off either way.
2. toilet.cpp merge (landed 57437ef4) uses a linker-stripped gap function `TLT_GetLevelFileName` holding TLT_Init's own
   sprintf, to place "data/%d/%d_%d/%s"; confirm it is the accepted gap-function form (not the declined dead branch).
3. Assignment inside an expression into a named local the function reuses (landed: GetObjInfo `(targetOffset = ...)`,
   UpdateAnimation `(fx = front.x)`)? Revert d3d800ae / 06b39691 if declined.
4. UpdateAnimation's `UpCross` helper (Cross written out with a named `rx`) in place of the header's "original" Cross
   (landed 06b39691); and should its free `operator*(float, const CVector3&)` / `SetNegative` move to the header?
5. player.cpp (InitMultiplayer): is a `#pragma inline_max_size(n)` acceptable like dont_inline/auto_inline (best still
   140 off)? Does the `GelziabarStone : dwi::IVisitor<ISceneNode>` RTTI-name stub count as a stripped class attested
   by the original?
6. Still declined, cases unchanged: DrawTextCentered (second inline body), PlayerScreenFlash (by-value operator=),
   DoTargetCheck (identity Copy()). Re-rule any?
7. Minor: BSFileReadClass's final loop as an inline helper (interim draft form only).
