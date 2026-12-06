"""tr13.py src.cpp [unit] [out.json]: tr.py for GC 1.3 (bA, 2026-12-05; colour entry 0x506f50, vreg numbering 0x4fcba0,
globals 0x5e6778/0x5e67d0/0x5e6a7c/0x5e7317 = the 1.3.2 ones less 0x2000/0x2008). Makes its int3 copy of
build/compiler/GC/1.3 in $TR13_CC (default scratch/tr13cc) on first use. Real scheduler (no nosched patch).
Original tr.py doc: compile with the int3-patched mwcceppc under ptrace; at each colour call (0x507a30) dump
the simplify stack (pop order) with node index, degree and neighbours, and the colours after. Output JSON lines."""
import sys,os,ctypes,struct,json,signal,tempfile
ROOT='/home/kyle/workspace/moh-frontline'
TR=os.environ.get('TR13_CC',ROOT+'/scratch/tr13cc')
if not os.path.exists(TR+'/mwcceppc.exe'):
    import shutil
    os.makedirs(TR,exist_ok=True)
    for f in os.listdir(ROOT+'/build/compiler/GC/1.3'): shutil.copy(ROOT+'/build/compiler/GC/1.3/'+f,TR)
    _d=bytearray(open(ROOT+'/build/compiler/GC/1.3/mwcceppc.exe','rb').read())
    for _va in (0x506f50,0x4fcba0):
        assert _d[_va-0x401000+0x400]==0x53; _d[_va-0x401000+0x400]=0xcc
    open(TR+'/mwcceppc.exe','wb').write(_d)
libc=ctypes.CDLL(None,use_errno=True)
libc.ptrace.restype=ctypes.c_long; libc.ptrace.argtypes=[ctypes.c_long,ctypes.c_long,ctypes.c_void_p,ctypes.c_void_p]
class R(ctypes.Structure): _fields_=[(n,ctypes.c_ulonglong) for n in 'r15 r14 r13 r12 rbp rbx r11 r10 r9 r8 rax rcx rdx rsi rdi orig_rax rip cs eflags rsp ss fs_base gs_base ds es fs gs'.split()]
ENTRY=0x506f50; NUM=0x4fcba0
BPS={}
MARK={}
for it in filter(None,os.environ.get('MARK','').split(';')):
    c,rest=it.split('@'); MARK[int(c)]={int(a):int(b) for a,b in (x.split(':') for x in rest.split(','))}
d=bytearray(open(ROOT+'/build/compiler/GC/1.3/mwcceppc.exe','rb').read())
for a in (ENTRY,NUM): BPS[a]=bytes([d[a-0x401000+0x400]])
src=sys.argv[1]; unit=sys.argv[2] if len(sys.argv)>2 else 'buddy_head'
t=json.load(open(f'{ROOT}/config/GMFE69/{unit}.json'))
w=tempfile.mkdtemp(); p=os.path.join(w,'probe.cpp'); open(p,'w').write(open(src).read())
dirs=t.get('include_dirs',[])+([] if 'include' in t.get('include_dirs',[]) else ['include'])
cmd=[ROOT+'/build/compiler/wibo',TR+'/mwcceppc.exe','-c',*t['compiler_flags'],'-I-',*[f'-I{ROOT}/{x}' for x in dirs],p,'-o',w+'/probe.o']
pid=os.fork()
if pid==0:
    os.chdir(w); libc.ptrace(0,0,None,None); os.execv(cmd[0],cmd)
os.waitpid(pid,0)
mem=None
def rd(a,n):
    mem.seek(a); return mem.read(n)
def u32(a): return struct.unpack('<I',rd(a,4))[0]
def s16(a): return struct.unpack('<h',rd(a,2))[0]
def wr(a,b):
    # POKEDATA 8 bytes
    a8=a&~7; old=libc.ptrace(2,pid,ctypes.c_void_p(a8),None)
    ob=bytearray(struct.pack('<q',old)); ob[a-a8:a-a8+len(b)]=b
    libc.ptrace(5,pid,ctypes.c_void_p(a8),ctypes.c_void_p(struct.unpack('<Q',bytes(ob))[0]))
regs=R(); pending=None; out=[]
libc.ptrace(7,pid,None,None)
armed=False; names=[]
while True:
    _,st=os.waitpid(pid,0)
    if os.WIFEXITED(st) or os.WIFSIGNALED(st): break
    sig=os.WSTOPSIG(st); fwd=0
    if sig==signal.SIGTRAP:
        if mem is None: mem=open(f'/proc/{pid}/mem','r+b',buffering=0)
        libc.ptrace(12,pid,None,ctypes.byref(regs)); ip=(regs.rip-1)&0xffffffff
        if ip==NUM:
            esp=regs.rsp&0xffffffff; obj=u32(esp+4); cls=rd(esp+8,1)[0]
            nm=u32(obj+10); name=rd(nm+10,40).split(b'\0')[0].decode('latin1') if nm else '?'
            names.append([cls,u32(0x5e6a7c+4*cls),name])
            wr(NUM,BPS[NUM]); regs.rip-=1; libc.ptrace(13,pid,None,ctypes.byref(regs))
            libc.ptrace(9,pid,None,None); os.waitpid(pid,0); wr(NUM,b'\xcc'); libc.ptrace(7,pid,None,None); continue
        if ip==ENTRY:
            esp=regs.rsp&0xffffffff; ret=u32(esp); lst=u32(esp+4)
            cls=rd(0x5e7317,1)[0]; arr=u32(0x5e67d0); lo=u32(0x5e6778+4*cls); hi=u32(0x5e6a7c+4*cls)
            ptrs={u32(arr+4*i):i for i in range(hi)}
            nodes=[]; n=lst
            while n:
                nodes.append(n); n=u32(n)
            rec={'cls':cls,'lo':lo,'hi':hi,'stack':[],'names':[x for x in names if x[0]==cls]}; names[:]=[x for x in names if x[0]!=cls]
            for n in nodes:
                k=s16(n+0x18); rec['stack'].append([ptrs.get(n,-1),s16(n+0x12),k,[s16(n+0x1a+2*j) for j in range(k)]])
            pending=(ret,rec,nodes,rd(ret,1))
            wr(ENTRY,BPS[ENTRY]); wr(ret,b'\xcc'); regs.rip-=1; libc.ptrace(13,pid,None,ctypes.byref(regs))
        elif pending and ip==pending[0]:
            ret,rec,nodes,ob=pending
            for e,n in zip(rec['stack'],nodes): e.append(s16(n+0x14))
            ncol=len(out)
            if MARK.get(ncol):
                for e,n in zip(rec['stack'],nodes):
                    if e[0] in MARK[ncol]: wr(n+0x14,struct.pack('<h',MARK[ncol][e[0]]))
            out.append(rec); pending=None
            wr(ret,ob); wr(ENTRY,b'\xcc'); regs.rip-=1; libc.ptrace(13,pid,None,ctypes.byref(regs))
        else: fwd=0  # exec trap
    else: fwd=sig
    libc.ptrace(7,pid,None,ctypes.c_void_p(fwd))
json.dump(out,open(sys.argv[3] if len(sys.argv)>3 else '/dev/stdout','w'))
import shutil; shutil.copy(w+'/probe.o',os.environ.get('TRO','/home/kyle/workspace/moh-frontline/scratch/tr13_last.o'))
