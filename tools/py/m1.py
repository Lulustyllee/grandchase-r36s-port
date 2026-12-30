from k3 import *
S={}
for m in re.finditer(r'\{\s*(\d+)\s*,\s*(\d+)\s*\}',open(R+'extracted/script/sameimageindex.lua','rb').read().decode('cp949','replace')): S[int(m[1])]=int(m[2])
SB=collections.defaultdict(list)
for a_,b_ in S.items(): SB[a_].append(b_); SB[b_].append(a_)
def canon(i):   # id proprio; senao, ate 3 saltos em sameimageindex (como icon_resolve.find)
    seen={i}; fr=[i]
    for _ in range(4):
        for x in fr:
            for k in (x//10,x):
                if 'abta%d.p3m'%k in idx or 'abta%03d.p3m'%k in idx or live.get(k): return k
        nx=[y for x in fr for y in SB.get(x,[]) if y not in seen]; seen|=set(nx); fr=nx
own=collections.defaultdict(list)   # chave -> prt ja exportado
for i,ps in E.items():
    if D.get(i): own[i//10]=own[i//10] or ps
if __name__=='__main__':
    C=collections.Counter(); K=set(); n=0
    for i,d in D.items():
        if d['slot'] not in SN+['acessorio'] or src[i]=='necklace' or E.get(i): continue
        k=canon(i); g='arma' if d['slot']=='arma' else 'acess' if d['slot']=='acessorio' else 'roupa'
        C[(src[i],g,'nada' if k is None else 'reuso' if own.get(k) else 'novo')]+=1
        if k and not own.get(k): K.add(k)
    for q in sorted(C.items()): print(*q)
    print('chaves novas',len(K)); f=collections.defaultdict(set)
    for i,ps in E.items():
        if i in D and D[i]['slot'] in SN+['acessorio']:
            for p in ps: f[p[2]].add(D[i]['slot'])
    x={a:b for a,b in f.items() if len(b)>1}; print('prt com slots em conflito',len(x),list(x.items())[:8])
