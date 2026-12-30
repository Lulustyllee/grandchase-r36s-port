#!/usr/bin/env python3
"""Colares elementais (loja de VP) e seus efeitos. Itens: 10 ids seguidos por personagem = +0..+9. Efeitos: ParticleEff.stg (arma/corpo),
AnimEff.stg CID_COMMON (sem EMIT = no acerto; com EMIT = ao usar especial). Nivel: +5..7=1, +8=2, +9=3 (medido no original).
-> coordi/necklace.txt+.tex, fx/neck.txt (regras), fx/neckfx.txt (particulas + sprites). Preco: 3500 do video; ataque +6%/nivel [EST]; quadros e tempos: GCAnim.stg."""
import os,re,sys,io,collections,json
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'))
import _br, equip_export as Q, sys_icons_export as SI, particles_export as PX, chars_export as E, depot
from PIL import Image
N=_br.items(); KC=Q.ko_char(); T=open('extracted/script/ItemTable.lua','rb').read().decode('cp949','replace')
K={int(m[1]):m[2].strip() for m in re.finditer(r'\{\s*(\d+),[^\n]*?--([^\n]*)',T)}
EL={'Colar do Fogo':'FIRE','Colar do Gelo':'ICE','Colar do Trovão':'LIGHTNING','Colar das Sombras':'DARK','Colar do Vento':'WIND','Colar da Luz':'SHINING','Colar do Amor':'LOVE','Colar das Rosas':'ROSE',
 'Colar da Morte':'DEATH','Colar de Átropos':'TIME','Colar das Folhas da Vida':'LIFE','Colar do Dragão Negro':'DARK_DRAGON_RED','Colar do Dragão Negro : Aura Azul':'DARK_DRAGON_BLUE','Colar de Halloween':'HALLOWEEN',
 'Colar da Serpente Negra':'ELIA','Colar do Unicórnio':'PEGASUS_NECK'}
g=collections.defaultdict(list)
for i,n in sorted(N.items()):
    n=re.sub(r'\s+',' ',n).strip()
    if n in EL and i in KC and '목걸이' in K.get(i,''): g[(EL[n],n,KC[i])].append(i)
res=SI.icon_resolver(); cells=[]; ics={}; rows=[]; bad=0; cnt=collections.Counter()
def ic(i):
    r=res(i)
    if not r: return None
    if r[0] not in ics: ics[r[0]]=len(cells); cells.append(Image.open(io.BytesIO(r[1])).convert('RGBA').resize((40,40),Image.LANCZOS))
    return ics[r[0]]
