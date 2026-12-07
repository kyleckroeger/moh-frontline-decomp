# Draft notes

Notes about a draft in `research/drafts/` (what was tried, why a line is spelled a certain way, open questions) go
here, one file per draft: `<draft file name without .cpp/.c>.md`, e.g. `DoTargetCheck.8001e59c.md` for
`research/drafts/DoTargetCheck.8001e59c.cpp` (decision (cs), 2026-12-07).

Why not in the draft: `check_draft.py --prove` marks a draft proven with the start of the draft file's SHA-1
(`route@1a2b3c4d` in `status.tsv`), and `--all` drops the mark once the file changes. A comment edit in the draft
would throw away a Dolphin proof run; a note here doesn't.

- `check_draft.py <name>` prints the note's path after the detail report (`check_draft.note_path`).
- `tests/test_draft_notes.py` checks that every note here belongs to a draft listed in `research/drafts/index.tsv`;
  rename or remove the note when its draft is renamed, linked or dropped.
- Comments already inside drafts stay where they are; don't move them (moving them would change the hash too).
- The draft globs (`research/drafts/*.c*`, `**/*.c*`) don't match `.md`, so notes never reach a build or a check.
