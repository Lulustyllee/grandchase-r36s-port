#!/usr/bin/env python3
"""[itens] Gera <dados>/items/ajustes.txt: correcoes lidas por ultimo pela engine (itens3.h). Fontes: ItemTable.lua (nome coreano e personagem),
ItemAttributeTable.lua (attributes.txt), ItemDesc, os proprios items.txt/sysitems/setitems/coordi. Uso: python itens3_export.py ; depois itens3_modelos.py
Linhas: slot <id> <espaco> [#]  | char <id> <c|-1> | stat <id> atk def hp crit | attr <id> <tabela> <nsel> | fx <id> ATRIBUTO:valor[,..] | plus <id> <nivel>
        name <id> <nome> | same <id que fica na loja> <ids iguais..> | hide <id> | days <id> <dias> | revive <id> <vezes por fase> | box <id> <ids> | set <idx> <nome>"""
import os,sys,struct
HERE=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,os.path.join(HERE,'py'))
from k3 import *
PIECE=SN
A={}; AT={}
for l in open(G+'attributes/attributes.txt',encoding='utf-8'):
    m=re.match(r'attr (\d+) .*type=(\w+) list=(\S+)',l)
    if m: AT[int(m[1])]=m[2]; A[int(m[1])]=[(p.split(':')[0],float(p.split(':')[1])) for p in m[3].split(',')]
B4=('ATTACK','DEFENCE','VITALITY','CRITICAL_ATTACK')
def first(t):
    r={}
    for n,v in A.get(t,[]): r.setdefault(n,v)
    return [r.get(n,0) for n in B4]
L=[]; N=collections.Counter()
def put(k,*a): L.append(k+' '+' '.join(str(x) for x in a)); N[k]+=1
for i,d in sorted(D.items()):
    o=OLD[i]
    if d['slot']!=o[0]: put('slot',i,d['slot'])
    if d['ch']!=o[1]: put('char',i,d['ch'])
# --- atributos
EST=[]; att={}
def cb(i): return base(i)
for i,d in sorted(D.items()):
    if src[i]=='necklace': continue
    if d['slot'] not in PIECE+['acessorio']:
        if OLD[i][0] in SNA and d['atk']+d['df']+d['hp']+d['crit']: put('stat',i,0,0,0,0)
        continue
    t=T.get(i,(0,0))[1]; z=d['atk']+d['df']+d['hp']+d['crit']==0 and not d['attr']
    if d['attr']: continue
    if t in A:
        extra=any(n not in B4 for n,_ in A[t])
        if AT[t]=='FIXED' and extra:                      # propriedades fixas do arquivo: valem inteiras (antes so entravam 4 das 24)
            put('stat',i,0,0,0,0); put('attr',i,t,0); att[i]=(t,0)
        elif z:                                           # estava no espaco errado e o exportador zerou: mesma conta dos outros
            v=first(t); put('stat',i,*['%g'%x for x in v]); d['atk'],d['df'],d['hp'],d['crit']=v
for i,d in D.items():
    if src[i]=='items' and OLD[i][0]=='consumivel' and d['slot']=='arma' and d['atk']==0: put('stat',i,int(d['lv']*6),0,0,0); d['atk']=d['lv']*6; EST.append(i)   # livro/cubo sem tabela: mesma conta de items_export
ANK={}
for i,d in D.items():
    m=re.match(r'캐쉬 방어 .*발찌$',cb(i))
    if m and i not in KITS and src[i]=='cash_items': ANK.setdefault(d['ch'],[]).append(i)
for c,v in ANK.items():
    v.sort(); assert len(v)==10 and v[9]-v[0]==90,(c,v)
    for n,i in enumerate(v):
        put('stat',i,0,round(275*(1+0.06*n)),0,0); D[i]['df']=round(275*(1+0.06*n)); EST.append(i)      # [EST] 1800 VP; colar de 3500 VP = 535 (tornozeleira so da defesa)
        if n: put('plus',i,n); D[i]['plus']=n
for i,d in sorted(D.items()):
    b=cb(i)
    if d['slot']!='acessorio': continue
    if re.match(r'방어 .*발찌$',b): put('stat',i,0,46,0,0); d['df']=46; EST.append(i)                      # [EST] mesma proporcao, 300 VP
    if '깨진' in b and '발찌' in b: put('hide',i)
put('attr',515950,151051,4); att[515950]=(151051,4)                                                      # [EST] Anel de Ellia Negro = resto do conjunto
if D[515950]['atk'] or D[515950]['df'] or D[515950]['hp']: put('stat',515950,0,0,0,0)
put('stat',225040,4,0,9,0)                                                                            # [EST] sem tabela: so o valor basico de acessorio (5% do total do nivel, 30/70)
for i,n in ((506050,1),(506060,7)): put('fx',i,'EXP_BONUS:50'); put('days',i,n); put('name',i,D[i]['name'].split('(')[0]+'_(%d_dia%s)'%(n,'' if n<2 else 's'))
for i in (12710,19360,35030):
    if i in D: put('revive',i,1)
for i,(c,n) in KITS.items():
    put('hide',i); a=ANK.get(c)
    if a: put('box',i,','.join(map(str,[a[n]]+[8880]*(20 if n else 30))))
for i,d in D.items():
    if src[i] in('cash_items','cash_extra') and d['slot']=='material' and OLD[i][0]=='material': put('hide',i)   # cupons, guias e caixas sem conteudo: nao fazem nada aqui
    if '스크롤' in cb(i) and 'Teste_da' in d['name'] or i==627270: put('hide',i)
