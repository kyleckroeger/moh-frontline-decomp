"""move_header.py: what header_change.py and fixweak.py share (a module, no command).

A header's inline members shift the numbers of the compiler's @N labels in every unit that includes it, and the unit
manifests name some of those labels (stripped_objects). These functions pair the labels of two compiles of one unit.
"""
import re
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from formats import Elf32  # noqa: E402


def one(u):
    """Run one_unit.py on a unit; returns the line that says VERIFIED or what failed."""
    r = subprocess.run([sys.executable, 'research/tools/one_unit.py', u], cwd=ROOT, capture_output=True, text=True, timeout=900)
    lines = (r.stdout + r.stderr).strip().splitlines()
    # one_unit prints the failing check first, then the linked sections
    return next((l for l in lines if ': FAIL ' in l or 'Error' in l or 'VERIFIED' in l), lines[-1] if lines else '')


def label_sigs(path):
    """Each @N object of a compiled object: (section, size, relocations with labels normalised, bytes)."""
    obj = Elf32(path.read_bytes()); syms = list(obj.symbols())
    def at(sec, addr):
        for s in syms:
            if s['section'] == sec and s['type'] in (1, 2) and s['address'] <= addr < s['address'] + max(s['size'], 1):
                return f"{s['name']}+{addr - s['address']:#x}"
        return f"{obj.sections[sec]['name']}+{addr:#x}"
    out = {}
    for s in syms:
        if not (re.fullmatch(r'@[0-9]+', s['name']) and s['section'] and s['section'] < 0xff00):
            continue
        rel = []
        for rs in obj.sections:
            if rs['type'] != 4 or rs['info'] != s['section']:
                continue
            data = obj.contents(rs)
            for o in range(0, rs['size'], 12):
                loc, info, add = struct.unpack_from('>IIi', data, o)
                if s['address'] <= loc < s['address'] + s['size']:
                    t = syms[info >> 8]
                    name = t['name'] if t['name'] and t['type'] != 3 else None
                    tgt = f"{name}+{add:#x}" if name else at(t['section'], t['address'] + add)
                    rel.append(f"{loc - s['address']:#x}:{info & 255}:{re.sub(r'@[0-9]+', '@', tgt)}")
        sec = obj.sections[s['section']]
        data = obj.contents(sec) if sec['type'] != 8 else b''
        out[s['name']] = (sec['name'], s['size'], tuple(rel), data[s['address']:s['address'] + s['size']].hex())
    return out


def extab_pairs(path):
    """Each extabindex @N label of a compiled object: (the function it covers, its extab @N label or None)."""
    obj = Elf32(path.read_bytes()); syms = list(obj.symbols())
    sec = {s['name']: s for s in obj.sections}
    if 'extabindex' not in sec or 'extab' not in sec:
        return {}
    xi, xt = sec['extabindex']['index'], sec['extab']['index']
    lab = {(s['section'], s['address']): s['name'] for s in syms if re.fullmatch(r'@[0-9]+', s['name'])}
    rel = {}
    for rs in obj.sections:
        if rs['type'] == 4 and rs['info'] == xi:
            data = obj.contents(rs)
            for o in range(0, rs['size'], 12):
                loc, info, add = struct.unpack_from('>IIi', data, o)
                rel[loc] = (syms[info >> 8], add)
    out = {}
    for s in syms:
        if s['section'] == xi and re.fullmatch(r'@[0-9]+', s['name']):
            f, t = rel.get(s['address']), rel.get(s['address'] + 8)
            tl = lab.get((xt, t[0]['address'] + t[1])) if t and t[0]['section'] == xt else None
            out[s['name']] = (f[0]['name'] if f and f[0]['name'] else None, tl)
    return out


def extab_mapping(control, moved):
    """Control @N -> moved @N for exception records, paired through the function each extabindex entry
    covers (identical extab entries can't be told apart by their bytes, and their order among equals moves
    when a header change adds or drops a function)."""
    byfn = {}
    for l, (fn, t) in extab_pairs(moved).items():
        if fn: byfn[fn] = (l, t)
    m = {}
    for l, (fn, t) in extab_pairs(control).items():
        if fn in byfn:
            m[l] = byfn[fn][0]
            if t and byfn[fn][1]: m[t] = byfn[fn][1]
    return m


def relabel(cfg, control, moved):
    """Rename the manifest's stripped @N labels from the control compile to the moved compile's: exception
    records through the function they cover (extab_mapping), the rest matched by section, size, relocations and
    bytes, in order among equals. Returns True on change."""
    a, b = label_sigs(control), label_sigs(moved)
    ex = extab_mapping(control, moved)
    key = lambda n: int(n[1:])
    mapping = {}
    for section in cfg['sections']:
        for l in section.get('stripped_objects', []):
            if not re.fullmatch(r'@[0-9]+', l) or l not in a:
                continue
            if l in ex:
                mapping[l] = ex[l]; continue
            same = [n for n in sorted(a, key=key) if a[n] == a[l]]
            allb = [n for n in sorted(b, key=key) if b[n] == a[l]]
            if len(same) != len(allb):
                return False
            mapping[l] = allb[same.index(l)]
    if all(k == v for k, v in mapping.items()):
        return False
    for section in cfg['sections']:
        if 'stripped_objects' in section:
            section['stripped_objects'] = [mapping.get(x, x) for x in section['stripped_objects']]
    return True
