#!/usr/bin/env python3
"""add_probes.py: put test code into the original image.

Each source file given is compiled with small data turned off, its symbols are resolved
against the original image, its code and data go into a new load segment where the arena
used to start, and the first instruction of each function it replaces becomes a branch to
the new one. Everything else stays original.

    add_probes.py FILE... [--output ELF] [--define NAME=VALUE] [--include DIR]   (default build/linked/Moh2RelGC_linked.elf)
    add_probes.py --coverage FILE...        log "COVER name" when a replaced function first runs

A file names the functions it replaces with lines "// replaces: MANGLED_NAME" (or "// replaces-if NAME:
MANGLED_NAME", only when --define NAME is given), defines it wants in every file with lines
"// define: NAME[=VALUE]" (as --define), and its compiler
settings with a first line "// settings: config/GMFE69/UNIT.json" (default: ipad.json). It may be
one of research/probes/*.cpp, the output of input_script.py, or a changed copy of a game file:
that is the way to test a change that alters a function's size without relinking the game.
docs/Emulator.md has the method.
"""
import argparse, bisect, collections, json, os, re, struct, sys, tempfile
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "research/tools"), str(ROOT / "tools")]
import fast
from formats import Elf32

ADDR32, ADDR16_LO, ADDR16_HI, ADDR16_HA, REL24, REL14, REL32, SDA21 = 1, 4, 5, 6, 10, 11, 26, 109
UADDR32 = 24  # unaligned ADDR32: debug info of probes with asm functions or file statics
SKIP_SECTIONS = {"extab", "extabindex", ".comment", ".ctors", ".dtors"}
ARENA_LO_HI, ARENA_LO_LO = 0x801104bc, 0x801104c0  # lis/addi of __ArenaLo in OSInit.
ARENA_STACK_HI, ARENA_STACK_LO = 0x801104f4, 0x801104f8  # lis/addi of _stack_addr in OSInit.
LOOSE = set()  # Symbols matched by name and class only, since a probe's parameter types differed.


def original_symbols(elf):
    exact, by_base, prefixes = {}, collections.defaultdict(set), collections.defaultdict(set)
    every = collections.defaultdict(set)
    for s in elf.symbols():
        name, addr = s["name"], s["address"]
        if not name or not s["section"] or name.startswith(("@", "...")):
            continue
        exact.setdefault(name, addr)
        every[name].add(addr)
        if "$" in name:
            by_base[name.split("$")[0]].add(addr)
        m = re.match(r"(.+?__(?:\d+\w+?|Q\d\w+?)?)[FC]", name)
        if m:
            prefixes[loose_key(name)].add(addr)
    return exact, by_base, prefixes, every


def original_references(elf):
    """(address of the reference, address it refers to) for every original relocation."""
    symbols = list(elf.symbols())
    refs = []
    for sec in elf.sections:
        if sec["type"] != 4 or not sec["name"].startswith((".rela.text", ".rela.init")):
            continue
        data = elf.contents(sec)
        for off in range(0, len(data), 12):
            where, info, addend = struct.unpack_from(">IIi", data, off)
            refs.append((where, symbols[info >> 8]["address"] + addend))
    return sorted(refs)


def references_in(refs, start, size):
    low = bisect.bisect_left(refs, (start, 0))
    high = bisect.bisect_left(refs, (start + size, 0))
    return [target for _, target in refs[low:high]]


def choose_address(candidates, hints):
    """Pick among file-local symbols sharing a name: the one the original function uses or is nearest."""
    candidates = sorted(candidates)
    if not hints:
        return candidates[0]
    return min(candidates, key=lambda c: min(abs(c - h) for h in hints))


def loose_key(name):
    """A mangled name without its parameter types: probes use their own views of types."""
    m = re.match(r"(.+?)__(\d+)(\w+)", name)
    if m and m[1]:
        return f"{m[1]}__{m[2]}{m[3][:int(m[2])]}"
    m = re.match(r"(.+?)__F", name)
    return f"{m[1]}__F" if m else name


