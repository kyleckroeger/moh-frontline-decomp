#!/usr/bin/env python3
"""labels.py SRC UNIT [normal|deferred]: the compiler-local `@N` labels of SRC built with UNIT's manifest, and their gaps.

MWCC numbers @N objects (pooled constants, extab and extabindex records) from one counter that inline expansions, branches,
loops and by-value class copies also advance. The gap between two functions' records therefore measures what the source of
the second one contains, and can be compared with the original's symbols (build/baseline/split/asm/FILE.s, `.obj "@N"`).
The whole file has to be in SRC (reverse order for `deferred`). Costs and limits: research/notes/dmcluster-hier-row74.md."""
import json, re, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent)); import fast
ROOT = Path(__file__).resolve().parents[2]
def labels(text, cfg):
    with tempfile.TemporaryDirectory() as w:
        obj, log = fast.compile_object(cfg, text, w)
        if not obj: sys.exit(log)
        t = subprocess.run([ROOT / 'build/tools/powerpc-eabi-objdump', '-t', obj], capture_output=True, text=True).stdout
    return sorted((int(m[3]), m[1], int(m[2], 16)) for m in re.finditer(r'^\w+ .{7} (\S+)\s+(\w+)\s+(?:\.hidden )?@(\d+)$', t, re.M))
if __name__ == '__main__':
    if len(sys.argv) < 3: sys.exit(__doc__)
    cfg = json.loads((ROOT / f'config/GMFE69/{sys.argv[2]}.json').read_text()); f = cfg['compiler_flags']
    if len(sys.argv) > 3: f[f.index('-inline') + 1] = {'normal': 'auto', 'deferred': 'auto,deferred'}[sys.argv[3]]
    last = None
    for n, sec, size in labels(Path(sys.argv[1]).read_text(), cfg):
        print(f'@{n:<6} {sec:12} {size:4}  {"" if last is None else "+%d" % (n - last)}'); last = n
