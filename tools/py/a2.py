from db import *
D,src,B,S0=load(); kn=strs('str_ItemName','baseString')
def base(i):
    k=T.get(i,(0,0,''))[2] or kn.get(i,''); k=re.sub(r'^\s*\(시즌\d\)|\[[^\]]*\]','',k)
    k=re.sub(r'\((?:엘리시스|리르|아르메|라스|라이언|로난|에이미|진|지크하트|마리|디오|제로|레이|루퍼스|린|아신|라임|에델|베이가스|우노|공용)[^)]*\)\s*$','',k).strip(); return k
if __name__=='__main__':
    C=collections.defaultdict(lambda:collections.defaultdict(list))
    for i,d in D.items():
        if src[i]=='necklace' or d['slot'] in('caixa','sistema','carta','titulo','pet'): continue
        w=base(i); w=re.sub(r'\+\d+$|\d+$|\(R\)|\(L\)','',w).strip().split(' ')[-1]; C[d['slot']][w].append(i)
    for s in C:
        print('##',s,sum(map(len,C[s].values())),' '.join('%s:%d'%(w,len(v)) for w,v in sorted(C[s].items(),key=lambda t:-len(t[1]))[:140]))