# --- repetidos na loja: mesmo nome, personagem, espaco, atributos, nivel e desenho do icone
TEX={}
def pix(i,l):
    f,u,v=l
    if f not in TEX:
        b=open(G+f,'rb').read(); w,h=struct.unpack('<HH',b[4:8]); TEX[f]=(w,b[12:])
    w,b=TEX[f]; u,v=int(float(u)),int(float(v)); return b''.join(b[((v+y)*w+u)*2:((v+y)*w+u+40)*2] for y in range(40))
def icon(i):
    p=D[i]['icon']
    if not p: return None
    f=p[0]
    if f in('cash_items','cash_extra','necklace'): f='coordi/'+{'cash_items':'cash_icons','cash_extra':'cash_extra','necklace':'necklace'}[f]+'.tex'
    return (f,p[1],p[2])
VP={}
for l in open(G+'items/prices_video.txt',encoding='utf-8'):
    m=re.match(r'(\d+) ([\d.]+) (\w+)',l)
    if m: VP[int(m[1])]=(float(m[2]),m[3])
GR=collections.defaultdict(list); hid={int(l.split()[1]) for l in L if l.startswith('hide')}
for i,d in D.items():
    if src[i] in('sysitems','craft','setitems','itens3') or i in hid or d.get('plus') or d['slot'] in('sistema',): continue
    if '+' in d['name'] and d.get('neck'): continue
    ic=icon(i)
    if not ic: continue
    t=T.get(i,(0,0))[1]
    GR[(d['name'],d['ch'],d['slot'],d['lv'],d['atk'],d['df'],d['hp'],d['crit'],d['attr'] or att.get(i,(0,))[0],d['nsel'],pix(i,ic))].append(i)
ng=0; ni=0; X=collections.Counter(); ex=[]
for k,v in GR.items():
    if len(v)<2: continue
    v.sort(key=lambda i:(i not in VP,i)); put('same',*v); ng+=1; ni+=len(v)-1; X[k[2]]+=len(v)-1; ex.append((len(v),k[0],k[1],v[0]))
# --- nomes de conjunto: o nome em portugues do arquivo era o de um item qualquer; usa a parte comum das pecas
bn=strs('str_ItemName'); PRE=re.compile(r'^\s*(\((Avito|Visual|Season 3|VP)\)|\[S3\])\s*',re.I); nset=0
for l in open(G+'sets/sets.txt',encoding='utf-8'):
    if not l.startswith('set '): continue
    k=dict(re.findall(r'(\w+)=(\S+)',l)); p=[int(x)*10 for x in k['parts'].split(',')]; a=[PRE.sub('',bn.get(i,'')).strip() for i in p]; a=[x for x in a if x]
    if len(a)<2: continue
    w=collections.Counter()
    for x in a:
        m=re.search(r'\b(d[aoe]s? .+)$',x) or re.match(r'\S+ (.+)$',x)
        if m: w[m[1]]+=1
    if not w: continue
    s,n=w.most_common(1)[0]
    if n<max(2,len(a)*0.4): continue
    nm=('Conjunto '+s).replace(' ','_')
    if nm!=(k.get('name_br') or ''): put('set',l.split()[1],nm); nset+=1
for i,dd,p in ((1522310,1,1000),(1522320,7,4000),(1522330,15,8000),(1522340,30,15000)): put('clube',i,dd,p,'Clube_GC_Premium_(%d_dia%s)'%(dd,'' if dd<2 else 's'))   # duracao: nome coreano do item; preco: loja do video
for l in L: assert l.isprintable(),l
# emblema do Clube na tela (particle7.kom, arte do proprio jogo)
sys.path.insert(0,os.path.join(HERE,'..','..','tools')); import depot; from PIL import Image
im=Image.open(depot.path('primium_gcclub_icon.dds')).convert('RGBA'); px=im.tobytes(); o=bytearray()
for j in range(0,len(px),4): r,g,b,a=px[j:j+4]; o+=struct.pack('<H',((r>>4)<<12)|((g>>4)<<8)|((b>>4)<<4)|(a>>4))
open(G+'ui2/clube_gc.tex','wb').write(b'GCT1'+struct.pack('<HHI',im.width,im.height,1)+bytes(o))
open(G+'items/ajustes.txt','w',encoding='utf-8',newline='\n').write('# gerado por itens3_export.py [itens]: lido por ultimo (itens3.h). Ver docs/exe_itens3.md\n'+'\n'.join(L)+'\n')
print(dict(N)); print('grupos repetidos',ng,'escondidos',ni,dict(X)); print(sorted(ex,reverse=True)[:12]); print('est',len(EST)); print([l for l in L if l.startswith('set ')][:14])
z=[(i,D[i]['name'],D[i]['ch'],src[i]) for i,d in D.items() if d['slot'] in SNA and src[i]!='necklace' and i not in att and not d['attr'] and d['atk']+d['df']+d['hp']+d['crit']==0 and T.get(i,(0,0))[1] not in A]
print('ainda zerados sem tabela',len(z),z[:50])
if '-v' in sys.argv:
    H=collections.defaultdict(list)
    for k,v in GR.items():
        for i in v: H[(k[0],k[1],k[2])].append((i,k[3:10],hash(k[10])%997,src[i]))
    r=[(k,v) for k,v in H.items() if len(v)>1]; print('mesmo nome+personagem+espaco',len(r),sum(len(v)-1 for _,v in r),collections.Counter(k[2] for k,_ in r))
    J=collections.defaultdict(list)
    for k,v in GR.items(): J[k[:10]]+=v
    r2=[(k,v) for k,v in J.items() if len(v)>1]; print('idem + mesmos atributos (icone difere)',len(r2),sum(len(v)-1 for _,v in r2))
    for k,v in r2[:25]: print(k[:3],k[3:],v[:8],[base(i) for i in v[:3]])
