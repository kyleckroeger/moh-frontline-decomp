"""blockreplay.py KEY ORIG_START SRC [v]: is one block's pre-RA order right? And what does its colouring need?
(mAM loop15, row 86: this metric found the three source orders that a line-score climb had missed at 191.)

KEY is a substring of the function name in research/drafts/index.tsv; ORIG_START the index (d.py row) near the block's
first non-branch instruction. The block must be one the compiler schedules again after allocation (spill code, a
deleted pcode): our post-RA input order is taken from sched.py, every value is renamed to the register the ORIGINAL
keeps it in (matched by symbolic value, live-ins included), register edges are rebuilt and the post-RA pass replayed.
  clash  uses whose original register was redefined in between: our pre-RA order is impossible for the original
  bad    positions that differ from the original's final order; mv = instructions out of order (smoother, climb this)
  0 / 0 / 0: the order is right, only colours are left, whatever the line score says.
Then each FPR web of the block is printed in pop order with its register and the original's. colclimb.c anneals the
index order of chosen webs on that graph (exact replay, about 10,000 orders a second) to say which must move.
Env: v as 4th argument prints the replay; CLIMB=32-49,505/81-85 COLCLIMB=<compiled colclimb> runs the annealer (each
'/'-group permutes among its own indices; the high index pops first = is declared first for user locals); SCHED_CC, TR
(the tracer tr.py of README.md) override the patched-compiler paths.
"""
import bisect,copy,csv,difflib,json,os,re,subprocess,sys,tempfile
R=os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))+'/'
sys.path.insert(0,R+'research/tools'); sys.path.insert(0,R+'research/tools/alloc')
import fast,varmap,score as sc,ssim
KEY,START=sys.argv[1],int(sys.argv[2])
row=[r for r in csv.DictReader(open(R+'research/drafts/index.tsv'),delimiter='\t') if KEY in r['function']][0]
UNIT=os.path.basename(row['compile_settings_from'])[:-5]
a=row['address'].replace('0x','');e=hex(int(a,16)+int(row['size']))
O=varmap.rows(['--start-address=0x'+a,'--stop-address='+e,fast.ELF])
ENV=dict(os.environ,SCHED_CC=os.environ.get('SCHED_CC',R+'scratch/sched_cc'))
TR=os.environ.get('TR',R+'scratch/loop4/tr2/tr.py')
COMM=('fadds','fmuls','add')
def sym(rs,lo,hi,comm=True,init=None,final=None):
    """symbolic value keys (operand-order insensitive unless comm=False)"""
    reg=dict(init or {});out=[];cnt={};calls=0
    for x in rs[lo:hi]:
        p=x.split(None,1); op=p[0]; A=p[1].strip().split(',') if len(p)>1 else []
        if op=='bl': calls+=1; reg={k:v for k,v in reg.items() if not(k in('r0',) or (k[0]=='f' and int(k[1:])<14) or (k[0]=='r' and 3<=int(k[1:])<=12))}; reg['f1']='ret%d'%calls; out.append('bl%d'%calls); continue
        def g(r): return reg.get(r,r+'_in')
        m=re.match(r'(-?\d+)\((\w+)\)$',A[-1]) if A else None
        if m and (op[:2] in('lf','lw','lb','lh')):
            k='%s(%s@%s)'%(op,m.group(1),m.group(2) if m.group(2) in('r1','0','r13','r2') else g(m.group(2))); dst=A[0]
        elif op.startswith('st'): k='%s[%s]=%s'%(op,','.join(A[1:]),g(A[0])); dst=None
        elif op[0]=='b' or op.startswith(('cmp','fcmp')): k=op+','.join(map(g,A)); dst=None
        else:
            a=[g(r) if re.match(r'[rf]\d+$',r) else r for r in A[1:]]
            if comm and op in COMM: a=sorted(a)
            if comm and op in('fmadds','fmsubs'): a=sorted(a[:2])+a[2:]
            k='%s(%s)'%(op,','.join(a)); dst=A[0]
        n=cnt[k]=cnt.get(k,0)+1
        if dst: reg[dst]=k
        out.append(k if n==1 else k+'#%d'%n)
    if final is not None: final.update(reg)
    return out
def state(rs,k):
    """symbolic value of every register at index k (linear from the function start)"""
    out={}; t=[re.sub(r'-?\d+\((r(?!1\)|13\))\d+)\)','77(r31)',x) if x.split()[0] in('lfs','lfd') else x for x in rs[:k]]
    t=[x for x in t if x.split()[0][:1]=='b' or re.search(r'\bf\d',x)]
    sym(t,0,len(t),final=out); return {r:v for r,v in out.items() if r[0]=='f'}
