#!/bin/sh
# commit_paths.sh "SUBJECT" "BODY" "TRAILERS" PATH...: stage and commit exactly PATH... (the commit step of the
# agents' patch-landing scripts, scratch/port1/*/land.sh). Only paths that exist are `git add`ed: a patch that
# deletes or renames a file has had the deletion staged already (`git apply --3way` / `git rm`), and `git add` of a
# vanished path fails ("pathspec did not match"). `git commit -- PATH...` still takes the deletion, because commit
# pathspecs match HEAD's files too. Nothing outside PATH... is committed, even if it is staged.
set -e
subj=$1; body=$2; trail=$3; shift 3
[ $# -gt 0 ] || { echo "commit_paths.sh: no paths"; exit 2; }
for p in "$@"; do
  if [ -e "$p" ]; then git add -- "$p"; fi
done
git commit -q -m "$subj" ${body:+-m "$body"} ${trail:+-m "$trail"} -- "$@"
