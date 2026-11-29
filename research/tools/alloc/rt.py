"""rt.py <func-substr> <src> [unit] : post-RA reschedule triage.
Compiles src under sched.py, maps every pre-RA-only block (no allocator edit, not in the post-RA pass) of the
function onto our asm, and for each block whose order (registers blinded) differs from the original replays the
post-RA pass on it with our real registers (blk.py logic). Prints per block: asm range, verdict.
Env: FIDX=n picks the n-th scheduled function of the file (default: by .text symbol order). V=1 prints the blocks."""
import sys,os,re,csv,json,tempfile,subprocess,difflib
R='/home/kyle/workspace/moh-frontline'; sys.path.insert(0,R+'/research/tools'); sys.path.insert(0,R+'/research/tools/alloc')
import fast,postsim,ssim
func,src=sys.argv[1],sys.argv[2]
rows_=list(csv.DictReader(open(R+'/research/drafts/index.tsv'),delimiter='\t'))
if os.environ.get('ROW'): rows_.append(dict(zip(['real_lines','size','address','function','compile_settings_from','draft'],os.environ['ROW'].split('|'))))
row=[r for r in rows_ if func in r['function']][0]
unit=sys.argv[3] if len(sys.argv)>3 else os.path.basename(row['compile_settings_from'])[:-5]
a=int(row['address'],16); e=a+int(row['size'])
OD=fast.OBJDUMP
def raw(args):
    out=[]
    for l in subprocess.run([OD,'-d','-M','raw']+args,capture_output=True,text=True).stdout.splitlines():
        m=re.match(r'^\s*([0-9a-f]+):\t[0-9a-f ]+\t(.*)$',l)
        if m:
            s=re.sub(r'\s+',' ',re.sub(r'<.*>','',m.group(2))).strip()
            s=re.sub(r'-?\d+\(r(2|13)\)','0(0)',s); s=re.sub(r'\b(b\w*) ([\w,]*?)[0-9a-f]+$',r'\1 \2T',s)
            out.append(s)
    return out
def nn(x): return re.sub(r'(?<![rf\w])-?\d+(?![\w])','N',x) if x.split(' ')[0] in ('addis','addi','lfs','lfd','lwz','stw','lhz','lha','sth','lbz','stb','stfs','stfd','bl') else x
def blind(x): return nn(re.sub(r'\b[fr]\d+\b','R',x))
orig=raw([f'--start-address={hex(a)}',f'--stop-address={hex(e)}',fast.ELF])
w=tempfile.mkdtemp()
dump=w+'/d.sched'; objp=w+'/o.o'
env=dict(os.environ,SCHED_OBJ=objp,SCHED_CC=os.environ.get('SCHED_CC',R+'/scratch/sched_cc'))
subprocess.run(['python3',R+'/research/tools/alloc/sched.py',src,unit,dump],env=env,check=True,capture_output=True)
ours=raw(['--disassemble='+row['function'],objp])
# function index in compile order
syms=[l.split()[-1] for l in subprocess.run([OD,'-t',objp],capture_output=True,text=True).stdout.splitlines() if ' F .text' in l]
txt=open(dump).read().split('\n'); optab=ssim.parse_optab(txt)
# split into function pairs
pairs=[]; cur=None
for i,l in enumerate(txt):
    if l.startswith('=== PASS pre-RA'): cur=[i,None]; pairs.append(cur)
    elif l.startswith('=== PASS post-RA'): cur[1]=i
fidx=int(os.environ['FIDX']) if 'FIDX' in os.environ else None
def npicks(p):
    s,m=p; return sum(1 for l in txt[s:m] if l.startswith('  pick') and ' n-1' not in l)
if fidx is None:
    cand=[k for k,p in enumerate(pairs) if p[1] and abs(npicks(p)-len(ours))<len(ours)*0.25+8]
    fidx=min(cand,key=lambda k:abs(npicks(pairs[k])-len(ours)))
