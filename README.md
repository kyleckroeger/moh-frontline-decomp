# Medal of Honor: Frontline

A matching decompilation of **Medal of Honor: Frontline** for GameCube, targeting the USA release **GMFE69, revision 0**. The game-code target is the disc's `Moh2RelGC.elf`.

[![Verified progress snapshot](https://github.com/kyleckroeger/moh-frontline-decomp/actions/workflows/progress.yml/badge.svg)](https://github.com/kyleckroeger/moh-frontline-decomp/actions/workflows/progress.yml)

**All of the game's code is decompiled.** Every function in the executable is built from C or C++ source in this repository and is
identical, byte for byte, to the original. The source is also the base of a native PC port, which has its own repository,
[moh-frontline-pc](https://github.com/kyleckroeger/moh-frontline-pc).

You need your own copy of the game. This repository holds no game files.

## Status

<!-- sync_docs:status -->
**1,414,400 of 1,414,400 code bytes (100.00%)** are built from source and identical to the original in the complete-image comparison: 5,009 functions in 554 units. Every function is exact.

| Category | Code bytes | Functions | Units | Compilers |
| --- | ---: | ---: | ---: | --- |
| `reconstructed_game` (game code and EA libraries) | 1,177,980 | 4,019 | 380 | `GC/1.3`, `GC/1.3.2` |
| `restored_library` (Dolphin SDK, Metrowerks runtime and C library, MetroTRK) | 236,420 | 990 | 174 | `GC/1.2.5`, `GC/1.2.5n`, `GC/1.3`, `GC/1.3.2` |

The total leaves out 172 bytes of `.init` and `.text` that are not code: two tables the linker writes and alignment padding, listed in `config/GMFE69/project.json` and checked by the build.
<!-- /sync_docs:status -->

Identical code does not mean identical source. Function and global names come from the original's symbol table, but member
names, local names and many types are inferred, and a little data still comes from the original.
[Remaining.md](docs/Remaining.md) has the details.

## Where to read on

| You want to | Read |
| --- | --- |
| build it and check it | [Local setup](#local-setup), then [docs/Progress.md](docs/Progress.md) |
| find or change game code | [docs/Game.md](docs/Game.md): conventions, compiler settings and an index of every file |
| know which source forms are accepted | [docs/SourceForms.md](docs/SourceForms.md) |
| know what is inferred or missing | [docs/Remaining.md](docs/Remaining.md) |
| use the source in the PC port | [docs/PortReadiness.md](docs/PortReadiness.md), [docs/ShellScripts.md](docs/ShellScripts.md) |
| read the libraries | [docs/Dolphin.md](docs/Dolphin.md) (GameCube SDK), [docs/Runtime.md](docs/Runtime.md) (C and C++ runtime, debugger stubs) |
| understand the build | [docs/Manifests.md](docs/Manifests.md), [docs/initial-audit.md](docs/initial-audit.md) (the original executable) |
| test an image in an emulator | [docs/Emulator.md](docs/Emulator.md) |
| contribute | [CONTRIBUTING.md](CONTRIBUTING.md) |
| check licences and sources | [docs/Licensing.md](docs/Licensing.md) |
| learn how it got here | [docs/History.md](docs/History.md), [research/](research/README.md) |

| Folder | Contents |
| --- | --- |
| `src/game`, `src/ea` | The game and its engine; EA's shared libraries |
| `src/dolphin`, `src/dolsdk2001`, `src/tww`, `src/prime`, `src/msl` | Restored libraries |
| `include/` | Headers, shared game types in `include/game/` |
| `config/GMFE69/` | One manifest per source file: compiler settings and original addresses |
| `tools/`, `tests/` | The build, the verification and their tests |
| `progress/` | The verified snapshot and the list of files for the port |
| `research/` | Notes, logs and working scripts; nothing here is built |

## Target facts

- `Moh2RelGC.elf`: 2,866,920 bytes; SHA-1 `eb75ebc0073db35e75eba06742b151591d36c004`.
- 18,811 symbol entries, including 5,005 function entries and 557 source-file entries.
- **Relocations are preserved** (`.rela.text`, `.rela.data`, …), so every cross-reference in the image is known exactly. Rising Sun's target has no such tables.
- Compiled with Metrowerks CodeWarrior (`extab`/`extabindex`, `.mwcats.text`, `__sinit_*_cpp`), not ProDG. No DWARF is present.
- The comparison covers the complete 1,641,760-byte DOL image derived from the ELF, and every allocated byte, the entry point and the BSS size of the ELF itself.

The result is an analysis image. The original ELF's symbol tables are not reproduced, and the disc's boot program (`boot.dol`, 168,544 bytes, identical to `Moh2BootRel.dol`), which loads the game's ELF, is not part of the project.

## Local setup

Requires Python 3.9+ on Linux x86-64 (including WSL2) or macOS ARM64. Tools are downloaded into ignored `build/tools/` and `build/compiler/` with pinned SHA-256 checksums; on Linux, wibo runs the Windows compilers natively.

```sh
python3 tools/import_disc.py "/path/to/Medal of Honor - Frontline (USA).iso"   # extract the executables
python3 tools/setup.py          # download the pinned tools and compilers
python3 tools/audit.py          # read the original's symbols and sections
python3 tools/baseline.py       # check the tools on the original's own bytes
python3 tools/reconstruct.py    # build the source and compare the complete image
python3 -m unittest discover -s tests -v
```

The importer reads the standard GameCube filesystem table of an uncompressed image (convert RVZ/NKit with Dolphin first). It extracts only the pinned executables into `orig/GMFE69/`, checks their sizes and SHA-1/SHA-256 digests, and leaves the input image untouched.

If `reconstruct.py` reports that `bsbifunc` or `attachobject` differs in a clean checkout, move the checkout to a directory with another path length: the compiler's output for two functions [depends on it](research/notes/checkout-path.md).

Run the scripts from any directory; all outputs remain inside this checkout. `baseline.py` and `reconstruct.py` recreate their own build directories, so keep experiments under `scratch/`.

## Outputs

| Path | Contents |
| --- | --- |
| `config/GMFE69/target.json` | Executable identities and hashes |
| `config/GMFE69/baseline.json` | Entry point, SDA bases and comparison layout |
| `config/GMFE69/project.json` | Accepted source units and the progress denominator |
| `build/audit/summary.json` | Section and symbol statistics |
| `build/audit/symbols.json` | Complete local symbol inventory |
| `build/audit/elf-config/` | dtk's own symbols and splits (research input) |
| `build/audit/file_map.json` | Recovered per-file ranges with evidence |
| `build/baseline/report.json` | Original-image relink result |
| `build/reconstruction/report.json` | Complete source-build result |
| `build/reconstruction/units/<id>/` | Each unit's object files |
| `progress/GMFE69.snapshot.json` | Public, locally verified progress snapshot |
| `progress/GMFE69.port_manifest.json` | Source file of every function and data symbol |

`tools/sync_docs.py` writes this page's status, the figures in `docs/Remaining.md` and the unit index in `docs/Game.md`. A test fails if they fall behind.

## License

Project-written tooling, documentation and configuration are dedicated to the public domain under [CC0 1.0](LICENSE). The tooling is adapted from the CC0 [moh-rising-sun](https://github.com/lifewillbeokay/moh-rising-sun) project. See [licensing scope](docs/Licensing.md). Bring your own game copy; this repository contains no game images, executables, assets or compiler binaries.
