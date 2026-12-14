"""idxclimb.py SRC FUNC BLOCK[,BLOCK] [SEEDS ITERS TEMP]: which index order of the webs of these blocks gives the original's
colours? (colclimb.c on this source's graph) prints the webs by index, ours against the best order found."""
import sys,os,subprocess,colobj
CC=os.environ.get('COLCLIMB','./colclimb')   # gcc -O2 -o colclimb colclimb.c -lm
t=colobj.target_from_env(sys.argv[2]); print(t.run(open(sys.argv[1]).read(),full=True)); rec,tg=t.graph[3]; t.close()
B={int(x) for x in sys.argv[3].split(',')}; S,I,T=(sys.argv[4:7]+['6','60000','.6'][len(sys.argv[4:7]):])
w=set(); wh={}; col={e[0]:e[4] for e in rec['nodes']}
for b,op,ops in rec['pcode']:
    for o in ops:
        if o[0]==0 and o[1]==3 and o[3]>=32:
            if b in B: w.add(o[3])
            if o[2]: wh.setdefault(o[3],f'b{b}:{op} '+','.join(str(q[3]) for q in ops[1:] if q[0]==0 and q[1]==3))
L=[str(len(rec['nodes']))]
for e in sorted(rec['nodes'],key=lambda e:e[0]): L.append(' '.join(map(str,[e[0],tg.get(e[0],-1),0 if e[0] in w else -1,len(e[3])]+list(e[3]))))
o=subprocess.run([CC,S,I,T],input='\n'.join(L),capture_output=True,text=True).stdout
res=[]
for l in o.splitlines():
    h,r=l.split(' |'); x,e0,be,nt=map(int,h.split()); od,miss=r.split(' ; miss'); res.append((-be,x,[int(q) for q in od.split()],miss)); print(x,e0,be,nt,miss)
res.sort(); best=res[0][2]; sl=sorted(w,reverse=True)
rank={v:i for i,v in enumerate(best)}
for i,v in enumerate(sl): print(f'{v:4} {wh.get(v,""):24} ours f{col.get(v)} orig f{tg.get(v)}  wanted rank {rank[v]} (ours {i})')
