"""ctrace.py: one real compile under ptrace that also returns the allocator's graph and the pcode it coloured.
trace(cfg, text, want) -> (object path, log, records). The compiler copy is the real one with a single int3 at the
colouring entry (0x507a30), so the object is the real object. want(i, cls) says which colouring calls to dump in
full (None = all). A record: {'cls','nodes':[[id,k,deg,nbrs,colour]] in pop order,'pcode':[(block,op,[(kind,cls,def,val)..])]}"""
import sys, os, ctypes, struct, signal, shutil
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
CC = os.environ.get('CTRACE_CC', ROOT + '/scratch/ctrace_cc'); REAL = ROOT + '/build/compiler/GC/1.3.2'
ENTRY = 0x507a30; OB = 0x53
libc = ctypes.CDLL(None, use_errno=True)
libc.ptrace.restype = ctypes.c_long; libc.ptrace.argtypes = [ctypes.c_long, ctypes.c_long, ctypes.c_void_p, ctypes.c_void_p]
class R(ctypes.Structure): _fields_ = [(n, ctypes.c_ulonglong) for n in 'r15 r14 r13 r12 rbp rbx r11 r10 r9 r8 rax rcx rdx rsi rdi orig_rax rip cs eflags rsp ss fs_base gs_base ds es fs gs'.split()]
def make_cc():
    if os.path.exists(CC + '/mwcceppc.exe'): return
    tmp = CC + '.%d' % os.getpid(); shutil.copytree(REAL, tmp)
    d = bytearray(open(REAL + '/mwcceppc.exe', 'rb').read()); o = ENTRY - 0x401000 + 0x400
    assert d[o] == OB; d[o] = 0xcc; open(tmp + '/mwcceppc.exe', 'wb').write(d)
    try: os.rename(tmp, CC)
    except OSError: shutil.rmtree(tmp)
