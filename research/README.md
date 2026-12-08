# Research

Everything the project has learned that isn't accepted source: working notes,
unfinished drafts and the scripts behind them. Nothing here is built or verified,
and none of it earns progress credit. For the current plan, start with
[Remaining.md](../docs/Remaining.md); for the settled method, [Game.md](../docs/Game.md).

New findings go here, or into the right doc, in the same commit as the work.

## Before you start on a function

Search the logs first. Most open functions have earlier attempts, and repeating
them is the most common way to waste time:

```sh
grep -n "GetPeekLocation" research/log/* research/notes/*
```

## What is here

| Path | Contents |
| --- | --- |
| `log/autopilot.md` | The main work log and decisions, oldest first. Append new entries at the end. |
| `log/lane-*.md` | Logs of the parallel agents, by lane of work (finished; the runs ended 2026-11-13) |
| `log/parallel-backlog.md` | The parallel agents' work queues, as they stood |
| `notes/matching-tricks.md` | Source forms that fixed specific compiler output. Try these on a near-miss. |
| `notes/game-code.md`, `notes/register-tools.md` | Compiler behaviour and register-allocation findings |
| `notes/autopilot-loop.md`, `notes/parallel-*.md`, `notes/parallel-agents.md` | How the agent runs were organised (finished, kept as a record) |
| `notes/pure-link.md` | The pure-source image (endgame W1): how `pure_link.py` links it, each problem found, where it stops |
| `notes/sdk-views.md`, `notes/shared-headers.md` | Game files' own SDK struct views, and the shared-header moves (endgame W2) |
| `notes/ptr32.md` | 32-bit pointer fields and byte order in loaded data, for the PC port (`include/game/GamePtr32.h`) |
| `notes/session-2026-11-16.md` | The 2026-11-16 session: link from 38 to 25 undefined names |
| `notes/buddy.md`, `notes/oom-guard.md`, `notes/runtime-libraries.md`, others | Topic notes |
| `plans/` | Live: `endgame.md` (the overall plan, 2026-11-16), `overnight-2026-11-17.md` (last run and the next session's decisions), `matching.md` with `matching_queue.tsv` and `matching_kinds.tsv` (the last 94 functions by kind of mismatch). Finished, kept as a record: `three-day-loop.md`, `loop-agents.md`, `loop_queue.tsv` |
| `drafts/` | The best draft of each open function, listed in `drafts/index.tsv` |
| `data/` | Original data tables written as source, each checked byte for byte by `research/tools/check_data.py` (PortReadiness step 2); `data/bss/` holds the zero-initialised globals |
| `layout/` | `layout_lint.py`'s output: `conflicts.tsv` (views that disagree), `classes.tsv` (per class: views, sizes, members all views agree on); the raw layouts go to `build/layout/views.json` |
| `notes/loop-2026-11-13.md` | Last loop day: results, rules found, decisions, where the unverified bytes are, next steps |
| `data_stopgap/` | Stopgap vtables for the pure-source link (`vtables.txt` lists them; `gen_vtable_stopgap.py` writes `vtables.cpp`) until their files merge |
| `probes/` | Test-image probes: `input_probe.cpp`, `clock_probe.cpp` and `arena_probe.cpp` (link both into every frame comparison; `docs/Dolphin.md`), the W1 probes (`morph63_probe.cpp`, `aram_upload_probe.cpp`, ...), and input scripts in `probes/scripts/` |
| `movies/` | Input routes in probe form (`route_*.txt`), hook files (`hooks_*.txt`) and a DTM movie |
| `archive/loop3-scratch/` | Agent notes, scripts and probes of the 2026-11-11..13 loop, copied out of the ignored `scratch/` |
| `tools/` | Working scripts, tested from the repository root |
| `tools/reference/` | Older scripts, kept for their method; logs and notes refer to them. They read local data that isn't in the repo, so they won't run as they are. |

## Reading the notes

These are working notes, kept as written:

- **They contain mistakes.** Later entries correct earlier ones, so read to the end.
- **"The user" means the project maintainer.** Dated decisions in the logs are
  summarised in [Remaining.md](../docs/Remaining.md), which wins if they differ.
- **Paths under `scratch/` are local.** That folder is ignored by git, so most of
  those files are not available. It holds bulk experiments; the best draft of each
  open function and the working scripts have been copied here.

## Drafts

`drafts/index.tsv` gives each draft's differing lines, size, address, function, the
manifest to take compiler settings from, and its path. The line counts were measured
when the drafts were collected. `drafts/status.tsv` holds the latest checker result for
each, and [Remaining.md](../docs/Remaining.md#partial-source-sweep) explains the sweep.
Notes about a draft go in `drafts/notes/<draft>.md`, not in the draft itself: editing a
draft changes its SHA-1 and voids its proof mark (see `drafts/notes/README.md`).

- **A low score isn't proof.** The scorer ignores small-data constants: three drafts
  that scored 0 had wrong floats. Only `one_unit.py` and `tools/reconstruct.py` prove
  a draft.
- **Some use declined forms.** `UpdateTargetPosition` and `InitMultiplayer` score 0
  only because of forms that were declined; see [Remaining.md](../docs/Remaining.md).
- **Types are inferred.** Class views in a draft are what that function needed, not
  recovered declarations.

## Working tools

Run these from the repository root, after `tools/setup.py` and `tools/audit.py`.

| Script | Use |
| --- | --- |
| `check_draft.py <name>...`, `--all`, `--widths` | Compare drafts with the original by content (calls, constants, strings, globals, offsets, and the size of each field access). `--all` rewrites `drafts/status.tsv`; `--widths` lists drafts that read or write some field at a different size. Use this first. |
| `score_draft.py [--regs] <name>...` | Differing lines of matching drafts against the original. By default the register numbers of relocated `lis`/`addi` lines are masked; `--regs` (or `SCORE_REGS=1` for `score.py`) counts them too (see `notes/score-regs-rescore.md`) |
| `sbs.py <manifest> <draft> <function> <start> <end>` | Side-by-side original and draft, marking register differences |
| `varmap.py` | Which variable sits in which register (uses `-sym on` debug output) |
| `one_unit.py <unit>` | Compile, link and verify one unit |
| `poolvals.py <unit>` | Print a unit's pool constants. Check these after `port_unit.py`. |
| `addunit.py <unit>...` | Register a unit in `project.json` |
| `land.sh "<subject>" [body]` | Full rebuild, snapshot, doc sync and tests, then commit |
| `block_files.py` | Per file, which open functions share a data block and can't land alone |
| `genh.py <output>` | Regenerate `src/game/ShellMenu_block.h` from the original's bytes |
| `bs_disasm.py <elf> <level.viv> <class>`, `--opcodes`, `--verify <viv>...` | Disassemble GameCube behaviour scripts (`.cbs`/`.sin`). Opcodes come from `BSInitMachine`'s code and built-in names from `BIFunc_` symbols. Its output is game data: don't commit it. |
| `dolphin_boot.py prepare/run/bisect/diff` | Boot a linked ELF in Dolphin from WSL, compare traces, and bisect crashing or diverging drafts (below) |
| `input_script.py <script.txt> <out.cpp>` | Build the input probe (`research/probes/input_probe.cpp`) from a text input script (`research/probes/scripts/`) |
| `unowned_data.py [--list KIND]` | Data symbols no accepted unit owns, by kind |
| `vtables.py [Class]`, `--json`, `--tsv` | Each class's virtual table from the original's relocations, word by word (parts, RTTI, offset, slots, pure-virtual zeros). `--tsv` writes `layout/vtables.tsv` with demangled targets |
| `vtable_order.py [--drafts]`, `--class NAME`, `--md` | Compare every class view's declared virtuals (text, bases and secondary parts followed) with `layout/vtables.tsv`: order, rename, placeholder, beyond, signature. Notes: `notes/vtable-order.md` |
| `layout_lint.py`, `--class NAME`, `--check FILE SETTINGS`, `--reuse` | Compare every file's view of each class (from `-sym on` debug output): members, vtable pointer, bases. Writes `layout/`. `--check` lints one new or edited draft against the stored views in seconds; run it before trusting a draft's class view. |
| `source_symbols.py [--jobs N]`, `--missing SECTION` | Which of the original's named symbols the units, drafts and `data/` would define in a pure-source link: defined, missing or duplicate, by section (PortReadiness 2.4's figure until that link exists). Writes `layout/source_symbols.tsv`. |
| `bss_decls.py [--force]`, `--dry-run` | Write `data/bss/`: a definition for each `.bss`/`.sbss` global no source defines, one file per original file, typed from existing extern declarations. Rerunnable; edit the output by hand afterwards. |
| `source_link.py [--jobs N]`, `--list KIND` | Resolve every unit, draft and data file with no original bytes, as a linker would: undefined, fragment-local, duplicate and small-data mismatches. Writes `layout/source_link.tsv` (PortReadiness 2.4). |
| `try_header.py CLASS [--only UNIT...]` | Move every unit with its own view of CLASS onto `include/game/CLASS.h` in a copy (field spellings rewritten), verify it like `one_unit.py`, and write `layout/header_moves/CLASS.tsv` (kept, lost, no_compile). Nothing in `src/` or `config/` changes. `TRY_HEADER_DIR`/`TRY_HEADER_WORK`/`TRY_HEADER_OUT` try an uncommitted header from a scratch directory. |
| `landlock.sh acquire\|release NAME`, `status` | Landing lock for parallel agents (scratch/loop3/LANDLOCK): only the holder builds, lands, edits research/ or pushes |
| `check_data.py [FILE]` | Compile the tables in `data/` and compare each with the original symbol: section, size, bytes and relocation targets. Tested (`tests/test_data_tables.py`). |
| `mismatch_kinds.py [OUT]` | Sort the unmatched drafts by kind of mismatch (register, order, near, structural, ...) by comparing instructions with registers blanked; feeds `plans/matching.md` |
| `pure_link.py [--probe FILE...] [--output ELF] [--probe-space N]` | Link the pure-source image with GNU ld: every unit, draft and data file, no original bytes, at a fresh layout (endgame W1; `notes/pure-link.md`) |
| `pure_data_check.py [ELF]` | Compare the pure image's initialised data with the original's, object by object, relocated words masked |
| `pure_align_check.py [ELF]` | List data objects the original has 32-byte aligned that the pure image doesn't (DMA lands 16 bytes early; the route 1_2 bug) |
| `rename_members.py CLASS [--apply] [--only UNIT...]` | One spelling per data member of CLASS: map each unit view's members to the header's by offset (DWARF), rename token by token, verify each unit with one_unit.py, revert failures (W2.3; `notes/shared-headers.md`) |
| `gen_vtable_stopgap.py` | Write `data_stopgap/vtables.cpp`: the vtables (and RTTI) still undefined in the pure-source link, slot by slot from the original's relocations |
| `entry_trace.py ELF OUT [--units-from PATTERN]` | Log the first entry of every game function in a `--probe-space` image, through EFB reads Dolphin logs |
| `boot_probe.py ELF OUT SYMBOL...` | Replace each symbol's first instruction with a logged BAT write, to see whether a direct boot reached it |
| `dolphin_direct.py ELF SECS WORKDIR` | Boot an ELF directly with `Dolphin.exe -e` and keep its log; used with `boot_probe.py` and `entry_trace.py` |
| `dolphin/gdbpeek.ps1` | Attach to Dolphin's GDB stub from the Windows side: run until a log line matches, then dump registers and the back chain; optional write watchpoint (`docs/Dolphin.md`) |
| `probe_hooks.py PROBE.cpp HOOKS.txt` | Add per-update test hooks (set position, call a built-in, log sound timing, ...) to an `input_script.py` probe |
| `move_header.py CLASS UNIT...` | Apply `try_header.py`'s moved source to each unit, listing weak duplicates and parking the data they bring (weak table, exception records) as stripped objects; keep the unit if `one_unit.py` verifies it, else revert |
| `try_dwi.py [--jobs 4] [--only UNIT...] [--out TSV]` | Move units with their own dwi container views onto `game/DwiContainers.h` and `game/DwiHashMap.h` in a copy, and verify as `try_header.py` does |
| `dedupe_protos.py FILE HEADER...` | Delete a file's own prototypes of functions the given SDK headers declare (`notes/sdk-views.md`); check each with `one_unit.py` |
| `gen_axdsp.py <out.c>` | Write `src/dolsdk2001/ax/DSPCode.c` (the data-only unit holding the AX DSP microcode) from the original ELF |
| `uis_disasm.py FILE.scr --events\|--dis\|--find` | Disassemble shell screen scripts (UI Studio `.scr`; `docs/ShellScripts.md`). Output is game data: don't commit it. |
| `bs_find.py LEVELDIR --calls NAME...\|--uses CLASS...` | Which level scripts call given built-ins, and where classes are placed. Output is game data. |
| `gcdisc.py DISC.iso -\|OUTDIR [GLOB]` | List or extract files of a GameCube disc through its FST (keep output outside the repo or under `scratch/`) |
| `fast.py`, `score.py`, `dw.py`, `extab_records.py` | Helpers: fast per-function diff count; the real-line scorer; DWARF dump of a unit's variables and registers; CodeWarrior extab record decoder |
| `addrval.py`, `brchk.py`, `fprclob.py` | Draft checks: address taken where the original reads a value (or the reverse); branch offsets that differ; f14-f19 kept across `CMatrix::Multiply` |
| `block_refs.py`, `blockgen.py` | Functions that reach a file's anonymous `...rodata.0`/`...data.0` block; items of ShellMenu's `.rodata` block |

Run untested scripts under `ulimit -v` and `timeout`: one bad script once took the
whole machine down (`notes/oom-guard.md`).

## Linked build

`research/tools/link_drafts.py` links every draft into `build/linked/Moh2RelGC_linked.elf` by patching
the original image, and writes the linked figure. Use `--exclude NAME` to leave functions out
when bisecting a crash. How it works and its known risks are in
[docs/Remaining.md](../docs/Remaining.md#two-progress-figures).

`research/tools/dolphin_boot.py` runs it. `prepare` copies the player's ISO into a
Windows-side work directory and writes a logging Dolphin profile; `run` writes an ELF after
the last file on that disc, points the FST entry at it, boots it and prints one JSON line
(exception, SRR0, LR, logged stack, movies played); `bisect` restores patched functions to
their original first instruction, halving until it finds the draft behind a crash. A run
takes about a minute. The control image for a bisect is the linked image with every patch
restored, so its memory layout is the same as the linked build's.

```sh
python3 research/tools/dolphin_boot.py prepare --iso "<Frontline ISO>" --dolphin "<Dolphin.exe>" --work /mnt/c/.../mohf-dolphin
python3 research/tools/dolphin_boot.py run --work /mnt/c/.../mohf-dolphin build/linked/Moh2RelGC_linked.elf
```

Dolphin's movie playback shows thin vertical stripes in this setup for the original ELF too,
so they aren't a draft bug.

### Scripted play

`research/probes/input_probe.cpp` replaces the pad driver's per-frame update in a test
image: controller 1 follows a fixed script, and every few updates it prints a trace line
(player position, yaw, pitch, weapon and a hash of the player object) with `OSReport`.
Build one with `input_script.py`, link it with `link_drafts.py --probe FILE --output ELF`,
and run it with `dolphin_boot.py run`. The run's log is saved as `<work>/<tag>.log`.

For a fair comparison, the control is the drafted image with every draft patch restored
(`dolphin_boot.Linked(...).build(set())`): same memory layout, same probe, original code.
`dolphin_boot.py diff A.log B.log` finds the first differing trace line, and
`bisect --reference CONTROL.log` treats any difference as a failure.

`prepare` gives Dolphin 64 MB of MEM1. The drafts' code segment takes about 510 KB from the
game's heap, and with the usual 24 MB, Mission 1 runs out while loading and crashes in
`CScene::AddNode_now` on a null node. That's the test setup, not a draft bug.
`research/probes/scripts/m1_opening.txt` reaches Omaha's beach from boot; the player has
control from about update 8,300.
