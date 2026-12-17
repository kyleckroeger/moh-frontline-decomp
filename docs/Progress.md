# Building, verifying and counting

Progress is measured by compiling every source file, linking it at the original's addresses and comparing the complete
image with the original, byte for byte. There is no partial credit and no mask. The tooling is adapted from
[moh-rising-sun](https://github.com/lifewillbeokay/moh-rising-sun).

| Command | What it proves |
| --- | --- |
| `python3 tools/baseline.py` | The tools can rebuild the original image from the original's own bytes. It earns no credit |
| `python3 tools/reconstruct.py` | The image with every source unit in place is identical to the original |
| `python3 -m unittest discover -s tests` | The tools' own rules, and that the snapshot and the generated documents are current |

A passing build says nothing about names, types or behaviour on another compiler; see [Remaining.md](Remaining.md).

## After a change

Run this after a change in `src/`, `include/`, `config/` or a tool the build loads, on a machine with the original:

```sh
python3 tools/reconstruct.py
python3 tools/progress_report.py --capture
python3 tools/port_manifest.py
python3 tools/sync_docs.py
python3 -m unittest discover -s tests -v
```

- `progress_report.py --capture` rechecks the rebuilt image and writes `progress/GMFE69.snapshot.json`: hashes of every
  source, header and configuration file, the verified units, and a map of the code. It holds no original bytes and no local paths.
- `port_manifest.py` writes the list of files the [PC port](PortReadiness.md) reads.
- `sync_docs.py` writes the figures and the unit index in `README.md` and `docs/`.

Commit all of it together with the change. `sh research/tools/land.sh "SUBJECT" "BODY" PATH...` does these
steps and commits the named files with the generated ones. Changes to documents only,
and to tools that verification does not load (`tools/inputs.py` decides), need no rebuild.

## What CI checks

CI has neither the game nor the compilers. It checks that the committed snapshot matches the committed files, runs the tests that need no
original, and exports an [objdiff report](https://github.com/encounter/objdiff/blob/0c48d711c7bd51f791b353d7d85ba948b277e2f2/objdiff-core/protos/report.proto)
(`build/progress/report.json`). Anyone can produce that report with `python3 tools/progress_report.py`.

So CI shows that someone verified these files, not that CI did. Fingerprints detect stale inputs; they don't detect a false claim.
Whoever reviews a snapshot change has to rebuild it.

## Extab padding patches

MWCC leaves two alignment bytes uninitialized in some exception-table actions:
the padding after the registers of a `new`/`new[]` cleanup (`DELETEPOINTERCOND`,
action byte `0x8b`) and after the unused byte of a `catch (...)` block
(`CATCHBLOCK_32`, `0x90`), each just before a 4-byte pointer. The original build
holds other leftover values there that no compiler version or source form
reproduces. Approved by the maintainer on 2026-10-27, `tools/project_build.py` patches
those two bytes, and nothing else, after compiling and before linking
(`tools/extab_patch.py`), for the functions listed in
`config/GMFE69/extab_patches.json`. Each entry names the unit, the function, the
offset of the field from the start of the function's extab record (found through
its `extabindex` entry), the action byte, our compiler's bytes and the original bytes. The build
fails unless the offset is the padding of such an action that the record's code
ranges reach and the bytes there are exactly the listed compiler output, so a
source change cannot be hidden by a patch. `compiled.o` and its hash stay the
unpatched compiler output, the report lists each unit's patches, and the patched
bytes are verified like every other byte; there are no masks.

| Unit | Function | Action | Offset | Compiled | Original |
| --- | --- | --- | --- | --- | --- |
| `AISplinePath` | `__ct__20CAISplinePathManagerFUl` | `0x8b` | `0x16` | `066c` | `2500` |
| `AIObject` | `AddChildrenToSearchNodeQueue__9CAIObjectFP11CSearchNodePC9CPathNodeR16CSearchNodeQueueR15CSearchNodeList` | `0x90` | `0x1a` | `ff7f` | `2500` |
| `weaponfactory` | `LoadWeaponObjects__14CWeaponFactoryFv` | `0x8b` | `0x16` | `066c` | `2500` |
| `AnimObjFactory` | `Init__18CAnimObjectFactoryFUlPc` | `0x8b` | `0x16` | `066c` | `2500` |
| `dmmorph` | `__sinit_dmmorph_cpp` | `0x8b` | `0x16` | `066c` | `2500` |
| `AIObject` | `ComputeAStarPath__9CAIObjectFP9CPathNodePC9CPathNodefR16CSearchNodeQueueR15CSearchNodeList` | `0x90` | `0x2a`, `0x3e` | `ff7f` | `2500` |
| `Gecko_ExceptionPPC` | `__unexpected` | `0x90` | `0x1a` | `ff7f` | `2500` |
| `staticobjfactory` | `Init__20CStaticObjectFactoryFv` | `0x8b` | `0x46`, `0x52`, `0x5e`, `0x6a`, `0x76`, `0x82`, `0x8e` | `066c` | `2500` |
| `AISplinePath` | `GenerateTestSplinePath__13CAISplinePathFRC20CAISplinePathManagerUlPC19_aifilter_simple_v3b` | `0x8b` | `0x16` | `066c` | `2500` |

## Zero-filled duplicates

Two objects in `compartment.cpp`'s data are linked as zeros, because the original's linker left zeros there
([Manifests.md](Manifests.md#duplicates)). The zeros are verified like every other byte.

## Counting rules

The total is 1,414,400 bytes: every allocated executable byte of `Moh2RelGC.elf` (1,414,572: `.init` 9,452 and `.text`
1,405,120) except 172 that are not code. Those are the linker's tables `_rom_copy_info` and `_bss_init_info` at the end of
`.init` (164 bytes) and two 4-byte runs of padding in `.text`, before `PS_IDCT_row` and `TRKAccessFile`. The maintainer chose to leave them out on
2026-12-14, and figures from before that day use 1,414,572. `project.json` lists them as `non_code`, and the build checks each
against the original. Don't add code to that list.

- Only verified source-built function bytes count, each once.
- Data, linker tables, dropped functions and original bytes earn nothing.
- Game code (`reconstructed_game`) and restored libraries (`restored_library`) are counted separately.
- Code under an assembly file's labels counts by the size of the compiled function ([Manifests.md](Manifests.md#assembly-labels)).

The snapshot's code map divides the whole executable into accepted source and other ranges with no gaps or overlaps. If
source is ever withdrawn, its functions appear there as unmatched, under the file the
[file map](initial-audit.md#per-file-splits) gives them.

Play tests are reported separately and never count ([Emulator.md](Emulator.md)).