s0,m0=pairs[fidx]; end=pairs[fidx+1][0] if fidx+1<len(pairs) else len(txt)
edited=set(re.findall(r'block ([0-9a-f]+)\]?',' '.join(l for l in txt[s0:m0] if l.startswith('  ['))))
edited|=set(re.findall(r'\[inserted \w+ block ([0-9a-f]+)\]',' '.join(txt[s0:m0])))
post=set(re.findall(r'^--- block \d+ \(([0-9a-f]+)\)$','\n'.join(txt[m0:end]),re.M))
CAN={'MR':'or','LI':'addi','LIS':'addis','BT':'bc','BF':'bc','BDNZ':'bc','BLR':'bclr','BCTR':'bcctr','BCTRL':'bcctrl',
     'MTCTR':'mtspr','MTLR':'mtspr','MFLR':'mfspr','MFCR':'mfcr','CRXOR':'crxor','NOT':'nor','NEG':'neg','SUBI':'addi'}
def cop(op): op=op.rstrip('!').lower().rstrip('.'); return CAN.get(op.upper(),op)
def aop(s): return s.split(' ')[0].rstrip('.').rstrip('+-')
# opcode sequence of our asm
aops=[aop(x) for x in ours]
blocks=[]
for st,blk,pre in ssim.blocks(txt[:end]):
    if st<s0 or st>m0: continue
    addr=re.search(r'\(([0-9a-f]+)\)',txt[st]).group(1)
    nodes,picks=ssim.parse(blk)
    seq=[cop(nodes[p[1]].op) for p in picks]
    blocks.append((st+1,addr,seq,nodes,picks,addr in edited or addr in post))
# map: walk forward through asm
pos=0; maps=[]; used=set()
for line,addr,seq,nodes,picks,ed in blocks:
    k=len(seq); hit=None
    if not ed:
        ms=[s for s in range(0,len(aops)-k+1) if aops[s:s+k]==seq and s not in used]
        if ms: hit=min(ms,key=lambda s:(s<pos, abs(s-pos)))
    if hit is None and not ed and os.environ.get('UM'): print('UNMAPPED',line,k,seq[:12],'asm@pos',aops[pos:pos+12])
    maps.append((line,addr,k,hit,ed))
    if hit is not None: pos=hit+k; used.add(hit)
# align ours->orig by blinded diff
ob=[blind(x) for x in orig]; ub=[blind(x) for x in ours]
o_of={}
for tag,i1,i2,j1,j2 in difflib.SequenceMatcher(None,[aop(x) for x in ours],[aop(x) for x in orig],autojunk=False).get_opcodes():
    if tag=='equal' or (tag=='replace' and i2-i1==j2-j1):
        for d in range(i2-i1): o_of[i1+d]=j1+d
if len(ours)==len(orig) and not os.environ.get('DIFFALIGN'): o_of={i:i for i in range(len(ours))}
print(f'{row["function"]}  unit={unit}  ours={len(ours)} orig={len(orig)} fidx={fidx}/{len(pairs)} blocks={len(blocks)} edited/post={sum(1 for b in blocks if b[5])}')
nmap=sum(1 for m in maps if m[3] is not None)
print('mapped pre-RA-only blocks:',nmap,'unmapped pre-RA-only:',sum(1 for m in maps if m[3] is None and not m[4]))
def replay(line,st,nb,oj):
    nodes,picks,_=postsim.load(dump,line)
    lat={n.op:n.lat for n in nodes}; mem=postsim.memedges(nodes)
    order=[p[1] for p in picks if p[1]>=0]
    seq=[(nid,nodes[nid].op,postsim.asmregs(ours[st+k].split(' ',1)[1]) if nodes[nid].op!='BL' and ' ' in ours[st+k] else []) for k,nid in enumerate(order)]
    g=postsim.build(seq,mem,lat)
    for k,x in enumerate(g):
        x.f4=nodes[seq[k][0]].f4
        if seq[k][1]=='BL':
            for i in range(len(g)):
                if i!=k: g[i].succ=sorted(dict(g[i].succ+[(k,0)]).items())
    out,h,sl=ssim.schedule(g,optab,prera=False)
    res=[ours[st+i] for c,i in out]
    return res
