"""postreplay.py UNIT FUNC ADDR SIZE SRC SCHED BLOCK START: would a post-allocation reschedule of one block give the original?

Compiles SRC (unit config/GMFE69/UNIT.json), takes pre-RA block number BLOCK from SCHED (a sched.py dump of SRC) and
our final instructions from index START (the block's first non-branch instruction; it must not have been rescheduled
after allocation in ours, i.e. our final order = its pre-RA picks). It rebuilds the post-allocation graph (the pre-RA
data/memory edges plus anti/output edges on the real registers), replays ssim.schedule(prera=False) with the pre-RA
pick order as input order, and compares with the original's instructions at the same indices.

"postRA == orig" means the original's block was rescheduled after allocation and ours was not: look for an edit that
inserts or deletes pcode in that block between the passes (a coalesced temp->temp copy, a dead pcode that 0x579ee5
deletes) and changes no code (research/notes/matching-rules.md, "A dead instruction deleted before allocation...").
mR (loop13) on row 45 block 2: ours 12 lines off, replay 0.
"""
import sys, json, copy, tempfile, re, os
R = os.path.dirname(os.path.abspath(__file__)) + '/../../..'
sys.path.insert(0, R + '/research/tools'); sys.path.insert(0, R + '/research/tools/alloc')
import fast, varmap, ssim

U, F, A, S, src, schedf, B, K = sys.argv[1:9]
A = int(A, 16); S = int(S); B = int(B); K = int(K)
with tempfile.TemporaryDirectory() as w:
    obj, log = fast.compile_object(json.load(open(f'{R}/config/GMFE69/{U}.json')), open(src).read(), w)
    if not obj: sys.exit(log[-2000:])
    m = varmap.rows(['--disassemble=' + F, obj])
o = varmap.rows(['--start-address=%#x' % A, '--stop-address=%#x' % (A + S), fast.ELF])
txt = open(schedf).read().split('\n'); optab = ssim.parse_optab(txt)
blk = None
for st, bl, pre in ssim.blocks(txt):
    if pre and txt[st].startswith('--- block %d ' % B): blk = bl; break
if blk is None: sys.exit('no pre-RA block %d' % B)
nodes, picks = ssim.parse(blk)
seq = [n for c, n in picks if not nodes[n].op.startswith('B')]
asm = {n: m[K + i] for i, n in enumerate(seq)}

def du(s):
    op, _, args = s.partition(' '); ar = [x for x in re.split(r'[,()]', args) if x]
    regs = [x for x in ar if re.match(r'^(r|f|cr)\d+$', x)]
    if op.startswith('st'): return [], regs
    if op.startswith('fcmp') or op.startswith('cmp'):
        return ([ar[0]] if ar[0].startswith('cr') else ['cr0']), [x for x in regs if not x.startswith('cr')]
    if op.endswith('.'): return regs[:1] + ['cr0'], regs[1:]
    return regs[:1], regs[1:]

order = seq + [n for n in range(len(nodes)) if n not in asm]
pos = {n: i for i, n in enumerate(order)}
nn = []
for n in order:
    x = copy.copy(nodes[n]); x.succ = [(pos[j], l) for j, l in nodes[n].succ]; nn.append(x)
for i in range(len(seq)):
    di, ui = du(asm[order[i]])
    for j in range(i + 1, len(seq)):
        dj, uj = du(asm[order[j]])
        if (set(ui) & set(dj)) or (set(di) & set(dj)):
            if not any(q == j for q, _ in nn[i].succ): nn[i].succ.append((j, 0))
out, h, sl = ssim.schedule(nn, optab, prera=False)
res = [asm[order[q]] for c, q in out if order[q] in asm]
oo = o[K:K + len(seq)]
print('ours vs orig', sum(1 for x, y in zip(m[K:K + len(seq)], oo) if x != y),
      'postRA vs orig', sum(1 for x, y in zip(res, oo) if x != y), 'of', len(seq))
for i, (x, y) in enumerate(zip(res, oo)):
    if x != y: print(K + i, x, '|', y)
