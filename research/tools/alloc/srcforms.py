"""srcforms.py: the source model of fclimb.py. A marked region of straight-line C is parsed into statements; moves
rewrite it freely and check(state) compares the symbolic result (every live-out name and stored location, as an
expression tree over the region's inputs) with the starting source, so a form that changes the arithmetic is never
compiled. Only the operand order of a single + or * may differ; association and contraction structure may not."""
import re, random, copy
TOK = re.compile(r'\s*(?:(\d+\.?\d*(?:[eE][-+]?\d+)?[fFuU]?|\.\d+f?)|([A-Za-z_]\w*(?:::\w+)*)|(->|\+=|-=|\*=|/=|[-+*/=().,\[\]&;]))')
TYPES = {'float', 'double', 'int', 'short', 'long', 'unsigned', 'char', 'CVector3', 'CVector4'}
class Bad(Exception): pass
def lex(s):
    out = []; i = 0; s = s.rstrip()
    while i < len(s):
        m = TOK.match(s, i)
        if not m: raise Bad('cannot read: ' + s[i:i + 40])
        out.append((1 if m.group(1) else 2 if m.group(2) else 3, m.group(0).strip())); i = m.end()
    return out + [(0, '')]
SUB = [(r'\.d\.v\[0\]$', '.x'), (r'\.d\.v\[1\]$', '.y'), (r'\.d\.v\[2\]$', '.z'), (r'\.d\.v\[3\]$', '.w'), (r'\.d\.c\.([xyzw])$', r'.\1'), (r'\.([xyzw])$', r'.\1')]
def canon(p):
    m = re.match(r'^\(\(float\*\)&([\w.\->]+)\)\[([0-3])\]$', p)
    if m: return m.group(1) + '.' + 'xyzw'[int(m.group(2))]
    for a, b in SUB:
        q = re.sub(a, b, p)
        if q != p: return q
    return p
class P:
    """expressions: ('k',text) ('n',local) ('m',text) ('b',op,a,b) ('u',a) ('c',fn,args) ('t',type,a)"""
    def __init__(s, txt, mem): s.t = lex(txt); s.i = 0; s.mem = mem
    def pk(s): return s.t[s.i][1]
    def eat(s, x=None):
        k, v = s.t[s.i]
        if x is not None and v != x: raise Bad(f'expected {x} got {v}')
        s.i += 1; return v
    def ex(s):
        a = s.term()
        while s.pk() in ('+', '-'): op = s.eat(); a = ('b', op, a, s.term())
        return a
    def term(s):
        a = s.un()
        while s.pk() in ('*', '/'): op = s.eat(); a = ('b', op, a, s.un())
        return a
    def un(s):
        if s.pk() == '-': s.eat(); return ('u', s.un())
        if s.pk() == '(':
            save = s.i; s.eat()
            if s.pk() in TYPES:
                ty = [s.eat()]
                while s.pk() in TYPES or s.pk() == '*': ty.append(s.eat())
                s.eat(')')
                if '*' in ty: raise Bad('pointer cast outside ((float*)&X)[i]')
                return ('t', ' '.join(ty), s.un())
            if s.pk() == '(' and s.t[s.i + 1][1] == 'float' and s.t[s.i + 2][1] == '*':   # ((float*)&X)[i]
                pass
            a = s.ex(); s.eat(')'); return s.post_paren(a)
        return s.prim()
    def post_paren(s, a): return a
    def prim(s):
        k, v = s.t[s.i]; s.i += 1
        if k == 1: return ('k', v)
        if k != 2: raise Bad('unexpected ' + v)
        if s.pk() == '(':
            s.eat(); args = []
            while s.pk() != ')':
                args.append(s.ex())
                if s.pk() == ',': s.eat()
            s.eat(')'); return ('c', v, tuple(args))
        p = v
        while s.pk() in ('.', '->', '['):
            o = s.eat()
            if o == '[': p += '[' + s.eat() + ']'; s.eat(']')
            else: p += o + s.eat()
        return ('m', p) if p != v or v in s.mem else ('n', v)
FC = re.compile(r'\(\(float\*\)&([\w.]+)\)\[(\d)\]')
def unfc(t): return FC.sub(lambda m: m.group(1) + '.fc' + m.group(2), t)
def canonm(p):
    m = re.match(r'(.*)\.fc(\d)$', p)
    return m.group(1) + '.' + 'xyzw'[int(m.group(2))] if m else canon(p)
