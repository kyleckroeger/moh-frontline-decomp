#!/bin/sh
# land.sh SUBJECT BODY PATH...: run the full check on a change, regenerate the generated files, and commit.
#
# It runs, and stops at the first failure: tools/reconstruct.py (the complete image must be identical),
# progress_report.py --capture, port_manifest.py, sync_docs.py and the tests. Then it commits PATH... and the files it
# regenerated (progress/GMFE69.*.json, README.md, docs/Remaining.md, docs/Game.md), and nothing else. Name every file
# you changed, added, deleted or renamed (both names). BODY may be empty (""). It doesn't push.
#
# The build reads the whole working tree, so it refuses to start while src/, config/ or include/ hold changes that
# are not among the paths: the commit would not be what was verified. It also refuses if a generated document has
# changes by hand that are not among the paths. On failure nothing is committed and your edits stay as they are.
set -e
cd "$(dirname "$0")/../.."
[ $# -ge 3 ] || { echo "usage: land.sh SUBJECT BODY PATH..."; exit 2; }
subj=$1; body=$2; shift 2
DOCS="README.md docs/Remaining.md docs/Game.md"
GEN="progress/GMFE69.snapshot.json progress/GMFE69.port_manifest.json $DOCS"
own=$(printf '%s\n' "$@" | sort -u)
dirty() { [ -n "$(git status --porcelain -- "$1")" ]; }
named() { printf '%s\n' "$own" | grep -qxF -- "$1"; }
other=$(git -c core.quotePath=false status --porcelain -uall -- src config include |
  cut -c4- | sed 's/ -> /\n/' | sort -u | grep -vxF "$own" || true)
if [ -n "$other" ]; then
  echo "CHANGES IN src/ config/ include/ THAT YOU DID NOT NAME (the build would include them):"
  printf '  %s\n' $other
  exit 2
fi
for d in $DOCS; do
  if ! named "$d" && dirty "$d"; then echo "GENERATED DOCUMENT CHANGED BY HAND: $d; name it if the change belongs here"; exit 2; fi
done
for f in $own; do
  case "$f" in config/GMFE69/*.json)
    if [ -e "$f" ] && ! git ls-files --error-unmatch -- "$f" >/dev/null 2>&1; then
      grep -q "\"$(basename "$f")\"" config/GMFE69/project.json || { echo "UNREGISTERED $f (run research/tools/addunit.py)"; exit 1; }
    fi;;
  esac
done
python3 tools/reconstruct.py | tail -1 | grep -q 'Complete image identical' || { echo RECONSTRUCT FAILED; exit 1; }
out=$(python3 tools/progress_report.py --capture 2>&1) || { echo "$out" | tail -3; echo PROGRESS CAPTURE FAILED; exit 1; }
echo "$out" | tail -1
python3 tools/port_manifest.py >/dev/null || { echo PORT MANIFEST FAILED; exit 1; }
python3 tools/sync_docs.py || { echo DOC SYNC FAILED; exit 1; }
t=$(python3 -m unittest discover -s tests 2>&1 | tail -1); echo "TESTS: $t"; echo "$t" | grep -q OK || { echo TESTS FAILED; exit 1; }
gen=$(for g in $GEN; do if dirty "$g"; then echo "$g"; fi; done)
paths=$(printf '%s\n' $own $gen | sort -u)
echo "COMMITTING: $(echo $paths)"
sh research/tools/commit_paths.sh "$subj" "$body" "" $paths
git log --oneline -1
