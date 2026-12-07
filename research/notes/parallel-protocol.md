# Parallel agent protocol (2026-10-23)

Retired workflow; scripts cited here may no longer exist.

Current (2026-12-07, tA3): the tools with fixed work directories honour `SCRATCH_WORK` (a directory relative to the
repository, default `scratch`). Set it to your own directory (`SCRATCH_WORK=scratch/loop11/NAME`) so parallel runs keep
apart: one_unit.py works in `$SCRATCH_WORK/one/<unit>` (fixweak.py, header_change.py and move_header.py read it there),
port_unit.py in `$SCRATCH_WORK/port/<id>`, try_header.py in `$SCRATCH_WORK/try` (TRY_HEADER_WORK still wins),
header_change.py in `$SCRATCH_WORK/hdrchg`. port_unit.py still writes `config/GMFE69/<id>.json`, so probe ids must be
per-agent too. The session's /tmp scratchpad is shared between agents: write probes under a per-agent subdirectory.

Current (2026-12-07, tA4, decision (cr)): land with the shared `research/tools/land.sh`, which commits only your own
paths and the files the landing regenerates, never `git add -A`:

    sh research/tools/landlock.sh acquire NAME
    LAND_TRAILERS="Co-Authored-By: ...
    Claude-Session: ..." sh research/tools/land.sh --agent NAME [--patch FILE] [--log "LOG LINE"] \
        "[loop11 NAME] subject" "body" [PATH...]
    sh research/tools/landlock.sh release NAME

Your paths are PATH... (files you edited in place, deletions included) plus every file FILE's diff names (land.sh
applies it with `git apply --3way`) plus research/log/autopilot.md when `--log` appends your line. land.sh adds the
regenerated progress/GMFE69.snapshot.json, progress/GMFE69.port_manifest.json, README.md, docs/Roadmap.md,
docs/Remaining.md and docs/Game.md, and commits through commit_paths.sh, so other agents' modified, staged or
untracked files stay out. It stops without committing if the lock is not held by NAME, if no paths are given, if
src/, config/ or include/ hold any modified, staged or untracked file that is not one of your paths (decision (cw):
the reconstruct builds the whole tree, so another agent's edit there would be counted in "image identical" without
being in your commit; this check runs before the patch or log line is applied, prints the offending paths, and you
wait until they are landed or reverted, or ask the coordinator; scratch/ and git-ignored build output don't count), if
the patch or the log touches a file someone else has modified, if one of the four regenerated documents is already
modified and not among your paths, or if an untracked unit manifest among your paths is not in project.json; then
it runs the full reconstruct (identical), progress capture, port_manifest, sync_docs and the unit tests. On failure
revert what you applied (`git checkout -- <your files>`, remove your new files) before releasing the lock.
Keep the main checkout's src/, config/ and include/ free of in-place edits outside the lock (work in your
worktree or scratch/), or every other agent's landing stops on them. tests/test_land.py covers the path rules. Notes about a
draft go in research/drafts/notes/ (decision (cs); research/drafts/notes/README.md).

Several agents share the main checkout <repo> at the same time. Follow these rules exactly.

## Workspace
- Your private dir is scratch/par/<NAME>/. Put ALL drafts, probes, permuter dirs and notes there.
  You may READ anything in scratch/ (older WIPs, tools); copy files into your dir before editing them.
- Outside the lock, NEVER write to config/, src/, include/, docs/, tools/, tests/, progress/, build/, or scratch/AUTOPILOT.md,
  and never run port_unit.py, reconstruct.py, one_unit.py, land.sh, ninja, or scratch/game/try.sh (it writes a fixed probe unit to config/).
- Matching outside the lock: scratch/fic/ss.py, scratch/coll/sbs.py, scratch/game/fast.py, scratch/perm/autoperm.py.
  These use temp dirs and are safe to run in parallel.
- Resources: 8 cores and 10 GB RAM are shared by 4 agents. Run the permuter with at most 2 jobs, and only one permuter at a time per agent.
  Run new or untested scripts as `(ulimit -v 2000000; timeout 600 python3 ...)`. Never `pkill -f`; use pgrep and kill <pid>.
  If a build is needed: ninja -j2.

## Landing (one agent at a time)
1. `sh scratch/par/lock.sh acquire <NAME>`. This waits for up to 15 minutes.
2. `git status --porcelain`: it must be clean apart from your own files. `git pull` is not needed: everyone shares one checkout.
   If someone else's stray files are there, release the lock and report it; do not touch their files.
3. Run port_unit, then poolvals/one_unit (read the output text: one_unit exits 0 even on FAIL), then scratch/land.sh "<subject>".
4. Append ONE log line for the landing to the Log at the end of scratch/AUTOPILOT.md (only the Log; leave the header to the coordinator).
5. `sh scratch/par/lock.sh release <NAME>`. ALWAYS release, even on failure; revert your partial config/src changes first
   (`git checkout -- <your files>`, and remove your untracked files).
Keep the lock as short as possible: finish matching before you acquire it.
Do NOT push. Do NOT amend or rebase. Only commit through land.sh.

## Reporting
Keep scratch/par/<NAME>/notes.md current: what you tried, best scores, draft paths, and new tricks.
When you stop, your final message must list landings (commit hashes), the best WIPs with their paths and scores, and any user-policy questions.
Never decide policy items (see "Waiting on the user" and the Decisions in AUTOPILOT.md); write them up as questions.