def schedobj(path):
    """sched dump and the asm rows from one compile"""
    f=tempfile.mktemp(suffix='.sched',dir='/tmp'); o=f+'.o'
    subprocess.run(['python3',R+'research/tools/alloc/sched.py',path,UNIT,f],env=dict(ENV,SCHED_OBJ=o),stdin=subprocess.DEVNULL,capture_output=True)
    if not os.path.exists(o): return None,None
    t=open(f).read().split('\n'); os.unlink(f); m=varmap.rows(['--disassemble='+row['function'],o]); os.unlink(o); return t,m
def du(s):
    op,_,args=s.partition(' '); ar=[x for x in re.split(r'[,()]',args.strip()) if x]
    regs=[x for x in ar if re.match(r'^(r|f|cr)\d+$',x)]
    if op.startswith('st'): return set(),set(regs)
    if op.startswith(('fcmp','cmp')): return {'cr0'},set(regs)
    return set(regs[:1]),set(regs[1:])
def findblk(txt,m,lo):
    """post-RA block whose picks' opcodes equal asm m from some index near lo"""
    best=None
    ops=[x.split()[0] for x in m]
    for s,b,pre in ssim.blocks(txt):
        if pre: continue
        nodes,picks=ssim.parse(b); seq=[n for c,n in picks if n>=0 and not re.match(r'B[A-Z]*$',nodes[n].op)]
        if len(seq)<40: continue
        want=[nodes[n].op.rstrip('!').lower() for n in seq]
        for k in range(lo-3,lo+4):
            got=ops[k:k+len(want)]
            e=sum(x!=y for x,y in zip(want,got))
            if best is None or e<best[0]: best=(e,k,nodes,seq,s)
    return best
def build(nodes,asm):
    """asm: text per node"""
    D=[du(x) for x in asm]; E=[{} for _ in nodes]
    for i in range(len(asm)):
        for j in range(i+1,len(asm)):
            di,ui=D[i]; dj,uj=D[j]
            if di&uj: E[i][j]=nodes[i].lat
            elif (ui&dj) or (di&dj): E[i][j]=0
    return E
def replay(nodes,E,optab):
    nn=[]
    for n,e in zip(nodes,E): x=copy.copy(n); x.succ=sorted(e.items()); nn.append(x)
    return [i for c,i in ssim.schedule(nn,optab,prera=False)[0]]
def run(txt,m,verbose=False):
    optab=ssim.parse_optab(txt); e,k,nodes,seq,s=findblk(txt,m,START)
    N=len(seq); 
    asm=[None]*len(nodes)
    for i,n in enumerate(seq): asm[n]=m[k+i]
    hasb=[i for i in range(len(nodes)) if asm[i] is None]
    nodes=nodes[:]; 
    for i in hasb: asm[i]='nop '
    E0=build(nodes,asm); mem=[{j:l for j,l in nodes[i].succ if j not in E0[i]} for i in range(len(nodes))]
    for i in range(len(nodes)):
        for j,l in mem[i].items(): E0[i][j]=l
    r=[i for i in replay(nodes,E0,optab) if i not in hasb]
    selfbad=sum(x!=y for x,y in zip(r,seq))
    a=sym(O,k,k+N,init=state(O,k)); b=sym(m,k,k+N,init=state(m,k)); ia={x:i for i,x in enumerate(a)}
    miss=[x for x in b if x not in ia]
    if miss: return dict(ops=e,k=k,N=N,selfbad=selfbad,unmatched=miss)
    n2o={n:ia[b[i]] for i,n in enumerate(seq)}
    asmo=[O[k+n2o[i]] if i in n2o else 'nop ' for i in range(len(nodes))]
    # overlaps: each use must read the same def as in the original
    ref={}; last={}
    for i in range(N):
        d,u=du(O[k+i]); ref[i]={x:last.get(x) for x in u}
        for x in d: last[x]=i
    last={}; clash=[]
    for n in range(len(nodes)):
        if n in hasb: continue
        d,u=du(asmo[n]); 
        for x in u:
            if last.get(x)!=ref[n2o[n]][x]: clash.append((n,asmo[n],x))
        for x in d: last[x]=n2o[n]
    E1=build(nodes,asmo)
    for i in range(len(nodes)):
        for j,l in mem[i].items(): E1[i][j]=max(l,E1[i].get(j,0))
    r=[n2o[i] for i in replay(nodes,E1,optab) if i not in hasb]
    bad=[i for i,x in enumerate(r) if x!=i]
    if verbose:
        for n in range(len(nodes)):
            if n in n2o: print('in',n,O.__getitem__(k+n2o[n]),'| final',k+n2o[n])
        for i,x in enumerate(r): print(' ' if x==i else '*',k+i,O[k+i],' <- ',O[k+x])
    t=[]
    for x in r:
        p=bisect.bisect(t,x)
        t[p:p+1]=[x]
    return dict(ops=e,k=k,N=N,selfbad=selfbad,clash=clash,bad=len(bad),mv=len(r)-len(t))
