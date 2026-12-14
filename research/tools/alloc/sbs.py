"""sbs.py SRC FUNC [FROM TO]: original and ours side by side, !! on lines that differ."""
import sys,colobj
t=colobj.target_from_env(sys.argv[2]); print(t.run(open(sys.argv[1]).read()))
a,b=(int(x) for x in sys.argv[3:5]) if len(sys.argv)>3 else (0,9999)
import itertools
for i,(x,y) in enumerate(itertools.zip_longest(t.o,t.m,fillvalue='')):
    if a<=i<b: print(f'{i:4} {"  " if colobj.score.eq(x,y) else "!!"} {x:34} {y}')
t.close()
