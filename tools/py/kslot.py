from a2 import *
KO={'엘리시스':0,'리르':1,'아르메':2,'라스':3,'라이언':4,'로난':5,'에이미':6,'진':7,'지크하트':8,'마리':9,'디오':10,'제로':11,'레이':12,'루퍼스':13,'린':14,'아신':15,'라임':16,'에델':17,'베이가스':18,'우노':19}
RX=[(r'제작서$','consumivel'),(r'(주문서|스크롤|\(10회\)|공구 세트|패키지|쿠폰|상자|박스|큐브)$','='),
 (r'(투구|헬멧|헬름)$','elmo'),(r'(상의|갑옷|복장|복장 ?세트)$','armadura'),(r'하의$','calca'),(r'장갑$','luva'),(r'(신발|부츠)$','bota'),(r'망토$','manto'),
 (r'(장식|발찌|반지|귀고리|귀걸이|목걸이|팔찌|(?<!소드)방패|실드|(?<!소드)쉴드|날개|날개 ?가방|윙|써클릿|서클릿|가면|마스크|뿔|리본|안경|선글라스|고글|안대|꼬리|사탕가방|슈즈나이프|토끼귀|여우귀|헤드셋|암즈|스카프)(\s*\([^)]*\))?$','acessorio')]
def ch_of(i):
    k=T.get(i,(0,0,''))[2]; m=re.search(r'[(/]\s*('+'|'.join(sorted(KO,key=len,reverse=True))+r')\s*\)?\s*$',k); return KO[m[1]] if m else (-1 if re.search(r'\(공용\)\s*$',k) else None)
W=collections.Counter()
def weapons(D,src):
    for i,d in D.items():
        if d['slot']=='arma':
            w=base(i).split(' ')[-1]
            if w: W[w]+=1
def kslot(i,d):
    b=re.sub(r'\+\d+$','',base(i)).strip()
    if not b: return None
    if b.endswith('매뉴얼북') and ch_of(i)==9 or b.endswith('큐브') and ch_of(i)==18: return 'arma'   # livro da Mari, cubo do Veigas
    for rx,s in RX:
        if re.search(rx,b): return None if s=='=' else s
    w=b.split(' ')[-1]
    if ch_of(i) not in(None,-1) and (W[w]>=10 or w in('무혈','스테프','롱스테프')): return 'arma'
    return None
if __name__=='__main__':
    D,src,B,S0=load(); weapons(D,src); C=collections.defaultdict(list); H=[]
    for i,d in D.items():
        if src[i]=='necklace' or d['slot'] in('caixa','carta','titulo','pet','sistema'): continue
        s=kslot(i,d)
        if s and s!=d['slot']: C[(src[i],d['slot'],s)].append(i)
        c=ch_of(i)
        if c is not None and c!=d['ch']: H.append((i,d['ch'],c,src[i],d['name']))
    for k,v in sorted(C.items()): print(k,len(v),[(i,D[i]['name']) for i in v[:3]])
    print('total',sum(map(len,C.values())),'char errado',len(H),H[:12])
    U=[(i,d['name'],base(i),d['slot']) for i,d in D.items() if src[i]!='necklace' and d['slot'] in('elmo','armadura','calca','luva','bota','manto','arma') and kslot(i,d) is None]
    print('sem regra',len(U)); [print('  ',u) for u in U if not u[2].startswith('룬')][:60]
    print([u for u in U if u[2].startswith('룬')][:6], collections.Counter((u[3],src[u[0]]) for u in U if u[2].startswith('룬')))
    S=[(i,d['name'],base(i)) for i,d in D.items() if d['slot'] in('sistema',) and kslot(i,d)]; print('sistema c/ regra',len(S),S[:20])
