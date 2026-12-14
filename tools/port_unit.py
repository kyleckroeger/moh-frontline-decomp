#!/usr/bin/env python3
"""Draft a unit manifest by matching a compiled object to the original.

The original executable keeps its relocations. Each relocation in the compiled
object is paired with the original relocation at the same code or data offset,
which fixes the address of every compiled section and every external without
guessing. Named functions and objects anchor sections that have no references.
The draft earns nothing by itself: reconstruct.py must verify every byte.
"""
import argparse
import json
import os
import struct
from pathlib import Path

from audit import load_target
from data_strip import (chunk_alignments, linker_stripped, offset_map, pool_item, rtti_base_lists, section_chunks,
                        stripped_layout, strip_objects, zero_fill_fingerprint)
from formats import Elf32
from sdk_build import compile_sdk
from setup import CONFIG, ROOT
from setup_compiler import setup_compiler
from tool_runner import run

SDA21 = 109
RISING_SUN = "https://github.com/lifewillbeokay/moh-rising-sun"


def relocations(elf):
    """Yield (target section index, offset, type, symbol, addend) for allocated targets."""
    symbols = list(elf.symbols())
    for section in elf.sections:
        if section["type"] != 4 or not elf.sections[section["info"]]["flags"] & 2:
            continue
        data = elf.contents(section)
        for offset in range(0, len(data), 12):
            where, info, addend = struct.unpack_from(">IIi", data, offset)
            yield section["info"], where, info & 255, symbols[info >> 8], addend


class Original:
    def __init__(self, elf):
        self.elf = elf
        self.symbols = list(elf.symbols())
        self.relocs = {where: (kind, symbol, addend) for _, where, kind, symbol, addend in relocations(elf)}
        # Target address -> [(location, kind)], to place sections that only
        # refer outward (an exception index points at its functions).
        self.referrers = {}
        for where, (kind, symbol, addend) in self.relocs.items():
            self.referrers.setdefault(symbol["address"] + addend, []).append((where, kind))
        self.section_of = lambda address: next(
            (s["name"] for s in elf.sections if s["flags"] & 2 and s["address"] <= address < s["address"] + s["size"]), None)
        self.files = [i for i, s in enumerate(self.symbols) if s["type"] == 4]

    def file_index(self, name, index=None):
        matches = [i for i in self.files if self.symbols[i]["name"] == name]
        if index is not None:
            if index not in matches:
                raise ValueError(f"Symbol {index} is not a file record for {name}")
            return index
        if len(matches) != 1:
            raise ValueError(f"{len(matches)} file records named {name}; pass --file-index")
        return matches[0]

    def locals_of(self, file_index):
        result = {}
        if file_index is None:
            return result  # A file with only global symbols has no record.
        for symbol in self.symbols[file_index + 1:]:
            if symbol["type"] == 4:
                break
            if symbol["binding"] == 0 and symbol["section"] and symbol["name"]:
                result.setdefault(symbol["name"], []).append(symbol)
        return result

    def globals(self, name):
        return [s for s in self.symbols if s["name"] == name and s["binding"] and s["section"]
                and s["type"] != 4 and s["section"] < 0xFF00]


def anchor(addresses, name, value):
    if addresses.setdefault(name, value) != value:
        raise ValueError(f"Inconsistent address for {name}: {addresses[name]:#x} vs {value:#x}")


def find(symbol, original, locals_):
    candidates = locals_.get(symbol["name"], []) if symbol["binding"] == 0 else original.globals(symbol["name"])
    if symbol["binding"] == 2 and symbol["type"] == 2 and not candidates:
        # CW emits member-template instances weak; the original kept a file-local copy.
        candidates = locals_.get(symbol["name"], [])
    if symbol["binding"] == 0 and not candidates:
        # MW numbers function statics per compilation: name$123.
        stem = symbol["name"].split("$", 1)[0]
        candidates = [s for key, items in locals_.items() if key.split("$", 1)[0] == stem for s in items]
        if len(candidates) > 1 and symbol["type"] == 1:
            # Two functions' statics of one name (UserInterface.cpp's two `buffer`s): the size tells them apart.
            candidates = [s for s in candidates if s["type"] == 1 and s["size"] == symbol["size"]]
    return candidates[0] if len(candidates) == 1 else None


CODE_SECTIONS = (".text", ".init")


def is_label(symbol):
    """An assembly file's entry point: a size-0 NOTYPE symbol."""
    return symbol["type"] == 0 and symbol["size"] == 0 and symbol["name"] and 0 < symbol["section"] < 0xFF00