class Unit:
    """One compiled probe, with its sections placed at load addresses."""
    def __init__(self, path, base):
        self.elf = Elf32(Path(path).read_bytes())
        self.place, self.blob = {}, bytearray()
        self.base = base
        for i, sec in enumerate(self.elf.sections):
            if sec["type"] not in (1, 8) or sec["name"] in SKIP_SECTIONS or not sec["size"]:
                continue
            align = max(sec["alignment"], 4)
            while (base + len(self.blob)) % align:
                self.blob.append(0)
            self.place[i] = base + len(self.blob)
            self.blob += self.elf.contents(sec) if sec["type"] == 1 else bytes(sec["size"])
        self.symbols = list(self.elf.symbols())
        self.relocs = []
        for sec in self.elf.sections:
            if sec["type"] == 4 and sec["info"] in self.place:
                data = self.elf.contents(sec)
                for off in range(0, len(data), 12):
                    where, info, addend = struct.unpack_from(">IIi", data, off)
                    self.relocs.append((sec["info"], where, info & 255, self.symbols[info >> 8], addend))
        self.funcs = {}
        for s in self.symbols:
            if s["name"] and s["section"] in self.place and s["size"] and s["type"] == 2:
                self.funcs[s["name"]] = (s["section"], s["address"], s["size"])
        self.hints = []  # What the original versions of this probe's functions refer to.


def resolve(sym, unit, wanted, orig):
    """The address of a symbol, or None. Own copies are used only for what's being linked."""
    exact, by_base, loose, every = orig
    name = sym["name"]
    defined = sym["section"] in unit.place
    if defined and (not name or name.startswith("@") or name in wanted):
        return unit.place[sym["section"]] + sym["address"]
    if name in exact:
        return choose_address(every[name], unit.hints) if unit.hints else exact[name]
    if "$" in name:
        hits = by_base.get(name.split("$")[0], ())
        if len(hits) == 1:
            return next(iter(hits))
    if defined:
        return unit.place[sym["section"]] + sym["address"]
    hits = loose.get(loose_key(name), ())
    if len(hits) == 1:
        LOOSE.add(name)
        return next(iter(hits))
    return None


def reachable(unit, name, wanted, orig):
    """Unresolved symbols a function can reach through the probe's own code."""
    seen, missing, todo = set(), set(), [name]
    while todo:
        f = todo.pop()
        if f in seen or f not in unit.funcs:
            continue
        seen.add(f)
        sec, start, size = unit.funcs[f]
        for rsec, where, kind, sym, addend in unit.relocs:
            if rsec != sec or not start <= where < start + size:
                continue
            if kind == SDA21 and sym["name"]:
                missing.add("small data: " + sym["name"])
            target = resolve(sym, unit, wanted, orig)
            if target is None:
                missing.add(sym["name"])
            elif sym["name"] in unit.funcs and sym["section"] in unit.place and target == unit.place[sym["section"]] + sym["address"]:
                todo.append(sym["name"])
    return missing


def apply_relocs(unit, wanted, orig):
    unresolved = 0
    for sec, where, kind, sym, addend in unit.relocs:
        target = resolve(sym, unit, wanted, orig)
        if target is None:
            unresolved += 1
            continue
        value = target + addend
        pos = unit.place[sec] - unit.base + where
        here = unit.base + pos
        if kind in (ADDR32, UADDR32):
            struct.pack_into(">I", unit.blob, pos, value & 0xffffffff)
        elif kind == ADDR16_LO:
            struct.pack_into(">H", unit.blob, pos, value & 0xffff)
        elif kind == ADDR16_HI:
            struct.pack_into(">H", unit.blob, pos, (value >> 16) & 0xffff)
        elif kind == ADDR16_HA:
            struct.pack_into(">H", unit.blob, pos, ((value + 0x8000) >> 16) & 0xffff)
        elif kind == REL24:
            word = struct.unpack_from(">I", unit.blob, pos)[0]
            struct.pack_into(">I", unit.blob, pos, (word & 0xfc000003) | ((value - here) & 0x03fffffc))
        elif kind == REL14:
            word = struct.unpack_from(">I", unit.blob, pos)[0]
            struct.pack_into(">I", unit.blob, pos, (word & 0xffff0003) | ((value - here) & 0xfffc))
        elif kind == REL32:
            struct.pack_into(">I", unit.blob, pos, (value - here) & 0xffffffff)
        elif kind != SDA21:
            raise ValueError(f"relocation type {kind} on {sym['name']}")
    return unresolved


