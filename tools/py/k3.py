from kslot import *
import struct
SNA=['elmo','armadura','calca','luva','bota','manto','arma','acessorio']
D,src,B,S0=load(); weapons(D,src)
if os.path.exists(G+'itens3/items.txt'):   # pecas novas (itens3_pecas.py)
    for l in open(G+'itens3/items.txt',encoding='utf-8'):
        t=l.split()
        if t and t[0]=='item':
            k=kv(l); i=int(t[1]); src[i]='itens3'; D[i]=dict(id=i,name=t[2],slot=k['slot'],ch=-1 if k['char']=='-' else int(k['char']),lv=float(k['lv']),atk=float(k['atk']),df=float(k['def']),hp=float(k['hp']),crit=float(k['crit']),price=float(k['price']),icon=('itens3/'+k['icon'],k['u'],k['v']),tag=None,attr=0,nsel=0)
OLD={i:(d['slot'],d['ch']) for i,d in D.items()}
KITS={}   # pacotes "tornozeleira + gemas" -> (id do personagem, nivel)
for i,d in D.items():
    if src[i]=='necklace' or d['slot'] in('caixa','carta','titulo','pet'): continue
    b=base(i); s=kslot(i,d)
    if '룬-' in b or re.search(r'제작서 ?:|제작서:',b): s='sistema'                      # runas e receitas nao se vestem
    elif re.search(r'(스크롤|주문서)$|환원 카드|공구 세트|^강화석$',re.sub(r'\(.*?\)','',b).strip()) and d['slot'] in SNA: s='sistema'
    elif '발찌' in b+d['name'] and '패키지' in b or '인첸트' in b and '패키지' in b and src[i]=='cash_items': s='sistema'; m=re.search(r'Plus(\d)',b); KITS[i]=(d['ch'],int(m[1]) if m else 0)
    if s and not(s=='consumivel' and d['slot'] in('sistema','material')): d['slot']=s
for i in (1561980,1563540): D[i]['ch']=-1   # "(공용)" na ItemTable
E=collections.defaultdict(list)
for l in open(G+'equip/equip.txt',encoding='utf-8'):
    if l.startswith('# [itens]'): break   # o que itens3_modelos.py acrescentou
    t=l.split()
    if t and t[0]=='equip': E[int(t[1])].append((t[2],int(t[3]),'equip/'+t[4]))
for i,d in D.items():
    p=d.get('part')
    if p and p!='-': E[i].append((str(d['ch']),int(p.split(':')[0]),'coordi/'+p.split(':')[1]))
SN=["elmo","armadura","calca","luva","bota","manto","arma"]
idx={m[1].lower() for m in re.finditer(r'\| ((?:live)?abta\d+(?:_\d+)?\.p3m)',open(R+'build/kom_index.txt',encoding='utf-8',errors='replace').read())}
live=collections.defaultdict(list)
for f in idx:
    m=re.match(r'liveabta(\d+)_',f)
    if m: live[int(m[1])].append(f)
def hdr(f): return struct.unpack('<I',open(G+f,'rb').read(16)[12:])[0]
if __name__=='__main__':
    C=collections.Counter(); X=collections.Counter(); ex={}
    for i,d in D.items():
        if d['slot'] not in SN+['acessorio'] or src[i]=='necklace': continue
        ks=set(hdr(f) for _,_,f in E.get(i,[]))
        has='prt' if ks else 'modelo no depot' if 'abta%d.p3m'%(i//10) in idx or live[i//10] else 'sem modelo'
        C[(src[i],'arma' if d['slot']=='arma' else 'acess' if d['slot']=='acessorio' else 'roupa',has)]+=1
        for k in ks:
            w=SN.index(d['slot']) if d['slot'] in SN else 261
            if k!=w: X[(d['slot'],k)]+=1; ex.setdefault((d['slot'],k),(i,d['name'],d['ch'],E[i][0][2]))
    for k,v in sorted(C.items()): print(k,v)
    print('cabecalho prt diferente'); 
    for k,v in X.most_common(): print(k,v,ex[k])