def trace(path):
    j=tempfile.mktemp(suffix='.json',dir='/tmp'); o=tempfile.mktemp(suffix='.o',dir='/tmp')
    subprocess.run(['python3',TR,path,UNIT,j],env=dict(os.environ,TRO=o),stdin=subprocess.DEVNULL,capture_output=True)
    d=json.load(open(j)); os.unlink(j); 
    if os.path.exists(o): os.unlink(o)
    f=[i for i,r in enumerate(d) if r['cls']==3 and len(r['stack'])>=0.6*max(len(q['stack']) for q in d if q['cls']==3)]
    names={}
    for i in f:
        for x in d[i]['names']: names[x[1]]=x[2]
    return d[f[-1]],names
def vtarget(txt,m):
    """vreg -> set of original registers, from the section's post block and its pre-RA block"""
    e,k,nodes,seq,s=findblk(txt,m,START); N=len(seq)
    a=sym(O,k,k+N,init=state(O,k)); b=sym(m,k,k+N,init=state(m,k)); ia={x:i for i,x in enumerate(a)}
    # pre block: best op-multiset match
    cand=[]
    inp=[n.op for n in nodes]
    for ps,pb,pre in ssim.blocks(txt):
        if not pre: continue
        pn,pp=ssim.parse(pb)
        if len(pn)<30: continue
        po=[pn[n].op for c,n in pp]
        cand.append((difflib.SequenceMatcher(None,po,inp,autojunk=False).ratio(),pn,pp))
    r,pn,pp=max(cand,key=lambda x:x[0]); po=[pn[n].op for c,n in pp]
    n2f={n:i for i,n in enumerate(seq)}
    T={}
    for tg,i1,i2,j1,j2 in difflib.SequenceMatcher(None,po,inp,autojunk=False).get_opcodes():
        if tg!='equal': continue
        for q in range(i2-i1):
            p=pn[pp[i1+q][1]]; jn=j1+q
            if jn not in n2f or b[n2f[jn]] not in ia: continue
            va=re.findall(r'f(\d+)\b',p.args); mt=m[k+n2f[jn]]; ot=O[k+ia[b[n2f[jn]]]]
            ra=re.findall(r'\bf(\d+)\b',mt); oa=re.findall(r'\bf(\d+)\b',ot)
            if len(va)!=len(ra) or len(oa)!=len(ra): continue
            dst=0 if ot.startswith(('st',)) else 1
            for z,(v,x) in enumerate(zip(va,oa)):
                # commutative source operands may be swapped in ours
                T.setdefault(int(v),{}).setdefault(int(x),0); T[int(v)][int(x)]+=1
    return r,T
if __name__=='__main__':
    f=sys.argv[3]; txt,m=schedobj(f)
    if not m: sys.exit('no compile')
    q=run(txt,m,len(sys.argv)>4)
    print({k:(v if k not in('unmatched','clash') else v[:6]) for k,v in q.items()})
    rec,nm=trace(f); ratio,T=vtarget(txt,m)
    for v,_,k,nb,c in rec['stack']:
        if v in T: print('%s %4d %-10s f%-3d orig %-10s deg %d'%(' ' if list(T[v])==[c] else '!',v,nm.get(v,''),c,'/'.join('f%d'%x for x in T[v]),len(nb)))
    if os.environ.get('CLIMB'):  # groups a-b,c/d-e : index slots that may permute among themselves
        G=[[y for p in g.split(',') for y in range(int(p.split('-')[0]),int(p.split('-')[-1])+1)] for g in os.environ['CLIMB'].split('/')]
        nb={x[0]:x[3] for x in rec['stack']}; g={v:i for i,x in enumerate(G) for v in x}
        tg={v:list(x)[0] for v,x in T.items() if len(x)==1}
        inp=[str(len(nb))]+[' '.join(map(str,[v,tg.get(v,-1),g.get(v,-1),len(nb[v])]+list(nb[v]))) for v in sorted(nb)]
        print(subprocess.run([os.environ['COLCLIMB'],'3','60000','0.5'],input='\n'.join(inp),capture_output=True,text=True).stdout)
