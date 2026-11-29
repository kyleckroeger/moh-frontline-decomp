"""blk.py <func> <src> <dump> <blockline> <asm start idx> : post-RA replay of a pre-RA-only block with OUR real
registers (as if an allocator edit cleared flag 8) and with the ORIG's instructions mapped by text; prints both
against the orig's order."""
import sys,os,re,csv,json,tempfile
R='/home/kyle/workspace/moh-frontline'; sys.path.insert(0,R+'/research/tools'); sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import fast,varmap,postsim,ssim
func,src,dump,line,st=sys.argv[1],sys.argv[2],sys.argv[3],int(sys.argv[4]),int(sys.argv[5])
row=[r for r in csv.DictReader(open(R+'/research/drafts/index.tsv'),delimiter='\t') if func in r['function']][0]
a=int(row['address'],16); e=a+int(row['size'])
orig=varmap.rows([f'--start-address={hex(a)}',f'--stop-address={hex(e)}',fast.ELF])
with tempfile.TemporaryDirectory() as w:
    obj,log=fast.compile_object(json.load(open(R+'/'+row['compile_settings_from'])),open(src).read(),w)
    ours=varmap.rows(['--disassemble='+row['function'],obj])
nodes,picks,optab=postsim.load(dump,line)
lat={n.op:n.lat for n in nodes}; mem=postsim.memedges(nodes)
order=[p[1] for p in picks]
nb=len(order)
def run(asm,label):
    if os.environ.get("DBG"):
        for k,nid in enumerate(order): print(nodes[nid].op, asm[st+k])
    seq=[(nid,nodes[nid].op,postsim.asmregs(asm[st+k].split(' ',1)[1]) if nodes[nid].op!='BL' else []) for k,nid in enumerate(order)]
    g=postsim.build(seq,mem,lat)
    for k,x in enumerate(g):
        x.f4=nodes[seq[k][0]].f4
        if seq[k][1]=='BL':
            for i in range(len(g)):
                if i!=k: g[i].succ=sorted(dict(g[i].succ+[(k,0)]).items())
    out,h,sl=ssim.schedule(g,optab,prera=False)
    res=[asm[st+i] for c,i in out]
    print(label,'== orig' if res==orig[st:st+nb] else 'differs')
    for k,(c,i) in enumerate(out):
        print(f'{k:3} c{c:<3} {res[k]:28} {orig[st+k]:28} {"<<" if res[k]!=orig[st+k] else ""}')
print('ours input:', 'same as orig' if ours[st:st+nb]==orig[st:st+nb] else 'differs')
run(ours,'post-RA(ours)')
if os.environ.get('ORIG'):
    # orig with its own order: pre-RA nodes matched by text from ours
    m={}; 
    for k in range(nb): m.setdefault(ours[st+k],[]).append(order[k])
    o2=[m[x].pop(0) for x in orig[st:st+nb]]
    order[:]=o2; run(orig,'post-RA(orig as input)')
if os.environ.get('SRCORD'):
    # input = pre-RA node order (source order), registers from ours by node id
    regs={nid:postsim.asmregs(ours[st+k].split(' ',1)[1]) if nodes[nid].op!='BL' else [] for k,nid in enumerate([p[1] for p in picks])}
    asm2={nid:ours[st+k] for k,nid in enumerate([p[1] for p in picks])}
    fake=list(ours); 
    for i in range(nb): fake[st+i]=asm2[i]
    order[:]=list(range(nb)); run(fake,'post-RA(source order)')
