"""inv.py: search an input order P (valid with the orig's registers) whose post-RA reschedule gives the orig order F."""
import sys,os,re,csv,json,random,pickle
R='/home/kyle/workspace/moh-frontline'; sys.path.insert(0,R+'/research/tools'); sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import fast,varmap,postsim,ssim
func,dump,line=sys.argv[1],sys.argv[2],int(sys.argv[3]); seed=int(sys.argv[4]); iters=int(sys.argv[5])
row=[r for r in csv.DictReader(open(R+'/research/drafts/index.tsv'),delimiter='\t') if func in r['function']][0]
a=int(row['address'],16); e=a+int(row['size'])
orig=varmap.rows([f'--start-address={hex(a)}',f'--stop-address={hex(e)}',fast.ELF])
nodes,picks,optab=postsim.load(dump,line)
lat={n.op:n.lat for n in nodes}; mem=postsim.memedges(nodes)
order=[p[1] for p in picks]
F=[(nid,nodes[nid].op,postsim.asmregs(orig[k].split(' ',1)[1])) for k,nid in enumerate(order)]
n=len(F)
# reaching defs in F
def rdefs(seq):
    last={}; r=[]
    for k,(nid,op,rg) in enumerate(seq):
        d,u=postsim.du(op,rg); r.append(tuple(sorted((x,last.get(x)) for x in u)))
        for x in d: last[x]=nid
    return r
RD=dict(zip([s[0] for s in F],rdefs(F)))
# also: the value live-out (last def of each reg) and the WAR constraints: a def must come after all readers of the previous value
def valid(P):
    pos={s[0]:k for k,s in enumerate(P)}
    for a_,b_,l in mem:
        if pos[a_]>pos[b_]: return False
    rd=rdefs(P)
    for k,s in enumerate(P):
        if rd[k]!=RD[s[0]]: return False
    # final defs equal
    return True
def post(P):
    g=postsim.build(P,mem,lat)
    for k,x in enumerate(g): x.f4=nodes[P[k][0]].f4
    out,_,_=ssim.schedule(g,optab,prera=False)
    return [P[i][0] for c,i in out]
Fid=[s[0] for s in F]
def cost(P):
    o=post(P); return sum(1 for x,y in zip(o,Fid) if x!=y)
random.seed(seed)
cur=list(F); best=cost(cur); print('start',best,flush=True)
import math
T=2.0
bestP=list(cur); bb=best
for it in range(iters):
    c=list(cur); i=random.randrange(n); j=min(n-1,max(0,i+random.randint(-6,6)))
    v=c.pop(i); c.insert(j,v)
    if not valid(c): continue
    s=cost(c)
    if s<=best or random.random()<math.exp((best-s)/T):
        cur=c; best=s
        if s<bb: bb=s; bestP=list(c); print(it,s,flush=True)
    T=max(0.05,T*0.9995)
    if bb==0: break
print('best',bb)
pickle.dump(bestP,open(f'inv_{func}_{seed}.pkl','wb'))
for k,s in enumerate(bestP): print(k, s[1], ','.join(s[2]), ' F@%d'%Fid.index(s[0]))
