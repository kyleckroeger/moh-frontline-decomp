"""degfit.py SRC FUNC [F|R] [STEPS]: which missing (+) or extra (-) coalesced copies would give the original's registers?
A copy the coalescer deletes leaves +1 degree on every web live across it, so a hypothesis is `+k on anchor n and its
neighbours`. Replays simplify + colouring with every anchor and k, judged by `order` (unmet colour requirements) and
wrong nodes, and applies the best step greedily; IDX=1 also tries single index moves in each step."""
import sys, os, colobj
VF = list(range(14)); VR = [0] + list(range(3, 13))
class G:
    def __init__(s, rec, tgt):
        s.st = rec['nodes']; s.tgt = tgt; s.cls = rec['cls']; s.nb = {e[0]: [u for u in e[3]] for e in s.st}; s.set = {v: set(n) for v, n in s.nb.items()}
        s.real = {e[0]: e[4] for e in s.st}; s.K = 32 if s.cls == 3 else 29; s.vol = VF if s.cls == 3 else VR
    def run(s, idx, add, log=None):
        nb = s.nb; order = sorted(nb, key=lambda v: idx[v]); deg = {v: len(nb[v]) + add.get(v, 0) for v in nb}; rem = set(nb); push = []; K = s.K
        while rem:
            got = False
            for v in order:
                if v in rem:
                    if log is not None: log.setdefault(v, []).append(deg[v])
                    if deg[v] < K:
                        rem.discard(v); push.append(v); got = True
                        for u in s.set[v]:
                            if u in deg: deg[u] -= 1
            if not got:
                v = max(rem, key=lambda v: (deg[v], -idx[v])); rem.discard(v); push.append(v)
                for u in s.set[v]:
                    if u in deg: deg[u] -= 1
        col = {}; obt = []
        for v in reversed(push):
            held = {col[u] for u in s.set[v] if u in col} | {u for u in s.set[v] if u < 32}
            c = next((x for x in s.vol + sorted(obt) if x not in held), None)
            if c is None: c = 31 - len(obt); obt.append(c)
            col[v] = c
        return col, push[::-1]
    def unmet(s, pop):
        done = set(); obt = set(); t = s.tgt; tot = 0; vs = set(s.vol)
        for v in pop:
            c = t.get(v); done.add(v)
            if c is None: continue
            held = {t[u] for u in s.set[v] if u in done and u in t} | {u for u in s.set[v] if u < 32}
            if c in vs: tot += sum(1 for x in s.vol[:s.vol.index(c)] if x not in held)
            else:
                tot += sum(1 for x in s.vol if x not in held) + sum(1 for x in obt if x not in held and (x < c if c in obt else x != c))
                if c not in obt: tot += sum(1 for x in range(c + 1, 32) if x not in obt)
                obt.add(c)
        return tot
    def sc(s, idx, add):
        c, p = s.run(idx, add); return s.unmet(p) + sum(1 for v, x in s.tgt.items() if c[v] != x), c
if __name__ == '__main__':
    t = colobj.target_from_env(sys.argv[2]); print(t.run(open(sys.argv[1]).read(), full=True))
    cls = 3 if (sys.argv[3] if len(sys.argv) > 3 else 'F') == 'F' else 4; g = G(*t.graph[cls]); pc = t.graph[cls][0]['pcode']
    where = {}
    for i, (b, op, ops) in enumerate(pc):
        for q in ops:
            if q[0] == 0 and q[1] == cls: where.setdefault(q[3], f'b{b}:{op}')
    idx = {v: v for v in g.nb}; add = {}; best, c = g.sc(idx, add); print('replay', sum(c[v] == g.real[v] for v in c), '/', len(c), 'score', best)
    for step in range(int(sys.argv[4]) if len(sys.argv) > 4 else 4):
        res = []
        for n in g.nb:
            grp = [u for u in g.set[n] if u >= 32] + [n]
            for k in (-2, -1, 1, 2, 3, 4, 6, 8, 10, 12):
                a = dict(add)
                for u in grp: a[u] = a.get(u, 0) + k
                res.append((g.sc(idx, a)[0], abs(k), 'deg', n, k, a, idx))
            if os.environ.get('IDX'):
                for x in sorted(g.nb)[::2]:
                    j = dict(idx); j[n] = x - .5 + .01 * step; res.append((g.sc(j, add)[0], .5, 'idx', n, x, add, j))
        res.sort(key=lambda r: r[:2] + r[3:5])
        for r in res[:6]: print('  ', r[0], r[2], r[3], where.get(r[3]), r[4], 'orig', g.tgt.get(r[3]))
        if res[0][0] >= best: break
        best, add, idx = res[0][0], res[0][5], res[0][6]; print('step', step, best, res[0][2:5], flush=True)
    c = g.sc(idx, add)[1]; print('left', [(v, where.get(v), c[v], g.tgt[v]) for v in g.tgt if c[v] != g.tgt[v]]); t.close()
