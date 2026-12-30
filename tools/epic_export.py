#!/usr/bin/env python3
"""Loja de Moedas Epicas -> game/epic/{items.txt,icons0.tex,shop.txt} (estoque, precos e limites transcritos do video do usuario).
Nomes: str_ItemName@br; grau e atributo: ItemTable.lua; icone: Texture/sbta*.dds. Uso: python -B epic_export.py [--out DIR]"""
import os,re,sys,io,argparse
H=os.path.dirname(os.path.abspath(__file__)); P=H
while not os.path.isdir(os.path.join(P,'tools')): P=os.path.dirname(P)
sys.path.insert(0,os.path.join(P,'tools')); sys.stdout.reconfigure(encoding='utf-8')
import _br, items_export as X, sys_icons_export as SI
from PIL import Image
ap=argparse.ArgumentParser(); ap.add_argument('--out',default=os.path.join(P,'build/game/epic')); O=ap.parse_args().out; os.makedirs(O,exist_ok=True)
BR=_br.items(); T=X.lua_comment_table()
raw=open(os.path.join(P,'extracted/script/ItemTable.lua'),'rb').read().decode('cp949','replace')
GR={int(a):int(b) for a,b in re.findall(r'\{\s*(\d+),\s*(-?\d+),',raw)}
KC=dict(X.CHARS); KC.update({'라임':16,'에델':17,'베이가스':18,'우노':19})
def ch(i):
    k=T.get(i,(0,''))[1]; m=re.search(r'\(([^()]*)\)\s*$',k); return KC.get(m.group(1)) if m else None
def fam(ko,lo,hi):          # um id por personagem, pelo nome coreano exato
    d={}
    for i in sorted(T):
        if lo<=i<=hi and T[i][0]!=-1 or (lo<=i<=hi and '상자' in ko):
            if re.sub(r'\(.*','',T[i][1]).strip()==ko and ch(i) is not None: d.setdefault(ch(i),i)
    return d
F={'gnosis':fam('그노시스의 귀고리',363630,1509150),'chamas':fam('지옥 수정 귀고리',451140,1509160),'fenix':fam('팬텀 피닉스 귀고리',787760,1556220),
   'calnat':fam('코우나트 코디 숄더 팩',517860,1556230),'anelh':fam('하르키온의 반지',1474130,1590400),'asas':fam('하르키온 날개',1487060,1590420),
   'asasg':fam('영광의 하르키온 날개',1487250,1590430),'caixa':fam('하르키온 날개 상자',1494470,1590550)}
for k,v in F.items(): print(k,len(v),sorted(v.items())[:2],sorted(set(range(20))-set(v)))
# nivel e base: Brincos das Chamas = lidos do video (LV 55, 128/128/130); o resto [EST] na mesma proporcao por nivel
def base(lv): return lv,round(128*lv/55),round(128*lv/55),round(130*lv/55)
B={'gnosis':base(55),'chamas':(55,128,128,130),'fenix':base(70),'anelh':base(80),'asas':base(80),'asasg':base(80),'calnat':(1,0,0,0),'caixa':(1,0,0,0)}
SL={'gnosis':'acessorio','chamas':'acessorio','fenix':'acessorio','calnat':'acessorio','anelh':'acessorio','asas':'acessorio','asasg':'acessorio','caixa':'sistema'}
rows=[]
for k,v in F.items():
    for c,i in sorted(v.items()): rows.append((i,SL[k],c,B[k],T[i][0]))
