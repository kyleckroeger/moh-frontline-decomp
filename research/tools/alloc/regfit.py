"""regfit.py json rec K nmap : region stale test: +k on every node live with a given node set (neighbours of ALL anchors)."""
import sys,re
src=open(__import__('os').path.join(__import__('os').path.dirname(__file__),'thrfit.py')).read()
cut=src.index('base,near=run(trace=True)')
exec(src[:cut])
b=run()
print('base',b)
anch=[int(x) for x in sys.argv[5].split(',')]
for k in (1,2,3,4,5):
    reg=set.intersection(*[und[a] for a in anch])|set(anch)
    reg={v for v in reg if v in nb0}
    print(k,'region',len(reg),'score',run({v:k for v in reg}),'only178',run({178:k}))
