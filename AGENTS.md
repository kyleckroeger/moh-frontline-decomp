# Agent instructions

Read README.md and CONTRIBUTING.md before changing this project. AI-assisted contributions are allowed.

Keep the original game and generated research under ignored directories. Do not alter the supplied disc image. Verify the pinned target before analysis or building.

Report original-image baseline success, individual function matches, complete source-build results and runtime tests separately. Do not count original bytes as reconstructed source.

Preserve symbol evidence and unknowns. Do not invent types, original names or source boundaries to get a match. Keep experiments in scratch/.

Run checks appropriate to the change. The original-image baseline command is `python3 tools/baseline.py`; the source build is `python3 tools/reconstruct.py`. Validation tests are `python3 -m unittest discover -s tests -v`. Read `docs/initial-audit.md` before changing splitting, file-map or baseline tooling: dtk's own per-file ranges are wrong for this target, and `tools/file_map.py` must keep its strong rules exact against verified units. Read `docs/Manifests.md` before changing a manifest, and `docs/Dolphin.md` before changing SDK units. This target is compiled with Metrowerks CodeWarrior; unit manifests default to the `GC` compiler family. A working compiler profile is not proof of the original compiler release. Every function is matched and the cleanup is done; `docs/Remaining.md` lists the open items. A change must keep the image identical. PC-only work (port hooks, platform code) goes in the separate `moh-frontline-pc` repository, not here.

Progress counts verified matching source-built function bytes against the 1,414,400 code bytes of the original's executable sections (`.init` and `.text`: 1,414,572 bytes, less the 172 that `project.json` lists as `non_code`, linker tables and padding). Never add code to that list. Preserve the separate reconstructed-game and restored-library categories, upstream attribution and licenses. Never count original context, linker tables, data bytes, discarded functions or overlapping ranges toward code progress.

Check the repository-local commit identity before committing; never inherit a personal identity without authorization. Preserve contributors' pseudonymity and upstream attribution. Follow docs/Progress.md when changing source, headers, configuration or tools: regenerate the public snapshot only after complete local verification. CI validates a snapshot and must not be described as rebuilding the game.

Before changing source, read docs/SourceForms.md (which source forms are accepted or declined, and the maintainer's rulings) and docs/Remaining.md (what is inferred or missing).

Keep everything current in the same commit as the work, never in a later batch. After `progress_report.py --capture`, run `python3 tools/port_manifest.py` and `python3 tools/sync_docs.py` (figures and unit index). Record new decisions, blockers, methods and tooling in the relevant doc by hand at the same time, and findings and attempts in research/notes/ (see research/README.md). Knowledge belongs in the repository, not only in agent memory or the ignored scratch/ folder; search research/notes/ before rewriting a function. The old work log, plans and drafts are in the tag `pre-cleanup-2026-12-16`. CI fails if the generated parts are stale.