def show(e, pr=0):
    k = e[0]
    if k == 'm':
        m = re.match(r'(.*)\.fc(\d)$', e[1]); return f'((float*)&{m.group(1)})[{m.group(2)}]' if m else e[1]
    if k in 'kn': return e[1]
    if k == 'u': return '-' + show(e[1], 3)
    if k == 't': return f'({e[1]})' + show(e[2], 3)
    if k == 'c': return f'{e[1]}({", ".join(show(a) for a in e[2])})'
    q = 1 if e[1] in '+-' else 2; s = f'{show(e[2], q)} {e[1]} {show(e[3], q + 1)}'
    return '(' + s + ')' if q < pr else s
# statements: ['as', lhs expr, op ('=', '+=', ..), rhs] | ['v', A, op, B] (whole-vector operator) | ['w', A, op, CVector3(x, y, z)]
class Region:
    def __init__(s, opts): s.o = opts
def parse_region(text, opts):
    """opts: live={..} names used after the region, mem={..} bare member names, vec={..} vector objects,
    noalias={..} bases that overlap nothing, pure/helpers {name: (params, body expr text)}"""
    decl = []; st = []; mode = {}
    text = re.sub(r'//[^\n]*', '', text); text = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
    for raw in text.split(';'):
        t = ' '.join(raw.split())
        if not t: continue
        if re.search(r'[{}]', t): raise Bad('control flow in a region: ' + t[:60])
        m = re.match(r'^((?:(?:const|unsigned|float|double|int|short|long|char|CVector\d?|bool)\b\s*)+)(.*)$', t); ty = None
        if m and not m.group(2).startswith(('(', ')')):
            ty, t = m.group(1).strip(), m.group(2); cst = 'const' in ty; ty = ty.replace('const', '').strip()
            if t.startswith('const '): cst = True; t = t[6:]
            if '=' not in t:
                for n in t.split(','): decl.append((ty, n.strip()))
                continue
            n = t.split('=')[0].strip()
            if not re.match(r'^\w+$', n): raise Bad('declaration: ' + t)
            decl.append((ty, n)); mode[n] = 2 if cst else 1
        m = re.match(r'^(\w+) ([-+*]=) (\w+)$', t)
        if m and m.group(1) in opts['vec']: st.append(['v', m.group(1), m.group(2), m.group(3)]); continue
        p = P(unfc(t), opts['mem']); l = p.prim(); op = p.eat(); r = p.ex()
        if l[0] == 'n' and l[1] in opts['vec'] and r[0] == 'c' and r[1] == 'CVector3' and len(r[2]) == 3 and not p.pk(): st.append(['w', l, op, r]); continue
        if l[0] not in 'nm' or op not in ('=', '+=', '-=', '*=', '/=') or p.pk(): raise Bad('statement: ' + t)
        st.append(['as', l, op, r])
    return {'decl': decl, 'st': st, 'mode': mode, 'opts': opts}
def names(e, out):
    if e[0] == 'n': out.append(e[1])
    elif e[0] == 'b': names(e[2], out); names(e[3], out)
    elif e[0] == 'u': names(e[1], out)
    elif e[0] == 't': names(e[2], out)
    elif e[0] == 'c': [names(a, out) for a in e[2]]
    return out
