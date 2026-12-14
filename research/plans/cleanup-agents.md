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
