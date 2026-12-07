"""Emulate MW's per-object data dead-stripping on a compiled object.

SN's linker cannot drop single objects from a section. Each object a manifest
section names in `stripped_objects` is moved, with its trailing padding, to the
end of its compiler section. The existing trimmed-tail checks then keep it out
of the compared and credited bytes and reject retained references into it.

Relocations located in bytes the original linker removed (parked sections,
trimmed slices and stripped objects) are pointed at their own section, so that
dead data does not keep discarded functions alive in SN's link.

A unit may list `weak_duplicates`: weak functions, or weak data objects such
as a class's virtual table, that it compiles but whose copy in the original
came from another file, as MW's linker kept the first weak definition and
dropped later ones. A listed virtual table may be compiled global (the unit
defines a weak destructor out of line, which makes it the key function) as
long as the original copy is weak. A weak duplicate compiled between the unit's own
data objects (a base class's weak table) may also be listed in `stripped_objects`. A unit may also list `file_duplicates`:
functions or data objects of any binding it compiles (a static helper it inlines, or a global
function of the same file that a recursive inline reaches) whose original copy
another unit of the same original source file places (or no unit yet: the
copy may stay unmatched). The compiled copy is
renamed `<name>$duplicate` and every relocation to it is pointed at a new
undefined symbol of the original name,
which the unit resolves to the retained copy; SN's unused-code stripping then
drops a renamed function, and a data section holding only renamed objects is
a stripped section.

A unit may list `pooled_sections`: compiler data sections whose objects the
original file shares with code outside the unit (a pool of `@N` constants or
strings), so the unit cannot place the section itself. Each compiler object
that retained code refers to is listed in `pool_references` with the original
address of identical bytes. Its references are pointed at a new undefined
symbol, `__pool_<address>`, which the unit resolves to that address, and the
compiled section is parked like a stripped one. The build compares every
listed object with the original bytes; pool bytes earn no credit.
A placed data section may also have pool references, for objects outside its
kept slice: the unit places one run of the pool's objects (its own, usually
the section's tail) and refers to the other items at their original addresses.

Stripped objects close up, but each kept object keeps its alignment: an
object's alignment is the largest power of two up to the section's alignment
that divides both its size and its compiled offset (a 4-byte constant dropped
in front of an 8-aligned double leaves a 4-byte hole, as MW's linker did). The
holes are zeros; when they make the section longer, the rewritten section
grows (its manifest `linked_size` is the grown size).

A placed data section may keep `zero-filled` objects: a weak or file duplicate
(a base class's weak virtual table) that the original linker kept in place as
zeros of its size instead of dropping it. Each one is listed, unit by unit, in
config/GMFE69/zero_fills.json with the SHA-256 of its compiled bytes and
relocations (`zero_fill_fingerprint`); the build fails unless the compiled
object is exactly that compiler output. Its bytes become zeros and its
relocations refer to a new absolute symbol `__zero_fill` at 0, so the linked
bytes stay zeros and the table keeps no function alive. The zeros are compared
with the original like every other kept byte.

A manifest section may set `input_alignment` to 4 when the original linker
placed an 8-aligned compiler data section at an address that is 4 mod 8 (MW's
linker did; SN's would pad the start or the size). Zero-initialized data may go
lower, to 2 or 1, when every object in it allows that alignment: MW packs
one-byte function-static guards at odd `.sbss` addresses. Only the section
header's alignment changes; the bytes are still compared with the original.

A unit may list `linker_stripped` definitions: functions and data objects
(virtual tables, RTTI records) of classes the original linker removed
entirely, which the source keeps as minimal stubs only because strings of
theirs survive in a pooled block. Each listed name must be exactly one
compiled definition. The functions are discarded functions; their exception
records (the `extabindex` entry that points at the function and the `extab`
entry it names) and the listed objects, with the base list each listed RTTI
record names, are moved to the end of their sections like stripped objects,
so the trimmed-tail checks keep them out of the compared and credited bytes.

A unit may list `rooted_locals`: file-local functions that nothing in the unit
calls (the original's callers lie in another fragment, or none survive) but that
the original keeps. SN's unused-code stripping can only be rooted by global
names, so each listed function gets a global size-0 label `<name>$root` at its
start, which the link roots like any global label in kept code; the function
keeps its local binding.

The rewrite permutes bytes and keeps the file size (apart from the symbol
tables that weak duplicates, pool references and zero fills move, and a
section grown by alignment holes); the original compiler output is still what
the build report hashes.
"""
import hashlib
import json
import re
import struct

