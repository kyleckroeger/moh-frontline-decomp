#!/bin/sh
# commit_paths.sh "SUBJECT" "BODY" "TRAILERS" PATH...: stage and commit exactly PATH... (the commit step of land.sh).
# Only paths that exist are `git add`ed: `git add` of a path that was deleted or renamed with `git rm` or `git mv` fails
# ("pathspec did not match"). `git commit -- PATH...` still takes the deletion, because commit pathspecs match HEAD's
# files too. Nothing outside PATH... is committed, even if it is staged.
set -e
subj=$1; body=$2; trail=$3; shift 3
[ $# -gt 0 ] || { echo "commit_paths.sh: no paths"; exit 2; }
for p in "$@"; do
  if [ -e "$p" ]; then git add -- "$p"; fi
done
git commit -q -m "$subj" ${body:+-m "$body"} ${trail:+-m "$trail"} -- "$@"
