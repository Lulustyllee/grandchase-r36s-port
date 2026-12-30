# ui_polish.py - acabamento de screens_rt.txt (rodar depois de ui_flow.py): fecha as frestas do 9-slice e reposiciona campos sobrepostos.
import sys
def gaps(L):
    out=[]; i=0
    while i<len(L):
        j=i
        while j<len(L) and L[j].startswith('I '): j+=1
        if j==i: out.append(L[i]); i+=1; continue
        P=[l.split() for l in L[i:j]]
        R=[[float(x) for x in p[2:10]] for p in P]
        for a,(p,r) in enumerate(zip(P,R)):
            for b in range(max(0,a-9),min(len(P),a+10)):
                if a==b or P[b][1]!=p[1]: continue
                q=R[b]
                g=q[4]-(r[4]+r[6])
                if 0<g<=3 and abs(q[5]-r[5])<.6 and abs(q[7]-r[7])<4: r[6]+=g
                g=q[5]-(r[5]+r[7])
                if 0<g<=3 and abs(q[4]-r[4])<.6 and abs(q[6]-r[6])<4: r[7]+=g
        for p,r in zip(P,R): out.append(' '.join(p[:2]+['%g'%x for x in r]+p[10:]))
        i=j
    return out
MOVE={('gacha','gacha_lista'):(520,160,178,22),('forja','forge_desc'):(470,562,320,72),('cartas_fusao','cartas_pagina'):(425,693,110,24),
      ('missoes','mis_nome*'):(None,None,170,None),('hero_dungeon','hero_info'):(None,None,640,None)}
DROP={('hero_recompensa','T label_hero_recompensa_0.tex'),('hero_recompensa','I heroshop_text00.tex 161 235 '),('hero_loja','I heroshop_text00.tex 2 167 278 38 657'),('hero_loja','I heroshop_text00.tex 248 79 127 27 732')}
ADD={'diaria':['D dq_btn 672 654 110 26']}
def main(p):
    L=open(p,encoding='utf-8').read().split('\n'); out=[]; s=''
    for l in L:
        t=l.split()
        if t and t[0]=='S':
            s=t[1]; out.append(l); out+=[a for a in ADD.get(s,[]) if a not in L]; continue
        if any(s==a and l.startswith(b) for a,b in DROP): continue
        if s=='vip' and t and t[0] in 'IP' and t[0]==l[0] and len(t)>8 and float(t[6 if t[0]=='I' else 2])>=750: continue
        if t and t[0]=='D':
            for (a,n),v in MOVE.items():
                if s==a and (t[1]==n or n.endswith('*') and t[1][:-1]==n[:-1] and t[1][-1].isdigit()):
                    t[2:6]=[t[2+k] if x is None else str(x) for k,x in enumerate(v)]; l=' '.join(t)
        if s=='chase' and (l.startswith('D chase_desc') or l.startswith('D chase_btn') or l.startswith('I mission_04.tex') and float(t[6])>=768 and float(t[7])>=650): continue
        if s=='chase' and l.startswith('T label_chase_7.tex'): t[6]='600'; l=' '.join(t)
        out.append(l)
    out=gaps(out); open(p,'w',encoding='utf-8',newline='\n').write('\n'.join(out)); print(p,len(L),'->',len(out))
for p in sys.argv[1:]: main(p)
