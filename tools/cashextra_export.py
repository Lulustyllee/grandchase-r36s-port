#!/usr/bin/env python3
"""Acessorios da loja de VP fora das listas de drop: conjunto de Ellia Negro e os demais do print do usuario.
-> coordi/cash_extra.txt (+ .tex, + cash/<n>.prt) em converted/ e build/game/. Atributos: ItemAttributeTable.lua; precos [EST].
Tambem marca os adornos .prt como slot 261 (somam ao avatar, nao trocam peca do corpo)."""
import os,sys,io,re,glob,struct,shutil
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'))
import chars_export as E, convert as C, coordi_export as CO, items_export as X, _br
from PIL import Image
E.idx_init(); os.makedirs(E.SCR,exist_ok=True); ic=E.KomIdx("sbta",["Texture/sbta*.kom"]); N=_br.items(); T=X.lua_comment_table()
WANT={'Brinco de Gnosis':(860,0,500,0,0),'Brincos das Chamas':(860,0,500,128,128),'Colar da Luz':(0,0,3500,535,0),'Tornozeleira Mágica':(0,0,300,0,40)}   # attr, nsel, vp, atk/def. Colar da Luz: preco e ataque do video; o resto [EST]
rows=[]; cells=[]; OUT=['converted/coordi','build/game/coordi']; seen=set()
def add(i,vp,attr,nsel,atk=0,df=0):
    k=i//10; b=ic.get('sbta%d.dds'%k)
    if not b: return   # copias por tempo/evento, sem arte propria
    ko=T.get(i,(0,''))[1]; ch=next((v for q,v in CO.KO.items() if re.search(r'[(/]\s*'+q+r'\s*\)?\s*$',ko)),None); part='-'
    if (N[i],ch) in seen: return
    seen.add((N[i],ch))
    pb,tb=E.MODEL.get('abta%d.p3m'%k),E.TEXI.get('abta%d.dds'%k)
    if pb and tb:
        fp=os.path.join(E.SCR,'ce.p3m'); open(fp,'wb').write(pb); m=C.parse_p3m(fp); im=Image.open(io.BytesIO(tb)); im.load(); part='5:cash/%d.prt'%k
        for o in OUT: os.makedirs(o+'/cash',exist_ok=True); CO.write_prt(f'{o}/cash/{k}.prt',m,im,261)
    n=len(cells); cells.append(Image.open(io.BytesIO(b)).convert('RGBA').resize((40,40),Image.LANCZOS))
    rows.append('cash %d %s src=extra char=%s slot=acessorio atk=%d def=%d hp=0 crit=0 vp=%d attr=%d nsel=%d u=%d v=%d w=40 h=40 part=%s'%(i,_br.token(N[i]),'-' if ch is None else ch,atk,df,vp,attr,nsel,n%25*40,n//25*40,part))
for i in (515900,515940,515910,515920,515930): add(i,1500,151051,4)
add(515950,1500,0,0)
for i in sorted(N):
    nm=re.sub(r'\s+',' ',N[i]).strip()
    if nm in WANT and i in T:
        at,ns,vp,a,d=WANT[nm]
        if at and T[i][0]!=at: continue
        add(i,vp,at,ns,a,d)
at=Image.new('RGBA',(1000,max(1,(len(cells)+24)//25)*40))
for k,im in enumerate(cells): at.paste(im,(k%25*40,k//25*40))
for o in OUT:
    C.write_tex(at,o+'/cash_extra.tex',1000); open(o+'/cash_extra.txt','w',encoding='utf-8',newline='\n').write('# tools/cashextra_export.py  (vp = [EST])\n'+'\n'.join(rows)+'\n')
    n=0
    for l in open(o+'/cash_items.txt',encoding='utf-8'):
        q=re.search(r'slot=acessorio.*part=\d+:(\S+)',l)
        if not q or not os.path.exists(o+'/'+q[1]): continue
        d=bytearray(open(o+'/'+q[1],'rb').read())
        if d[:4]==b'GCP1' and struct.unpack_from('<I',d,12)[0]==5: struct.pack_into('<I',d,12,261); open(o+'/'+q[1],'wb').write(d); n+=1
    print(o,'itens',len(rows),'adornos remarcados',n)
g='build/game/ui2/grades.txt'
for g in ('build/game/ui2/grades.txt','converted/ui2/grades.txt'):
    if os.path.exists(g):
        s=open(g).read(); s='\n'.join(l for l in s.split('\n') if not re.match(r'5159[0-5]0 ',l)).rstrip('\n')+'\n'+''.join('%d 3\n'%i for i in range(515900,515951,10)); open(g,'w',newline='\n').write(s)
print('\n'.join(rows[:8]))
