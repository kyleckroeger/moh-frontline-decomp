#!/usr/bin/env python3
# move_header.py CLASS UNIT...: apply try_header's moved source for each unit; when the compiled
# object only adds weak copies of CLASS's members (and its table), list them as weak duplicates
# with their original addresses, and park the data they bring (the weak table, the copies'
# exception records) as stripped objects; keep the unit if one_unit.py verifies it, else revert.
import json, os, re, shutil, struct, subprocess, sys
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
ONE = ROOT / os.environ.get('SCRATCH_WORK', 'scratch') / 'one'  # one_unit.py's work
TRY = ROOT / os.environ.get('TRY_HEADER_WORK', Path(os.environ.get('SCRATCH_WORK', 'scratch')) / 'try')  # try_header.py's
sys.path.insert(0, str(ROOT / 'tools'))
from formats import Elf32
cls = sys.argv[1]; mangled = f"{len(cls)}{cls}"
_syms = [s for s in Elf32((ROOT / 'orig/GMFE69/Moh2RelGC.elf').read_bytes()).symbols() if s['name']]
orig = {s['name']: s['address'] for s in _syms}
orig_weak = {s['name'] for s in _syms if s['binding'] == 2}
def one(u):
    r = subprocess.run(['python3', 'research/tools/one_unit.py', u], cwd=ROOT, capture_output=True, text=True, timeout=900)
    lines = (r.stdout + r.stderr).strip().splitlines()
    # one_unit prints the failing check first, then the linked sections
    return next((l for l in lines if ': FAIL ' in l or 'Error' in l or 'VERIFIED' in l), lines[-1] if lines else '')

def relocations(obj, target):
    """{offset: (symbol, addend)} of the relocations on section TARGET."""
    secs = obj.sections; syms = list(obj.symbols())
    idx = next((s['index'] for s in secs if s['name'] == target), None)
    for s in secs:
        if s['type'] == 4 and s['info'] == idx:
            d = obj.contents(s)
            return {w: (syms[info >> 8], add) for w, info, add in (struct.unpack_from('>IIi', d, o) for o in range(0, len(d), 12))}
    return {}