def compile_probe(path, text, settings, work, include=()):
    template = dict(json.load(open(ROOT / settings)))
    template["include_dirs"] = list(template.get("include_dirs", [])) + list(include)
    # With pooling on, neighbouring globals are reached from a section anchor plus fixed
    # offsets, which would leave the probe using a private copy instead of the original's.
    template["compiler_flags"] = list(template["compiler_flags"]) + ["-sdata", "0", "-sdata2", "0", "-pool", "off"]
    os.environ["SUFFIX"] = Path(path).suffix.lstrip(".")
    return fast.compile_object(template, text, work)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("files", nargs="+", metavar="FILE")
    ap.add_argument("--coverage", action="store_true",
                    help="enter each replaced function through a stub that logs 'COVER name' with OSReport on its first call")
    ap.add_argument("--output", default="build/linked/Moh2RelGC_linked.elf")
    ap.add_argument("--define", action="append", default=[], metavar="NAME[=VALUE]",
                    help="#define NAME VALUE in every file (after its first line), e.g. PT_PICTURES=100,200")
    ap.add_argument("--include", action="append", default=[], metavar="DIR",
                    help="another include directory for every file, after its settings' (relative to the repository)")
    args = ap.parse_args()
    # A file can ask for defines in every file with lines "// define: NAME[=VALUE]" (input_script.py's
    # `trace N` gives the parity trace PT_EVERY=N).
    for f in args.files:
        for d in re.findall(r"^//\s*define:\s*(\S+)", Path(f).read_text(), re.M):
            if d not in args.define:
                args.define.append(d)
    defines = "".join("#define %s %s\n" % tuple((d.split("=", 1) + ["1"])[:2]) for d in args.define)
    files = [Path(f).resolve() for f in args.files]
    os.chdir(ROOT)
    original = Path(fast.ELF).read_bytes()
    orig_elf = Elf32(original)
    orig = original_symbols(orig_elf)
    sizes = {s["name"]: s["size"] for s in reversed(list(orig_elf.symbols())) if s["type"] == 2 and s["name"]}
    refs = original_references(orig_elf)
    arena = (orig[0]["__ArenaLo"] + 31) & ~31
    blob, patches, names, unresolved = bytearray(), [], {}, 0
    for path in files:
        text = path.read_text()
        first = text.splitlines()[0]
        if defines:
            text = first + "\n" + defines + text[len(first) + 1:]
        settings = first.split("settings:")[1].strip() if "settings:" in first else "config/GMFE69/ipad.json"
        wanted = set(re.findall(r"^//\s*replaces:\s*(\S+)", text, re.M))
        defined = {d.split("=", 1)[0] for d in args.define}
        wanted |= {f for name, f in re.findall(r"^//\s*replaces-if\s+(\S+):\s*(\S+)", text, re.M) if name in defined}
        if not wanted or wanted - sizes.keys():
            raise SystemExit(f"{path}: no '// replaces:' line" if not wanted else
                             f"{path}: not in the original: {' '.join(sorted(wanted - sizes.keys()))}")
        with tempfile.TemporaryDirectory() as work:
            obj, log = compile_probe(path, text, settings, work, args.include)
            if not obj:
                raise SystemExit(f"{path} does not compile:\n{log}")
            while (arena + len(blob)) % 32:
                blob.append(0)
            unit = Unit(obj, arena + len(blob))
        unit.hints = [t for f in sorted(wanted) for t in references_in(refs, orig[0][f], sizes[f])]
        for f in sorted(wanted):
            if f not in unit.funcs:
                raise SystemExit(f"{path} does not define {f}")
            missing = reachable(unit, f, wanted, orig)
            if missing:
                raise SystemExit(f"{path}: {f} reaches undefined names: {'; '.join(sorted(missing))}")
            section, start, _ = unit.funcs[f]
            patches.append((orig[0][f], unit.place[section] + start))
            names[orig[0][f]] = f
        unresolved += apply_relocs(unit, wanted, orig)
        blob += unit.blob
    print(f"replaced {len(patches)} functions; segment {len(blob):,} bytes; {len(LOOSE)} symbols matched loosely; "
          f"{unresolved} unresolved references outside reachable code")
    if args.coverage:
        patches = coverage_stubs(patches, names, orig[0]["OSReport"], arena, blob)
    write_elf(original, orig_elf, patches, arena, blob, args.output)


