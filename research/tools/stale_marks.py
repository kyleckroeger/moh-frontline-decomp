#!/usr/bin/env python3
"""stale_marks.py: drafts in index.tsv whose proven mark (status.tsv) is missing or names another
file hash, i.e. the drafts a route still has to (re-)prove. Prints size, function, mark, current hash."""

import csv,hashlib,os
os.chdir('/home/kyle/workspace/moh-frontline')
marks={r['function']:r.get('proven') or '' for r in csv.DictReader(open('research/drafts/status.tsv'),delimiter='\t')}
for r in csv.DictReader(open('research/drafts/index.tsv'),delimiter='\t'):
    h=hashlib.sha1(open(r['draft'],'rb').read()).hexdigest()[:8]
    m=marks.get(r['function'],'')
    if not m.endswith('@'+h): print(r['size'],r['function'][:60],m or '-',h,sep='\t')
