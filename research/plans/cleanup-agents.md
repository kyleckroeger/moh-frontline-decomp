# Agents for the cleanup plan: brief and protocol (2026-12-14)

Launched with: "Read research/plans/cleanup-agents.md and follow it as agent NAME on lane LANE."
Plan: research/plans/cleanup.md. All code is already exact, so nothing here is worth a regression.

## Read first

1. This file and research/plans/cleanup.md.
2. research/notes/parallel-protocol.md, the two "Current" paragraphs at the top only (the rest is retired).
3. docs/Remaining.md: accepted and declined source forms.
4. research/notes/unowned-data.md ("Method for a whole-file unit" and the player.cpp run), research/notes/vtable-order.md,
   the merge and inline-budget parts of research/notes/matching-rules.md, and `labels.py`'s docstring.
5. Grep your file's name in research/notes, research/log and docs before starting it: many merges were tried, and the reason they
   stopped may be gone now that every function is matched.

## Step 1: one unit per original file

**Done** means one source file and one manifest for the original file, owning its functions and as much of its .data, .rodata, .sdata,
.sdata2, .bss, .sbss, vtables and RTTI as reproduces, with the fragments and their manifests deleted. Work a file in this order:

1. Join the fragments in scratch. Find the file's compile mode first (inline mode, RTTI, budget, source order): labels.py on the original's
   `@N` gaps, the order of weak copies, the neighbours' flags. Fragments with different flags mean at least one was a stand-in.
2. Replace the fragments' private views with the shared headers or one definition in the file. Keep the better evidenced name and type.
3. Compare every function with the image, then the data sections, then the order of weak copies.
4. If one function resists, doubt the source first: a wrong type, count, size or signature, an invented local, a helper that was a
   separate function. A fragment's form may have been right only on its own.
5. If the whole file won't go, merge the longest runs that do, and write the blocker and what was tried in
   research/notes/merge-NAME.md. Fewer pieces is a good result. Stop after about 90 minutes without progress on one file.

Forms: the lists in docs/Remaining.md apply. No new device, guessed dead code, dont_inline or invented function just to make a merge work:
write it up as a question. Removing a device that the merge makes unnecessary is welcome; say so in the log line. Never weaken a check,
a test or the verifier, never mask bytes, and never add to `non_code`. No function may leave the exact set, not even for one commit.
Comments say what the code does and what is inferred; drop text about how it was matched when you merge, unless it explains an odd form.

## Lanes (smallest first; in this order unless one blocks)

| Agent | Files |
| --- | --- |
| cA | toilet, explosion, quaternion, dmcluster, dmmorph, animmorph, dmesh, capsule, matrix, anim_callback, cdbgeom, cdbobject, box |
| cB | spktplay, sfrsf, swvideodisplaylist, hwvideodisplaylist, input, debug_prof, decal, stream, publisher, font, Gecko_ExceptionPPC, smixer, path, then the units with no original file name |
| cC | staticobjfactory, proxtrig, PathNodeList, CoverPoint, player_weapon_object, Soldier_object, AISplinePath, static_obj, AIObject, AIFilter |
| cD | objcreate, particlesystem, UserInterface, scene, compartment, ShellMenu, bsbifunc |

## Working together in one checkout

- Work in `scratch/cleanup/NAME/` with `SCRATCH_WORK=scratch/cleanup/NAME` exported. Keep notes.md there current; it is the handoff.
- Outside the lock, write nothing in src/, config/, include/, docs/, tools/, tests/, progress/, research/ or build/, and don't run
  port_unit.py, one_unit.py, reconstruct.py or land.sh there. Compile in scratch with research/tools/fast.py and the tools built on it.
- Lock: `sh research/tools/landlock.sh acquire NAME`, always chained with `&&`, and always released, also after a failure (revert your own
  files first). Prepare everything before acquiring; hold it for one landing; wait a minute before taking it again.
- Landing: port_unit/addunit, `python3 research/tools/one_unit.py ID` for every unit touched (read its text: it exits 0 on FAIL),
  `header_change.py` for every shared header touched, then land.sh with `--log` and your paths, deletions included. Set LAND_TRAILERS to the
  two attribution lines of your session's instructions. One original file per commit. Subject: `[cleanup NAME] FILE.cpp: N units -> M`.
- In the same commit: docs/Game.md rows (or Runtime.md/Dolphin.md for libraries), tests and notes that name a removed unit, and the file's
  row in research/notes/merge-candidates.md if it has one. Tests that used a removed fragment get an equivalent case, not a deletion.
