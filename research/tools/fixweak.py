#!/usr/bin/env python3
"""fixweak.py UNIT CONTROL.o: fix UNIT's config after a header change stops it compiling some weak copies.

Use when a shared-header edit (typically giving a class a key function, so its table and inline virtuals are no
longer emitted by every includer) makes a unit fail one_unit with a smaller function set or missing stripped objects.
CONTROL.o is the unit compiled before the change (header_change.py keeps it as scratch/hdrchg/ctl/UNIT.o); the new
compile is read from $SCRATCH_WORK/one/UNIT/compiled.o (default scratch/), so run one_unit.py on the unit first. Configs only:
1. weak_duplicates / file_duplicates the new compile no longer defines are dropped, with their externals when
   nothing in the new compile refers to them;
2. stripped objects the new compile doesn't have are dropped: named ones (the table, its RTTI) and the exception
   records (extab/extabindex @N) of functions it no longer compiles;
3. the remaining stripped @N labels are renamed to the new compile's numbering: exception records through the
   function each extabindex entry covers (move_header.extab_mapping), the others by a unique signature;
4. each section with stripped objects gets the new compile's size as linked_size; stripped_sections left empty go.
Prints what it dropped and any UNMAPPED label (then the config needs a manual look). Run one_unit.py afterwards.
Decisions (p) and (ab) in research/plans/port-first.md cover this bookkeeping.
"""
import json, os, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ONE = ROOT / os.environ.get('SCRATCH_WORK', 'scratch') / 'one'  # one_unit.py's work (SCRATCH_WORK)
_src = (ROOT / 'research/tools/move_header.py').read_text().split('\nfor u in sys.argv[2:]:')[0]
_argv, sys.argv = sys.argv, ['move_header.py', 'X']
MH = {'__file__': str(ROOT / 'research/tools/move_header.py'), '__name__': 'move_header'}
exec(compile(_src, 'move_header.py', 'exec'), MH)
sys.argv = _argv
Elf32 = MH['Elf32']


def info(path):
    o = Elf32(path.read_bytes()); syms = list(o.symbols())
    defined = {s['name'] for s in syms if s['name'] and s['section'] and s['section'] < 0xff00}
    undef = {s['name'] for s in syms if s['name'] and s['binding'] and not s['section']}
    secsize = {s['name']: s['size'] for s in o.sections}
    return defined, undef, secsize


def fixweak(cfg, control, new, log=print):
    """Edit cfg (a unit config dict) in place; returns the list of UNMAPPED labels."""
    cd, cu, _ = info(control)
    nd, nu, nsec = info(new)
    for key in ('weak_duplicates', 'file_duplicates'):
        if key in cfg:
            gone = [n for n in cfg[key] if n not in nd]
            cfg[key] = [n for n in cfg[key] if n in nd]
            for n in gone:
                if n not in nu: cfg.get('externals', {}).pop(n, None)
            if not cfg[key]: del cfg[key]
            if gone: log(f'{key} dropped {gone}')
    cext = MH['extab_pairs'](control)
    newfns = {fn for fn, _ in MH['extab_pairs'](new).values()}
    dead = {l for l, (fn, t) in cext.items() if fn not in newfns} | {t for fn, t in cext.values() if fn not in newfns and t}
    m = MH['extab_mapping'](control, new)
    cs, ns = MH['label_sigs'](control), MH['label_sigs'](new)
    inv = {}
    for k, v in ns.items(): inv.setdefault(v, []).append(k)
    for k, v in cs.items():
        if k not in m and k not in dead and len(inv.get(v, [])) == 1: m[k] = inv[v][0]
    unmapped = []
    for s in cfg['sections']:
        so = s.get('stripped_objects')
        if not so: continue
        out = []
        for n in so:
            if n.startswith('@'):
                if n in m: out.append(m[n])
                elif n in dead: log(f'drop {n}')
                else: log(f'UNMAPPED {n}'); unmapped.append(n); out.append(n)
            elif n in nd: out.append(n)
            else: log(f'drop {n}')
        s['stripped_objects'] = out
        if 'linked_size' in s: s['linked_size'] = nsec[s['name']]
        if not out:
            del s['stripped_objects']
            if s.get('linked_size') == s['size'] and not s.get('linked_offset'):
                s.pop('linked_size'); s.pop('linked_offset', None)
    if 'stripped_sections' in cfg:
        cfg['stripped_sections'] = [n for n in cfg['stripped_sections'] if nsec.get(n)]
        if not cfg['stripped_sections']: del cfg['stripped_sections']
    return unmapped


if __name__ == '__main__':
    if len(sys.argv) != 3: sys.exit(__doc__)
    u, control = sys.argv[1], Path(sys.argv[2])
    cfgp = ROOT / f'config/GMFE69/{u}.json'; cfg = json.loads(cfgp.read_text())
    bad = fixweak(cfg, control, ONE / f'{u}/compiled.o')
    cfgp.write_text(json.dumps(cfg, indent=2) + '\n')
    sys.exit(1 if bad else 0)