OPN = {}
def trace(cfg, text, w, want=None, names=False):
    make_cc(); src = os.path.join(w, 'probe.' + os.environ.get('SUFFIX', 'cpp')); open(src, 'w').write(text)
    obj = os.path.join(w, 'probe.o')
    if os.path.exists(obj): os.unlink(obj)
    dirs = cfg.get('include_dirs', []) + ([] if 'include' in cfg.get('include_dirs', []) else ['include'])
    cmd = [ROOT + '/build/compiler/wibo', CC + '/mwcceppc.exe', '-c', *cfg['compiler_flags'], '-I-', *[f'-I{ROOT}/{x}' for x in dirs], src, '-o', 'probe.o']
    pid = os.fork()
    if pid == 0:
        try:
            os.chdir(w); fd = os.open('log', os.O_CREAT | os.O_TRUNC | os.O_WRONLY); os.dup2(fd, 1); os.dup2(fd, 2)
            libc.ptrace(0, 0, None, None); os.execv(cmd[0], cmd)
        finally: os._exit(127)
    os.waitpid(pid, 0); fd = None; regs = R(); pend = None; recs = []; n = -1
    def rd(a, k): return os.pread(fd, k, a)
    def u32(a): return struct.unpack('<I', os.pread(fd, 4, a))[0]
    def wr(a, b):
        a8 = a & ~7; ob = bytearray(os.pread(fd, 8, a8)); ob[a - a8:a - a8 + len(b)] = b
        libc.ptrace(5, pid, ctypes.c_void_p(a8), ctypes.c_void_p(struct.unpack('<Q', bytes(ob))[0]))
    def opname(op):
        if op not in OPN: OPN[op] = rd(u32(0x5bee80 + op * 0x12 - 8), 16).split(b'\0')[0].decode('latin1')
        return OPN[op]
    def pcode():
        out = []; b = u32(0x5e87b0); bi = 0
        while b:
            pc = u32(b + 0x14)
            while pc:
                h = rd(pc, 0x24); op, k = struct.unpack_from('<hh', h, 0x20); raw = rd(pc + 0x24, 12 * k) if k else b''
                ops = []
                for j in range(k):
                    a = j * 12; kind, cls, fl = struct.unpack_from('<BBH', raw, a)
                    if kind == 0: ops.append((0, cls, 1 if fl & 2 else 0, struct.unpack_from('<h', raw, a + 4)[0]))
                    elif kind in (2, 3): ops.append((kind, 0, 0, struct.unpack_from('<i', raw, a + 2)[0]))
                    else: ops.append((kind, 0, 0, 0))
                out.append((bi, opname(op), ops)); pc = struct.unpack_from('<I', h, 0)[0]
            b = u32(b); bi += 1
        return out
    libc.ptrace(7, pid, None, None)
    while True:
        _, st = os.waitpid(pid, 0)
        if os.WIFEXITED(st) or os.WIFSIGNALED(st): break
        sig = os.WSTOPSIG(st); fwd = 0
        if sig == signal.SIGTRAP:
            if fd is None: fd = os.open(f'/proc/{pid}/mem', os.O_RDONLY)
            libc.ptrace(12, pid, None, ctypes.byref(regs)); ip = (regs.rip - 1) & 0xffffffff
            if ip == ENTRY:
                n += 1; esp = regs.rsp & 0xffffffff; ret, lst = struct.unpack('<II', rd(esp, 8)); cls = rd(0x5e931f, 1)[0]
                if want is None or want(n, cls):
                    hi = u32(0x5e8a7c + 4 * cls); arr = struct.unpack('<%dI' % hi, rd(u32(0x5e87d0), 4 * hi)); ptr = {p: i for i, p in enumerate(arr)}
                    nodes = []; addrs = []; x = lst
                    while x:
                        h = rd(x, 0x1a); k = struct.unpack_from('<h', h, 0x18)[0]
                        nodes.append([ptr.get(x, -1), k, struct.unpack_from('<h', h, 0x12)[0], list(struct.unpack('<%dh' % k, rd(x + 0x1a, 2 * k)))]); addrs.append(x)
                        x = struct.unpack_from('<I', h, 0)[0]
                    pend = (ret, {'i': n, 'cls': cls, 'nodes': nodes, 'pcode': pcode()}, addrs, rd(ret, 1)); wr(ret, b'\xcc')
                # emulate the replaced `push ebx` and go on (no single step)
                regs.rsp -= 4; wr(regs.rsp & 0xffffffff, struct.pack('<I', regs.rbx & 0xffffffff)); libc.ptrace(13, pid, None, ctypes.byref(regs))
            elif pend and ip == pend[0]:
                ret, rec, addrs, ob = pend
                for e, x in zip(rec['nodes'], addrs): e.append(struct.unpack('<h', rd(x + 0x14, 2))[0])
                recs.append(rec); pend = None; wr(ret, ob); regs.rip -= 1; libc.ptrace(13, pid, None, ctypes.byref(regs))
        else: fwd = sig
        libc.ptrace(7, pid, None, ctypes.c_void_p(fwd))
    if fd is not None: os.close(fd)
    log = open(os.path.join(w, 'log')).read()
    return (obj if os.path.exists(obj) else None), log, recs
if __name__ == '__main__':
    import json, tempfile, time
    cfg = json.load(open(f'{ROOT}/config/GMFE69/{sys.argv[2]}.json')); w = tempfile.mkdtemp()
    t = time.time(); o, log, r = trace(cfg, open(sys.argv[1]).read(), w); print(o, log[:300], time.time() - t)
    for x in r:
        ids = {e[0] for e in x['nodes']}; pv = {q[3] for p in x['pcode'] for q in p[2] if q[0] == 0 and q[1] == x['cls']}
        print(x['i'], x['cls'], len(x['nodes']), len(x['pcode']), 'pcode vregs not nodes', sorted(v for v in pv - ids if v >= 32)[:20], 'unused nodes', sorted(ids - pv)[:20])
    if len(sys.argv) > 3:
        for p in r[int(sys.argv[3])]['pcode']: print(p)
    shutil.rmtree(w)
