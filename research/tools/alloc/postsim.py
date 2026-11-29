"""postsim.py <sched dump> <block start line> <regs: 'orig'|'ours'|file> [order: 'final'|'pre']
Rebuild the post-RA graph of a pre-RA-scheduled block with real registers (memory edges copied from
the pre-RA graph by node identity) and replay the post-RA scheduler. Real registers come from the
final code (orig disasm or ours), matched to pre-RA nodes through the pre-RA pick order (needs blind 0)."""
import sys,re,os
R='/home/kyle/workspace/moh-frontline'
sys.path.insert(0,R+'/research/tools/alloc'); sys.path.insert(0,R+'/research/tools')
import ssim
def load(dump,line):
    txt=open(dump).read().split('\n'); optab=ssim.parse_optab(txt)
    for st,blk,pre in ssim.blocks(txt):
        if st+1==line or st==line:
            nodes,picks=ssim.parse(blk); return nodes,picks,optab
    raise SystemExit('no block')
MEMOPS=('LFS','LFD','LWZ','STFS','STFD','STW','LHA','LHZ','LBZ','STH','STB')
def memedges(nodes):
    """pre-RA edges between two memory ops = memory deps (keep them)."""
    m=set()
    for i,n in enumerate(nodes):
        for j,l in n.succ:
            if j<len(nodes) and n.op in MEMOPS and nodes[j].op in MEMOPS: m.add((i,j,l))
    return m
def du(op,regs):
    """regs: list of real regs in asm operand order; return defs,uses"""
    if op.startswith("ST"): return set(),set(regs)
    if not regs: return set(),set()
    return {regs[0]},set(regs[1:])
def build(seq,mem,lat):
    """seq: list of (node_id, op, regs) in input order; returns ssim nodes in input order"""
    n=len(seq); pos={s[0]:k for k,s in enumerate(seq)}; succ=[dict() for _ in range(n)]
    D=[du(s[1],s[2]) for s in seq]
    def e(i,j,l): succ[i][j]=max(succ[i].get(j,-1),l)
    for i in range(n):
        for j in range(i+1,n):
            di,ui=D[i]; dj,uj=D[j]
            if di&uj: e(i,j,lat[seq[i][1]])
            if ui&dj: e(i,j,0)
            if di&dj: e(i,j,0)
    for a,b,l in mem:
        i,j=pos[a],pos[b]
        if i<j: e(i,j,l)
        else: raise SystemExit('mem order violated %d %d'%(a,b))
    out=[]
    for k,(nid,op,rg) in enumerate(seq):
        x=ssim.Node(); x.op=op; x.f4=op.startswith('ST'); x.args=','.join(('=' if (r in D[k][0]) else '')+r for r in rg); x.lat=lat[op]; x.succ=sorted(succ[k].items()); out.append(x)
    return out
def asmregs(line):
    return re.findall(r'\b[rf]\d+\b',line)