- Never push, amend, rebase, reset, stash or touch another agent's files. The coordinator pushes.
- Memory: 10 GB shared by all. New scripts run under `(ulimit -v 3000000; timeout 900 ...)`; at most 2 parallel compiles each; check
  `free -m` before anything heavy; any build uses `-j2`, and never more than `ninja -j4` in total. Kill only processes you started, by PID.
- Don't start further agents.

Finish when the lane is done, or when your context is getting long (about 4 hours): release the lock, leave no stray files, and report
landings (commit, units before and after, data bytes gained, devices removed), files left with their blockers, and questions.

## Run 2 (2026-12-16): the last split files, data, shared types, names

The rules above ("Read first", "Working together in one checkout", forms, the lock, memory) apply; the step 1 lane table is done.
Work in scratch/cleanup/NAME/. A lane never edits another lane's source files: ask through your report instead. Headers are shared, so
re-read a header after taking the lock and run header_change.py on the version you land.

| Agent | Work |
| --- | --- |
| dA | compartment.cpp (16 units), then matrix.cpp (3), AIObject.cpp (2). Read the merge-*.md / compartment-merge.md note first and don't repeat what it tried; doubt the source (types, signatures, inline keywords, who calls whom) before the compiler. Owns these three files, also for types and names |
| dB | Data still from the original in every other file (`research/tools/unowned_data.py --list KIND`), by the methods in unowned-data.md. Then each accepted form in docs/Remaining.md that only steers the compiler: one recheck each now that files are whole, starting with DMClusterSkelTraverseHeirarchy's guessed line. Form rechecks in src/ea and the types dD moves wait for those lanes |
| dC | src/ea and the libraries: one shared header per type defined in several sources (SNDGSVIEW 15, SNDVOICEVIEW 12, RCMP_SYSTEM 10, UNPACKINITPARAMS 8, MEMBLOCK, MEMCLASS, SNDPLAYOPTS 7, ...), then placeholder member names there (snddrv.c, ssysinit.c, stagpat.c, spktplay.c first) |
| dD | src/game: the same (CAIObject 12, ConfigView 9, ExtentNodeView 6, the UIS and BS types, ...), private definitions that shadow a class already in include/game, then placeholder names (propdat.cpp, bsmachin.cpp, bsbifunc.cpp, AIFilter.cpp first) |

**Types.** One definition per type, in a header where every user stays exact. Where two views disagree, find out which is right from
sizes, offsets and symbols, and say what decided it. Use the original's name when a symbol or a sibling file proves one; a `...View` name
stays if nothing does. A user that isn't exact on the shared form keeps its own, with the reason in research/notes/shared-headers.md.

**Names.** Only from evidence: symbols, strings, scripts, the code that uses the member, or the sibling Rising Sun project. A name
inferred from use is marked so in the header. A member without evidence keeps its placeholder: an honest blank is the final state.
Never invent one to lower the count. Renames change no code, but land them through the same checks.

**Reports** separate what was verified (one_unit/land.sh output) from what is inferred, and list what was tried and failed.
Log lines, commits and LAND_TRAILERS as before; dates are today's.

## Run 3 (2026-12-16): the final pass (step 4 of cleanup.md)

The lock, memory and landing rules above apply. Work in scratch/cleanup/NAME/. dD is still landing in src/game and include/game: leave those
two directories alone until the coordinator says it has finished.

| Agent | Work |
| --- | --- |
| eA | README.md and docs/: one current account each of what the project is, how to build and verify, the source's conventions (accepted and declined forms), and what is known to be inferred or missing. History that explains nothing about today's source goes to one short history page or is dropped; rulings stay, shortened, with their dates. Rulings and the port hand-off list in research/plans/port-first.md and port-handoff-2026-12-07.md that still hold move into docs/ |
| eB | research/, tools/ and tests: a proposal, not a removal. For every file or directory: keep, move (where) or remove, with one line of reason, in scratch/cleanup/eB/proposal.tsv plus a one-page summary. For each removal, name what cites it and which facts must be written elsewhere first, and write those facts down (that part may land). Then try the README's steps in a clean clone outside the checkout's build directory and report what a newcomer would hit |

**Nothing tracked is deleted from research/ or tools/ in this run.** The maintainer confirms the removal list first. Docs that eA merges into
another page may be removed in the commit that moves their content.

Check every claim you keep against the code, the manifests or a tool's output: several pages describe states that are long gone. Link
targets must exist. tools/sync_docs.py writes some figures and tests read some pages: grep for a page's name before renaming or
removing it, and leave generated blocks to their generator.
