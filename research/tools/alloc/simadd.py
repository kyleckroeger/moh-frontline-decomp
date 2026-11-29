"""simadd.py json rec name=+n ...: sim2 simplify with extra degree on named nodes; prints visit degrees per sweep and pop order of callee nodes."""
import json,sys
d=json.load(open(sys.argv[1])); r=d[int(sys.argv[2])]; K=29
nm={x[1]:x[2] for x in r['names']}
nb={e[0]:e[3] for e in r['stack']}; real={e[0]:e[4] for e in r['stack']}
add={}
for a in sys.argv[3:]:
    k,v=a.split('='); 
    if k.isdigit(): add[int(k)]=int(v)
    for n,s in nm.items():
        if s==k: add[n]=int(v)
deg={v:len(nb[v])+add.get(v,0) for v in nb}; rem=set(nb); push=[]; sweep=0
def remove(v):
    rem.discard(v); push.append(v)
    for u in nb[v]:
        if u in deg: deg[u]-=1
while rem:
    sweep+=1; got=False; vis=[]
    for v in sorted(rem):
        if real[v]>=26: vis.append('%s:%d'%(nm.get(v,v),deg[v]))
        if deg[v]<K: remove(v); got=True
    print(' sweep',sweep,'visit',' '.join(vis))
    if not got:
        v=min(rem,key=lambda v:1/deg[v]); remove(v)
print('push (callee):',' '.join(nm.get(v,str(v)) for v in push if real[v]>=26))
print('real regs:',' '.join('%s:r%d'%(nm.get(v,str(v)),real[v]) for v in push if real[v]>=26))
