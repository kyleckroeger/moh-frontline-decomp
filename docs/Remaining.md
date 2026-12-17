# What is inferred or missing

Every function compiles to the original's exact bytes. That proves the instructions, not the source. This page says what
the bytes do not prove and what still comes from the original. For the accepted and declined source forms and the
maintainer's rulings, see [SourceForms.md](SourceForms.md).

## Open items

- **A play test.** The rebuilt image is identical to the original, byte for byte, so no difference is expected there. The image built
  from source alone links without errors but was not played since the last functions became exact ([Emulator.md](Emulator.md)).
- **A release tag.**

Nothing else is planned. The rest of this page lists what stays as it is until someone finds new evidence.

## What is certain and what is not

| | Where it comes from |
| --- | --- |
| Instructions, data values, addresses | The original, compared byte for byte |
| Names of functions, globals and most files | The original's symbol table |
| Parameter types | The original's mangled names (C++ only) |
| Virtual function order, base classes | The original's virtual tables and type records |
| Return types, member names, member types, local names | **Inferred** from use |
| Names and bodies of inlined helpers | **Inferred**, except those the symbol table names |
| Comments | This project's; no original comment survives |
| Compiler version and flags | A setting that reproduces the bytes, not proof of the original's |

## Data taken from the original

Code is complete, but some data symbols are not defined by any source file. The build takes their bytes from the original.

<!-- sync_docs:data -->
**1,974,219 of 1,976,252 bytes of data symbols** are defined by source. The other 2,033 bytes come from the original:

| Section | From the original | In the section's symbols |
| --- | ---: | ---: |
| `.sdata2` | 1,385 | 9,272 |
| `.rodata` | 513 | 52,828 |
| `.data` | 135 | 101,486 |
<!-- /sync_docs:data -->

All of it is in the constant and string blocks the compiler builds for a file. A block holds the constants of every
function in the order the compiler met them, so one function that the original's linker removed is enough to shift the rest.
Where such a function's content is unknown, the file's block cannot be reproduced. The source compiles its own copy of each
constant it uses, the build checks that copy against the original's, and the original's block is what the image holds.

`python3 research/tools/unowned_data.py` lists these bytes, and [`unowned-data.md`](../research/notes/unowned-data.md) gives
the reason for each file: `player.cpp`, `ConfigGC.cpp`, `AIObject.cpp`, `ShellMenu.cpp`, `rcmp_main.cpp`, `aramalloc.cpp`,
`projectilebullet.cpp`, `matrix.cpp`, `AISplinePath.cpp`, `Pause.cpp`, `path.c`, `bullet.cpp` and `animskinned.cpp`.

A build from source alone does not need them: the source defines every constant it uses
([Emulator.md](Emulator.md#the-image-built-from-source-alone)).

## Files

- **Two original files are still split** into several units: `matrix.cpp` and `AIObject.cpp`
  ([why](Game.md#one-source-file-per-original-file)).
- **Nineteen library units have no original file on record**, because the symbol table records no name for a file with only
  global symbols. They keep the names of the references they come from.
- **Some owners of data are inferred**: where the evidence did not settle which file defines an object, one was picked
  ("owner inferred" in [`unowned-data.md`](../research/notes/unowned-data.md)).

## Code the original does not have

Some source files hold functions that the original's linker removed. They compile, the build's linker drops them, and
they earn no credit. Their names and bodies are reconstructions, and each is marked as inferred in its file. The list
is in [SourceForms.md](SourceForms.md#code-the-originals-linker-removed).

One line of live source is a guess: `if (depth--) depth = 0;` in `DMClusterSkelTraverseHeirarchy` (`dmcluster.cpp`). It never
runs its body.

## Types and names

- **Placeholder members.** Members whose meaning is not known are named after their offset (`unknown1c`, `field_20`). They
  keep those names until there is evidence.
- **Private copies.** Types belong in `include/game/`, but a few files keep their own version of a type that a shared
  header defines, because the shared one changes their code: `camera.cpp`, `world_volume.cpp`, `alarm.cpp`,
  `csg_volume.cpp`, `debug_picker.cpp`, `volume_query_test.cpp`, `hwvideodisplaylist.cpp`, and `CPublisher` in `mainloop.cpp`,
  `static_obj.cpp` and `thrownbullet.cpp`.
  Reasons are in [`shared-headers.md`](../research/notes/shared-headers.md).
- **Return types** of plain C functions and of functions whose result nobody reads are guesses.

## Behaviour

The exact image runs the original's instructions, so it behaves like the original. Source can still behave differently when
another compiler builds it, for example where the original reads stack memory it never wrote, or assumes 32-bit
pointers. Those places are in [PortReadiness.md](PortReadiness.md) and [`pc-hazards.md`](../research/notes/pc-hazards.md).
