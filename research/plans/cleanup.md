# Cleanup to a final state (plan, 2026-12-14)

Every function is exact since e2d072de. The maintainer's goal now: correct the file layout, the data and the guesses, then make a
final pass over the whole repository, after which it should change little. Figures below were measured on 2026-12-14.

**Accepted by the maintainer, 2026-12-14: work this plan until it is completed, with several agents at once wherever a step allows.**
Agent rules and lanes: research/plans/cleanup-agents.md. Progress: the "Status" section at the end of this file.

**The gate for every step:** complete image identical, 100% of the code still exact, tests OK. A cleanup that loses a byte is reverted,
not excused. Bytes first, readability second, and no new guess to make something look finished.

## 1. File layout (first, because most of 2 and 3 waits on it)

942 units come from 535 original files. 491 files are already one unit; **44 are split, into 451 pieces**. Largest: bsbifunc 68,
ShellMenu 39, scene 32, compartment 25, particlesystem 22, AIFilter 21, objcreate 16, AIObject and UserInterface 14.

- Start with the files in 2 to 6 pieces, then the large ones. player.cpp (30 -> 1) and toilet.cpp show the method; research/notes has both.
- Use research/tools/labels.py (compiler label gaps) to read each file's inline mode and source order before merging.
- A file that can't be one unit gets its pieces reduced as far as they go, with the blocker written down. Known: compartment.cpp
  (research/notes/compartment-merge.md). ShellMenu and bsbifunc need their string blocks placed (docs/Remaining.md, block-header form).
- Eighteen units of 3,696 bytes have no original file name on record; they keep this project's names.

## 2. Data

About 19 KB of initialised data is still taken from the original (unowned_data.py): .rodata 7,646 B, .data 5,702 B, .sdata2 5,253 B,
.sdata 313 B; plus 245 B of .bss/.sbss/.sbss2 without an owner. Most of it is compiler constants, vtables and strings that only a whole-file
unit can place, so it goes with step 1. The rest: evidence in research/notes/unowned-data.md, else marked "owner inferred".

## 3. Guesses

- 247 class or struct names are defined in more than one source file (923 definitions; CAIObject 46). Move each to one shared header where
  every user stays exact.
- About 4,100 uses of placeholder member names (`unknown1c`, `field_20`). Name a member only from evidence: symbols, strings, scripts, its
  use, or the sibling Rising Sun project. One without evidence keeps its placeholder: an honest blank is the final state for it.
- The accepted forms that only steer the compiler (docs/Remaining.md) are each rechecked once. The last day showed that some stand in for
  a wrong size, type or count. The guessed line in DMClusterSkelTraverseHeirarchy comes first.

## 4. Final pass over the repository

- Docs: one current account each of what the project is, how to build and verify, the source's conventions, and what is known to be
  inferred. Remaining.md, PortReadiness.md and Roadmap.md are mostly history now.
- research/: 1,079 of the repository's 4,061 files are research/archive. Proposal (the plan was accepted as a whole; confirm with the
  maintainer once more right before removing anything): tag the repository first, then
  remove the archive, the finished plans and the lane logs from main, and keep the notes, rules and tools that explain the source.
- tools/ and research/tools/: keep what builds, verifies or documents; remove one-off scripts. CI, licences and attribution reviewed.
- A clean clone must build and verify by the README alone. Then a last play test of the rebuilt image and a release tag.

## Status

- 2026-12-14: step 1 started, run 1, agents cA to cD. Start: 942 units, 44 split files in 451 pieces.
- 2026-12-14, run 1 ended (agents cA to cE): **942 -> 573 units; 43 named split files -> 4.** sbasync.c was joined from two units without a
  file name. Data still from the original: 8,401 B initialised (was about 19 KB: .data 3,866, .sdata2 3,013, .rodata 1,448, .sdata 16) and
  58 B of .sbss (was 245 B). Code stays at 1,414,400 / 1,414,400.

- 2026-12-16: publisher.cpp landed as one unit (569 units, 3 split files). It needed no header change any more.
- 2026-12-16, run 2 started: agents dA (compartment, matrix, AIObject), dB (the rest of the data, then the odd forms), dC (types and names in
  src/ea), dD (types and names in src/game). Lanes: cleanup-agents.md, "Run 2". Measured at the start by a top-level class/struct search in
  src/: 148 names defined in more than one source file (454 definitions); about 3,700 placeholder member names in src/ and include/.
  Data still from the original: .data 3,866, .sdata2 3,013, .rodata 1,340, .sdata 16, .sbss 58 B.

- 2026-12-16: dC finished (9 landings): no type in src/ea is defined twice (47 types, 172 definitions before); named placeholders there
  443 -> 74, the rest without evidence in Frontline or Rising Sun. compartment.cpp is one unit (dA).

- 2026-12-16: dA finished. Two split files are left, and no plan to try them again without a new idea: matrix.cpp (3 units: Rotate's float
  registers, merge-matrix.md) and AIObject.cpp (2: the compiler expands RemoveFromGlobalList in the destructor, merge-AIObject.md).
- 2026-12-16: dB's data lane done: 2,123 B of initialised data stay from the original, reasons per file in unowned-data.md (before ConfigGC).
- 2026-12-16: 2445beb3 verified in a clean clone (image identical, 194 tests OK) and pushed.

- 2026-12-16: dB finished: 2,033 B of initialised data stay from the original. Run 3 (step 4) started: eA docs, eB research/tools proposal.

- 2026-12-16: dD finished: 8 types in src/game still have more than one definition (109 before), 426 placeholder members there (775 before);
  reasons in shared-headers.md. The port's rename table: research/layout/port-renames-2026-12-16.tsv.
- 2026-12-16: eA finished: README and docs/ rewritten as current pages. eB's proposal for research/ and tools/ is ready: keep 231 files, move
  1, remove 1,312 (5.7 MB); scratch/cleanup/eB/proposal.tsv, summary.md, worktrees.tsv. eB also found that the build depended on the
  checkout's path length; fixed in c14d0d5c. 2a08c63c verified in two clean clones (195 tests OK) and pushed.

### Next

1. **Waits for the maintainer's yes:** the removal list, and separately the local worktrees and branches. Then, in eB's order: tag; take draft
   handling out of the tools; fix the citations; remove; the log and the plans last.
2. Source opening comments that still say "a fragment of" their file; research/README.md; line numbers in pc-hazards.md; the leftovers in
   research/data that units now define.
3. A last play test of the rebuilt image, then a release tag.

### Inventory for step 4 (2026-12-16, read-only survey)

- 3,297 tracked files; 1,079 of them are research/archive/loop3-scratch. Kept files that cite it and need a pointer to the tag (or the
  fact written out) before it goes: docs/PortReadiness.md, research/notes/loop-2026-11-13.md, loop3-tricks-2026-11-12.md,
  research/plans/structural-agents.md. The log keeps its citations.
- research/plans: 18 of 19 files are finished plans, queues or agent briefs. port-first.md and port-handoff-2026-12-07.md hold rulings and
  the port's hand-off list: move what is still true into docs/ first.
- research/tools: 96 files. Those that only served matching (most of alloc/, the hill climbers, block and draft tools) have no work left;
  what builds, verifies, documents or reads game formats stays. Decide file by file; a low reference count alone proves nothing.
- Local only: scratch/ is 15 GB, with 105 extra worktrees and about 30 branches. Check each for work that isn't on main before removing it.

### Questions

(q1)-(q4) were answered on 2026-12-16: docs/Remaining.md, "Rulings (maintainer, 2026-12-16". None is open.
