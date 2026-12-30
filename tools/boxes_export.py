#!/usr/bin/env python3
"""Pacotes de roupa e baus (abrir da as pecas), equivalentes por personagem e colares elementais.
Saida (converted/ e build/game/):
  setitems/items.txt + icons<N>.tex  pecas dos pacotes que faltavam no banco (formato de items.txt)
  setitems/boxes.txt                 box <id> <pecas> | pick <id> <opcoes (uma por personagem)> | sib <grupo> <char> <id>
  equip/                             + pecas .prt das roupas novas
  coordi/necklace.txt + .tex         colares (0..+9 por personagem); preco do video, ataque por nivel [EST]
  fx/neck.txt, fx/neckfx.txt         efeitos do colar (ParticleEff.stg, AnimEff.stg)
Conteudo do pacote: mesmo prefixo coreano + mesmo personagem na ItemTable. Nivel do efeito: +5..7=1, +8=2, +9=3."""
import os,re,sys,io,collections,shutil,struct
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'))
import _br, items_export as X, chars_export as E, coordi_export as CO, equip_export as Q, sys_icons_export as SI, particles_export as PX, convert as C
from PIL import Image
N=_br.items(); OUT=['converted','build/game']
T=open('extracted/script/ItemTable.lua','rb').read().decode('cp949','replace')
K={int(m[1]):(int(m[2]),m[3].strip()) for m in re.finditer(r'\{\s*(\d+),\s*-?\d+,\s*(-?\d+),[^\n]*?--([^\n]*)',T)}
KC=Q.ko_char(); A=X.attr_table()
def split(k):
    m=re.match(r'(.*?)\s*\(([^()]*)\)\s*$',k); return (re.sub(r'\s+','',m[1]),m[2]) if m else (re.sub(r'\s+','',k),'')
db={}
for fn in ('items','sysitems','craft'):
    p='build/game/%s/items.txt'%fn
    if os.path.exists(p):
        for l in open(p,encoding='utf-8'):
            t=l.split()
            if t and t[0]=='item': db.setdefault(int(t[1]),dict(x.split('=',1) for x in t[3:] if '=' in x))
PC={'투구':'elmo','헬름':'elmo','모자':'elmo','상의':'armadura','하의':'calca','장갑':'luva','신발':'bota','망토':'manto','서클릿':'acessorio','써클릿':'acessorio'}
by=collections.defaultdict(list)
for i,(a,k) in K.items(): b,c=split(k); by[c].append((b,i))
BOX={}; new={}; bases=set()
def pieces(i):
    b,c=split(K[i][1]); m=re.match(r'(.*?)(풀)?복장(풀)?세트$',b)
    if not m or not c: return None
    base=m[1]; seen={}
    for q,j in sorted(by[c],key=lambda t:abs(t[1]-i)):
        if q.startswith(base) and q[len(base):] in PC and abs(j-i)<30000: seen.setdefault(PC[q[len(base):]],j)
    return base,seen
packs=[i for i in db if i in K and pieces(i) and pieces(i)[1]]
for i in packs:
    base,s=pieces(i); bases.add(base); BOX[i]=list(s.values()); lv=float(db[i].get('lv',1))
    for sl,j in s.items():
        if j not in db: new[j]=(sl,KC.get(j,db[i].get('char','-')),lv)
        elif db[j]['slot']!=sl: print('slot diverge',j,db[j]['slot'],sl)
PICK={}
rings=collections.OrderedDict()
for i,(a,k) in sorted(K.items()):
    if re.sub(r'\s+','',k).startswith('달빛요괴의반지(') and i in KC: rings.setdefault(KC[i],i)
if rings:
    PICK[1243820]=list(rings.values())
    for c,j in rings.items(): new[j]=('acessorio',c,30)
ear=[i for i,n in N.items() if re.search(r'Brinco',n) and 'Vilarejo Assombrado' in n and i in K and not re.search('상자',K[i][1])]
print('brincos do vilarejo:',[(i,N[i],K[i][1]) for i in sorted(ear)[:6]],len(ear))
if ear:
    d=collections.OrderedDict(); [d.setdefault(KC.get(i,-1),i) for i in sorted(ear)]; PICK[1017190]=list(d.values())
    for c,j in d.items():
        if j not in db: new[j]=('acessorio',c if c>=0 else '-',30)
