#!/usr/bin/env python3
"""Pecas de pacote sem malha propria: usa a do item equivalente (sameimageindex.lua), como o jogo. Roda depois de boxes_export.py."""
import os,re,sys,shutil
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'))
import equip_export as Q
same={int(a):int(b) for a,b in re.findall(r'\{\s*(\d+)\s*,\s*(\d+)\s*\}',open('extracted/script/sameimageindex.lua','rb').read().decode('cp949','replace'))}
eq=open('converted/equip/equip.txt',encoding='utf-8').read(); have={int(l.split()[1]) for l in eq.splitlines() if l.startswith('equip ')}
it={}
for l in open('build/game/setitems/items.txt',encoding='utf-8'):
    t=l.split()
    if t[0]=='item': kv=dict(x.split('=',1) for x in t[3:] if '=' in x); it[int(t[1])]=(kv['slot'],kv['char'])
def root(i):
    s=set()
    while i in same and i not in s and i//10 not in M: s.add(i); i=same[i]
    return i
Q.E.idx_init(); M={int(m[1]) for k in Q.E.MODEL.map for m in [re.match(r'(?:live)?abta(\d+)(?:_\d+)?\.p3m$',k)] if m}
todo={}
for i,(sl,c) in it.items():
    if i in have: continue
    r=root(i)
    if r//10 in M: todo.setdefault(r,[]).append(i)
fx=open('converted/equip/fixes.txt',encoding='utf-8').read(); Q.items=lambda:[(r,'x',it[v[0]][0],it[v[0]][1]) for r,v in sorted(todo.items())]
try: Q.main(); new=[l.split() for l in open('converted/equip/equip.txt',encoding='utf-8') if l.startswith('equip ')]
finally: open('converted/equip/fixes.txt','w',encoding='utf-8').write(fx); open('converted/equip/equip.txt','w',encoding='utf-8').write(eq)
add=[]
for _,r,c,s,f in new:
    shutil.copyfile('converted/equip/'+f,'build/game/equip/'+f)
    add+=['equip %d %s %s %s'%(i,it[i][1],s,f) for i in todo[int(r)]]
for p in ('converted','build/game'):
    q=p+'/equip/equip.txt'; g=open(q,encoding='utf-8').read(); h=set(g.split('\n')); open(q,'w',encoding='utf-8').write(g.rstrip('\n')+'\n'+'\n'.join(a for a in add if a not in h)+'\n')
print('raizes',len(todo),'pecas ligadas',len({a.split()[1] for a in add}),'de',len(it)-len(have&set(it)))