def text_layout(obj, original, locals_, duplicates=(), file_duplicates=()):
    """Keep functions the original has; discard absent ones; reject size changes.

    A function whose original symbol is a size-0 NOTYPE label (an assembly
    file) is kept with its compiled size; the build compares its bytes.
    Named weak duplicates are dropped like discarded functions; the original's
    copy elsewhere is linked instead.

    Returns, per compiled code section index, its kept functions with their
    packed offsets, the discarded functions and the packed size.
    """
    layout, discarded = {}, []
    for code in (s for s in obj.sections if s["name"] in CODE_SECTIONS and s["size"]):
        functions = sorted((s for s in obj.symbols() if s["type"] == 2 and s["section"] == code["index"]),
                           key=lambda s: s["address"])
        kept, packed = [], 0
        for function in functions:
            if function["name"] in file_duplicates:
                continue
            if function["name"] in duplicates:
                if function["binding"] != 2:
                    raise ValueError(f"Weak duplicate is not weak in the compiled object: {function['name']}")
                continue
            target = find(function, original, locals_)
            absent = target is None and not (locals_.get(function["name"]) if function["binding"] == 0
                                             else original.globals(function["name"]))
            if target is not None and (target["size"] == function["size"] or is_label(target)):
                kept.append((function, packed))
                packed += function["size"]
            elif absent:
                discarded.append(function)
            else:
                raise ValueError(f"Function differs from the original: {function['name']}")
        layout[code["index"]] = (kept, packed)
    return layout, discarded


def pool_reference(obj, section, offset, target, pool):
    """Record the original address of the pool object a retained reference uses."""
    containing = [s for s in obj.symbols() if s["section"] == section["index"] and s["type"] == 1
                  and s["size"] and s["address"] <= offset < s["address"] + s["size"]]
    if len(containing) != 1:
        raise ValueError(f"Pool reference is not inside one compiler object: {section['name']}+{offset:#x}")
    start = containing[0]["address"]
    anchor(pool, (section["name"], start, pool_item(obj, section, start)), target - (offset - start))


