"""sk.py json rec K [name=+n ...]: sim2 simplify (any class); prints per sweep the nodes with visit degree
within 2 of K (near-threshold), number of sweeps, and all-in-sweep-1 count. rec may be 'max' or index or 'cls=N' (largest of that class)."""
import json,sys
d=json.load(open(sys.argv[1])); a=sys.argv[2]
if a=='max': r=max(d,key=lambda r:len(r['stack']))
elif a.startswith('cls='): r=max([x for x in d if str(x['cls'])==a[4:]],key=lambda r:len(r['stack']))
else: r=d[int(a)]
K=int(sys.argv[3])
nm={x[1]:x[2] for x in r['names']}
nb={e[0]:e[3] for e in r['stack']}; real={e[0]:e[4] for e in r['stack']}
add={}
for x in sys.argv[4:]:
    k,v=x.split('=')
    if k.isdigit(): add[int(k)]=int(v)
    for n,s in nm.items():
        if s==k: add[n]=int(v)
deg={v:len(nb[v])+add.get(v,0) for v in nb}; rem=set(nb); push=[]; sweep=0; sw={}
def remove(v):
    rem.discard(v); push.append(v)
    for u in nb[v]:
        if u in deg: deg[u]-=1
print('cls',r['cls'],'nodes',len(nb),'K',K)
while rem:
    sweep+=1; got=False; near=[]
    for v in sorted(rem):
        if K-2<=deg[v]<=K+1: near.append('%s/%s:%d->r%d'%(v,nm.get(v,''),deg[v],real[v]))
        if deg[v]<K: remove(v); got=True; sw[v]=sweep
    print(' sweep',sweep,'near',' '.join(near))
    if not got:
        v=min(rem,key=lambda v:1/deg[v]); remove(v); sw[v]=-sweep
from collections import Counter
print('sweep counts',sorted(Counter(sw.values()).items()))
realpush=[e[0] for e in r['stack']][::-1]
print('match real push',push==realpush)
