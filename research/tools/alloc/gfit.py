"""gfit.py json nmap [steps]: greedy multi-change fit (index moves + degree adds), GPR K=29, volatile model of fit.py."""
import json,sys,re
r=max(json.load(open(sys.argv[1])),key=lambda r:len(r['stack'])); K=29
nb0={e[0]:e[3] for e in r['stack']}; real={e[0]:e[4] for e in r['stack']}
orig={}
for l in open(sys.argv[2]):
    m=re.match(r'[! ]\s+(\d+)\s.*?ours r(\d+)\s+orig r(\d+)\s',l)
    if m: orig[int(m.group(1))]=int(m.group(3))
und0={v:set(nb0[v]) for v in nb0}
for v in nb0:
    for u in nb0[v]:
        if u in und0: und0[u].add(v)
def run(key={},add={}):
    deg={v:len(nb0[v])+add.get(v,0) for v in nb0}; rem=set(nb0); push=[]
    order=sorted(nb0,key=lambda v:key.get(v,v))
    while rem:
        got=False
        for v in order:
            if v in rem and deg[v]<K:
                rem.discard(v); push.append(v); got=True
                for u in nb0[v]:
                    if u in deg: deg[u]-=1
        if not got:
            v=min(rem,key=lambda v:1/deg[v]); rem.discard(v); push.append(v)
            for u in nb0[v]:
                if u in deg: deg[u]-=1
    vol=[0]+list(range(3,13)); obt=[]; col={}
    for v in push[::-1]:
        if real[v]==0 and not nb0[v]: col[v]=0; continue
        held={col[u] for u in und0[v] if u in col}|{u for u in und0[v] if u<32}
        c=next((x for x in sorted(vol+obt) if x not in held),None)
        if c is None: c=31-len(obt); obt.append(c)
        col[v]=c
    return sum(1 for v in orig if col.get(v)==orig[v]),col
key={};add={}
base,_=run(); print('mapped',len(orig),'base',base)
idxs=sorted(nb0)
for step in range(int(sys.argv[3]) if len(sys.argv)>3 else 4):
    best=None
    for v in nb0:
        for t in [32.5]+[x+0.5 for x in idxs if x!=v]+[x-0.25 for x in idxs]:
            k2=dict(key); k2[v]=t
            s,_=run(k2,add)
            if best is None or s>best[0]: best=(s,'idx',v,t)
        for k in [1,2,3,-1,-2,-3,5,10]:
            a2=dict(add); a2[v]=a2.get(v,0)+k
            s,_=run(key,a2)
            if best is None or s>best[0]: best=(s,'add',v,k)
    print('step',step,best)
    if best[0]<=base: break
    base=best[0]
    if best[1]=='idx': key[best[2]]=best[3]
    else: add[best[2]]=add.get(best[2],0)+best[3]
    if base==len(orig): break
_,col=run(key,add)
print('wrong:',[(v,col.get(v),orig[v]) for v in orig if col.get(v)!=orig[v]])