def match(obj, original, file_index, duplicates=(), pooled=(), file_duplicates=(), dropped=(), zero_filled=()):
    """Return section addresses, external addresses and the stripped text layout.

    References into a pooled section are recorded per item in `pool` instead
    of placing the section. Relocations inside `dropped` objects (linker-
    stripped definitions) pin nothing. Nor do those inside `zero_filled`
    duplicates, which keep their place (the original linker zero-filled them).
    """
    symbols = list(obj.symbols())
    locals_ = original.locals_of(file_index)
    names = {s["index"]: s["name"] for s in obj.sections}
    addresses, externals, pool = {}, {}, {}
    layout, discarded = text_layout(obj, original, locals_, duplicates, file_duplicates)
    duplicates = set(duplicates) | set(file_duplicates)

    # Relocations inside a weak duplicate (a dropped virtual table's entries)
    # must not pin anything: the duplicate is not placed.
    dropped_spans = [(s["section"], s["address"], s["address"] + s["size"]) for s in symbols
                     if (s["name"] in duplicates or s["name"] in dropped) and s["section"] and s["section"] < 0xFF00]
    # Nor do the records of code the unit drops (a weak duplicate's exception-index
    # entry and table): their relocations point where the original linker kept
    # another file's records.
    kept_ranges = [(f["section"], f["address"], f["address"] + f["size"])
                   for kept, _ in layout.values() for f, _ in kept]
    foreign = foreign_records(obj, symbols, kept_ranges)
    dropped_spans += [(s["section"], s["address"], s["address"] + s["size"]) for s in symbols
                      if s["type"] == 1 and s["size"] and (s["section"], s["address"]) in foreign]

    def in_dropped(section, where):
        return any(section == d and a <= where < b for d, a, b in dropped_spans)
    zero_spans = {(s["section"], s["address"], s["address"] + s["size"]) for s in symbols
                  if s["name"] in zero_filled and s["section"] and s["section"] < 0xFF00}
    closing_spans = [span for span in dropped_spans if span not in zero_spans]

    # The section's address is that of its compiled start (a leading run of dropped
    # objects is trimmed later and adds to the address), so only the dropped spans
    # after its first placed object close up.
    first_placed = {}
    for s in symbols:
        if (s["type"] == 1 and s["size"] and s["section"] and s["section"] < 0xFF00
                and not in_dropped(s["section"], s["address"])):
            first_placed[s["section"]] = min(first_placed.get(s["section"], s["address"]), s["address"])

    closed = {}

    def close_up(section):
        """The data_strip layout of a data section whose dropped objects after its first placed one move away."""
        if section not in closed:
            data = obj.sections[section]
            bounds, _ = section_chunks(obj, data, [])
            first = first_placed.get(section)
            flags = [first is not None and first <= a and any(d == section and s == a for d, s, _ in closing_spans)
                     for a, _ in bounds]
            closed[section] = offset_map(bounds, flags, data["size"], chunk_alignments(obj, data, bounds))[1]
        return closed[section]

    def position(section, offset):
        """Offset after stripping: discarded code has no position, and the dropped
        records between placed objects of a data section (exception records of
        discarded code) close up, the kept objects keeping their alignment."""
        if section not in layout:
            if in_dropped(section, offset):
                return None
            return close_up(section)(offset)
        for function, packed in layout[section][0]:
            if function["address"] <= offset < function["address"] + function["size"]:
                return packed + offset - function["address"]
        return None

    # Named functions and objects anchor their sections.
    for symbol in symbols:
        if (symbol["section"] and symbol["section"] < 0xFF00 and symbol["type"] in (1, 2)
                and not symbol["name"].startswith("@") and names[symbol["section"]] not in pooled
                and symbol["name"] not in duplicates):
            target = find(symbol, original, locals_)
            offset = position(symbol["section"], symbol["address"])
            label = symbol["type"] == 2 and target is not None and is_label(target)
            if target is not None and (target["size"] == symbol["size"] or label) and offset is not None:
                anchor(addresses, names[symbol["section"]], target["address"] - offset)
    if not (any(names[i] in addresses for i in layout) if layout else addresses):
        # A data-only file (no compiled code) is placed by its named data objects.
        raise ValueError("No compiled function was found in the original file record"
                         if file_index is not None else "No compiled global function was found in the original")
    # Relocations pin the rest; repeat until no new section is placed.
    changed = True
    while changed:
        changed = False
        for section, where, kind, symbol, addend in relocations(obj):
            if in_dropped(section, where):
                continue
            base = addresses.get(names[section])
            where = position(section, where)
            if base is None or where is None or base + where not in original.relocs:
                continue
            okind, osymbol, oaddend = original.relocs[base + where]
            if okind != kind:
                raise ValueError(f"Relocation type differs at {base + where:#x}")
            target = osymbol["address"] + oaddend
            if symbol["section"] == 0 or symbol["name"] in duplicates:
                if osymbol["name"] and osymbol["name"] != symbol["name"] and not addend:
                    raise ValueError(f"Compiled code refers to {symbol['name']} where the original "
                                     f"refers to {osymbol['name']} (at {base + where:#x})")
                anchor(externals, symbol["name"], target - addend)
            elif symbol["section"] < 0xFF00 and names[symbol["section"]] in pooled:
                pool_reference(obj, obj.sections[symbol["section"]], symbol["address"] + addend, target, pool)
            elif symbol["section"] < 0xFF00:
                offset = position(symbol["section"], symbol["address"] + addend)
                if offset is None:
                    if section in layout:
                        raise ValueError(f"Kept code references discarded code at {base + where:#x}")
                    continue  # data of discarded code (e.g. a jump table), trimmed later
                name = names[symbol["section"]]
                if name not in addresses:
                    changed = True
                anchor(addresses, name, target - offset)
    # A section nothing placed refers to (extabindex) is pinned by its own
    # references to placed code: the original relocation from the section of
    # the same name to the same target fixes its base.
    for section, where, kind, symbol, addend in relocations(obj):
        name = names[section]
        if name in addresses or symbol["section"] not in layout or names[symbol["section"]] not in addresses:
            continue
        if in_dropped(section, where):
            continue
        offset = position(symbol["section"], symbol["address"] + addend)
        if offset is None:
            continue
        target = addresses[names[symbol["section"]]] + offset
        sources = [w for w, k in original.referrers.get(target, []) if k == kind and original.section_of(w) == name]
        packed = position(section, where)
        if len(sources) == 1 and packed is not None:
            anchor(addresses, name, sources[0] - packed)
            changed = True
    while changed:
        changed = False
        for section, where, kind, symbol, addend in relocations(obj):
            if in_dropped(section, where):
                continue
            base = addresses.get(names[section])
            where = position(section, where)
            if base is None or where is None or base + where not in original.relocs:
                continue
            okind, osymbol, oaddend = original.relocs[base + where]
            if (symbol["section"] and symbol["section"] < 0xFF00 and names[symbol["section"]] not in addresses
                    and names[symbol["section"]] not in pooled and symbol["name"] not in duplicates):
                offset = position(symbol["section"], symbol["address"] + addend)
                if offset is not None and okind == kind:
                    anchor(addresses, names[symbol["section"]], osymbol["address"] + oaddend - offset)
                    changed = True
    return addresses, externals, layout, discarded, pool


def referenced(obj, index, kept, addresses, duplicates=()):
    """Whether retained code, or a placed section, refers into a section.

    References to a weak duplicate do not count: they link to the original copy.
    """
    names = {s["index"]: s["name"] for s in obj.sections}
    for section, where, _, symbol, _ in relocations(obj):
        if symbol["section"] != index or symbol["name"] in duplicates:
            continue
        if names[section] in CODE_SECTIONS:
            if any(f["section"] == section and f["address"] <= where < f["address"] + f["size"] for f, _ in kept):
                return True
        elif names[section] in addresses:
            return True
    return False


