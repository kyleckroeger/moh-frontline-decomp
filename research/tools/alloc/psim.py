"""psim.py DUMP [SEED ITERS] : replay MWCC 1.3.2's FPR simplify (K=32, sim2 rules: sweeps in index order, immediate
degree decrements, blocked -> highest degree) and colouring (lowest volatile or already-obtained callee register no
coloured neighbour holds, else the next callee register from f31 down) on a traced graph, with the function-scope user
locals' indices permuted as a declaration order would (first declared = highest index). DUMP is nmap.py's DUMP=
output (stack, names, original target colours). Without SEED it checks the replay against the real colours (must be
all nodes) and prints the original-colour hits; with SEED it random-climbs the declaration order in simulation (ms per
order instead of a compile) and prints the best order. Verify the order with a real compile afterwards.
ADD=node:n,.. adds degree to nodes (a copy that coalesces next to them) and IDX=node:i,.. renumbers nodes (mAO loop15);
the replay line then no longer has to match, compare the target hits and the printed misses.
mT loop13 (2026-12-07), row 32: reproduced 446/446 FPR colours; showed the declaration order alone cannot reach the
original's colouring on the current graph (best ~190 of 401 target hits), so a structural difference remains.
"""
import json,os,sys,random
D=json.load(open(sys.argv[1])); st=D['stack']; tgt={int(k):v for k,v in D['tgt'].items()}
nm={x[1]:x[2] for x in D['names']}
nb={e[0]:set(e[3]) for e in st}; real={e[0]:e[4] for e in st}
K=32
def env(k): return {int(a.split(':')[0]):float(a.split(':')[1]) for a in os.environ.get(k,'').split(',') if a}
ADD,IDX=env('ADD'),env('IDX')
users=sorted(v for v in nb if v in nm and not nm[v].startswith('@') and v>=32 and v<=80)
def run(perm):
    slots=sorted(users,reverse=True)
    idx={v:v for v in nb}
    for v,s in zip(perm,slots): idx[v]=s
    idx.update(IDX)
    order=sorted(nb,key=lambda v:idx[v])
    deg={v:len(nb[v])+ADD.get(v,0) for v in nb}; rem=set(nb); push=[]
    while rem:
        got=False
        for v in order:
            if v in rem and deg[v]<K:
                rem.discard(v); push.append(v); got=True
                for u in nb[v]:
                    if u in deg: deg[u]-=1
        if not got:
            v=max(rem,key=lambda v:(deg[v],-idx[v])); rem.discard(v); push.append(v)
            for u in nb[v]:
                if u in deg: deg[u]-=1
    col={}; obt=[]
    for v in reversed(push):
        held={col[u] for u in nb[v] if u in col}|{u for u in nb[v] if u<32}
        c=next((x for x in list(range(14))+obt if x not in held),None)
        if c is None: c=31-len(obt); obt.append(c); obt.sort()
        col[v]=c
    return col
def score(col): return sum(1 for v,c in tgt.items() if col.get(v)==c)
cur=[v for v in sorted(users,reverse=True)]
c0=run(cur); print('replay matches real:',sum(1 for v in nb if c0[v]==real[v]),'/',len(nb),' target hits',score(c0),'/',len(tgt))
if ADD or IDX: print('miss',' '.join(f'{v}{nm.get(v,"")}:f{c0[v]}/f{c}' for v,c in sorted(tgt.items()) if c0[v]!=c))
if len(sys.argv)>2:
    best=score(c0); random.seed(int(sys.argv[2]))
    for it in range(int(sys.argv[3]) if len(sys.argv)>3 else 3000):
        i,j=random.randrange(len(cur)),random.randrange(len(cur))
        c=cur[:]; v=c.pop(i); c.insert(j,v)
        s=score(run(c))
        if s>=best:
            if s>best: print(it,'hits',s,flush=True)
            best=s; cur=c
    print('ORDER',' '.join(nm[v] for v in cur))
    col=run(cur)
    print('named:',' '.join(f'{nm[v]}:f{col[v]}/f{tgt.get(v)}' for v in cur))
