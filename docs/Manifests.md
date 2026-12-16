# Unit manifests and the linker

Each source file has a manifest, `config/GMFE69/<id>.json`. It says how to compile the file and where its functions and
data lie in the original. `config/GMFE69/project.json` lists the manifests. The build compiles each unit, links it at the
original's addresses and compares the complete image ([Progress.md](Progress.md)).

Most manifest fields exist because the original was linked by Metrowerks' linker, which drops unused functions and data
one object at a time. This project links with SN's `ngcld`, which does not work the same way. The fields describe what
the original's linker did. None of them hides a difference: every byte that is placed is compared with the original.

## Drafting a manifest

```sh
python3 tools/port_unit.py <id> <source> --like <manifest> --category <category> [--original-file X.c] [--compiler 1.2.5n]
# add "<id>.json" to config/GMFE69/project.json, then:
python3 tools/reconstruct.py
python3 tools/unit_diff.py <id>        # if verification reports differing bytes
```

`port_unit.py` compiles the source and pairs each compiled relocation with the original's at the same offset, which
fixes every section address and external name without guesswork. That is possible because this game kept its relocation
tables. A draft earns nothing until `reconstruct.py` has verified the image.

- `--like` copies compiler settings and provenance from an existing manifest.
- `--category` is `restored_library` by default. Pass `reconstructed_game` for game and EA code.
- `--no-file-record` is for a file that has only global symbols, so that the original has no record of its name. Nineteen
  library units are like this, and their manifests have no `original_file`.

The other options draft the fields below.

## Main fields

| Field | Content |
| --- | --- |
| `id`, `source`, `category`, `original_file` | What the unit is |
| `compiler_version`, `compiler_flags` | The compiler and its flags |
| `sections` | Each section: name, address, size, type, and the fields below that apply to it |
| `functions` | Each function: name, address, size |
| `externals`, `sda_externals`, `local_externals` | Names the unit refers to, with their addresses: global, small-data and file-local |
| `data_only` | The unit defines data and has no code (11 units) |
| `label_functions` | Functions named by assembly labels ([below](#assembly-labels)) |
| `upstream`, `adapted_from` | Where the source comes from ([Licensing.md](Licensing.md)) |

## Functions and data the original dropped

- **Functions** (`strip_unused`, `discarded_functions`). Compiled functions the original does not have are listed, and the
  linker drops them.
- **Whole data sections** (`stripped_sections`). A section that only dropped code refers to is parked at
  `0x10000000 + n * 0x100000`, outside the image. If kept code used it, the byte comparison would fail.
- **The ends of a section** (`linked_offset`, `linked_size`). The unit names the slice the original kept. The rest must be
  whole objects that kept code does not refer to.
- **Objects inside a section** (`stripped_objects`). `tools/data_strip.py` moves each listed object behind the section's kept
  bytes, in a copy of the object file (`input.o`). `compiled.o` stays the compiler's own output, which is hashed. The kept objects close up but keep
  their alignment: the largest power of two, up to the section's, that divides both an object's size and its compiled
  offset. Numbered literals are listed by their `@N` label, so adding code to a file can require new labels.
- **Classes and functions removed by name** (`linker_stripped`). The original's linker could remove a class (its functions,
  virtual table and type record) while its name string survived in the file's string block. The source keeps a stub of
  the class so that the string is in its place. `data_strip.py` removes the listed functions and objects, their
  exception records and their base lists. The same field covers the
  [gap functions and block functions](SourceForms.md#code-the-originals-linker-removed). `ShellMenu.cpp`'s
  `ShellMenuBlockStrings`, for example, only names strings whose users are gone.

A listed name may not exist in the original, and kept code may not refer to it.

## Duplicates

- **Weak duplicates** (`weak_duplicates`). The original's linker kept the first copy of a weak function, such as an inline
  virtual function, and dropped the later ones. A unit that compiles a later copy lists it. The copy is renamed
  `<name>$duplicate`, every reference goes to the original's copy, and the duplicate is dropped. Weak virtual tables work the same way.
- **File duplicates** (`file_duplicates`). The same, for a function or object that another unit of the same original file
  defines. Only `AIObject` uses it.
- **Zero-filled duplicates** (`config/GMFE69/zero_fills.json`). Sometimes the original's linker left zeros in place of a
  dropped duplicate. `compartment.cpp`'s `.data` has 0x128 zero bytes at `0x80183b04`, where `ISceneNode`'s and `IVolume`'s
  weak tables would be. The build checks that the compiled object is exactly the listed one, by SHA-256, and only then
  links it as zeros. The zeros are compared like every other byte.
- **Weak locals** (`weak_locals`, 2 units). The compiler emits a member template as weak where the original kept a
  file-local copy. The build accepts the different binding for the listed names.

## Constants taken from the original's pool

The compiler collects a file's constants and strings into shared blocks. Where a block cannot be reproduced, because a
removed function's constants are unknown, the unit lists the section in `pooled_sections` and each constant it uses in
`pool_references`. The build checks that each listed constant equals the original's bytes at that address, then points
the code there. The block itself is then taken from the original
([list](Remaining.md#data-taken-from-the-original)). Fifteen units use these fields.

A unit can also place one run of its own objects and refer to the pool for the rest (`port_unit.py --pool-run`).

## Assembly labels

An assembly file in the original (`targsupp.s`, `__exception.s`, `gc_idct.asm`) left only labels without a size. Its source
here is written as CodeWarrior `asm` functions, each named after the label at its start, with `entry` statements for the
labels inside. `label_functions` lists name, address, size and binding. The build requires every original label at its
address, and the code section covered without gaps.

## Other linker behaviour

- **References from removed bytes** are pointed at their own section before linking. Otherwise SN keeps a dropped function
  alive through data that is dropped too.
- **Weak symbols** count as global when names are resolved. SN writes weak definitions as global, so `validate_object` checks
  the binding in the compiled object.
- **Labels inside kept code**, such as `_savegpr_14`, are passed to SN as roots. Otherwise it drops code that other files
  reach only through them.
- **Names that only exist elsewhere** (`undefined_in_discarded_code`). Some `__declspec(section ".init")` declarations make
  the compiler emit undefined symbols that nothing uses.
- **Code in `.init`** works like code in `.text`. Original functions must cover each code section without gaps.

## Fields no unit uses now

The tools still support these. They date from the time when most original files were split into several units:
`leading_filler`, `rooted_locals` and `input_alignment`. `tests/` covers them, and comments in
`tools/port_unit.py` and `tools/project_build.py` explain them.

Changing what the verifier accepts needs the maintainer's approval, and belongs on this page.