def foreign_records(obj, symbols, kept_ranges):
    """(section, address) of the data objects owned by code the unit drops.

    An object whose first word is a relocation to code outside the kept
    functions is that code's record (an exception-index entry); numbered
    objects reached from it (the exception table it indexes) are its too.
    """
    code = {s["index"] for s in obj.sections if s["name"] in CODE_SECTIONS}
    data = {}
    for s in symbols:
        if s["type"] == 1 and s["size"] and s["section"] and s["section"] < 0xFF00 and s["section"] not in code:
            data.setdefault(s["section"], []).append(s)
    relocs = list(relocations(obj))
    owned = set()
    for section, where, _, symbol, addend in relocs:
        target = symbol["address"] + addend
        if (symbol["section"] in code and section in data
                and not any(symbol["section"] == c and a <= target < b for c, a, b in kept_ranges)):
            owned |= {(section, s["address"]) for s in data[section] if s["address"] == where}
    roots = list(owned)
    while roots:
        section, start = roots.pop()
        end = next(s["address"] + s["size"] for s in data[section] if s["address"] == start)
        for where_section, where, _, symbol, addend in relocs:
            if where_section != section or not start <= where < end:
                continue
            target = symbol["address"] + addend
            for s in data.get(symbol["section"], []):
                key = (symbol["section"], s["address"])
                if s["name"].startswith("@") and s["address"] <= target < s["address"] + s["size"] and key not in owned:
                    owned.add(key)
                    roots.append(key)
    return owned


def kept_span(obj, index, kept, original, locals_, base=None, duplicates=()):
    """Compiled [start, end) of objects the original kept, if MW trimmed the ends.

    Weak duplicates (a compiled copy of a weak table the original links from
    elsewhere) are never kept: references to them link to the original copy.
    Nor are linker-stripped records (passed with them), not even when the move
    to the section's end puts one where a numbered record of the same size
    follows in the original. Nor are the records of code this unit does not
    keep (discarded statics, file and weak duplicates): an object whose first
    word points at such code (its exception-index entry) and the numbered
    objects it reaches (its exception table) belong to that code.
    """
    symbols = list(obj.symbols())
    objects = [s for s in symbols if s["section"] == index and s["type"] == 1 and s["size"]]
    kept_ranges = [(f["section"], f["address"], f["address"] + f["size"]) for f, _ in kept]
    foreign = foreign_records(obj, symbols, kept_ranges)
    keep = {(s["address"], s["size"]) for s in objects
            if not s["name"].startswith("@") and s["name"] not in duplicates
            and find(s, original, locals_) is not None}
    if base is not None:
        # Compiler-numbered objects reached through a block base register
        # (a static initialiser's registration records, strings addressed as
        # ...rodata.0 + offset) or only through kept named data (a weak
        # table's type record and base list) have no relocation of their own
        # from kept code; keep one when the original file has a numbered
        # object of the same size at the placed address.
        numbered = {(s["address"], s["size"]) for items in locals_.values() for s in items
                    if s["name"].startswith("@")}
        keep |= {(s["address"], s["size"]) for s in objects
                 if s["name"].startswith("@") and s["name"] not in duplicates
                 and (index, s["address"]) not in foreign
                 and (base + s["address"], s["size"]) in numbered}
    roots = [(f["section"], f["address"], f["address"] + f["size"]) for f, _ in kept]
    # What the kept named objects reach is kept: a weak table without a function of this
    # unit (CScreenFlash's) still brings its type record's base list, which the address
    # test above misses when a dropped object stands before it.
    roots += [(index, s["address"], s["address"] + s["size"]) for s in objects
              if not s["name"].startswith("@") and (s["address"], s["size"]) in keep]
    # Objects that point at kept code (exception-index entries) are kept too,
    # unless they belong to dropped code (its exception table naming a kept
    # destructor).
    if not objects:
        # No objects to trim by (a .ctors entry): kept whole if it points at kept code.
        if any(where_section == index and any(symbol["section"] == c and a <= symbol["address"] + addend < b
                                              for c, a, b in kept_ranges)
               for where_section, _, _, symbol, addend in relocations(obj)):
            return 0, obj.sections[index]["size"], []
        return None
    by_section = {}
    for s in symbols:
        if s["type"] == 1 and s["size"] and s["section"] and s["section"] < 0xFF00:
            by_section.setdefault(s["section"], []).append(s)
    for where_section, where, _, symbol, addend in relocations(obj):
        target = symbol["address"] + addend
        if any(symbol["section"] == c and a <= target < b for c, a, b in kept_ranges):
            for s in by_section.get(where_section, []):
                if (s["address"] <= where < s["address"] + s["size"] and s["name"] not in duplicates
                        and (where_section, s["address"]) not in foreign):
                    if where_section == index:
                        keep.add((s["address"], s["size"]))
                    roots.append((where_section, s["address"], s["address"] + s["size"]))
    visited = set()
    while roots:
        section, start, end = roots.pop()
        for where_section, where, _, symbol, addend in relocations(obj):
            if where_section != section or not start <= where < end:
                continue
            target = symbol["address"] + addend
            if symbol["section"] != index:
                # Follow kept data through other sections too (a class's
                # virtual table -> its .sdata type record -> its hierarchy).
                for s in by_section.get(symbol["section"], []):
                    key = (symbol["section"], s["address"])
                    if s["address"] <= target < s["address"] + s["size"] and key not in visited:
                        visited.add(key)
                        roots.append((symbol["section"], s["address"], s["address"] + s["size"]))
                continue
            for s in objects:
                if (s["address"] <= target < s["address"] + s["size"] and (s["address"], s["size"]) not in keep
                        and s["name"] not in duplicates):
                    keep.add((s["address"], s["size"]))
                    roots.append((index, s["address"], s["address"] + s["size"]))
    if not keep:
        return None
    start, end = min(a for a, _ in keep), max(a + n for a, n in keep)
    # Records of dropped code between kept ones (exception tables of a
    # discarded function or weak duplicate) become stripped objects.
    inner = sorted((s["address"], s["name"]) for s in objects
                   if start <= s["address"] < end and (s["address"], s["size"]) not in keep)
    return start, end, [name for _, name in inner]


