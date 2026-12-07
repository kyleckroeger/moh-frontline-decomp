#!/usr/bin/env python3
"""header_change.py [--base REV] [--jobs N] [--revert] HEADER...: check an edit to shared headers.

Edit the headers in place first (include/game/X.h), then run this from the checkout root. For every unit
that includes one of HEADER (directly or through another include/game header):
1. control: compile it with the BASE version of the headers (default HEAD) and keep scratch/one/UNIT/compiled.o
   as scratch/hdrchg/ctl/UNIT.o (units that already fail at BASE are reported and not checked further);
2. put the edited headers back and run one_unit.py on each;
3. a unit that now fails (typically "Stripped object ...": inline code added to a header renumbers the
   compiler's @N labels) gets its stripped @N labels renamed from the control's numbering to the new
   compile's (move_header.py's relabel(), configs only, decision (p)) and is run again;
4. one that still fails and lists weak/file duplicates gets fixweak.py's step (weak copies it no longer
   compiles dropped, labels renumbered) and is run again; FIXWEAK in the report.
Prints VERIFIED / RELABELLED / FIXWEAK / FAIL per unit and a summary. --revert puts BASE's headers and the configs back
when any unit fails. Unit sources are not touched; an edited unit source counts in both runs.
"""
import json, os, re, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CFG = ROOT / 'config/GMFE69'
SCRATCH = ROOT / os.environ.get('SCRATCH_WORK', 'scratch')  # per-agent work (one_unit.py reads it too)
WORK = SCRATCH / 'hdrchg'

args = sys.argv[1:]
base, jobs, revert = 'HEAD', 3, False
while args and args[0].startswith('--'):
    a = args.pop(0)
    if a == '--base': base = args.pop(0)
    elif a == '--jobs': jobs = int(args.pop(0))
    elif a == '--revert': revert = True
    else: sys.exit(__doc__)
if not args: sys.exit(__doc__)
headers = [str(Path(h).resolve().relative_to(ROOT)) if Path(h).exists() else h for h in args]

# move_header.py's relabel() without running its command loop
_src = (ROOT / 'research/tools/move_header.py').read_text().split('\nfor u in sys.argv[2:]:')[0]
_argv, sys.argv = sys.argv, ['move_header.py', 'X']
MH = {'__file__': str(ROOT / 'research/tools/move_header.py'), '__name__': 'move_header'}
exec(compile(_src, 'move_header.py', 'exec'), MH)
sys.argv = _argv
# fixweak.py's fixweak() (drops weak copies a unit no longer compiles)
FW = {'__name__': 'fixweak', '__file__': str(ROOT / 'research/tools/fixweak.py')}
exec(compile((ROOT / 'research/tools/fixweak.py').read_text(), 'fixweak.py', 'exec'), FW)


def includes(text):
    return set(re.findall(r'#include\s+"(game/[^"]+)"', text))


def users(hs):
    inc = {}
    for h in (ROOT / 'include/game').glob('*.h'):
        inc['game/' + h.name] = includes(h.read_text(errors='replace'))
    need = {'game/' + Path(h).name for h in hs}
    out = []
    for n in json.loads((CFG / 'project.json').read_text())['units']:
        cfg = json.loads((CFG / n).read_text())
        src = ROOT / cfg.get('source', '')
        if not cfg.get('source') or not src.is_file():
            continue
        seen, todo = set(), list(includes(src.read_text(errors='replace')))
        while todo:
            x = todo.pop()
            if x not in seen:
                seen.add(x); todo += inc.get(x, ())
        if seen & need:
            out.append(cfg['id'])
    return sorted(out)


def one(u):
    return MH['one'](u)


def run_all(us):
    with ThreadPoolExecutor(jobs) as ex:
        return dict(zip(us, ex.map(one, us)))


edited = {h: (ROOT / h).read_text() for h in headers}
based = {}
for h in headers:
    r = subprocess.run(['git', 'show', f'{base}:{h}'], cwd=ROOT, capture_output=True, text=True)
    based[h] = r.stdout if r.returncode == 0 else None  # a new header: absent at BASE
us = users(headers)
print(f'{len(us)} users of {", ".join(headers)}', flush=True)
shutil.rmtree(WORK / 'ctl', ignore_errors=True); (WORK / 'ctl').mkdir(parents=True)
cfg_saved = {u: (CFG / f'{u}.json').read_text() for u in us}

try:
    for h in headers:
        if based[h] is None: (ROOT / h).unlink()
        else: (ROOT / h).write_text(based[h])
    ctl = run_all(us)
finally:
    for h in headers:
        (ROOT / h).write_text(edited[h])
good = [u for u in us if 'VERIFIED' in ctl[u]]
for u in good:
    shutil.copy(SCRATCH / f'one/{u}/compiled.o', WORK / f'ctl/{u}.o')
for u in sorted(set(us) - set(good)):
    print(f'{u}: FAILS AT {base} (not checked): {ctl[u]}')

res = run_all(good)
status = {}
for u in good:
    if 'VERIFIED' in res[u]:
        status[u] = 'VERIFIED'; continue
    cfgp = CFG / f'{u}.json'; before = cfgp.read_text(); cfg = json.loads(before)
    if (SCRATCH / f'one/{u}/compiled.o').exists() and MH['relabel'](cfg, WORK / f'ctl/{u}.o', SCRATCH / f'one/{u}/compiled.o'):
        cfgp.write_text(json.dumps(cfg, indent=2) + '\n')
        r = one(u)
        if 'VERIFIED' in r:
            status[u] = 'RELABELLED'; continue
        res[u] = r
    # the change stopped the unit compiling weak copies (e.g. a class got a key function): fixweak.py's step
    if (SCRATCH / f'one/{u}/compiled.o').exists() and (cfg.get('weak_duplicates') or cfg.get('file_duplicates')):
        relabelled = cfgp.read_text(); cfg = json.loads(before)
        if not FW['fixweak'](cfg, WORK / f'ctl/{u}.o', SCRATCH / f'one/{u}/compiled.o', log=lambda m: None):
            cfgp.write_text(json.dumps(cfg, indent=2) + '\n')
            r = one(u)
            if 'VERIFIED' in r:
                status[u] = 'FIXWEAK'; continue
        cfgp.write_text(relabelled)
    status[u] = 'FAIL ' + res[u]
for u in good:
    print(f'{u}: {status[u]}')
fails = [u for u in good if status[u].startswith('FAIL')]
relab = [u for u in good if status[u] in ('RELABELLED', 'FIXWEAK')]
print(f'SUMMARY: {len(good)} checked, {len(relab)} relabelled, {len(fails)} failed, '
      f'{len(us) - len(good)} failing at {base}' + (f'; relabelled: {" ".join(relab)}' if relab else ''))
if fails and revert:
    for h in headers:
        if based[h] is None: (ROOT / h).unlink()
        else: (ROOT / h).write_text(based[h])
    for u, t in cfg_saved.items():
        (CFG / f'{u}.json').write_text(t)
    print('REVERTED headers and configs')
sys.exit(1 if fails else 0)
