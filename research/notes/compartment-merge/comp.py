# comp.py SRC OBJ (run from the repository root): compile SRC as compartment.cpp with the compartment profile; OVL=DIR puts DIR first on the include path
import sys, json, tempfile, shutil, os, subprocess
R=os.getcwd()
SRC0=os.path.abspath(sys.argv[1]); OUT0=os.path.abspath(sys.argv[2])
sys.path.insert(0,R+'/tools')
from setup_compiler import setup_compiler
cfg=json.load(open(R+'/config/GMFE69/compartment_render.json'))
fl=cfg['compiler_flags']
fl[fl.index('-inline')+1]='auto,deferred'; fl[fl.index('-RTTI')+1]='on'
fl=[f for i,f in enumerate(fl) if not f.startswith('inline_max_total_size') and not (f=='-pragma' and i+1<len(fl) and fl[i+1].startswith('inline_max_total_size'))]; fl+=['-pragma','inline_max_total_size(%s)'%os.environ.get('BUD','6300')]
dirs=[os.path.abspath(os.environ.get('OVL','/nonexistent'))]+[R+'/'+d for d in cfg['include_dirs']]
compiler, wrapper = setup_compiler('1.3.2','GC')
with tempfile.TemporaryDirectory() as w:
    shutil.copy(SRC0, w+'/compartment.cpp')
    r=subprocess.run([str(wrapper), str(compiler/'mwcceppc.exe'),'-c',*fl,'-I-',*['-I'+d for d in dirs],'-ir',R+'/src/game','compartment.cpp','-o','c.o'],cwd=w,capture_output=True,text=True,timeout=600)
    if r.returncode or not os.path.exists(w+'/c.o'): print((r.stdout+r.stderr)[:3000]); sys.exit(1)
    shutil.copy(w+'/c.o', OUT0); print('OK')
