# History

A short account of how the project got here. Nothing on this page is needed to use or change the source.

The work log, the plans, the drafts of unfinished functions and the matching tools were removed on 2026-12-16, when the work they
served was done. The tag `pre-cleanup-2026-12-16` holds the tree as it was before, for example
`git show pre-cleanup-2026-12-16:research/log/autopilot.md`. What is still useful is in [`docs/`](Game.md) and [`research/`](../research/README.md).

| When | What |
| --- | --- |
| 2026-10 | Start. Tooling and verification rules adapted from the [Rising Sun decompilation](https://github.com/lifewillbeokay/moh-rising-sun). The original's symbols and relocation tables made an exact map of the image possible ([initial audit](initial-audit.md)) |
| 2026-11-13 | The Dolphin SDK, the C library, the C++ runtime and MetroTRK are complete |
| 2026-11 | Unfinished functions exist as drafts. An image with all drafts plays scripted routes like the original ([Emulator.md](Emulator.md)) |
| 2026-11-17 | The game links from source alone and boots |
| 2026-12-06 | Every loaded file format has its structures in shared headers; all 27 levels have a test route |
| 2026-12-14 | The last function, `DMClusterSkelTraverseHeirarchy`, is exact: 100% of the code |
| 2026-12-14 to 12-16 | Cleanup: 942 units become 554, nearly one per original file; private copies of types move into shared headers; placeholder names are replaced where there is evidence; `research/` shrinks from 1,482 files to what explains or checks the source |
| 2026-12-16 | Tag `v1.0`: all code exact, the cleanup done. A milestone, not an end: work can go on from here |

For most of that time, files were split into "fragments": several units per original file, each holding the functions
that already matched. Older notes and commit messages use that word, names such as `bsbifunc_coverleave`, and "row N" for
a function's place in the work queue.

Most of the work was done by AI agents (Claude Code) under the maintainer's direction. Each landing had to pass the same
check: the complete image identical, and the tests green.