for line,addr,k,hit,ed in maps:
    if hit is None or k==0: continue
    if any(hit+d not in o_of for d in range(k)): print(f'  blk@{line} asm[{hit}:{hit+k}] no orig alignment'); continue
    oj=o_of[hit]
    if [o_of[hit+d] for d in range(k)]!=list(range(oj,oj+k)): print(f'  blk@{line} asm[{hit}:{hit+k}] broken alignment'); continue
    best=None
    for dd in range(-6,7):
        j=oj+dd
        if j<0 or j+k>len(ob) or sorted(ub[hit:hit+k])!=sorted(ob[j:j+k]): continue
        sc=sum(1 for x,y in zip(ub[hit:hit+k],ob[j:j+k]) if x!=y)
        if best is None or (sc,abs(dd))<best[0]: best=((sc,abs(dd)),j)
    if best: oj=best[1]
    if ub[hit:hit+k]==ob[oj:oj+k]:
        if os.environ.get('V'): print(f'  blk@{line} asm[{hit}:{hit+k}] same order')
        continue
    if sorted(ub[hit:hit+k])!=sorted(ob[oj:oj+k]): print(f'  blk@{line} asm[{hit}:{hit+k}] orig[{oj}] different instrs (not an order diff)'); continue
    try: res=replay(line,hit,k,oj)
    except Exception as ex: print(f'  blk@{line} asm[{hit}:{hit+k}] replay error {ex}'); continue
    nd=sum(1 for x,y in zip(ub[hit:hit+k],ob[oj:oj+k]) if x!=y)
    rb=[blind(x) for x in res]; nr=sum(1 for x,y in zip(rb,ob[oj:oj+k]) if x!=y)
    exact=[nn(x) for x in res]==[nn(x) for x in orig[oj:oj+k]]
    print(f'  blk@{line} asm[{hit}:{hit+k}] orig[{oj}] ORDER DIFF {nd} pos; post-RA replay: {"== ORIG (exact)" if exact else ("== orig blind" if nr==0 else f"{nr} pos differ")}')
    if os.environ.get('V'):
        for d in range(k): print(f'     {ours[hit+d]:30} {res[d]:30} {orig[oj+d]:30}')
# also: post-RA blocks in ours (rescheduled) that differ - just list asm diffs count

# converse: blocks edited (rescheduled) in ours whose pre-RA order (minus deleted ops) appears in the ORIG
import itertools,collections
dels=collections.defaultdict(list)
for l in txt[s0:m0]:
    m=re.match(r'  \[deleted from block ([0-9a-f]+) by ([0-9a-f]+)\] (\S+)',l)
    if m: dels[m.group(1)].append(cop(m.group(3)))
oops=[aop(x) for x in orig]
for line,addr,seq,nodes,picks,ed in blocks:
    if not ed or len(seq)<4: continue
    if os.environ.get('DBG2'): print('ED',line,addr,seq,dels.get(addr))
    D=collections.Counter(dels.get(addr,[]))
    idxs=[[i for i,o in enumerate(seq) if o==op] for op in D]
    cands=[]
    for combo in itertools.product(*[list(itertools.combinations(ix,min(D[op],len(ix)))) for op,ix in zip(D,idxs)]):
        rm=set(x for c in combo for x in c); cands.append([o for i,o in enumerate(seq) if i not in rm])
        if len(cands)>200: break
    hits=set()
    for c in cands:
        k=len(c)
        if k<4: continue
        for j in range(len(oops)-k+1):
            if oops[j:j+k]==c: hits.add((j,k))
    for j,k in sorted(hits):
        same=[aop(x) for x in ours[j:j+k]]==oops[j:j+k]
        sb=[blind(x) for x in ours[j:j+k]]==[blind(x) for x in orig[j:j+k]]
        if not sb: print(f'  EDITED blk@{line} ({addr}, {len(dels.get(addr,[]))} del) pre-RA order found in orig[{j}:{j+k}]; ours there {"same ops" if same else "DIFFERENT op order"}{"" if sb else ", blind differs"}')
cov=set()
for line,addr,k,hit,ed in maps:
    if hit is not None: cov|=set(range(hit,hit+k))
dif=[i for i in range(len(ours)) if i in o_of and nn(ours[i])!=nn(orig[o_of[i]])]
unal=[i for i in range(len(ours)) if i not in o_of]
print('diff positions:',len(dif),'in pre-RA-only blocks:',sum(1 for i in dif if i in cov),'elsewhere (edited/rescheduled):',[i for i in dif if i not in cov][:30],'unaligned:',len(unal))
print('dump:',dump)
