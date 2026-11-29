"""thrfit.py json rec K nmap [maxpairs]: threshold sweep. Finds every node whose degree AT ITS VISIT is K-1 or K in some
sweep (one degree from the other sweep), tries add -1/+1 on each (and on pairs), scores colours vs nmap (R or F by K)."""
import json,sys,re,itertools
d=json.load(open(sys.argv[1])); a=sys.argv[2]
r=max(d,key=lambda r:len(r['stack'])) if a=='max' else d[int(a)]
K=int(sys.argv[3]); F=K==32
nb0={e[0]:e[3] for e in r['stack']}; real={e[0]:e[4] for e in r['stack']}
nm={x[1]:x[2] for x in r['names']}
orig={}
pat=r'[! ]\s+(\d+)\s.*?ours %s(\d+)\s+orig %s(\d+)\s'%(('f','f') if F else ('r','r'))
for l in open(sys.argv[4]):
    m=re.match(pat,l)
    if m: orig[int(m.group(1))]=int(m.group(3))
und={v:set(nb0[v]) for v in nb0}
for v in nb0:
    for u in nb0[v]:
        if u in und: und[u].add(v)
def run(add={},trace=False):
    deg={v:len(nb0[v])+add.get(v,0) for v in nb0}; rem=set(nb0); push=[]; near={}
    while rem:
        got=False
        for v in sorted(nb0):
            if v in rem:
                if trace and deg[v] in (K-1,K): near.setdefault(v,set()).add(deg[v])
                if deg[v]<K:
                    rem.discard(v); push.append(v); got=True
                    for u in nb0[v]:
                        if u in deg: deg[u]-=1
        if not got:
            v=min(rem,key=lambda v:1/deg[v]); rem.discard(v); push.append(v)
            for u in nb0[v]:
                if u in deg: deg[u]-=1
    vol=list(range(0,14)) if F else [0]+list(range(3,13)); obt=[]; col={}
    for v in push[::-1]:
        if real[v]==0 and not nb0[v]: col[v]=0; continue
        held={col[u] for u in und[v] if u in col}|{u for u in und[v] if 0<=u<32}
        c=next((x for x in sorted(vol+obt) if x not in held),None)
        if c is None: c=31-len(obt); obt.append(c)
        col[v]=c
    sc=sum(1 for v in orig if col.get(v)==orig[v])
    return (sc,near) if trace else sc
base,near=run(trace=True)
print('mapped',len(orig),'base',base,'real-check',sum(1 for v in orig if real[v]==orig[v]),'near nodes',len(near))
res=[]
for v,ds in near.items():
    for k in (-1,1,-2,2):
        res.append((run({v:k})-base,'%s/%s%+d'%(v,nm.get(v,''),k)))
mp=int(sys.argv[5]) if len(sys.argv)>5 else 400
nl=sorted(near)
pairs=list(itertools.combinations(nl,2))[:mp]
for x,y in pairs:
    for kx in (-1,1):
        for ky in (-1,1):
            res.append((run({x:kx,y:ky})-base,'%s/%s%+d %s/%s%+d'%(x,nm.get(x,''),kx,y,nm.get(y,''),ky)))
res.sort(key=lambda t:-t[0])
print('best:',res[:12])
print('near:',' '.join('%s/%s:%s'%(v,nm.get(v,''),sorted(near[v])) for v in nl)[:1500])
