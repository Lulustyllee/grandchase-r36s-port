#!/usr/bin/env python3
"""[itens] Pecas que faltavam nos conjuntos com bonus (quase todas armas): sem elas o ultimo bonus nunca podia ser ligado.
Entra quem esta em sets.txt junto de peca ja existente e tem icone nos arquivos. Saida: <dados>/itens3/items.txt e icons0.tex (mesmo formato de items/).
Rodar ANTES de itens3_export.py e itens3_modelos.py."""
import os,sys
HERE=os.path.dirname(os.path.abspath(__file__)); sys.path[:0]=[os.path.join(HERE,'py'),os.path.join(HERE,'..','..','tools')]
if os.path.exists(os.path.join(HERE,'../build/game/itens3/items.txt')): os.remove(os.path.join(HERE,'../build/game/itens3/items.txt'))
from m1 import *
import icon_resolve as IR, icons_fix as IF, _br
from PIL import Image
A={}
for l in open(G+'attributes/attributes.txt',encoding='utf-8'):
    m=re.match(r'attr (\d+) .*list=(\S+)',l)
    if m:
        A[int(m[1])]={}
        for p in m[2].split(','): A[int(m[1])].setdefault(p.split(':')[0],float(p.split(':')[1]))
bn=strs('str_ItemName'); F={}
for l in open(G+'sets/sets.txt',encoding='utf-8'):
    if not l.startswith('set ') or 'bonus=-' in l: continue
    p=[int(x)*10 for x in re.search(r'parts=(\S+)',l)[1].split(',')]; have=[i for i in p if i in D]
    if have:
        for i in p:
            if i not in D and i not in F: F[i]=have
cells=[]; L=[]; no=[]
for i,have in sorted(F.items()):
    s=kslot(i,dict(slot='')); c=ch_of(i); ic=IR.find(i)
    if not s or c is None or not ic or not bn.get(i): no.append((i,bn.get(i),s,c,bool(ic))); continue
    lv=collections.Counter(int(D[h]['lv']) for h in have).most_common(1)[0][0]; a=A.get(T[i][1],{}); k=len(cells); cells.append(IF.cell(ic[0]))
    L.append('item %d %s slot=%s char=%s lv=%d atk=%d def=%d hp=%d crit=%g price=%d icon=icons0.tex u=%d v=%d w=40 h=40'%(i,_br.token(bn[i]),s,'-' if c<0 else c,lv,a.get('ATTACK',0),a.get('DEFENCE',0),a.get('VITALITY',0),a.get('CRITICAL_ATTACK',0),max(100,lv*lv*40),k%25*40,k//25*40))
os.makedirs(G+'itens3',exist_ok=True); im=Image.new('RGBA',(1000,40*((len(cells)+24)//25)))
for k,c in enumerate(cells): im.paste(c,(k%25*40,k//25*40))
IF.write_tex(im,G+'itens3/icons0.tex'); open(G+'itens3/items.txt','w',encoding='utf-8',newline='\n').write('# itens3_pecas.py [itens]: pecas que faltavam nos conjuntos\n'+'\n'.join(L)+'\n')
print('pecas novas',len(L),collections.Counter(l.split('slot=')[1].split()[0] for l in L),'sem arte',len(no),no[:3]); print(L[:2])
