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