def compare_functions(obj, original, file_index):
    """Print compiled vs original function layout to diagnose a failed match."""
    locals_ = original.locals_of(file_index)
    for symbol in sorted(obj.symbols(), key=lambda s: s["address"]):
        if symbol["type"] != 2 or not symbol["section"]:
            continue
        found = locals_.get(symbol["name"], []) if symbol["binding"] == 0 else original.globals(symbol["name"])
        where = ", ".join(f"{s['address']:#x} size {s['size']}" for s in found) or "absent"
        flag = "" if len(found) == 1 and found[0]["size"] == symbol["size"] else "  <--"
        print(f"  +{symbol['address']:#06x} size {symbol['size']:5}  {symbol['name']:40} original: {where}{flag}")


def adapted_from(like, reference, unit_id, config=CONFIG, root=ROOT):
    """The provenance a --like template gives a drafted unit. Only a template
    from outside this project (a Rising Sun manifest) is a source the unit was
    adapted from; a template from config/ or from anywhere else in this
    repository (an agent's copy under scratch/) only lends compiler settings,
    and re-porting a unit keeps its own recorded provenance."""
    if "id" not in reference:
        return None
    path = like.resolve()
    if not (path.is_relative_to(config.resolve()) or path.is_relative_to(root.resolve())):
        return {"repository": RISING_SUN, "manifest": like.name}
    if reference["id"] == unit_id:
        return reference.get("adapted_from")
    return None


def foreign_type_records(obj, original, file_index):
    """Compiled type records (`__RTTI__`) whose copies only other files' records hold.

    MW emits a class's type record file-local wherever its table is emitted. A
    unit that drops a weak table (another file's copy is linked) still compiles
    the record, between its own `.sdata` objects; the original linker dropped
    that copy too, and its name exists only as other files' locals, so it is
    neither a weak nor a file duplicate. Such records (and, through
    `rtti_base_lists`, their base lists) are dropped like linker-stripped
    objects: they pin nothing and are drafted as `stripped_objects`."""
    if file_index is None:
        return set()
    own = original.locals_of(file_index)
    elsewhere = {s["name"] for s in original.symbols if s["binding"] == 0 and s["section"]
                 and s["name"].startswith("__RTTI__")}
    return {s["name"] for s in obj.symbols() if s["type"] == 1 and s["binding"] == 0 and 0 < s["section"] < 0xFF00
            and s["name"].startswith("__RTTI__") and s["name"] not in own and s["name"] in elsewhere
            and not original.globals(s["name"])}


def owned_elsewhere(unit_id):
    """[start, end) original ranges other configured units place or refer to as pool items."""
    project = json.loads((CONFIG / "project.json").read_text())
    ranges = []
    for name in project["units"]:
        unit = json.loads((CONFIG / name).read_text())
        if unit["id"] == unit_id:
            continue
        ranges += [(int(s["address"], 16), int(s["address"], 16) + s["size"]) for s in unit["sections"]]
        ranges += [(int(r["address"], 16), int(r["address"], 16) + r["size"]) for r in unit.get("pool_references", [])]
    return ranges