from formats import Elf32
from setup import CONFIG

STT_OBJECT, STT_SECTION = 1, 3
R_PPC_ADDR32 = 1
SECTION_HEADER_SIZE, ALIGNMENT_FIELD = 40, 32
STB_GLOBAL, STB_WEAK, STT_FUNC = 1, 2, 2
DUPLICATE_SUFFIX = "$duplicate"
ROOT_SUFFIX = "$root"
SHN_ABS = 0xFFF1
ZERO_SYMBOL = "__zero_fill"
ZERO_FILLS = CONFIG / "zero_fills.json"


def append_symbols(data, obj, renames, additions):
    """Rename symbols and append undefined globals; return (data, new indices).

    The symbol and string tables are rewritten after the end of the file
    (section headers record where), so no other offset moves. `renames` maps
    a symbol index to a new name; `additions` lists (name, type) pairs, where
    a name may be a string-table offset to reuse, and an optional third item
    is a defined symbol's section index (an absolute symbol at 0).
    """
    symtab = next(s for s in obj.sections if s["type"] == 2)
    strtab = obj.sections[symtab["link"]]
    table = bytearray(obj.contents(symtab))
    strings = bytearray(obj.contents(strtab))
    for index, name in renames.items():
        struct.pack_into(">I", table, index * 16, len(strings))
        strings += name.encode() + b"\0"
    indices = []
    for name, kind, *defined in additions:
        if isinstance(name, str):
            offset = len(strings)
            strings += name.encode() + b"\0"
        else:
            offset = name
        indices.append(len(table) // 16)
        table += struct.pack(">IIIBBH", offset, 0, 0, 1 << 4 | kind, 0, defined[0] if defined else 0)
    out = bytearray(data)
    section_headers = struct.unpack_from(">I", data, 32)[0]
    for section, contents in ((symtab, table), (strtab, strings)):
        out += bytes(-len(out) % 4)
        header = section_headers + section["index"] * SECTION_HEADER_SIZE
        struct.pack_into(">II", out, header + 16, len(out), len(contents))
        out += contents
    return out, indices


def root_local_functions(data, unit):
    """Add a global label `<name>$root` at each listed local function (`rooted_locals`)."""
    names = unit.get("rooted_locals", [])
    if not names:
        return data
    obj = Elf32(data)
    symbols = list(obj.symbols())
    symtab = next(s for s in obj.sections if s["type"] == 2)
    strtab = obj.sections[symtab["link"]]
    table = bytearray(obj.contents(symtab))
    strings = bytearray(obj.contents(strtab))
    for name in names:
        matches = [s for s in symbols if s["name"] == name and s["section"]]
        if (len(matches) != 1 or matches[0]["type"] != STT_FUNC or matches[0]["binding"] != 0
                or obj.sections[matches[0]["section"]]["name"] not in (".text", ".init")):
            raise ValueError(f"Rooted local is not one compiled local function: {name}")
        table += struct.pack(">IIIBBH", len(strings), matches[0]["address"], 0, STB_GLOBAL << 4, 0,
                             matches[0]["section"])
        strings += (name + ROOT_SUFFIX).encode() + b"\0"
    out = bytearray(data)
    section_headers = struct.unpack_from(">I", data, 32)[0]
    for section, contents in ((symtab, table), (strtab, strings)):
        out += bytes(-len(out) % 4)
        header = section_headers + section["index"] * SECTION_HEADER_SIZE
        struct.pack_into(">II", out, header + 16, len(out), len(contents))
        out += contents
    return bytes(out)


def redirect_relocations(data, obj, out, target):
    """Point relocations at new symbols: target(symbol index, addend) -> (index, addend) or None."""
    for rela in obj.sections:
        if rela["type"] != 4:
            continue
        for entry in range(rela["offset"], rela["offset"] + rela["size"], 12):
            _, info, addend = struct.unpack_from(">IIi", data, entry)
            redirect = target(info >> 8, addend)
            if redirect is not None:
                struct.pack_into(">Ii", out, entry + 4, redirect[0] << 8 | info & 255, redirect[1])


def redirect_weak_duplicates(data, unit):
    """Rename each listed weak copy and refer to the original name instead."""
    names = unit.get("weak_duplicates", []) + unit.get("file_duplicates", [])
    if not names:
        return data
    obj = Elf32(data)
    symbols = list(obj.symbols())
    symtab = next(s for s in obj.sections if s["type"] == 2)
    found = []
    for name in names:
        matches = [i for i, s in enumerate(symbols) if s["name"] == name and s["section"]]
        symbol = symbols[matches[0]] if len(matches) == 1 else None
        code = symbol is not None and obj.sections[symbol["section"]]["name"] in (".text", ".init")
        # A virtual table may be compiled global: defining a weak destructor out
        # of line makes it the class's key function. The original copy must
        # still be weak (project_build checks that), and the compiled table is
        # dropped like any other duplicate.
        vtable = symbol is not None and name.startswith("__vt__") and (symbol["type"], code) == (STT_OBJECT, False)
        # A file duplicate is a function or data object (such as a class's
        # file-local RTTI record) of any binding whose original copy another
        # unit of the same original source file places.
        if name in unit.get("file_duplicates", []):
            if symbol is None or (symbol["type"], code) not in ((STT_FUNC, True), (STT_OBJECT, False)):
                raise ValueError(f"File duplicate is not one compiled function or data object: {name}")
            found.append(matches[0])
            continue
        if (symbol is None or symbol["binding"] not in ((STB_WEAK, STB_GLOBAL) if vtable else (STB_WEAK,))
                or (symbol["type"], code) not in ((STT_FUNC, True), (STT_OBJECT, False))):
            raise ValueError(f"Weak duplicate is not one compiled weak function or data object: {name}")
        found.append(matches[0])
    # The new global reuses the original name's string-table offset.
    original_names = [struct.unpack_from(">I", obj.contents(symtab), i * 16)[0] for i in found]
    out, added = append_symbols(data, obj, {i: symbols[i]["name"] + DUPLICATE_SUFFIX for i in found},
                                [(offset, symbols[i]["type"]) for offset, i in zip(original_names, found)])
    redirect = dict(zip(found, added))
    redirect_relocations(data, obj, out, lambda index, addend: (redirect[index], addend) if index in redirect else None)
    return bytes(out)


def pool_symbol(address):
    """The undefined symbol a pooled item's references use."""
    return f"__pool_{int(address, 16):08x}"


def pool_item(obj, section, offset):
    """Size of the compiler object (an `@N` constant or string) starting at an offset."""
    starting = [s for s in obj.symbols() if s["section"] == section["index"] and s["type"] == STT_OBJECT
                and s["size"] and s["address"] == offset]
    if len(starting) != 1:
        raise ValueError(f"Pool item is not one compiler object: {section['name']}+{offset:#x}")
    return starting[0]["size"]


def redirect_pool_references(data, unit):
    """Refer to each listed pool item's original address instead of its compiled copy."""
    # A placed data section's pool references lie outside its kept slice (validate_pool).
    pooled = unit.get("pooled_sections", []) + [m["name"] for m in unit["sections"]
                                                if m["name"] not in (".text", ".init")]
    if not unit.get("pool_references"):
        return data
    obj = Elf32(data)
    symbols = list(obj.symbols())
    by_name = {s["name"]: s for s in obj.sections}
    items = {}  # section index -> [(start, end, address)]
    for reference in unit.get("pool_references", []):
        if reference["section"] not in pooled or reference["section"] not in by_name:
            raise ValueError(f"Pool reference is outside a pooled section: {reference['section']}")
        start = reference["offset"]
        items.setdefault(by_name[reference["section"]]["index"], []).append(
            (start, start + reference["size"], reference["address"]))
    addresses = sorted({address for group in items.values() for _, _, address in group})
    out, added = append_symbols(data, obj, {}, [(pool_symbol(a), 0) for a in addresses])
    symbol_of = dict(zip(addresses, added))

    def target(index, addend):
        symbol = symbols[index]
        if symbol["section"] not in items:
            return None
        offset = symbol["address"] + addend
        for start, end, address in items[symbol["section"]]:
            if start <= offset < end:
                return symbol_of[address], offset - start
        return None  # Discarded code's references stay with the parked section.
    redirect_relocations(data, obj, out, target)
    return bytes(out)


def load_zero_fills(unit_id=None):
    """The checked-in zero-fill entries of one unit, or all (config/GMFE69/zero_fills.json)."""
    entries = json.loads(ZERO_FILLS.read_text())["zero_fills"] if ZERO_FILLS.exists() else []
    seen = set()
    for entry in entries:
        key = (entry["unit"], entry["object"])
        if key in seen or set(entry) != {"unit", "section", "object", "size", "compiled_sha256"}:
            raise ValueError(f"Invalid zero-fill entry: {key}")
        seen.add(key)
    return [e for e in entries if unit_id is None or e["unit"] == unit_id]


def zero_fill_fingerprint(obj, symbol):
    """SHA-256 of a compiled data object's bytes and the relocations located in it.

    Each relocation is `offset type target addend`, the target being the symbol
    name (a section symbol by its section's name), so the hash names the
    compiler output independently of symbol-table order."""
    symbols = list(obj.symbols())
    section = obj.sections[symbol["section"]]
    start, end = symbol["address"], symbol["address"] + symbol["size"]
    lines = [obj.contents(section)[start:end].hex()]
    for rela in obj.sections:
        if rela["type"] != 4 or rela["info"] != section["index"]:
            continue
        for entry in range(0, rela["size"], 12):
            where, info, addend = struct.unpack_from(">IIi", obj.contents(rela), entry)
            if start <= where < end:
                target = symbols[info >> 8]
                name = (obj.sections[target["section"]]["name"] if target["type"] == STT_SECTION
                        else target["name"])
                lines.append(f"{where - start:#x} {info & 255} {name} {addend}")
    lines[1:] = sorted(lines[1:], key=lambda line: int(line.split()[0], 16))
    return hashlib.sha256("\n".join(lines).encode()).hexdigest()


def zero_fill_objects(data, unit, entries):
    """Keep each listed duplicate in place as zeros (see the module docstring)."""
    if not entries:
        return data
    obj = Elf32(data)
    symbols = list(obj.symbols())
    duplicates = set(unit.get("weak_duplicates", [])) | set(unit.get("file_duplicates", []))
    manifests = {m["name"]: m for m in unit["sections"]}
    out, (zero,) = append_symbols(data, obj, {}, [(ZERO_SYMBOL, 0, SHN_ABS)])
    spans = {}
    for entry in entries:
        name = entry["object"]
        manifest = manifests.get(entry["section"])
        if (name not in duplicates or manifest is None or entry["section"] in (".text", ".init")
                or name in manifest.get("stripped_objects", [])):
            raise ValueError(f"Zero-filled object is not a duplicate in a placed data section: {name}")
        found = [s for s in symbols if s["name"] == name and s["type"] == STT_OBJECT
                 and 0 < s["section"] < 0xFF00 and obj.sections[s["section"]]["name"] == entry["section"]]
        if len(found) != 1 or found[0]["size"] != entry["size"]:
            raise ValueError(f"Zero-filled object is not one compiled data object of its size: {name}")
        symbol = found[0]
        fingerprint = zero_fill_fingerprint(obj, symbol)
        if fingerprint != entry["compiled_sha256"]:
            raise ValueError(f"Zero-filled object is not the listed compiler output: {unit['id']} {name} "
                             f"(compiled {fingerprint})")
        section = obj.sections[symbol["section"]]
        if section["type"] != 8:
            at = section["offset"] + symbol["address"]
            out[at:at + symbol["size"]] = bytes(symbol["size"])
        spans.setdefault(section["index"], []).append((symbol["address"], symbol["address"] + symbol["size"]))
    for rela in obj.sections:
        if rela["type"] != 4 or rela["info"] not in spans:
            continue
        for entry in range(rela["offset"], rela["offset"] + rela["size"], 12):
            where, info, _ = struct.unpack_from(">IIi", data, entry)
            if any(a <= where < b for a, b in spans[rela["info"]]):
                if info & 255 != R_PPC_ADDR32:
                    raise ValueError("Unsupported relocation in a zero-filled object")
                struct.pack_into(">Ii", out, entry + 4, zero << 8 | R_PPC_ADDR32, 0)
    return bytes(out)


def linker_stripped(obj, unit):
    """The compiled objects of a unit's `linker_stripped` definitions.

    Returns (functions, objects): the listed function symbols, and every data
    object to remove (the listed objects, the listed functions' exception
    records and listed RTTI records' base lists). A listed name that is not
    exactly one compiled definition of its kind fails.
    """
    spec = unit.get("linker_stripped", {})
    if not spec:
        return [], []
    if set(spec) - {"functions", "objects"}:
        raise ValueError("Unknown linker-stripped definition kind")
    symbols = list(obj.symbols())

    def code(symbol):
        return obj.sections[symbol["section"]]["name"] in (".text", ".init")

    def one(name, kind):
        found = [s for s in symbols if s["name"] == name and 0 < s["section"] < 0xFF00
                 and s["type"] == kind and s["size"] and code(s) == (kind == STT_FUNC)]
        if len(found) != 1:
            raise ValueError(f"Linker-stripped definition is not one compiled "
                             f"{'function' if kind == STT_FUNC else 'data object'}: {name}")
        return found[0]

    functions = [one(name, STT_FUNC) for name in spec.get("functions", [])]
    listed = [one(name, STT_OBJECT) for name in spec.get("objects", [])]
    objects = {(s["section"], s["address"]): s for s in symbols
               if s["type"] == STT_OBJECT and s["size"] and 0 < s["section"] < 0xFF00}

    def containing(section, offset):
        found = [s for (i, a), s in objects.items() if i == section and a <= offset < a + s["size"]]
        return found[0] if len(found) == 1 else None

    references = []  # (located object, target section, target offset)
    for rela in obj.sections:
        if rela["type"] != 4 or not obj.sections[rela["info"]]["flags"] & 2:
            continue
        for entry in range(0, rela["size"], 12):
            where, info, addend = struct.unpack_from(">IIi", obj.contents(rela), entry)
            symbol = symbols[info >> 8]
            located = containing(rela["info"], where)
            if located is not None and 0 < symbol["section"] < 0xFF00:
                references.append((located, where - located["address"], symbol["section"], symbol["address"] + addend))
    removed = {(s["section"], s["address"]): s for s in listed}
    by_name = {s["index"]: s["name"] for s in obj.sections}
    for function in functions:
        for located, _, section, target in references:
            if (by_name[located["section"]] == "extabindex" and section == function["section"]
                    and target == function["address"]):
                removed[(located["section"], located["address"])] = located
                for other, _, extab, offset in references:
                    if other is located and by_name[extab] == "extab":
                        record = containing(extab, offset)
                        if record is None:
                            raise ValueError(f"Exception record is not one compiler object: {function['name']}")
                        removed[(record["section"], record["address"])] = record
    for record in listed:
        if record["name"].startswith("__RTTI__"):
            for located, offset, section, target in references:
                base_list = containing(section, target)
                if located is record and offset == 4 and base_list is not None and base_list["name"].startswith("@"):
                    removed[(base_list["section"], base_list["address"])] = base_list
    return functions, list(removed.values())


def rtti_base_lists(obj, names):
    """The compiler-numbered base lists (`@N`) that the named RTTI records point at.

    A duplicate RTTI record (another unit places the original) takes its base list
    with it: nothing else refers to the list."""
    symbols = list(obj.symbols())
    objects = [s for s in symbols if s["type"] == STT_OBJECT and s["size"] and 0 < s["section"] < 0xFF00]
    records = [s for s in objects if s["name"] in names and s["name"].startswith("__RTTI__")]
    found = set()
    for rela in obj.sections:
        if rela["type"] != 4:
            continue
        for entry in range(0, rela["size"], 12):
            where, info, addend = struct.unpack_from(">IIi", obj.contents(rela), entry)
            target = symbols[info >> 8]
            for record in records:
                if record["section"] == rela["info"] and where == record["address"] + 4:
                    offset = target["address"] + addend
                    for o in objects:
                        if (o["section"] == target["section"] and o["address"] == offset
                                and o["name"].startswith("@")):
                            found.add(o["name"])
    return found


def natural_alignment(size):
    """Largest power of two up to 8 dividing an object's size."""
    alignment = 1
    while alignment < 8 and size % (alignment * 2) == 0 and size:
        alignment *= 2
    return alignment


def c_identifier(name):
    """MW numbers function statics (`name$123`); manifests use the C name."""
    match = re.fullmatch(r"([A-Za-z_]\w*)[$.]\d+", name)
    return match.group(1) if match else name


def section_chunks(obj, section, names, offsets=()):
    """Split a section at object starts; return (chunks, stripped flags).

    `offsets` are the starts of further objects to strip (linker-stripped
    definitions, found by symbol rather than by C name)."""
    objects = sorted((s["address"], s["size"], c_identifier(s["name"])) for s in obj.symbols()
                     if s["section"] == section["index"] and s["type"] == STT_OBJECT and s["size"])
    starts = sorted({a for a, _, _ in objects} | {0})
    bounds = list(zip(starts, starts[1:] + [section["size"]]))
    stripped = [False] * len(bounds)
    for name in names:
        # A weak duplicate's compiled copy was renamed when its references were
        # redirected to the original copy.
        found = [o for o in objects if o[2] in (name, name + DUPLICATE_SUFFIX)]
        if len(found) != 1:
            raise ValueError(f"Stripped object is not one compiler object: {name}")
        address, size, _ = found[0]
        if sum(1 for o in objects if o[0] == address) != 1:
            raise ValueError(f"Stripped object shares its address: {name}")
        index = starts.index(address)
        if address + size > bounds[index][1]:
            raise ValueError(f"Stripped object overlaps the next object: {name}")
        stripped[index] = True
    for address in offsets:
        stripped[starts.index(address)] = True
    return bounds, stripped


def chunk_alignments(obj, section, bounds):
    """Each chunk's alignment: that of the object starting it (see the module docstring)."""
    sizes = {s["address"]: s["size"] for s in obj.symbols()
             if s["section"] == section["index"] and s["type"] == STT_OBJECT and s["size"]}
    alignments = []
    for start, _ in bounds:
        alignment = min(max(section["alignment"], 1), natural_alignment(sizes[start])) if start in sizes else 1
        while start % alignment:
            alignment //= 2
        alignments.append(alignment)
    return alignments


def offset_map(bounds, stripped, size, alignments=None):
    """Kept chunks keep their order and alignment; stripped chunks follow them at the end.

    Returns (new starts by chunk, remap, new section size)."""
    order = [i for i, s in enumerate(stripped) if not s] + [i for i, s in enumerate(stripped) if s]
    new_start, cursor = {}, 0
    for i in order:
        if alignments and not stripped[i]:
            cursor += -cursor % alignments[i]
        new_start[i] = cursor
        cursor += bounds[i][1] - bounds[i][0]
    new_size = max(cursor, size)

    def remap(offset):
        if offset == size:
            return new_size
        for i, (start, end) in enumerate(bounds):
            if start <= offset < end:
                return new_start[i] + offset - start
        raise ValueError("Offset lies outside its section")
    return new_start, remap, new_size


def stripped_layout(obj, section, names, offsets=()):
    """(remap, new size) of a section after its stripped objects move (it may grow by alignment holes)."""
    bounds, stripped = section_chunks(obj, section, names, offsets)
    return offset_map(bounds, stripped, section["size"], chunk_alignments(obj, section, bounds))[1:]


def strip_objects(data, unit, check_kept=True, zero_fills=None):
    """Return a rewritten object for linking, or the input when nothing applies.

    `check_kept` requires every linker-stripped object to land outside its
    section's kept slice (port_unit drafts the slices from the moved object).
    `zero_fills` defaults to the unit's checked-in entries (zero_fills.json)."""
    if zero_fills is None:
        zero_fills = load_zero_fills(unit["id"]) if "id" in unit else []
    data = zero_fill_objects(data, unit, zero_fills)
    data = redirect_pool_references(redirect_weak_duplicates(data, unit), unit)
    obj = Elf32(data)
    out = bytearray(data)
    grown = {}  # section index -> rewritten contents longer than the compiled section
    by_name = {s["name"]: s for s in obj.sections}
    remaps, dead = {}, {}  # section index -> remap function / dead [start, end) ranges
    _, stubs = linker_stripped(obj, unit)
    stub_offsets = {}
    for stub in stubs:
        stub_offsets.setdefault(stub["section"], set()).add(stub["address"])
    placed = {by_name[m["name"]]["index"] for m in unit["sections"]}
    parked = {by_name[n]["index"] for n in unit.get("stripped_sections", []) + unit.get("pooled_sections", [])
              if n in by_name}
    if any(index not in placed | parked for index in stub_offsets):
        raise ValueError("Linker-stripped data lies in an unaccounted section")
    for manifest in unit["sections"]:
        names = manifest.get("stripped_objects", [])
        section = by_name[manifest["name"]]
        offsets = stub_offsets.get(section["index"], ())
        if names or offsets:
            if not unit["strip_unused"] or manifest["name"] in (".text", ".init"):
                raise ValueError("Object stripping requires native unused-code stripping of data")
            bounds, stripped = section_chunks(obj, section, names, offsets)
            new_start, remap, new_size = offset_map(bounds, stripped, section["size"],
                                                    chunk_alignments(obj, section, bounds))
            remaps[section["index"]] = remap
            contents = bytearray(new_size)
            if section["type"] != 8:
                old = obj.contents(section)
                for i, (a, b) in enumerate(bounds):
                    contents[new_start[i]:new_start[i] + b - a] = old[a:b]
                if new_size == section["size"]:
                    out[section["offset"]:section["offset"] + section["size"]] = contents
            if new_size != section["size"]:
                grown[section["index"]] = bytes(contents)
        start = manifest.get("linked_offset", 0)
        if manifest["name"] not in (".text", ".init"):
            dead[section["index"]] = [(0, start), (start + manifest["size"], 1 << 32)]
    for name in unit.get("stripped_sections", []) + unit.get("pooled_sections", []):
        dead[by_name[name]["index"]] = [(0, by_name[name]["size"])]
    for entry in zero_fills:
        # The zero-filled copy (renamed as a duplicate) stays inside the kept bytes.
        found = [s for s in obj.symbols() if s["name"] == entry["object"] + DUPLICATE_SUFFIX
                 and s["type"] == STT_OBJECT and 0 < s["section"] < 0xFF00]
        remap = remaps.get(found[0]["section"]) if found else None
        offset = remap(found[0]["address"]) if remap else found[0]["address"] if found else None
        if not found or any(a <= offset < b or a < offset + found[0]["size"] <= b
                            for a, b in dead.get(found[0]["section"], [])):
            raise ValueError(f"Zero-filled object is outside the kept data: {entry['object']}")
    if check_kept:
        for stub in stubs:
            remap = remaps.get(stub["section"])
            offset = remap(stub["address"]) if remap else stub["address"]
            if stub["section"] not in dead or not any(a <= offset and offset + stub["size"] <= b
                                                      for a, b in dead[stub["section"]]):
                raise ValueError(f"Linker-stripped object is inside the kept data: {stub['name']}")

    section_headers = struct.unpack_from(">I", data, 32)[0]
    for manifest in unit["sections"]:
        if "input_alignment" in manifest:
            section = by_name[manifest["name"]]
            relaxed = manifest["input_alignment"]
            if manifest["name"] in (".text", ".init") or relaxed not in (1, 2, 4) or relaxed >= section["alignment"]:
                raise ValueError("Input alignment may only relax compiler data alignment")
            if relaxed < 4:
                # Below 4 only for zero-initialized data whose objects allow it
                # (one-byte function-static guards, which MW packs at odd addresses).
                natural = max((natural_alignment(o["size"]) for o in obj.symbols()
                               if o["section"] == section["index"] and o["type"] == STT_OBJECT), default=1)
                if section["type"] != 8 or natural > relaxed:
                    raise ValueError("Input alignment is below the section objects' natural alignment")
            elif section["alignment"] != 8:
                raise ValueError("Input alignment may only relax 8-aligned compiler data to 4")
            struct.pack_into(">I", out, section_headers + section["index"] * SECTION_HEADER_SIZE + ALIGNMENT_FIELD, relaxed)

    symbol_table = next(s for s in obj.sections if s["type"] == 2)
    for i, symbol in enumerate(obj.symbols()):
        remap = remaps.get(symbol["section"])
        if remap and symbol["type"] != STT_SECTION:
            struct.pack_into(">I", out, symbol_table["offset"] + i * 16 + 4, remap(symbol["address"]))
    symbols = list(obj.symbols())
    section_symbol = {s["section"]: i for i, s in enumerate(symbols) if s["type"] == STT_SECTION}
    for rela in obj.sections:
        if rela["type"] != 4:
            continue
        target = rela["info"]
        for entry in range(rela["offset"], rela["offset"] + rela["size"], 12):
            location, info, addend = struct.unpack_from(">IIi", data, entry)
            symbol = symbols[info >> 8]
            if target in remaps:
                location = remaps[target](location)
            if symbol["type"] == STT_SECTION and symbol["section"] in remaps:
                addend = remaps[symbol["section"]](addend)
            if any(a <= location < b for a, b in dead.get(target, [])):
                # The original link removed these bytes. SN rejects R_PPC_NONE,
                # so refer to the dead section itself instead of a live symbol.
                if info & 255 != R_PPC_ADDR32:
                    raise ValueError("Unsupported relocation in stripped data")
                info, addend = section_symbol[target] << 8 | R_PPC_ADDR32, 0
            struct.pack_into(">IIi", out, entry, location, info, addend)
    for index, contents in grown.items():
        # The alignment holes made the section longer: its contents move to the end of the file.
        header = section_headers + index * SECTION_HEADER_SIZE
        if obj.sections[index]["type"] != 8:
            out += bytes(-len(out) % 32)
            struct.pack_into(">I", out, header + 16, len(out))
            out += contents
        struct.pack_into(">I", out, header + 20, len(contents))
    return bytes(out)