for i in (457060,1479870,1473900): rows.append((i,'consumivel' if i==1479870 else 'sistema','-',(1,0,0,0),-1))
res=SI.icon_resolver(); cells=[]; seen={}; out=[]
for i,s,c,b,a in rows:
    r=res(i); 
    if not r: print('sem icone',i,BR.get(i)); ic='icon=- u=0 v=0 w=0 h=0'
    else:
        if r[0] not in seen: seen[r[0]]=len(cells); cells.append(Image.open(io.BytesIO(r[1])).convert('RGBA').resize((40,40),Image.LANCZOS))
        n=seen[r[0]]; ic='icon=icons0.tex u=%d v=%d w=40 h=40'%(n%25*40,n//25*40)
    out.append('item %d %s slot=%s char=%s lv=%d atk=%d def=%d hp=%d crit=0 price=100 %s'%(i,_br.token(BR[i]),s,c,*b,ic))
im=Image.new('RGBA',(1000,(len(cells)+24)//25*40),(0,0,0,0))
for n,c in enumerate(cells): im.paste(c,(n%25*40,n//25*40))
SI.tex(os.path.join(O,'icons0.tex'),im)
open(os.path.join(O,'items.txt'),'w',encoding='utf-8',newline='\n').write('# gerado por epic_export.py (itens da Loja de Moedas Epicas)\n'+'\n'.join(out)+'\n')
A=lambda k:','.join(str(i) for c,i in sorted(F[k].items()))
S=['# Loja de Moedas Epicas (video do usuario). sell <aba 0 epico 2 abismo 3 julgamento> <moeda epica|pedaco|abismo|julgamento> <preco> <qtd> <limite semanal, 0 = sem> <filtro 1 acessorio 2 carta 3 caixa/item> <ids: um por personagem>',
'# attr <id> <tabela de ItemAttributeTable.lua>; grade <id> <grau real 2 comum 3 raro 4 epico 5 lendario>; box <id> <itens>; rnd <id> = bau de sorteio [EST]; dead <id> <motivo>']
def sell(t,m,p,q,w,f,ids): S.append('sell %d %s %d %d %d %d %s'%(t,m,p,q,w,f,ids)); used.update(int(x) for x in str(ids).split(','))
used=set()
sell(0,'epica',70,1,0,1,A('gnosis')); sell(0,'epica',80,1,0,1,A('chamas')); sell(0,'epica',110,1,0,1,A('fenix')); sell(0,'epica',40,1,0,1,A('calnat'))
for p,i in ((2,875330),(4,875340),(6,875350),(8,875360),(10,875380),(12,875370)): sell(0,'epica',p,1,0,3,i)
sell(0,'epica',35,1,0,2,367300); sell(0,'epica',35,1,0,2,367310); sell(0,'epica',3,5,0,3,875320)
sell(0,'epica',3,15,0,3,189540); sell(0,'epica',3,10,0,3,189550); sell(0,'epica',3,15,0,3,189560); sell(0,'epica',3,3,0,3,440220); sell(0,'epica',3,1,0,3,440210)
sell(0,'pedaco',10,1,0,3,362080); sell(0,'epica',20,1,0,3,359980); sell(0,'epica',20,1,0,3,457060)
sell(2,'abismo',5,1,0,3,1479870)
sell(3,'julgamento',75,1,4,3,1017260); sell(3,'julgamento',2,1,100,3,1479870); sell(3,'julgamento',5,1,0,3,1479870); sell(3,'julgamento',7,1,30,3,506050)
sell(3,'julgamento',10,1,10,3,1473900); sell(3,'julgamento',300,1,0,3,A('anelh')); sell(3,'julgamento',750,1,0,3,1473920); sell(3,'julgamento',120,1,0,3,A('caixa')); sell(3,'julgamento',2000,1,0,3,A('asasg'))
for k in F:
    for c,i in sorted(F[k].items()):
        if T[i][0]>0: S.append('attr %d %d'%(i,T[i][0]))
for c,i in sorted(F['caixa'].items()):
    if c in F['asas']: S.append('box %d %d'%(i,F['asas'][c]))
for i in (875330,875340,875350,875360,875370,875380,1473900): S.append('rnd %d'%i)
S.append('potion 1479870 0.5 0.5 5')
for i in (359980,457060,1017260): S.append('dead %d'%i)
used|=set(F['asas'].values())
for i in sorted(used):
    if i in GR and GR[i]>0: S.append('grade %d %d'%(i,GR[i]))
open(os.path.join(O,'shop.txt'),'w',encoding='utf-8',newline='\n').write('\n'.join(S)+'\n'); print(len(rows),'itens',len(cells),'icones')
if os.path.isdir(os.path.join(H,'v')): im.save(os.path.join(H,'v/epic_icons.png'))
