"""colobj.py: score one candidate against the original with the allocator's own graph (from ctrace.py).
terms: lines (score.py rules), blind (lines that differ with registers masked), wrong (nodes not in the original's
register), order (colour requirements of the original that our pop order doesn't meet yet, 0 = same colours),
mix (nodes the original keeps in several registers), conf (edges joining two nodes of one original register)."""
import sys, os, re, csv, json, difflib, collections, tempfile, shutil
import ctrace
ROOT = ctrace.ROOT
sys.path.insert(0, ROOT + '/research/tools'); import fast, varmap, score
RX = re.compile(r'\b([rf])(\d+)\b')
bl = lambda x: RX.sub('R', x)
VF = list(range(14)); VR = [0] + list(range(3, 13))
def self_masks(y, x):
    """same instruction up to a relocated field (score.py's rules with registers masked)"""
    if x.split()[0] != y.split()[0]: return False
    if x.endswith('0(0)'): return True
    return x.startswith(('lis ', 'addi ')) and x.endswith(',0') and re.sub(r'-?\d+$', '', bl(x)) == re.sub(r'-?\d+$', '', bl(y))
class Target:
    def __init__(s, func, adr=None, size=None, unit=None):
        s.func = func
        if adr is None:
            rows = [r for r in csv.DictReader(open(ROOT + '/research/drafts/index.tsv'), delimiter='\t') if func == r['function']]
            if not rows: sys.exit('no index.tsv row for ' + func + ' (give ADR, SIZE, UNIT)')
            r = rows[0]; adr = int(r['address'], 16); size = int(r['size']); unit = unit or os.path.basename(r['compile_settings_from'])[:-5]
        s.cfg = json.load(open(f'{ROOT}/config/GMFE69/{unit}.json')); s.unit = unit
        s.o = varmap.rows([f'--start-address={adr:#x}', f'--stop-address={adr + size:#x}', fast.ELF])
        s.o = [re.sub(r'^addi (r\d+),r(2|13),-?\d+$', r'li \1,0', x) for x in s.o]   # small-data addresses: ours are relocated `li rX,0`
        s.ob = [bl(x) for x in s.o]
        s.w = tempfile.mkdtemp(prefix='fclimb_'); s.rec = {}; s.n = 0
    def close(s): shutil.rmtree(s.w, ignore_errors=True)
    def run(s, text, full=False):
        """-> dict of terms or None when it does not compile"""
        s.n += 1; rk = s.rec
        want = (lambda i, c: i in rk.values()) if rk else None
        obj, log, recs = ctrace.trace(s.cfg, text, s.w, want)
        if not obj: s.log = log; return None
        m = varmap.rows(['--disassemble=' + s.func, obj])
        if not m: s.log = 'function not in the object'; return None
        s.m = m; mb = [bl(x) for x in m]
        if len(m) == len(s.o): mb = [b if self_masks(y, x) else x2 for x, y, b, x2 in zip(m, s.o, s.ob, mb)]
        res = {'lines': sum(1 for x, y in zip(s.o, m) if not score.eq(x, y)) + abs(len(s.o) - len(m))}
        if mb == s.ob: jm = list(range(len(m))); res['blind'] = 0
        else:
            jm = [None] * len(m); d = 0
            for tg, i1, i2, j1, j2 in difflib.SequenceMatcher(None, mb, s.ob, autojunk=False).get_opcodes():
                if tg == 'equal':
                    for k in range(i2 - i1): jm[i1 + k] = j1 + k
                elif not all(score.eq(y, x) for x, y in zip(mb[i1:i2], s.ob[j1:j2])) or i2 - i1 != j2 - j1: d += max(i2 - i1, j2 - j1)
                else:
                    for k in range(i2 - i1): jm[i1 + k] = j1 + k
            res['blind'] = d
        if not rk:  # find the function's records: the pcode whose coloured operands fit the final code best
            for cls in (3, 4):
                best = None
                for r in recs:
                    if r['cls'] != cls: continue
                    a, hit = s.map(r, m); v = (-hit / max(len(m), len(r['pcode'])), r['i'])
                    if best is None or v <= best[0]: best = (v, r['i'])
                if best: rk[cls] = best[1]
        res.update(wrong=0, order=0, mix=0, conf=0); s.detail = []; s.graph = {}
        for r in recs:
            if r['i'] not in rk.values(): continue
            g = s.colours(r, m, jm, full)
            for k in g: res[k] += g[k]
        return res
    def map(s, r, m):
        """pair coloured pcode with the final instructions -> [(asm line, pcode index)]"""
        cls = r['cls']; col = {e[0]: e[4] for e in r['nodes']}; ch = 'f' if cls == 3 else 'r'
        byk = collections.defaultdict(collections.deque)
        for i, x in enumerate(m):
            op = x.split(' ', 1)[0].rstrip('.'); byk[(op, tuple(int(n) for c, n in RX.findall(x) if c == ch))].append(i)
        out = []; left = []
        AL = {'MR': 'mr', 'LI': 'li', 'CMPI': 'cmpwi', 'CMPLI': 'cmplwi', 'CMP': 'cmpw', 'CMPL': 'cmplw', 'RLWINM': 'rlwinm'}
        for pi, (b, op, ops) in enumerate(r['pcode']):
            regs = tuple(col.get(q[3], q[3]) for q in ops if q[0] == 0 and q[1] == cls)
            if not regs: continue
            k = (AL.get(op, op.lower()), regs)
            if byk.get(k): out.append((byk[k].popleft(), pi))
            else: left.append((pi, op.lower(), regs))
        rest = sorted((i, k) for k, d in byk.items() for i in d)
        for pi, op, regs in left:  # printed under another mnemonic (clrlwi, cmpwi crN, calls' implicit operands)
            for t, (i, k) in enumerate(rest):
                if k[1] and k[1] == regs[:len(k[1])] and (op[:2] == k[0][:2] or op[:2] == 'rl' and k[0] in ('clrlwi', 'slwi', 'srwi', 'rotlwi', 'clrrwi', 'extrwi', 'clrlslwi')):
                    out.append((i, pi)); rest.pop(t); break
        return out, len(out)
    def colours(s, r, m, jm, full):
        cls = r['cls']; ch = 'f' if cls == 3 else 'r'; vol = VF if cls == 3 else VR; vs = set(vol)
        votes = collections.defaultdict(collections.Counter); pairs, _ = s.map(r, m)
        for i, pi in pairs:
            if jm[i] is None: continue
            a = [int(n) for c, n in RX.findall(m[i]) if c == ch]; b = [int(n) for c, n in RX.findall(s.o[jm[i]]) if c == ch]
            v = [q for q in r['pcode'][pi][2] if q[0] == 0 and q[1] == cls]
            if len(a) != len(b) or len(v) < len(a): continue
            for q, y in zip(v, b): votes[q[3]][y] += 1
        tgt = {}; mix = 0
        for e in r['nodes']:
            c = votes.get(e[0])
            if c:
                tgt[e[0]] = c.most_common(1)[0][0]
                if len(c) > 1: mix += sum(c.values()) - c.most_common(1)[0][1]
        nb = {e[0]: e[3] for e in r['nodes']}; conf = sum(1 for v in tgt for u in nb[v] if u > v and tgt.get(u) == tgt[v])
        done = set(); obt = set(); order = 0; wrong = 0; det = []
        for e in r['nodes']:
            v = e[0]; c = tgt.get(v)
            if c is None: done.add(v); continue
            held = {tgt[u] for u in nb[v] if u in done and u in tgt} | {u for u in nb[v] if u < 32}
            if c in vs: miss = [x for x in vol[:vol.index(c)] if x not in held]
            else:
                miss = [x for x in vol if x not in held] + [x for x in obt if x not in held and (x < c if c in obt else x != c)]
                if c not in obt: miss += [x for x in range(c + 1, 32) if x not in obt]
                obt.add(c)
            order += len(miss); w = e[4] != c; wrong += w; done.add(v)
            if full: det.append((v, e[4], c, miss, e[1]))
        if full: s.detail.append((cls, det, {k: dict(x) for k, x in votes.items() if len(x) > 1}))
        if full: s.graph[cls] = (r, tgt)
        return {'wrong': wrong, 'order': order, 'mix': mix, 'conf': conf}
def target_from_env(func):
    e = os.environ
    return Target(func, int(e['ADR'], 16) if 'ADR' in e else None, int(e['SIZE']) if 'SIZE' in e else None, e.get('UNIT'))
if __name__ == '__main__':
    import time
    t = target_from_env(sys.argv[2]); x = open(sys.argv[1]).read(); r = t.run(x, full=True); print(r, t.rec, getattr(t, 'log', '')[:400])
    for cls, det, mx in t.detail:
        for d in det:
            if d[1] != d[2] or os.environ.get('ALL'): print('FR'[cls - 3], 'node %d ours %d orig %d unmet %s k%d' % d, mx.get(d[0], ''))
    t0 = time.time()
    for _ in range(10): t.run(x)
    print('%.3f s per candidate' % ((time.time() - t0) / 10))
    t.close()