def symb(r):
    """-> (live-out values, memory) as nested tuples with + and * operands sorted"""
    o = r['opts']; env = {}; mem = {}; wlog = []; H = o['helpers']; ic = o.setdefault('_ic', {})
    def I(x): return ic.setdefault(x, len(ic))
    def mk(op, a, b): return I(('b', op) + ((min(a, b), max(a, b)) if op in '+*' else (a, b)))
    def base(p): return re.split(r'\.|->|\[', p)[0] if re.search(r'\.|->|\[', p) else 'this'
    def lp(p): return canonm(p)
    def load(p):
        c = lp(p)
        if c in mem: 
            b = base(c)
            if b in o['noalias'] or not any(q != b for q, _ in wlog[mem[c][1]:]): return mem[c][0]
            return I(('ld', c, mem[c][0], tuple(x for q, x in wlog[mem[c][1]:] if q != b)))
        b = base(c)
        if b in o['noalias'] or b in o['vec']: return I(('in', c))
        al = tuple(x for q, x in wlog if q != b); return I(('in', c, al)) if al else I(('in', c))
    def store(p, v):
        c = lp(p); b = base(c)
        if b not in o['noalias'] and b not in o['vec']: wlog.append((b, I((c, v))))
        mem[c] = (v, len(wlog))
    def ev(e, loc=None):
        k = e[0]
        if k == 'k': return I(e)
        if k == 'n':
            if loc is not None and e[1] in loc: return loc[e[1]]
            return env[e[1]] if e[1] in env else I(('in', e[1]))
        if k == 'm': return load(e[1])
        if k == 'b': return mk(e[1], ev(e[2], loc), ev(e[3], loc))
        if k == 'u': return I(('u', ev(e[1], loc)))
        if k == 't': return I(('t', e[1], ev(e[2], loc)))
        if e[1] in H: ps, body = H[e[1]]; return ev(body, dict(zip(ps, [ev(a, loc) for a in e[2]])))
        return I(('c', e[1]) + tuple(ev(a, loc) for a in e[2]))
    for x in r['st']:
        if x[0] == 'v':
            for c in '.x', '.y', '.z':
                a = load(x[1] + c); b = load(x[3] + c) if x[3] in o['vec'] else ev(('n', x[3])); store(x[1] + c, mk(x[2][0], a, b))
            continue
        if x[0] == 'w':
            q = [ev(a) for a in x[3][2]]
            for c, b in zip(('.x', '.y', '.z'), q): store(x[1][1] + c, b if x[2] == '=' else mk(x[2][0], load(x[1][1] + c), b))
            continue
        _, l, op, e = x; v = ev(e)
        if l[0] == 'n':
            if op != '=': v = mk(op[0], ev(l), v)
            env[l[1]] = v
        else:
            if op != '=': v = mk(op[0], load(l[1]), v)
            store(l[1], v)
    live = {n: v for n, v in env.items() if n in o['live']}
    if any(n in o.get('need', ()) and n not in env for n in o['live']): pass
    return live, {p: v[0] for p, v in mem.items() if base(p) not in o['dead']}, tuple(wlog) if len({b for b, _ in wlog}) > 1 else ()   # stores through bases that may overlap keep their order
def defs_ok(r):
    """no read of a region local before its first definition; init-at-declaration modes are legal"""
    loc = {n for _, n in r['decl']}; seen = set(); nd = {}
    for x in r['st']:
        if x[0] == 'v':
            if x[3] in loc and x[3] not in r['opts']['vec'] and x[3] not in seen: return False
            continue
        for n in names(x[3], []) + ([x[1][1]] if x[1][0] == 'n' and x[2] != '=' else []):
            if n in loc and n not in seen: return False
        if x[1][0] == 'n':
            n = x[1][1]; nd[n] = nd.get(n, 0) + 1; seen.add(n)
    for n, m in r['mode'].items():
        if m == 2 and nd.get(n, 0) != 1: r['mode'][n] = 1
    return True
def steer(r):
    """cost of unnatural source: name-to-name copies (a copy that only steers registers is a declined form; one that
    a compound statement then changes is cheap) and locals reused for a second, unrelated value"""
    c = 0.; S = r['st']; nd = {}
    for i, x in enumerate(S):
        if x[0] != 'as' or x[1][0] != 'n' or x[2] != '=': continue
        n = x[1][1]; nd[n] = nd.get(n, 0) + 1
        if x[3][0] == 'n':
            y = next((y for y in S[i + 1:] if y[0] == 'as' and (y[1] == x[1] or n in names(y[3], []))), None)
            c += .2 if y and y[1] == x[1] and y[2] != '=' else 2.
        if nd[n] > 1 and n not in names(x[3], []): c += .6
    for x in S:   # spellings: ((float*)&v)[i] worst, v[i] a little worse than the named field
        if x[0] == 'v': continue
        for e in (x[1], x[3]):
            for _, q in subs(e):
                if q[0] == 'm': c += .15 if '.fc' in q[1] else .03 if '.d.v[' in q[1] else 0
    return c
