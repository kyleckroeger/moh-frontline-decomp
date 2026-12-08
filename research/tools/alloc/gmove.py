"""gmove.py DUMP [K]: GPR variant of mX's imove.py (mAC loop13): exact simplify+colour replay of an nmap.py DUMP=
graph (K 29; colours volatile r0,r3..r12 first, then the lowest callee register already obtained, else the next below
r31), then index experiments. Env: SET=node:index,... (score one renumbering), MOVE=n,n|all (single-node moves),
GREEDY=n (n greedy move steps). Replay is 141/141 on mZ's PROFILE_UPDATE L1 dump."""
import json,sys,os
D=json.load(open(sys.argv[1])); st=D['stack']; tgt={int(k):v for k,v in D['tgt'].items()}
K=int(sys.argv[2]) if len(sys.argv)>2 else 29
nm={x[1]:x[2] for x in D['names']}
nb={e[0]:set(e[3]) for e in st}; real={e[0]:e[4] for e in st}
VOL=[0]+list(range(3,13))
def run(idx,add={}):
    order=sorted(nb,key=lambda v:idx[v])
    deg={v:len(nb[v])+add.get(v,0) for v in nb}; rem=set(nb); push=[]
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
        c=next((x for x in VOL+sorted(obt) if x not in held),None)
        if c is None: c=31-len(obt); obt.append(c)
        col[v]=c
    return col,push
sc=lambda col: sum(1 for v,c in tgt.items() if col.get(v)==c)
base={v:v for v in nb}; c0,p0=run(base)
print('K',K,'replay',sum(c0[v]==real[v] for v in nb),len(nb),'hits',sc(c0),len(tgt))
print('realmiss',[(v,nm.get(v,''),c0[v],real[v]) for v in nb if c0[v]!=real[v]][:20])
if os.environ.get('MOVE'):
    res=[]; nodes=sorted(nb)
    mov=[int(x) for x in os.environ['MOVE'].split(',')] if os.environ['MOVE']!='all' else nodes
    for v in mov:
        for x in nodes+[max(nodes)+1]:
            idx=dict(base); idx[v]=x-0.5
            res.append((sc(run(idx)[0]),v,nm.get(v,''),x))
    res.sort(reverse=True); print(res[:20])
if os.environ.get('GREEDY'):
    idx=dict(base); cur=sc(run(idx)[0]); nodes=sorted(nb)
    for step in range(int(os.environ['GREEDY'])):
        best=(cur,None,None)
        for v in nodes:
            for x in nodes+[max(nodes)+1]:
                t=dict(idx); t[v]=x-0.5+0.001*step
                s=sc(run(t)[0])
                if s>best[0]: best=(s,v,x)
        if best[1] is None: break
        cur=best[0]; idx[best[1]]=best[2]-0.5+0.001*step
        print('step',step,cur,best[1],nm.get(best[1],''),'->',best[2],flush=True)
    col=run(idx)[0]
    print('miss',[(v,nm.get(v,''),col[v],tgt[v]) for v in tgt if col[v]!=tgt[v]])
if os.environ.get('SET'):
    idx=dict(base)
    for kv in os.environ['SET'].split(','):
        a,b=kv.split(':'); idx[int(a)]=float(b)
    col=run(idx)[0]; print('SET hits',sc(col))
    print('miss',[(v,nm.get(v,''),col[v],tgt[v]) for v in tgt if col[v]!=tgt[v]])