def pool_run(obj, section, pool, elf, owned):
    """The longest run of a pooled section's own objects that equals the original: (start, end, base) or None.

    Candidate bases come from the section's pool references (original address -
    compiled offset). A run is whole compiler objects with their padding, equal
    to the original bytes at base + offset, inside the original section of the
    same name, outside ranges other units place or pool-reference, and holding
    no pool reference whose original address is elsewhere."""
    objects = sorted(s["address"] for s in obj.symbols() if s["section"] == section["index"] and s["type"] == 1
                     and s["size"])
    if not objects or section["type"] != 1:
        return None
    bounds = list(zip(objects, objects[1:] + [section["size"]]))
    references = {start: address for (name, start, _), address in pool.items() if name == section["name"]}
    compiled = obj.contents(section)
    best = None
    for base in sorted({address - start for start, address in references.items()}):
        target = next((s for s in elf.sections if s["name"] == section["name"] and s["flags"] & 2
                       and s["address"] <= base + objects[0] and base + section["size"] <= s["address"] + s["size"]),
                      None)
        if target is None:
            continue
        original = elf.contents(target)

        def own(a, b):
            at = base + a - target["address"]
            return (compiled[a:b] == original[at:at + b - a]
                    and not any(x < base + b and base + a < y for x, y in owned)
                    and all(references[r] == base + r for r in references if a <= r < b))
        run_start = None
        for a, b in bounds + [(section["size"], None)]:
            if b is not None and own(a, b):
                run_start = a if run_start is None else run_start
                continue
            if run_start is not None and (best is None or a - run_start > best[1] - best[0]):
                best = (run_start, a, base)
            run_start = None
    return best


def resolve_externals(undefined, externals, original, locals_):
    """Give each undefined name the address it links to: a single original global, or else this file's own static.

    A file static (or static function) that only file-duplicate code uses is not anchored by matching retained code;
    its file record still names it, so it links there as a local external (decision (cn))."""
    for name in undefined:
        if name in externals:
            continue
        if len(original.globals(name)) == 1:
            externals[name] = original.globals(name)[0]["address"]
        elif not original.globals(name) and len(locals_.get(name, [])) == 1:
            externals[name] = locals_[name][0]["address"]
    return externals


