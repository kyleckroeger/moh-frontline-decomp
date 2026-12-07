#!/bin/sh
# land.sh --agent NAME [--patch FILE] [--log LINE] SUBJECT BODY [PATH...]: verify and commit one landing.
#
# Commits only (a) the caller's own paths: PATH... plus every path FILE's diff names (old and new side of a rename),
# plus research/log/autopilot.md with --log; and (b) the files the landing itself regenerates: progress/GMFE69.*.json
# (progress_report --capture, port_manifest) and README.md, docs/Roadmap.md, docs/Remaining.md, docs/Game.md
# (sync_docs). Other agents' modified, staged or untracked files in the shared checkout are never committed
# (decision (cr); research/notes/parallel-protocol.md). Checks: the lock is held by NAME; FILE applies to paths
# nobody else has edited; src/, config/ and include/ hold no modified, staged or untracked files outside the
# caller's paths (decision (cw)); untracked unit manifests among the paths are registered in project.json; a regenerated
# document that someone else left modified stops the landing; full reconstruct identical; progress capture;
# port_manifest; sync_docs; unit tests. Commit trailers: $LAND_TRAILERS (default: the Co-Authored-By line).
# The lock directory is $LANDLOCK (default scratch/loop3/LANDLOCK). On failure nothing is committed; the caller
# reverts what it applied.
set -e
cd "$(dirname "$0")/../.."
usage() { echo "usage: land.sh --agent NAME [--patch FILE] [--log LINE] SUBJECT BODY [PATH...]"; exit 2; }
agent=; patch=; logline=
while [ $# -gt 0 ]; do
  case "$1" in
    --agent) agent=$2; shift 2;;
    --patch) patch=$2; shift 2;;
    --log) logline=$2; shift 2;;
    --*) usage;;
    *) break;;
  esac
done
[ $# -ge 2 ] && [ -n "$agent" ] || usage
subj=$1; body=$2; shift 2
lock=${LANDLOCK:-scratch/loop3/LANDLOCK}
[ "$(cut -d' ' -f1 "$lock/owner" 2>/dev/null)" = "$agent" ] || { echo "LOCK NOT HELD by $agent ($lock)"; exit 2; }
LOG=research/log/autopilot.md
DOCS="README.md docs/Roadmap.md docs/Remaining.md docs/Game.md"
GEN="progress/GMFE69.snapshot.json progress/GMFE69.port_manifest.json $DOCS"
own=$(printf '%s\n' "$@")
dirty() { [ -n "$(git status --porcelain -- "$1")" ]; }
pp=
if [ -n "$patch" ]; then
  pp=$(grep '^diff --git ' "$patch" | awk '{print substr($3,3); print substr($4,3)}' | sort -u)
  [ -n "$pp" ] || { echo "PATCH NAMES NO FILES: $patch"; exit 2; }
fi
# Decision (cw): the reconstruct builds the whole working tree, so nobody else may have edits in the build inputs.
# Modified, staged or untracked files under src/, config/ or include/ must all be the caller's paths (git-ignored
# build output does not show up in git status).
foreign=$(git -c core.quotePath=false status --porcelain -uall -- src config include |
  cut -c4- | sed 's/ -> /\n/' | sort -u | grep -vxF "$(printf '%s\n' $own $pp)" || true)
if [ -n "$foreign" ]; then
  echo "OTHER EDITS IN src/ config/ include/ (not among your paths; the reconstruct would count them):"
  printf '  %s\n' $foreign
  echo "Nothing applied. Wait until they are landed or reverted, or ask the coordinator."
  exit 2
fi
if [ -n "$patch" ]; then
  for p in $pp; do
    if dirty "$p"; then echo "PATCH PATH ALREADY MODIFIED (someone else's edit?): $p"; exit 2; fi
  done
  git apply --3way "$patch"
  own=$(printf '%s\n' $own $pp)
fi
if [ -n "$logline" ]; then
  if dirty $LOG; then echo "$LOG ALREADY MODIFIED (someone else's edit?)"; exit 2; fi
  echo "$logline" >> $LOG
  own=$(printf '%s\n' $own $LOG)
fi
own=$(printf '%s\n' $own | sort -u)
[ -n "$own" ] || { echo "NO PATHS: name your paths (or --patch / --log); land.sh never stages the whole tree"; exit 2; }
for f in $own; do
  case "$f" in config/GMFE69/*.json)
    if [ -e "$f" ] && ! git ls-files --error-unmatch -- "$f" >/dev/null 2>&1; then
      grep -q "\"$(basename "$f")\"" config/GMFE69/project.json || { echo "UNREGISTERED $f (run research/tools/addunit.py)"; exit 1; }
    fi;;
  esac
done
for d in $DOCS; do
  if printf '%s\n' $own | grep -qxF "$d"; then continue; fi
  if dirty "$d"; then echo "GENERATED DOC ALREADY MODIFIED (someone else's edit?): $d; name it as your path if it is yours"; exit 2; fi
done
python3 tools/reconstruct.py | tail -1 | grep -q 'Complete image identical' || { echo RECONSTRUCT FAILED; exit 1; }
out=$(python3 tools/progress_report.py --capture 2>&1) || { echo "$out" | tail -3; echo "PROGRESS CAPTURE FAILED (re-run reconstruct, then land again)"; exit 1; }
echo "$out" | tail -1
python3 tools/port_manifest.py >/dev/null || { echo PORT MANIFEST FAILED; exit 1; }
python3 tools/sync_docs.py || { echo DOC SYNC FAILED; exit 1; }
t=$(python3 -m unittest discover -s tests 2>&1 | tail -1); echo "TESTS: $t"; echo "$t" | grep -q OK || { echo TESTS FAILED; exit 1; }
gen=$(for g in $GEN; do if dirty "$g"; then echo "$g"; fi; done)
paths=$(printf '%s\n' $own $gen | sort -u)
echo "COMMITTING: $(echo $paths)"
sh research/tools/commit_paths.sh "$subj" "$body" "${LAND_TRAILERS:-Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>}" $paths
git log --oneline -1