for (e,n,c),v in sorted(g.items()):
    run=[x for x in v if all(x+10*k in v for k in range(10))]
    if not run: bad+=1; continue
    b=run[0]; cnt[e]+=1
    for k in range(10):
        p=ic(b+10*k); p=ic(b) if p is None else p
        if p is None: continue
        rows.append('cash %d %s src=neck char=%d slot=acessorio atk=%d def=0 hp=0 crit=0 vp=3500 neck=%s plus=%d u=%d v=%d w=40 h=40 part=-'%(b+10*k,_br.token(n),c,535*(1+.06*k),e,k,p%25*40,p//25*40))
print('colares',dict(cnt),'sem 10 niveis',bad,'icones',len(cells))
at=Image.new('RGBA',(1000,(len(cells)+24)//25*40))
for k,im in enumerate(cells): at.paste(im,(k%25*40,k//25*40))
# efeitos
def load(f):
    s=re.sub(r'--[^\n]*','',open('extracted/script/'+f,'rb').read().decode('cp949','replace')); return re.findall(r'\{(?:[^{}]|\{[^{}]*\})*\}',s[s.index('{')+1:])
cid={'ELESIS':0,'LIRE':1,'ARME':2,'LAS':3,'RYAN':4,'RONAN':5,'AMY':6,'JIN':7,'SIEG':8,'MARI':9,'DIO':10,'ZERO':11,'LEY':12,'LUPUS':13,'RIN':14,'ASIN':15,'LIME':16,'EDEL':17,'BEIGAS':18,'UNO':19}
def chars(b):
    if 'CID_COMMON' in b: return '*'
    o=[]
    for a,j in re.findall(r'CID_([A-Z]+)(\d)?',b): o+=['%d_%d'%(cid[a],int(j)-1)] if j else ['%d_%d'%(cid[a],q) for q in range(4)]
    return ','.join(sorted(set(o)))
seqs={}
for p in PX.ktp_files():
    for e in PX.parse_ktp(PX.rd(p)): seqs.setdefault(e['name'],[]).append(e)
els=set(EL.values()); rules=[]; need=set()
for b in load('ParticleEff.stg'):
    for e in set(re.findall(r'"ITEM_ELEMENTAL_(\w+)"',b))&els:
        s=re.findall(r'"([^"]+)"',re.search(r'SEQUENCE_NAME\s*=\s*\{([^}]*)\}',b)[1]); s=[x for x in s if x in seqs]; L=re.search(r'ENCHANT_LEVEL\s*=\s*\{([^}]*)\}',b)[1]; y=re.search(r'Y_OFFSET\s*=\s*([-\d.]+)',b); tr=re.search(r'TRACE_TIME\s*=\s*([\d.]+)',b)
        if not s or not chars(b): continue
        need|=set(s); rules.append('w %s %s %s %s %g %g %s'%(e,''.join(re.findall(r'\d',L)),','.join(re.findall(r'EPT_(\w+)',b)),chars(b),float(y[1])*320 if y else 0,float(tr[1]) if tr else -1,','.join(s)))
fl=[]
for n in sorted(need): fl+=[x for x in (PX.fx_line(e) for e in seqs[n]) if x]
for o in ('build/game/fx','converted/fx'): os.makedirs(o,exist_ok=True)
G=re.sub(r'--[^\n]*','',open('extracted/script/GCAnim.stg','rb').read().decode('cp949','replace'))
TX={m[1].lower():m[2] for m in re.finditer(r'\{\s*"([^"]+)"\s*,\s*"([^"]+\.(?:dds|tga))"\s*\}',G,re.I)}; SQ={}
for m in re.finditer(r'NAME\s*=\s*"([^"]+)"(.*?)(?=NAME\s*=|\Z)',G,re.S):
    F=sorted((int(x),t,int(ms)) for x,t,ms in re.findall(r'FRAME(\d+)\s*=\s*\{\s*"([^"]+)"\s*,\s*(\d+)',m[2])); d=re.search(r'DESTBLEND\s*=\s*"(\w+)"',m[2])
    SQ.setdefault(m[1].lower(),([(t,ms) for _,t,ms in F],not(d and 'INV' in d[1])))
ON_DISK={m[1].lower():m[1] for m in re.finditer(r'\| (.+?\.(?:dds|tga))\s*$',open('build/kom_index.txt',encoding='utf-8',errors='replace').read(),re.M)}
sheet={}; miss=set(); seen=set()
def flip(name):
    if name in sheet: return sheet[name]
    F,add=SQ.get(name.lower(),([],True)); im=[]; lead=0; F=list(F)
    while F and F[0][0].lower()=='empty': lead+=F.pop(0)[1]
    while F and F[-1][0].lower()=='empty': F.pop()
    F=F[:16]; tot=sum(x[1] for x in F)
    for t,ms in F:
        f=ON_DISK.get(TX.get(t.lower(),'').lower())
        b=depot.get(f) if f and depot.exists(f) else None
        if b: im.append(Image.open(io.BytesIO(b)).convert('RGBA'))
    if not im: miss.add(name); sheet[name]=None; return None
    w,h=im[0].size; sc=min(1,128/max(w,h)); a,bb=max(4,int(w*sc)),max(4,int(h*sc)); cols=4 if len(im)>4 else len(im); rw=-(-len(im)//cols); S=Image.new('RGBA',(a*cols,bb*rw))
    for k,x in enumerate(im): S.paste(x.resize((a,bb),Image.LANCZOS),(k%cols*a,k//cols*bb))
    for o in ('build/game/fx','converted/fx'): SI.tex('%s/nk_%s.tex'%(o,name.lower()),S)
    sheet[name]=(w,h,cols,rw,len(im),add,tot/1000,lead/1000); return sheet[name]
f1=lambda b,k,d=0.: float((re.search(r'\b'+k+r'\s*=\s*([-\d.]+)',b) or [0,d])[1])
for b in load('AnimEff.stg'):
    if 'CID_COMMON' not in b: continue
    for e in set(re.findall(r'"ITEM_ELEMENTAL_(\w+)"',b))&els:
        s=re.search(r'SEQUENCE_NAME(?:_RIGHT)?\s*=\s*"([^"]+)"',b); L=re.search(r'ENCHANT_LEVEL\s*=\s*(\d)',b)
        if not s or not L or (e,s[1],L[1],f1(b,'POSY_MIN'),f1(b,'SCALEX_MIN'),f1(b,'EMIT_MIN')) in seen: continue
        seen.add((e,s[1],L[1],f1(b,'POSY_MIN'),f1(b,'SCALEX_MIN'),f1(b,'EMIT_MIN'))); q=flip(s[1])
        if not q: continue
        w,h,c,r,n,add,tot,lead=q; sx=(f1(b,'SCALEX_MIN')+f1(b,'SCALEX_MAX'))/2*w*320; sy=(f1(b,'SCALEY_MIN')+f1(b,'SCALEY_MAX'))/2*h*320; nm='nk%d'%len(rules); life=max(.05,tot)
        fl.append('fx %s tex=nk_%s.tex blend=%s life=%.3f count=1 rate=1 dur=0 burst=1 vx=0 vy=0 spread=0 spready=0 gx=0 gy=0 ex=%g ey=%g erx=%g ery=%g scale0=%g scale1=%g hkeys=0:%g alpha0=1 alpha1=1 rgb0=ffffff rgb1=ffffff rot=0 rotr=0 rot1=0 layer=0 frames=%dx%d fps=%g'%(nm,s[1].lower(),'add' if add else 'alpha',life,(f1(b,'POSX_MIN')+f1(b,'POSX_MAX'))*160,(f1(b,'POSY_MIN')+f1(b,'POSY_MAX'))*160,abs(f1(b,'POSX_MAX')-f1(b,'POSX_MIN'))*160,abs(f1(b,'POSY_MAX')-f1(b,'POSY_MIN'))*160,sx,sx,sy,c,r,n/max(.05,tot)))
        rules.append('%s %s %s %s %d %d %g'%('s' if 'EMIT_MIN' in b else 'h',e,L[1],nm,f1(b,'EMIT_MIN',1),f1(b,'EMIT_MAX',1),f1(b,'MAX_TIME')))
for o in ('build/game','converted'):
    os.makedirs(o+'/coordi',exist_ok=True); SI.tex(o+'/coordi/necklace.tex',at)
    open(o+'/coordi/necklace.txt','w',encoding='utf-8',newline='\n').write('# tools/necklace_export.py\n'+'\n'.join(rows)+'\n')
    open(o+'/fx/neck.txt','w',newline='\n').write('# w elem niveis pos chars yoff trace seqs | h/s elem nivel fx emin emax maxt\n'+'\n'.join(rules)+'\n')
    open(o+'/fx/neckfx.txt','w',encoding='utf-8',newline='\n').write('\n'.join(fl)+'\n')
print('regras',collections.Counter((r.split()[0],r.split()[1]) for r in rules)); print('particulas',len(need),'linhas fx',len(fl),'sprites',sum(v is not None for v in sheet.values()),'sem arte',sorted(miss))