def coverage_stubs(patches, names, osreport, arena, blob):
    """Route each patch in `names` through a stub that reports the new function's first call.

    The stub tests its flag byte, and on the first call saves the argument registers
    (r3-r10, f1-f8, CR), calls OSReport("COVER name\n"), restores them and branches on to
    the new function. r11, r12 and r0 are free at a function's entry. Appends to `blob`."""
    def ha(v):
        return ((v + 0x8000) >> 16) & 0xffff

    def d_form(op, rd, ra, imm):
        return (op << 26) | (rd << 21) | (ra << 16) | (imm & 0xffff)
    STUB = 53 * 4
    while (arena + len(blob)) % 32:
        blob.append(0)
    todo = [(a, t) for a, t in patches if a in names]
    base = arena + len(blob)
    strings = base + STUB * len(todo)
    text, out = bytearray(), []
    pool = bytearray()
    entries = []
    for addr, target in todo:
        entries.append((addr, target, len(pool)))
        pool += f"COVER {names[addr]}\n".encode() + b"\0"
    while len(pool) % 4:
        pool.append(0)
    flag_base = strings + len(pool)
    for i, (addr, target, soff) in enumerate(entries):
        here = base + len(text)
        flag, string = flag_base + i, strings + soff
        code = [d_form(15, 11, 0, ha(flag)), d_form(34, 12, 11, flag), d_form(11, 0, 12, 0)]
        go = len(code)  # patched below: bne to the final branch
        code += [0, d_form(14, 12, 0, 1), d_form(38, 12, 11, flag),
                 d_form(37, 1, 1, -0x80), 0x7C0802A6, d_form(36, 0, 1, 0x84), 0x7D800026, d_form(36, 12, 1, 0x6c)]
        code += [d_form(36, r, 1, 8 + 4 * (r - 3)) for r in range(3, 11)]
        code += [d_form(54, f, 1, 0x28 + 8 * (f - 1)) for f in range(1, 9)]
        code += [d_form(15, 3, 0, ha(string)), d_form(14, 3, 3, string), 0x4CC63182]
        call = here + 4 * len(code)
        code += [0x48000001 | ((osreport - call) & 0x03fffffc)]
        code += [d_form(32, 12, 1, 0x6c), 0x7D8FF120]
        code += [d_form(32, r, 1, 8 + 4 * (r - 3)) for r in range(3, 11)]
        code += [d_form(50, f, 1, 0x28 + 8 * (f - 1)) for f in range(1, 9)]
        code += [d_form(32, 0, 1, 0x84), 0x7C0803A6, d_form(14, 1, 1, 0x80)]
        last = len(code)
        code += [0x48000000 | ((target - (here + 4 * last)) & 0x03fffffc)]
        code[go] = (16 << 26) | (4 << 21) | (2 << 16) | ((4 * (last - go)) & 0xfffc)
        assert len(code) * 4 == STUB, len(code)
        text += b"".join(struct.pack(">I", w) for w in code)
        out.append((addr, here))
    blob += text + pool + bytes(len(entries))
    redirected = dict(out)
    return [(a, redirected.get(a, t)) for a, t in patches]


def build_elf(original, patches, arena, blob):
    """Return (ELF bytes, new arena start) with the patches and the new load segment."""
    data = bytearray(original)
    phoff, shoff = struct.unpack_from(">II", data, 28)
    phsize, phnum, shsize, shnum = struct.unpack_from(">HHHH", data, 42)
    headers = [list(struct.unpack_from(">8I", data, phoff + i * phsize)) for i in range(phnum)]

    def offset(addr):
        for h in headers:
            if h[0] == 1 and h[4] and h[2] <= addr < h[2] + h[4]:
                return h[1] + addr - h[2]
        raise ValueError(hex(addr))
    for addr, target in patches:
        struct.pack_into(">I", data, offset(addr), 0x48000000 | ((target - addr) & 0x03fffffc))
    # OSInit sets the arena start twice: first from __ArenaLo, then from _stack_addr when
    # the boot information block has none. Both must move past the new segment.
    end = (arena + len(blob) + 31) & ~31
    for hi, lo in ((ARENA_LO_HI, ARENA_LO_LO), (ARENA_STACK_HI, ARENA_STACK_LO)):
        struct.pack_into(">H", data, offset(hi) + 2, ((end + 0x8000) >> 16) & 0xffff)
        struct.pack_into(">H", data, offset(lo) + 2, end & 0xffff)
    # The game's disc loader reads every segment as empty if the program headers move away
    # from the start of the file, so make room for the new one where the table already is.
    first = min(h[1] for h in headers if h[4])
    table_end = phoff + phsize * (phnum + 1)
    shift = (max(table_end - first, 0) + 31) & ~31
    data[first:first] = bytes(shift)
    for h in headers:
        if h[1] >= first:
            h[1] += shift
    if shoff >= first:
        struct.pack_into(">I", data, 32, shoff + shift)
        for i in range(shnum):
            at = shoff + shift + i * shsize + 16
            section_offset, = struct.unpack_from(">I", data, at)
            if section_offset >= first:
                struct.pack_into(">I", data, at, section_offset + shift)
    while len(data) % 32:
        data.append(0)
    headers.append([1, len(data), arena, 0, len(blob), len(blob), 7, 32])
    data += blob
    for i, h in enumerate(headers):
        struct.pack_into(">8I", data, phoff + i * phsize, *h)
    struct.pack_into(">H", data, 44, len(headers))
    return data, end


def write_elf(original, elf, patches, arena, blob, output="build/linked/Moh2RelGC_linked.elf"):
    data, end = build_elf(original, patches, arena, blob)
    out = ROOT / output
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(data)
    print(f"wrote {os.path.relpath(out, ROOT)}:{len(patches)} patches, arena now starts at {end:#x}")


if __name__ == "__main__":
    main()
