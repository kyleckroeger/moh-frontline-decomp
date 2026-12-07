"""preorder.py DUMP BLOCKLINE SRC LO HI : which pre-RA INPUT order of one block gives the original's instruction order?

DUMP is a sched.py dump of SRC; BLOCKLINE is the dump line of the block's '--- block' header (pre-RA pass); LO..HI
are the block's instruction indices in the function (the same rows d.py / dump.py print; HI excludes the branch).
The block must not be rescheduled after allocation in our build (then our final order = the pre-RA picks).
Our block's instructions are matched to the original's by symbolic value (loads by base/offset, arithmetic by its
operands' values), then ssim.schedule replays the pre-RA pass:
  (default)   our input order, or ORDER='python list of node numbers' -> mismatching positions vs the original
  GREEDY=1    best single node moves (repeated) that reach the original's order: names the nodes whose
              codegen position differs (e.g. a product emitted before or after its add).
Env KEY = substring of the function name in research/drafts/index.tsv (picks the original's address/size).
mN loop12 (2026-12-07), row 45 CVolBox::TestCollision(CVolCapsule): showed the tail needed the products emitted
before the adds (Evaluate/BoxPoint `x = t * d.x; x = s.x + x;`).
"""
import sys, re, os, json, csv, tempfile
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ssim, fast, varmap
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))) + '/'
dump, bl, src, lo, hi = sys.argv[1], int(sys.argv[2]), sys.argv[3], int(sys.argv[4]), int(sys.argv[5])
txt = open(dump).read().split('\n'); optab = ssim.parse_optab(txt)
blk = next(b for s, b, p in ssim.blocks(txt) if s + 1 == bl)
nodes, picks = ssim.parse(blk); picks = [p for p in picks if nodes[p[1]].op != 'BF']
key = os.environ['KEY']
for row in csv.DictReader(open(R + 'research/drafts/index.tsv'), delimiter='\t'):
    if key in row['function']: break
else: sys.exit('no row')
a = row['address'].replace('0x', ''); e = hex(int(a, 16) + int(row['size']))
o = varmap.rows(['--start-address=0x' + a, '--stop-address=' + e, fast.ELF])
with tempfile.TemporaryDirectory() as w:
    cfg = json.load(open(R + row['compile_settings_from'])); obj, log = fast.compile_object(cfg, open(src).read(), w)
    m = varmap.rows(['--disassemble=' + row['function'], obj])
O = [x.split() for x in o[lo:hi]]; M = [x.split() for x in m[lo:hi]]
assert len(M) == len(picks), (len(M), len(picks))
def sym(lines):
    reg = {}; out = []; cnt = {}
    for op, args in lines:
        a = args.split(',')
        if op in ('lfs', 'lfd'):
            mm = re.match(r'(-?\d+)\((\w+)\)', a[1]); s = (op, mm.group(2), int(mm.group(1))); reg[a[0]] = s
        elif op in ('stfs', 'stfd'):
            mm = re.match(r'(-?\d+)\((\w+)\)', a[1]); s = (op, mm.group(2), int(mm.group(1)), reg.get(a[0]))
        elif op == 'fcmpo':
            s = (op, reg.get(a[1]), reg.get(a[2]))
        else:
            ops = [reg.get(x, x) for x in a[1:]]
            if op in ('fadds', 'fmuls'): ops = sorted(ops, key=repr)
            s = (op,) + tuple(ops); reg[a[0]] = s
        k = repr(s); cnt[k] = cnt.get(k, 0) + 1; out.append(k + '#%d' % cnt[k])
    return out
so = sym([(x[0], x[1]) for x in O]); sm = sym([(x[0], x[1]) for x in M])
idx = {k: i for i, k in enumerate(so)}
miss = [k for k in sm if k not in idx]
if miss: sys.exit('unmatched: %s' % miss[:5])
node2orig = {n: idx[sm[i]] for i, (c, n) in enumerate(picks)}
N = len(nodes)
preds = {j: set() for j in range(N)}
for i, x in enumerate(nodes):
    for j, l in x.succ: preds[j].add(i)
def ev(order, show=False):
    pos = {n: k for k, n in enumerate(order)}
    if any(pos[p] > pos[n] for n in order for p in preds[n]): return 999
    nl = []
    for n in order:
        x = nodes[n]; nd = ssim.Node(); nd.op = x.op; nd.f4 = x.f4; nd.args = x.args; nd.lat = x.lat
        nd.succ = sorted((pos[j], l) for j, l in x.succ); nl.append(nd)
    out, h, sl = ssim.schedule(nl, optab, prera=True)
    seq = [node2orig[order[i]] for _, i in out if order[i] in node2orig]
    if show: print(seq)
    return sum(1 for x, y in zip(seq, sorted(seq)) if x != y)
if os.environ.get('GREEDY'):
    def move(o, n, p):
        o = [x for x in o if x != n]; o.insert(p, n); return o
    cur = list(range(N)); cs = ev(cur); print('start', cs)
    for it in range(8):
        res = []
        for n in range(N):
            for p in range(N):
                o = move(cur, n, p)
                if o != cur:
                    sc = ev(o)
                    if sc < cs: res.append((sc, n, p, o))
        if not res: break
        res.sort(key=lambda r: r[0])
        print('move', res[0][1:3], '->', res[0][0], ' alternatives', [r[:3] for r in res[1:8]], flush=True)
        cs, cur = res[0][0], res[0][3]
        if cs == 0: break
else:
    order = eval(os.environ['ORDER']) if os.environ.get('ORDER') else list(range(N))
    print('mismatching positions', ev(order, show=True))
