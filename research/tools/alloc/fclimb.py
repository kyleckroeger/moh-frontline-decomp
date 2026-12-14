"""fclimb.py SRC FUNC [SECONDS] [SEED] [OUT]: source-form climber guided by the register allocator. See README."""
import sys, os, re, time, math, random, pickle, glob, hashlib
import srcforms, colobj
def opts_of(head, whole):
    o = {'live': set(), 'mem': set(), 'vec': set(), 'noalias': set(), 'dead': set(), 'helpers': {}, 'wrap': {}, 'taken': set(re.findall(r'[A-Za-z_]\w*', whole)),
         'maxdecl': 40, 'moves': None, 'spell': ['.d.c.C', '.d.v[I]'], 'vops': {'+=', '-=', '*='}}
    for w in head.split():
        k, _, v = w.partition('=')
        if k in ('live', 'mem', 'vec', 'noalias', 'dead', 'vops'): o[k] = set(v.split(',')) - {''}
        elif k == 'moves': o['moves'] = v.split(',')
        elif k == 'nomoves': o['moves'] = [m for m in srcforms.ALL if m not in v.split(',')]
        elif k == 'helper':      # helper=Mul:a*b  (two parameters a, b)
            n, b = v.split(':'); o['helpers'][n] = (('a', 'b'), srcforms.P(b, set()).ex()); o['wrap'][b[1]] = n
        elif k == 'spell': o['spell'] = v.split('|')
        elif k == 'maxdecl': o['maxdecl'] = int(v)
        elif k == 'memsplit': o['memsplit'] = True
    return o
class Source:
    """splits SRC at its //@ marks: climb ... end | lines ... end | alt ... or ... end"""
    def __init__(s, text):
        s.parts = []; s.ind = []; L = text.split('\n'); buf = []; i = 0
        while i < len(L):
            m = re.match(r'^(\s*)//@ (climb|lines|alt)\b(.*)$', L[i])
            if not m: buf.append(L[i]); i += 1; continue
            s.parts.append(('txt', '\n'.join(buf))); buf = []; j = i + 1; body = []
            while not re.match(r'^\s*//@ end', L[j]): body.append(L[j]); j += 1
            kind = m.group(2)
            if kind == 'climb': s.parts.append(('climb', srcforms.parse_region('\n'.join(body), opts_of(m.group(3), text)), m.group(1) or re.match(r'\s*', next(l for l in body if l.strip())).group(0), L[i]))
            elif kind == 'lines': s.parts.append(('lines', [l for l in body if l.strip()], m.group(3)))
            else:
                alts = [[]]
                for l in body:
                    if re.match(r'^\s*//@ or', l): alts.append([])
                    else: alts[-1].append(l)
                s.parts.append(('alt', ['\n'.join(a) for a in alts]))
            i = j + 1
        s.parts.append(('txt', '\n'.join(buf)))
        s.ids = [i for i, p in enumerate(s.parts) if p[0] != 'txt']
        if not s.ids: sys.exit('no //@ climb, lines or alt block in the source')
    def start(s): return {i: (s.parts[i][1] if s.parts[i][0] != 'alt' else 0) for i in s.ids}
    def render(s, st, marks=False):
        out = []
        for i, p in enumerate(s.parts):
            if p[0] == 'txt': out.append(p[1])
            elif p[0] == 'climb': out += ([p[3]] if marks else []) + [srcforms.render(st[i], p[2])] + (['//@ end'] if marks else [])
            elif p[0] == 'lines': out += (['//@ lines'] if marks else []) + list(st[i]) + (['//@ end'] if marks else [])
            elif marks: out += ['//@ alt'] + ['\n//@ or\n'.join([p[1][st[i]]] + [a for k, a in enumerate(p[1]) if k != st[i]])] + ['//@ end']
            else: out.append(p[1][st[i]])
        return '\n'.join(out)