def render(r, ind):
    first = set(); out = []; done = set(); body = []
    for x in r['st']:
        if x[0] == 'v': body.append(f'{x[1]} {x[2]} {x[3]};'); continue
        s = f'{show(x[1])} {x[2]} {show(x[3])};'
        if x[1][0] == 'n':
            n = x[1][1]
            if n not in done and r['mode'].get(n) and x[2] == '=':
                ty = next(t for t, q in r['decl'] if q == n); s = ('const ' if r['mode'][n] == 2 else '') + ty + ' ' + s; first.add(n)
            done.add(n)
        body.append(s)
    out = [f'{t} {n};' for t, n in r['decl'] if n not in first]
    return '\n'.join(ind + l for l in out + body)
def subs(e, path=()):
    yield path, e
    if e[0] == 'b': yield from subs(e[2], path + (2,)); yield from subs(e[3], path + (3,))
    elif e[0] == 'u': yield from subs(e[1], path + (1,))
    elif e[0] == 't': yield from subs(e[2], path + (2,))
    elif e[0] == 'c':
        for i, a in enumerate(e[2]): yield from subs(a, path + (('a', i),))
def put(e, path, v):
    if not path: return v
    p = path[0]
    if isinstance(p, tuple): a = list(e[2]); a[p[1]] = put(a[p[1]], path[1:], v); return (e[0], e[1], tuple(a))
    return e[:p] + (put(e[p], path[1:], v),) + e[p + 1:]
def clone(r): return {'decl': list(r['decl']), 'st': [list(x) for x in r['st']], 'mode': dict(r['mode']), 'opts': r['opts']}
def prune(r):
    used = set()
    for x in r['st']:
        if x[0] == 'v': used |= {x[1], x[3]}; continue
        used |= set(names(x[3], [])) | set(names(x[1], []))
        for e in (x[1], x[3]):
            for _, q in subs(e):
                if q[0] == 'm': used.add(re.split(r'\.|->|\[', q[1])[0])
    keep = r['opts']['live'] | r['opts']['vec']
    r['decl'] = [d for d in r['decl'] if d[1] in used or d[1] in keep]
    r['mode'] = {n: m for n, m in r['mode'].items() if n in used}