def draft(args):
    reference = json.loads(Path(args.like).read_text()) if args.like else {}
    unit = {"id": args.id, "source": args.source, "category": args.category,
            "compiler_family": "GC", "compiler_version": args.compiler or reference["compiler_version"],
            "compiler_flags": reference.get("compiler_flags", []), "include_dirs": reference.get("include_dirs", []),
            "strip_unused": False}
    if "source_root" in reference:
        unit["source_root"] = reference["source_root"]
    if args.leading_filler:
        unit["leading_filler"] = args.leading_filler
    if args.define:
        names = tuple(f"-D{d.split('=')[0]}=" for d in args.define)
        unit["compiler_flags"] = [f for f in unit["compiler_flags"] if not f.startswith(names)]
        unit["compiler_flags"] += [f"-D{d}" for d in args.define]
    _, elf = load_target()
    original = Original(elf)
    file_index = None if args.no_file_record else original.file_index(args.original_file or Path(args.source).name, args.file_index)
    work = ROOT / os.environ.get("SCRATCH_WORK", "scratch") / "port" / args.id  # per-agent with SCRATCH_WORK
    work.mkdir(parents=True, exist_ok=True)
    compiler, wrapper = setup_compiler(unit["compiler_version"], "GC")
    compile_sdk(unit, compiler, wrapper, work, lambda stage, *a: run(a, work, work / f"{stage}.log"))
    obj = Elf32((work / "compiled.o").read_bytes())
    stubs = set()
    if args.linker_stripped:
        # Classes the original linker removed whole: move their objects to the
        # end of their sections, as the build does, and match the rest.
        names = {s["name"]: s for s in obj.symbols() if s["section"] and s["section"] < 0xFF00}
        spec = {"functions": [n for n in args.linker_stripped if n in names and names[n]["type"] == 2],
                "objects": [n for n in args.linker_stripped if n in names and names[n]["type"] == 1]}
        if len(spec["functions"]) + len(spec["objects"]) != len(args.linker_stripped):
            raise ValueError("A linker-stripped name is not a compiled function or data object")
        unit["linker_stripped"] = {k: v for k, v in spec.items() if v}
        data_sections = [{"name": s["name"], "size": s["size"]} for s in obj.sections
                         if s["flags"] & 2 and s["size"] and s["name"] not in CODE_SECTIONS]
        obj = Elf32(strip_objects((work / "compiled.o").read_bytes(),
                                  {"strip_unused": True, "linker_stripped": unit["linker_stripped"],
                                   "sections": data_sections}, check_kept=False))
        _, objects = linker_stripped(obj, unit)
        stubs = {s["name"] for s in objects}
    # A duplicate RTTI record's base list goes with it (nothing else refers to it).
    stubs |= rtti_base_lists(obj, set(args.weak_duplicate) | set(args.file_duplicate))
    foreign = foreign_type_records(obj, original, file_index)
    stubs |= foreign | rtti_base_lists(obj, foreign)
    try:
        if not set(args.zero_fill) <= set(args.weak_duplicate) | set(args.file_duplicate):
            raise ValueError("A zero-filled object must be a weak or file duplicate")
        addresses, externals, layout, discarded, pool = match(obj, original, file_index, set(args.weak_duplicate),
                                                             set(args.pool), set(args.file_duplicate), stubs,
                                                             set(args.zero_fill))
        kept = [k for kept_, _ in layout.values() for k in kept_]
    except ValueError:
        compare_functions(obj, original, file_index)
        raise
    sections, stripped = [], []
    dropped = discarded or args.weak_duplicate or args.file_duplicate
    duplicates = set(args.weak_duplicate) | set(args.file_duplicate)
    if stubs and not {f["name"] for f in discarded} >= set(unit.get("linker_stripped", {}).get("functions", [])):
        raise ValueError("A linker-stripped function is in the original")
    owned = owned_elsewhere(args.id) if args.pool_run else []
    compiled_obj = Elf32((work / "compiled.o").read_bytes())
    for section in obj.sections:
        if section["name"] in args.pool_run and section["name"] in args.pool:
            # Place the pool's own run of objects; the other items stay pool references.
            run_ = pool_run(obj, section, pool, elf, owned)
            if run_ is None:
                raise ValueError(f"No run of own objects equals the original: {section['name']}")
            start, end, base = run_
            entry = {"name": section["name"], "address": hex(base + start), "size": end - start,
                     "type": section["type"], "linked_offset": start, "linked_size": section["size"]}
            if section["alignment"] == 8 and base % 8 == 4:
                entry["input_alignment"] = 4
            sections.append(entry)
            pool = {key: address for key, address in pool.items()
                    if key[0] != section["name"] or not start <= key[1] < end}
            continue
        if not section["flags"] & 2 or not section["size"] or section["name"] in args.pool:
            continue
        if section["name"] not in addresses:
            if dropped and not referenced(obj, section["index"], kept, addresses, duplicates):
                stripped.append(section["name"])
                continue
            raise ValueError(f"Could not place compiled section {section['name']}")
        if section["index"] in layout:
            if not layout[section["index"]][0]:
                raise ValueError(f"Code section {section['name']} has no original function")
            sections.append({"name": section["name"], "address": hex(addresses[section["name"]]),
                             "size": layout[section["index"]][1], "type": 1})
            continue
        span = kept_span(obj, section["index"], kept, original, original.locals_of(file_index),
                         addresses[section["name"]], duplicates | stubs)
        if span is None and dropped:
            stripped.append(section["name"])
            continue
        start, end, inner = span if span and dropped else (0, section["size"], [])
        inner = [name for name in inner if name not in args.zero_fill]  # kept in place as zeros
        # Kept objects move down past stripped ones, keeping the alignment their compiled
        # offsets give (data_strip lays out the compiler output, before linker-stripped
        # objects move, so the layout is taken from compiled.o).
        linked_size, kept_start, kept_end = section["size"], start, end
        if inner:
            raw = next(s for s in compiled_obj.sections if s["name"] == section["name"])
            raw_objects = {o["name"]: o for o in compiled_obj.symbols() if o["section"] == raw["index"]
                           and o["type"] == 1 and o["size"]}
            moved = sorted({n for n in raw_objects if n in stubs} - set(inner))
            remap, linked_size = stripped_layout(compiled_obj, raw, inner + moved)

            def at_compiled(offset):
                held = next(o for o in obj.symbols() if o["section"] == section["index"] and o["type"] == 1
                            and o["size"] and o["address"] <= offset < o["address"] + o["size"])
                return raw_objects[held["name"]]["address"] + offset - held["address"]
            kept_start, kept_end = remap(at_compiled(start)), remap(at_compiled(end - 1)) + 1
        entry = {"name": section["name"], "address": hex(addresses[section["name"]] + start),
                 "size": kept_end - kept_start, "type": section["type"]}
        if (start, end) != (0, section["size"]) or inner:
            entry.update(linked_offset=kept_start, linked_size=linked_size)
        if inner:
            entry["stripped_objects"] = inner
        if section["alignment"] == 8 and addresses[section["name"]] % 8 == 4:
            entry["input_alignment"] = 4  # MW's linker placed it at 4 mod 8.
        elif section["type"] == 8 and addresses[section["name"]] % min(section["alignment"], 4):
            # MW packs one-byte function-static guards at odd .sbss addresses.
            entry["input_alignment"] = 1 if addresses[section["name"]] % 2 else 2
        sections.append(entry)
    code = [(int(c["address"], 16), int(c["address"], 16) + c["size"]) for c in sections if c["name"] in CODE_SECTIONS]
    functions = [{"name": s["name"], "address": hex(s["address"]), "size": s["size"], "binding": s["binding"]}
                 for s in original.symbols if s["type"] == 2 and s["section"]
                 and any(a <= s["address"] < b for a, b in code)]
    label_functions = []
    for index, (kept_, _) in layout.items():
        for function, packed in kept_:
            target = find(function, original, original.locals_of(file_index))
            if is_label(target):
                label_functions.append({"name": function["name"],
                                        "address": hex(addresses[obj.sections[index]["name"]] + packed),
                                        "size": function["size"], "binding": target["binding"]})
    obj_symbols = list(obj.symbols())
    undefined = sorted({s["name"] for s in obj_symbols if s["binding"] and not s["section"] and s["name"]}
                       | duplicates)
    locals_ = original.locals_of(file_index)
    resolve_externals(undefined, externals, original, locals_)
    unit["strip_unused"] = bool(dropped)
    sda = sorted({symbol["name"] for _, _, kind, symbol, _ in relocations(obj) if kind == SDA21 and not symbol["section"]})
    unit.update(
        sections=sections, functions=functions,
        externals={name: hex(externals[name]) for name in undefined if name in externals},
        undefined_in_discarded_code=[name for name in undefined if name not in externals],
        discarded_functions=[f["name"] for f in discarded],
        upstream=dict(reference.get("upstream", {}), **({"path": args.upstream_path} if args.upstream_path else {})),
        local_externals=sorted(n for n in externals if n in undefined and n in locals_ and not original.globals(n)),
        discarded_local_functions=[f["name"] for f in discarded if f["binding"] == 0], sda_externals=sda)
    if file_index is not None:
        unit.update(original_file=original.symbols[file_index]["name"], original_file_index=file_index)
    if not code:
        unit["data_only"] = True
    else:
        unit["discarded_local_functions"] = []
    if label_functions:
        unit["label_functions"] = label_functions
    if stripped:
        unit["stripped_sections"] = stripped
    if args.weak_duplicate:
        unit["weak_duplicates"] = sorted(args.weak_duplicate)
    if args.file_duplicate:
        unit["file_duplicates"] = sorted(args.file_duplicate)
    if args.rooted_local:
        unit["rooted_locals"] = sorted(args.rooted_local)
    weak_locals = sorted(f["name"] for f, _ in kept if f["binding"] == 2 and f["type"] == 2
                         and not original.globals(f["name"]))
    if weak_locals:
        unit["weak_locals"] = weak_locals
    if [name for name in args.pool if name not in args.pool_run]:
        unit["pooled_sections"] = [name for name in args.pool if name not in args.pool_run]
    if pool:
        unit["pool_references"] = [{"section": name, "offset": start, "size": size, "address": hex(address)}
                                   for (name, start, size), address in sorted(pool.items())]
    if args.like:
        adapted = adapted_from(Path(args.like), reference, args.id)
        if adapted:
            unit["adapted_from"] = adapted
    output = CONFIG / f"{args.id}.json"
    output.write_text(json.dumps(unit, indent=2) + "\n")
    compiled = Elf32((work / "compiled.o").read_bytes())
    symbols = {s["name"]: s for s in compiled.symbols() if s["type"] == 1 and s["section"] and s["section"] < 0xFF00}
    for name in args.zero_fill:
        # The checked-in list (data_strip.ZERO_FILLS) names the compiler output the build expects.
        print("Zero fill entry for config/GMFE69/zero_fills.json: " + json.dumps(
            {"unit": args.id, "section": compiled.sections[symbols[name]["section"]]["name"], "object": name,
             "size": symbols[name]["size"], "compiled_sha256": zero_fill_fingerprint(compiled, symbols[name])}))
    placed = functions + label_functions
    print(f"Drafted {output.relative_to(ROOT)}: {len(placed)} functions, "
          f"{sum(f['size'] for f in placed)} code bytes at " + ", ".join(hex(a) for a, _ in code))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("id")
    parser.add_argument("source", help="Source path relative to the repository root")
    parser.add_argument("--like", help="Existing manifest to copy compiler settings and provenance from")
    parser.add_argument("--original-file", help="Original file-record name (default: source basename)")
    parser.add_argument("--file-index", type=int)
    parser.add_argument("--no-file-record", action="store_true",
                        help="The original has no file record for this source (only global symbols)")
    parser.add_argument("--compiler")
    parser.add_argument("--define", action="append", help="Replace or add a -D definition, e.g. SDK_REVISION=0")
    parser.add_argument("--category", default="restored_library")
    parser.add_argument("--weak-duplicate", action="append", default=[],
                        help="A weak function or data object (a vtable) this unit compiles whose original copy came from another file")
    parser.add_argument("--file-duplicate", action="append", default=[],
                        help="A function this unit compiles whose original copy another unit of the same file places")
    parser.add_argument("--rooted-local", action="append", default=[],
                        help="A file-local function this unit places that nothing in it calls (kept through stripping)")
    parser.add_argument("--pool", action="append", default=[],
                        help="A compiler data section whose items link at their original pool addresses")
    parser.add_argument("--pool-run", action="append", default=[],
                        help="A --pool section that places its longest run of own objects equal to the original")
    parser.add_argument("--zero-fill", action="append", default=[],
                        help="A weak or file duplicate the original linker kept in place as zeros")
    parser.add_argument("--linker-stripped", action="append", default=[],
                        help="A function or data object (vtable, RTTI record) of a class the original linker removed whole")
    parser.add_argument("--leading-filler", type=int,
                        help="Bytes of the file's earlier .bss that set this fragment's .bss alignment phase")
    parser.add_argument("--upstream-path", help="Path of the source in the upstream repository")
    draft(parser.parse_args())
