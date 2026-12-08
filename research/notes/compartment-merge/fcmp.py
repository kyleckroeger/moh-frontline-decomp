# fcmp.py OBJ (run from the repository root; mX3 probe): per function, compiled .text bytes vs original at the original address (relocated words masked)
import sys, glob, json, subprocess
sys.path.insert(0,'tools')
from formats import Elf32
o=Elf32(open(sys.argv[1],'rb').read())
orig=Elf32(open('orig/GMFE69/Moh2RelGC.elf','rb').read())
addr={}
for f in glob.glob('config/GMFE69/compartment*.json'):
    for fn in json.load(open(f))['functions']: addr[fn['name']]=(int(fn['address'],16),fn['size'])
def obytes(a,n):
    for s in orig.sections:
        if s['type']==1 and s['address']<=a<s['address']+s['size'] and s['address']:
            off=s['offset']+a-s['address']; return orig.data[off:off+n]
text=[i for i,s in enumerate(o.sections) if s['name']=='.text'][0]
tsec=o.sections[text]; tdata=o.contents(tsec)
rel=set()
out=subprocess.run(['build/tools/powerpc-eabi-readelf','-rW',sys.argv[1]],capture_output=True,text=True).stdout
cur=None
for l in out.splitlines():
    if l.startswith('Relocation section'): cur=l.split("'")[1]
    elif cur=='.rela.text' and l[:1] in '0123456789abcdef' and len(l.split())>2:
        try: rel.add(int(l.split()[0],16)&~3)
        except: pass
for s in o.symbols():
    if s['type']==2 and s['section']==text and s['name'] in addr:
        a,n=addr[s['name']]
        c=tdata[s['address']:s['address']+s['size']]
        if s['size']!=n: print('SIZE', s['name'], s['size'], n); continue
        ob=obytes(a,n); bad=[i for i in range(0,n,4) if (s['address']+i) not in rel and c[i:i+4]!=ob[i:i+4]]
        print('OK  ' if not bad else 'DIFF', s['name'], len(bad))