ALL = ('move', 'chain', 'decl', 'flip', 'split', 'join', 'helper', 'load', 'name', 'inline', 'reuse', 'fork', 'mode', 'vec', 'scalar', 'spell')
WEIGHT = {'move': 4, 'chain': 2.5, 'decl': 4, 'flip': 1.5, 'reuse': .6, 'mode': .7}
def mutate(r, rng, kinds):
    """one random move on a copy; None when it does not apply"""
    r = clone(r); S = r['st']; D = r['decl']; k = rng.choices(kinds, [WEIGHT.get(q, 1) for q in kinds])[0]; o = r['opts']; N = len(S)
    if not N: return None
    i = rng.randrange(N); x = S[i]
    def fresh(hint):
        hint = re.sub(r'\W+', '', hint); hint = re.sub(r'\d+$', '', hint)[:8] or 't'; have = {n for _, n in D} | o['taken']; q = 1
        if hint[0].isdigit(): hint = 't' + hint
        while f'{hint}{q}' in have: q += 1
        return f'{hint}{q}'
    def newdecl(n): D.insert(rng.randrange(len(D) + 1), ('float', n))
    tmp = lambda l: l[0] == 'n' and l[1] not in o['live'] and l[1] not in o['vec'] or l[0] == 'm' and re.split(r'\.|->|\[', l[1])[0] in o['dead']
    if k == 'move':
        w = rng.choice((1, 1, 1, 2, 3)); b = S[i:i + w]; del S[i:i + w]
        j = rng.randrange(len(S) + 1) if rng.random() < .4 else max(0, min(len(S), i + rng.choice((-3, -2, -1, 1, 2, 3)))); S[j:j] = b
    elif k == 'chain':       # a statement and the next ones that read (or go on changing) its value move together
        if x[0] != 'as': return None
        key = lambda l: l[1] if l[0] == 'n' else canonm(l[1])
        g = [i]; v = {key(x[1])}
        for j in range(i + 1, N):
            y = S[j]
            if y[0] != 'as' or len(g) > 3: break
            if key(y[1]) in v or any(e[0] in 'nm' and key(e) in v for _, e in subs(y[3])):
                g.append(j); v.add(key(y[1]))
                if rng.random() < .5: break
        b = [S[j] for j in g]
        for j in reversed(g): del S[j]
        j = rng.randrange(len(S) + 1) if rng.random() < .5 else max(0, min(len(S), i + rng.randrange(-8, 9))); S[j:j] = b
    elif k == 'decl':
        if len(D) < 2: return None
        a = rng.randrange(len(D)); d = D.pop(a); D.insert(rng.randrange(len(D) + 1), d)
    elif k == 'mode':
        L = [n for t, n in D if n not in o['vec'] and n not in o['live']]
        if not L: return None
        n = rng.choice(L); r['mode'][n] = rng.choice((0, 1, 2))
    elif k == 'vec':
        if x[0] == 'v':
            S[i:i + 1] = [['as', ('m', x[1] + s), x[2], ('m', x[3] + s) if x[3] in o['vec'] else ('n', x[3])] for s in ('.d.c.x', '.d.c.y', '.d.c.z')]
        else:
            if x[0] != 'as' or x[2] == '=' or x[1][0] != 'm' or x[3][0] not in 'nm': return None
            A = canonm(x[1][1]).rsplit('.', 1)[0]; B = x[3][1] if x[3][0] == 'n' else canonm(x[3][1]).rsplit('.', 1)[0]
            if A not in o['vec'] or (x[3][0] == 'm' and B not in o['vec']): return None
            js = [j for j, y in enumerate(S) if y[0] == 'as' and y[2] == x[2] and y[1][0] == 'm' and canonm(y[1][1]).rsplit('.', 1)[0] == A
                  and (y[3] == x[3] if x[3][0] == 'n' else y[3][0] == 'm' and canonm(y[3][1]) == B + canonm(y[1][1])[len(A):])]
            if len(js) != 3: return None
            if x[2] not in o['vops']: return None
            S[i] = ['v', A, x[2], B]
            for j in sorted(js, reverse=True):
                if j != i: del S[j]
    elif x[0] == 'v': return None
    elif k == 'scalar':
        if x[1][0] != 'm' or not tmp(x[1]) or len(D) >= o['maxdecl']: return None
        c = canonm(x[1][1]); vs = [c] if rng.random() < .5 else [c[:-1] + q for q in 'xyz']; b = c.split('.')[0]
        if any(y[0] in 'vw' and (y[1] == b or y[3] == b) for y in S): return None
        at = rng.randrange(len(D) + 1)
        for q in vs:
            n = fresh(b + q[-1:])
            D.insert(at, ('float', n))
            for y in S:
                if y[0] == 'v': continue
                if y[1][0] == 'm' and canonm(y[1][1]) == q: y[1] = ('n', n)
                for p, e in list(subs(y[3])):
                    if e[0] == 'm' and canonm(e[1]) == q: y[3] = put(y[3], p, ('n', n))
    elif k == 'flip':
        c = [(p, e) for p, e in subs(x[3]) if e[0] == 'b' and e[1] in '+*']
        if not c: return None
        p, e = rng.choice(c); x[3] = put(x[3], p, ('b', e[1], e[3], e[2]))
    elif k == 'split':       # v = a op b  ->  v = a; v op= b
        if x[2] != '=' or x[3][0] != 'b': return None
        if x[3][1] + '=' not in ('+=', '-=', '*='): return None
        if x[0] != 'as' or x[1][0] == 'm' and not tmp(x[1]) and not o.get('memsplit'): return None
        S[i:i + 1] = [['as', x[1], '=', x[3][2]], ['as', x[1], x[3][1] + '=', x[3][3]]]
    elif k == 'join':        # v op= b folded into the last plain def of v
        if x[0] != 'as' or x[2] == '=': return None
        j = next((j for j in range(i - 1, -1, -1) if S[j][0] == 'as' and S[j][1] == x[1]), None)
        if j is None: S[i] = ['as', x[1], '=', ('b', x[2][0], x[1], x[3])]
        elif rng.random() < .7 and S[j][2] == '=': S[i] = ['as', x[1], '=', ('b', x[2][0], S[j][3], x[3])]; del S[j]
        else: S[i] = ['as', x[1], '=', ('b', x[2][0], x[1], x[3])]
    elif k == 'helper':
        c = [(p, e) for p, e in subs(x[3]) if e[0] == 'b' and e[1] in o['wrap'] or e[0] == 'c' and e[1] in o['wrap'].values()]
        if not c: return None
        p, e = rng.choice(c)
        if e[0] == 'b': x[3] = put(x[3], p, ('c', o['wrap'][e[1]], (e[2], e[3])))
        else: x[3] = put(x[3], p, ('b', next(a for a, b in o['wrap'].items() if b == e[1]), e[2][0], e[2][1]))
    elif k in ('load', 'name'):   # give a member load / a subexpression its own local
        c = [(p, e) for p, e in subs(x[3]) if (e[0] == 'm' if k == 'load' else e[0] == 'b' and p)]
        if not c or len(D) >= o['maxdecl']: return None
        p, e = rng.choice(c); n = fresh(canonm(e[1]).rsplit('.', 1)[-1] if k == 'load' else 't')
        key = canonm(e[1]) if k == 'load' else e; every = k == 'load' and rng.random() < .8
        first = i
        for j, y in enumerate(S):
            if y[0] == 'v' or (j != i and not every): continue
            for p2, e2 in list(subs(y[3])):
                if (j == i and p2 == p and not every) or every and e2[0] == 'm' and canonm(e2[1]) == key: y[3] = put(y[3], p2, ('n', n)); first = min(first, j)
        S.insert(rng.randrange(max(0, first - 4), first + 1) if rng.random() < .5 else first, ['as', ('n', n), '=', e]); newdecl(n)
    elif k == 'inline':
        if x[0] != 'as' or x[2] != '=' or not tmp(x[1]): return None
        n = x[1][1]; me = (lambda e: e == ('n', n)) if x[1][0] == 'n' else (lambda e: e[0] == 'm' and canonm(e[1]) == canonm(n))
        if sum(1 for y in S if y[0] == 'as' and me(y[1])) != 1: return None
        if x[1][0] == 'm' and any(y[0] in 'vw' and n.split('.')[0] in (y[1], y[3]) for y in S): return None
        for y in S:
            if y[0] == 'v' and y[3] == n: return None
            if y is x or y[0] == 'v': continue
            while True:
                q = next((p for p, e in subs(y[3]) if me(e)), None)
                if q is None: break
                y[3] = put(y[3], q, x[3])
        del S[i]
    elif k == 'reuse':       # v's webs go into u
        L = [n for _, n in D if n not in o['vec']]; v = [n for n in L if n not in o['live']]
        if not v or len(L) < 2: return None
        v = rng.choice(v); u = rng.choice([n for n in L if n != v]); ren(S, v, u, 0)
        S[:] = [y for y in S if not (y[0] == 'as' and y[2] == '=' and y[1] == y[3])]
    elif k == 'fork':        # a later plain definition starts a new variable
        if x[0] != 'as' or x[1][0] != 'n' or x[2] != '=' or x[1][1] in o['live'] or len(D) >= o['maxdecl']: return None
        v = x[1][1]
        if not any(y[0] == 'as' and y[1] == x[1] for y in S[:i]): return None
        n = fresh(v); e = x[3]; ren(S, v, n, i); x[3] = e; newdecl(n)
    elif k == 'spell':
        c = [(0, p, e) for p, e in subs(x[3]) if e[0] == 'm'] + ([(1, (), x[1])] if x[1][0] == 'm' else [])
        if not c: return None
        w, p, e = rng.choice(c); q = canonm(e[1]); a, _, b = q.rpartition('.')
        if not a or b not in 'xyzw': return None
        t = ('m', a + rng.choice(o['spell']).replace('C', b).replace('I', str('xyzw'.index(b))))
        if w: x[1] = t
        else: x[3] = put(x[3], p, t)
    prune(r)
    if not defs_ok(r): return None
    return r
def ren(S, v, n, start):
    for y in S[start:]:
        if y[0] == 'v':
            if y[3] == v: y[3] = n
            continue
        for p, e in list(subs(y[3])):
            if e == ('n', v): y[3] = put(y[3], p, ('n', n))
        if y[1] == ('n', v): y[1] = ('n', n)
