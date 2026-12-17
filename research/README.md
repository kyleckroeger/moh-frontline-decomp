# Research

Working notes and scripts behind the source. Nothing here is built or verified by the main build, and none of it earns progress credit.
The settled documentation is in [`docs/`](../docs/Game.md); for what is still inferred or missing, see [Remaining.md](../docs/Remaining.md).

To find what is known about a function, a type or a file, search for its name:

```sh
grep -rn "GetPeekLocation" docs research/notes src/game
```

## What is here

| Path | Contents |
| --- | --- |
| `notes/` | What was learned, by topic (below) |
| `tools/` | Scripts to check, inspect and run the build (below) |
| `data/` | Named data that no source file defines: one constant, `DEFAULT_FOV`. `tools/check_data.py` compares it with the original. Only the image built from source alone links it |
| `layout/vtables.tsv` | Each class's virtual table, slot by slot, from the original's relocations |
| `layout/classes.tsv`, `conflicts.tsv` | Each class's size and members as the files see them, and where two files disagree |
| `layout/port-renames-2026-12-16.tsv` | The names that the cleanup changed in `include/game/`, for a port that uses the old ones |
| `probes/` | Test code for a Dolphin run: scripted input, a fixed clock, levels to start in, and logging ([Emulator.md](../docs/Emulator.md)) |
| `movies/` | Input routes for those runs (`route_*.txt`), test hooks (`hooks_*.txt`) and a Dolphin movie |

## Notes

| Notes | Subject |
| --- | --- |
| [`shared-headers.md`](notes/shared-headers.md) | Evidence for each shared class header, and why some files keep their own version of a type |
| [`disc-formats.md`](notes/disc-formats.md), [`ptr32.md`](notes/ptr32.md) | The formats of loaded files: structures, stored offsets, byte order, 32-bit pointers |
| [`pc-hazards.md`](notes/pc-hazards.md) | Source that does something else in a 64-bit little-endian build |
| [`unowned-data.md`](notes/unowned-data.md) | Which file owns which data, and what still comes from the original |
| [`sdk-views.md`](notes/sdk-views.md) | Structures of the Dolphin SDK that game files declared for themselves |
| [`vtable-order.md`](notes/vtable-order.md), [`layout-conflicts.md`](notes/layout-conflicts.md) | Virtual function order and member layouts: which view is right, and how that was decided |
| [`real-names-map-2026-11-12.tsv`](notes/real-names-map-2026-11-12.tsv) | Invented names that the original's symbols replaced, with the evidence |
| [`merge-matrix.md`](notes/merge-matrix.md), [`merge-AIObject.md`](notes/merge-AIObject.md) | Why two original files are still split |
| [`merge-path.md`](notes/merge-path.md), [`compartment-merge.md`](notes/compartment-merge.md), [`buddy.md`](notes/buddy.md) | How the pieces of those files were joined |
| [`mwcc-allocator.md`](notes/mwcc-allocator.md) | How the compiler allocates registers and orders instructions |
| [`matching-rules.md`](notes/matching-rules.md), [`matching-tricks.md`](notes/matching-tricks.md), [`loop3-tricks-2026-11-12.md`](notes/loop3-tricks-2026-11-12.md), [`loop7-tricks-2026-11-30.md`](notes/loop7-tricks-2026-11-30.md) | What the compiler does with particular source forms. Look here before you rewrite a line that seems odd |
| [`cvector3-header-variants.md`](notes/cvector3-header-variants.md) | How `CVector3`'s declaration was settled |
| `*-rowNN.md` | One hard function each: which forms were tried, and why the accepted one is what it is |
| [`pure-link.md`](notes/pure-link.md) | How the image built from source alone came to run |
| [`checkout-path.md`](notes/checkout-path.md) | How the length of the checkout's path can change the compiler's output |

Most of them are working notes, kept as written:

- **They contain mistakes.** Later entries correct earlier ones, so read to the end.
- **The docs win.** [SourceForms.md](../docs/SourceForms.md) has the maintainer's rulings and the lettered decisions that notes cite.
- **They name things that are gone:** units that were merged since, drafts, tools, and files under the ignored `scratch/`. "Row N"
  is a function's place in the old work queue, and names such as "mAL" are the agents that did the work.

The work log, the plans, the drafts and the tools for matching were removed on 2026-12-16. They are in the tag `pre-cleanup-2026-12-16`:

```sh
git show pre-cleanup-2026-12-16:research/log/autopilot.md
git ls-tree -r --name-only pre-cleanup-2026-12-16 research/
```

## Tools

Run these from the repository root, after [`tools/setup.py` and `tools/audit.py`](../README.md). Each script's opening comment has its options.

| Script | Use |
| --- | --- |
| **Change the source** | |
| `one_unit.py UNIT` | Compile, link and verify one unit in seconds |
| `header_change.py HEADER` | After a change to a shared header, verify every unit that includes it, and renumber compiler labels in the manifests where only those moved |
| `fixweak.py`, `move_header.py` | Parts of that: weak copies and compiler labels in a unit's manifest |
| `fast.py`, `sbs.py`, `varmap.py` | Compare a function with the original: the number of differing lines, the two listings side by side, or which variable sits in which register |
| `dw.py`, `labels.py`, `poolvals.py`, `extab_records.py` | A unit's variables and registers, its compiler labels, its pool constants and its exception records |
| `addunit.py UNIT...` | Register a new manifest in `project.json` |
| `land.sh` | The full check, the generated files and the commit in one go ([Progress.md](../docs/Progress.md)) |
| **Check types and data** | |
| `layout_lint.py` | Do all files that declare a class agree on its layout? Writes `layout/classes.tsv` and `conflicts.tsv` |
| `vtables.py`, `vtable_order.py` | The original's virtual tables, and whether the class declarations follow them |
| `unowned_data.py` | Data that no source file defines |
| `check_data.py` | Compare `data/` with the original |
| `leguard.py`, `gen_axdsp.py` | Put the byte-swap guards around a file's conversions; write the DSP microcode file from the original |
| **Link from source alone** | |
| `source_link.py` | Resolve every name without the original: what is undefined or defined twice |
| `pure_link.py` | Link that image |
| `pure_data_check.py`, `pure_align_check.py` | Compare its data and its alignment with the original's |
| **Run it in Dolphin** ([Emulator.md](../docs/Emulator.md)) | |
| `dolphin_boot.py` | Prepare a disc, run an image, compare two runs, and find the function that causes a difference |
| `add_probes.py` | Put test code into the original image |
| `input_script.py`, `probe_hooks.py` | Build the scripted input from a text file, and add test hooks to it |
| `entry_trace.py`, `boot_probe.py`, `dolphin_direct.py`, `dolphin/gdbpeek.ps1` | Trace which functions run; see whether the boot reaches a function; start an ELF directly; read registers through Dolphin's debugger |
| **Read the game's files** | |
| `gcdisc.py` | List or extract the files of a disc image |
| `bs_disasm.py`, `bs_find.py` | Disassemble behaviour scripts; find which scripts use a built-in or a class |
| `uis_disasm.py` | Disassemble the shell's screen scripts ([ShellScripts.md](../docs/ShellScripts.md)) |

Output of the last three is game data: keep it out of commits. Run an untested script under `ulimit -v` and `timeout`, because one
that built a too large set once took the whole machine down.