print('pacotes',len(BOX),'pecas novas',len(new),'baus de escolha',{k:len(v) for k,v in PICK.items()})
# equivalentes por personagem
sib=collections.defaultdict(dict)
blist=sorted(bases,key=len,reverse=True)
for i in sorted(set(db)|set(new)):
    if i not in K or i not in KC: continue
    sl=new[i][0] if i in new else db[i]['slot']; b,_=split(K[i][1])
    key=b
    if sl=='arma': key=next((x for x in blist if b.startswith(x)),None); key=key and key+'#arma'
    if key: sib[key].setdefault(KC[i],[]).append(i)
# icones
res=SI.icon_resolver(); cells=[]; seen={}; place={}
for j in sorted(new):
    r=res(j)
    if not r: continue
    if r[0] not in seen:
        try: im=Image.open(io.BytesIO(r[1])).convert('RGBA').resize((40,40),Image.LANCZOS)
        except Exception: continue
        seen[r[0]]=len(cells); cells.append(im)
    place[j]=seen[r[0]]
for o in OUT:
    os.makedirs(o+'/setitems',exist_ok=True)
    for s in range(0,len(cells),625):
        part=cells[s:s+625]; im=Image.new('RGBA',(1000,(len(part)+24)//25*40))
        for n,ic in enumerate(part): im.paste(ic,(n%25*40,n//25*40))
        SI.tex('%s/setitems/icons%d.tex'%(o,s//625),im)
    with open(o+'/setitems/items.txt','w',encoding='utf-8',newline='\n') as f:
        f.write('# tools/boxes_export.py\n')
        for j,(sl,c,lv) in sorted(new.items()):
            p=place.get(j); ic='icon=icons%d.tex u=%d v=%d w=40 h=40'%(p//625,p%625%25*40,p%625//25*40) if p is not None else 'icon=- u=0 v=0 w=0 h=0'
            st=A.get(K[j][0],{}) if K[j][0]>0 else {}
            f.write('item %d %s slot=%s char=%s lv=%g atk=%d def=%d hp=%d crit=%g price=%d %s\n'%(j,_br.token(N.get(j) or 'Peça'),sl,c,lv,st.get('ATTACK',0),st.get('DEFENCE',0),st.get('VITALITY',0),st.get('CRITICAL_ATTACK',0),max(100,int(lv*60)),ic))
    with open(o+'/setitems/boxes.txt','w',newline='\n') as f:
        for i,v in sorted(BOX.items()): f.write('box %d %s\n'%(i,','.join(map(str,v))))
        for i,v in sorted(PICK.items()): f.write('pick %d %s\n'%(i,','.join(map(str,v))))
        g=0
        for k,d in sib.items():
            if len(d)<2: continue
            g+=1
            for c,v in d.items():
                for i in v: f.write('sib %d %s %d\n'%(g,c,i))
print('sem icone',len(new)-len(place),'icones',len(cells))
# modelos das pecas
old=Q.items; rows=[(j,'x',sl,str(c)) for j,(sl,c,lv) in sorted(new.items())]
ck='extracted/_boxequip'; os.makedirs(ck,exist_ok=True)
Q.items=lambda:rows
root=Q.E.ROOT; tmp=os.path.abspath(ck); os.makedirs(tmp+'/converted',exist_ok=True)
# equip_export escreve em ROOT/converted/equip: guarda e junta depois
keep=open('converted/equip/equip.txt',encoding='utf-8').read(); fx=open('converted/equip/fixes.txt',encoding='utf-8').read()
try:
    Q.main(); add=[l for l in open('converted/equip/equip.txt',encoding='utf-8') if l.startswith('equip ')]
finally: open('converted/equip/fixes.txt','w',encoding='utf-8').write(fx)
have={tuple(l.split()[1:5]) for l in keep.splitlines() if l.startswith('equip ')}
add=[l for l in add if tuple(l.split()[1:5]) not in have]
open('converted/equip/equip.txt','w',encoding='utf-8').write(keep.rstrip('\n')+'\n'+''.join(add))
for l in add:
    f=l.split()[4]; shutil.copyfile('converted/equip/'+f,'build/game/equip/'+f)
bk='build/game/equip/equip.txt'; g=open(bk,encoding='utf-8').read(); hg={tuple(l.split()[1:5]) for l in g.splitlines() if l.startswith('equip ')}
open(bk,'w',encoding='utf-8').write(g.rstrip('\n')+'\n'+''.join(l for l in add if tuple(l.split()[1:5]) not in hg))
print('pecas com modelo',len(add))