WT = [float(x) for x in os.environ.get('WEIGHTS', '.5,3,.5,1,3,4').split(',')]   # lines blind wrong order mix conf
TERMS = ('lines', 'blind', 'wrong', 'order', 'mix', 'conf')
KEEP = 10; TIDY = bool(os.environ.get('TIDY'))   # TIDY=1: keep the score, climb towards the simplest source
class Climb:
    def __init__(s, path, func, seed):
        s.src = Source(open(path).read()); s.t = colobj.target_from_env(func); s.rng = random.Random(seed); s.cache = {}; s.seed = seed; s.bad = s.rej = 0
        s.ref = {i: srcforms.symb(p[1]) for i, p in enumerate(s.src.parts) if p[0] == 'climb'}
    def energy(s, st):
        x = s.src.render(st)
        if x not in s.cache:
            if len(s.cache) > 200000: s.cache.clear()
            r = s.t.run(x)
            if r is None: s.bad += 1
            size = sum(len(p['st']) + len(p['decl']) for p in st.values() if isinstance(p, dict)); dev = sum(srcforms.steer(p) for p in st.values() if isinstance(p, dict))
            s.cache[x] = (1e6, None) if not r else (30 * r['lines'] + .2 * size + 4 * dev, r) if TIDY else (sum(w * r[k] for w, k in zip(WT, TERMS)) + .05 * size + dev, r)
        return s.cache[x]
    def step(s, st):
        c = dict(st); rng = s.rng
        for _ in range(rng.choice((1, 1, 1, 2, 2, 3))):
            i = rng.choice(s.wt); p = s.src.parts[i]
            if p[0] == 'alt': c[i] = rng.randrange(len(p[1]))
            elif p[0] == 'lines':
                l = list(c[i]); a = l.pop(rng.randrange(len(l))); l.insert(rng.randrange(len(l) + 1), a); c[i] = l
            else:
                q = srcforms.mutate(c[i], rng, c[i]['opts']['moves'] or [m for m in srcforms.ALL if m not in ('spell', 'vec')])
                if q is None: continue
                if srcforms.symb(q) != s.ref[i]: s.rej += 1; continue
                c[i] = q
        return c
    def save(s, pool, e, st):
        f = f'{pool}/{e:09.2f}_{hashlib.md5(s.src.render(st).encode()).hexdigest()[:10]}.pkl'   # same source, same name
        tmp = f'{f}.{os.getpid()}.tmp'
        pickle.dump({i: ({k: p[k] for k in ('decl', 'st', 'mode')} if isinstance(p, dict) else p) for i, p in st.items()}, open(tmp, 'wb')); os.rename(tmp, f)
        for x in sorted(glob.glob(pool + '/*.pkl'))[KEEP:]:
            try: os.unlink(x)
            except OSError: pass
    def pick(s, pool):
        L = sorted(glob.glob(pool + '/*.pkl'))[:KEEP]
        if not L: return None
        try: st = pickle.load(open(L[int(len(L) * s.rng.random() ** 2)], 'rb'))
        except OSError: return None
        return {i: (dict(p, opts=s.src.parts[i][1]['opts']) if isinstance(p, dict) else p) for i, p in st.items()}
    def go(s, T, out, pool=None):
        """annealing cycles of $CYCLE seconds; each starts from a pool state (shared by every process given the same
        directory), one in five from the source itself"""
        st0 = s.src.start(); s.wt = []
        for i in s.src.ids: s.wt += [i] * (max(2, len(st0[i]['st'])) if isinstance(st0[i], dict) else 3)
        e, r = s.energy(st0)
        if r is None: sys.exit('the start does not compile: ' + s.t.log[:800])
        print('start %.2f' % e, r, flush=True); best = (e, st0, r); bl = (r['lines'], e); t0 = time.time(); n = 0
        hot = float(os.environ.get('TEMP', '3')); cyc = min(T, float(os.environ.get('CYCLE', '60'))); ncy = 0
        pool = pool or out + '.pool'; os.makedirs(pool, exist_ok=True)
        while time.time() - t0 < T and (TIDY or best[2]['lines']):
            cur = None if ncy == 0 or s.rng.random() < .2 else s.pick(pool)
            cur = cur or st0; e, _ = s.energy(cur); cb = (e, cur); c0 = time.time(); h = hot * s.rng.choice((.35, .7, 1, 1)); ncy += 1
            while time.time() - c0 < cyc:
                n += 1; c = s.step(cur); x, r = s.energy(c); now = time.time()
                temp = h * (1 - min(1, (now - c0) / cyc)) ** 2 + .05
                if x <= e or s.rng.random() < math.exp((e - x) / temp): cur, e = c, x
                if x < cb[0] - 1e-9: cb = (x, c)
                if r and (r['lines'], x) < bl: bl = (r['lines'], x); open(out + '.lines', 'w').write(s.src.render(c, True))
                if x < best[0] - 1e-9:
                    best = (x, c, r); open(out, 'w').write(s.src.render(c, True)); print(n, int(now - t0), '%.2f' % x, r, flush=True)
                    if r['lines'] == 0 and not TIDY: break
            s.save(pool, *cb)
        print('end', n, 'steps,', s.t.n, 'compiles, rejected', s.rej, 'failed', s.bad, 'best %.2f' % best[0], best[2], 'fewest lines', bl[0]); s.t.close()
if __name__ == '__main__':
    a = sys.argv[1:] + [None] * 5; seed = int(a[3] or 1)
    Climb(a[0], a[1], seed).go(float(a[2] or 300), a[4] or a[0] + f'.s{seed}.cpp', os.environ.get('POOL'))