def weak_layout(cfg, obj, weak):
    """Data a weak duplicate brings: its own data objects (a weak table) and the exception records
    of weak duplicate functions. List them as stripped objects (data_strip parks them at the
    section's end, outside the compared slice) and take the compiled sizes as linked sizes.
    Returns True when the manifest changed."""
    syms = list(obj.symbols()); secs = {s['name']: s for s in obj.sections}
    objects = lambda name: sorted((s['address'], s['name']) for s in syms
                                  if name in secs and s['section'] == secs[name]['index'] and s['type'] == 1 and s['size'])
    drop = {}
    for name in secs:
        drop[name] = {n for _, n in objects(name) if n in weak}
    if 'extabindex' in secs:  # entry: function, size, record
        xr = relocations(obj, 'extabindex')
        at = {a: n for a, n in objects('extabindex')}
        rec = {a: n for a, n in objects('extab')}
        for off, (fn, _) in xr.items():
            if off % 12 == 0 and fn['name'] in weak and off in at:
                drop['extabindex'].add(at[off])
                es, add = xr.get(off + 8, (None, 0))
                if es is not None and add + (es['address'] if es['type'] != 3 else 0) in rec:
                    drop.setdefault('extab', set()).add(rec[add + (es['address'] if es['type'] != 3 else 0)])
    changed = False
    for section in cfg['sections']:
        name = section['name']
        if name == '.text' or name not in secs or not drop.get(name):
            continue
        compiled = secs[name]['size']
        if compiled == section.get('linked_size', section['size']):
            continue
        section['linked_size'] = compiled
        section['stripped_objects'] = sorted(set(section.get('stripped_objects', [])) | drop[name])
        changed = True
    # a compiled data section the manifest doesn't list that holds only weak duplicates (a base class's
    # weak table in a unit that has no .data of its own) is dead-stripped whole
    listed = {s['name'] for s in cfg['sections']} | set(cfg.get('stripped_sections', [])) | set(cfg.get('pooled_sections', []))
    for name, sec in secs.items():
        if name in listed or not sec['flags'] & 2 or sec['flags'] & 4:
            continue
        held = objects(name)
        if held and all(n in weak for _, n in held):
            cfg['stripped_sections'] = sorted(set(cfg.get('stripped_sections', [])) | {name})
            changed = True
    return changed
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
for u in sys.argv[2:]:
    cfgp = ROOT / f'config/GMFE69/{u}.json'; cfg = json.loads(cfgp.read_text())
    src = ROOT / cfg['source']; moved = TRY / f'{u}/src/{src.name}'
    old_src, old_cfg = src.read_text(), cfgp.read_text()
    src.write_text(moved.read_text())
    if 'include' not in cfg['include_dirs']:
        cfg['include_dirs'].append('include')
    cfgp.write_text(json.dumps(cfg, indent=2) + '\n')
    res = one(u)
    # each fix can expose the next failure (stripped labels, then the weak copies of the header's base
    # classes as a function-set difference): run the steps until the unit verifies or nothing changes
    for _round in range(3):
        before = (res, cfgp.read_text())
        if 'VERIFIED' not in res and 'function set' in res or 'dependencies' in res:
            obj = Elf32((ONE / f'{u}/compiled.o').read_bytes())
            known = {f['name'] for f in cfg['functions']}
            extra = sorted({s['name'] for s in obj.symbols() if s['binding'] == 2 and 0 < s['section'] < 0xFF00
                            and s['type'] in (1, 2) and s['name'] not in known
                            and s['name'] not in cfg.get('file_duplicates', [])  # placed by a sibling unit already
                            and s['name'] not in cfg.get('discarded_functions', [])})  # the unit's own discarded copies
            if extra and all(n in orig_weak for n in extra):  # every extra copy is one of the original's weak copies
                cfg['weak_duplicates'] = sorted(set(cfg.get('weak_duplicates', [])) | set(extra))
                cfg['externals'] = {**cfg.get('externals', {}), **{n: hex(orig[n]) for n in extra}}
                cfgp.write_text(json.dumps(cfg, indent=2) + '\n')
                res = one(u)
        if 'VERIFIED' not in res and 'dependencies' in res and cfg.get('weak_duplicates'):
            # the discarded weak copies' own calls (the destructor's operator delete) resolve to the original
            obj = Elf32((ONE / f'{u}/compiled.o').read_bytes())
            und = {s['name'] for s in obj.symbols() if s['binding'] and not s['section'] and s['name']}
            pools = {n for n in cfg['externals'] if n.startswith('__pool_')}
            want = set(cfg['externals']) | set(cfg['undefined_in_discarded_code'])
            missing, extra = want - und - pools, und - want
            weak = set(cfg['weak_duplicates'])
            if extra and missing <= weak and all(n in orig and n not in orig_weak for n in extra):
                cfg['externals'] = {**cfg['externals'], **{n: hex(orig[n]) for n in sorted(extra)}}
                cfgp.write_text(json.dumps(cfg, indent=2) + '\n')
                res = one(u)
        if 'lacks one retained original copy' in res and not cfg.get('strip_unused'):
            # weak duplicates need a stripping unit (project_build); try it
            cfg['strip_unused'] = True
            cfgp.write_text(json.dumps(cfg, indent=2) + '\n')
            res = one(u)
        if 'VERIFIED' not in res and cfg.get('weak_duplicates') and any(
                k in res for k in ('data layout differs', 'sections differ', 'source bytes differ', 'Trimmed data', 'allocated compiler output')):
            # a weak table or exception records of the weak copies now sit in the data sections
            cfg['strip_unused'] = True
            if weak_layout(cfg, Elf32((ONE / f'{u}/compiled.o').read_bytes()), set(cfg['weak_duplicates'])):
                cfgp.write_text(json.dumps(cfg, indent=2) + '\n')
                res = one(u)
        control = TRY / f'{u}/control/compiled.o'
        if 'VERIFIED' not in res and 'not one compiler object' in res and control.exists():
            # the header's inline members add @N labels before the unit's own: rename the stripped ones
            try:
                changed = relabel(cfg, control, ONE / f'{u}/compiled.o')
            except Exception as e:  # keep going: the unit is reverted below
                changed = False; res += f' (relabel: {e})'
            if changed:
                cfgp.write_text(json.dumps(cfg, indent=2) + '\n')
                res = one(u)
                if 'VERIFIED' not in res and cfg.get('weak_duplicates') and any(
                        k in res for k in ('data layout differs', 'sections differ', 'source bytes differ', 'Trimmed data', 'allocated compiler output')):
                    if weak_layout(cfg, Elf32((ONE / f'{u}/compiled.o').read_bytes()), set(cfg['weak_duplicates'])):
                        cfgp.write_text(json.dumps(cfg, indent=2) + '\n')
                        res = one(u)
        if 'VERIFIED' in res or (res, cfgp.read_text()) == before:
            break
    if 'VERIFIED' in res:
        print('MOVED', u)
        subprocess.run(['git', 'add', str(src), str(cfgp)], cwd=ROOT)
    else:
        src.write_text(old_src); cfgp.write_text(old_cfg)
        print('KEPT VIEW', u, res[:120])
