#!/usr/bin/env python3
"""[itens] Modelos que faltavam: o jogo troca o id pelo canonico de sameimageindex.lua (ItemTable -> abta<canonico>.p3m) e o exportador ignorava isso.
Saida: <dados>/equip/<chave>.prt e linhas novas em equip/equip.txt (depois da marca "# [itens]"); arruma o tipo de peca (offset 12 do GCP1) de todos
os .prt de equip/ e coordi/ para o espaco certo do item (0 elmo .. 6 arma, 261 = adorno que soma). Rodar depois de itens3_export.py ficar pronto."""
import os,sys,io,struct,re
HERE=os.path.dirname(os.path.abspath(__file__)); os.environ['GC_SCRATCH']=os.path.join(HERE,'../build/tmp_itens3'); os.makedirs(os.path.join(HERE,'../build/tmp_itens3'),exist_ok=True)
sys.path[:0]=[os.path.join(HERE,'py'),os.path.join(HERE,'..','..','tools')]
import chars_export as X, convert as C, coordi_export as CO
from PIL import Image
from m1 import *
# itens da Loja de Moedas Epicas (agente telas), ja com o espaco certo: as Asas do Harkyon somam, nao ocupam o manto
for l in open(G+'epic/items.txt',encoding='utf-8'):
    t=l.split()
    if t and t[0]=='item' and int(t[1]) not in D:
        k=dict(x.split('=',1) for x in t[3:] if '=' in x); D[int(t[1])]=dict(name=t[2],slot=k['slot'],ch=-1 if k['char']=='-' else int(k['char'])); src[int(t[1])]='epic'
def sg(ix,n):
    try: return ix.get(n)
    except Exception: return None
def main():
    X.idx_init(); out=G+'equip/'; L=[]; done={}; bad=collections.Counter(); new=0; size=0; cnt=collections.Counter(); badex={}
    for i,d in sorted(D.items()):
        if d['slot'] not in SN+['acessorio'] or src[i]=='necklace' or E.get(i): continue
        k=canon(i)
        if k is None: continue
        w=SN.index(d['slot']) if d['slot'] in SN else 261
        if own.get(k):
            for _,_,f in own[k]:
                L.append('equip %d %s %d %s'%(i,'-' if d['ch']<0 else d['ch'],w,f[6:] if f.startswith('equip/') else '../'+f))
            cnt[(src[i],d['slot'])]+=1; continue
        if (k,w) not in done:
            P=[]; nm='abta%d'%k if 'abta%d.p3m'%k in idx else 'abta%03d'%k
            try:
                b,t=sg(X.MODEL,nm+'.p3m'),sg(X.TEXI,nm+'.dds')
                if b and not t: t=sg(X.TEXI,'abta%d.dds'%(i//10))
                if b and t:
                    fp=os.path.join(X.SCR,'m.p3m'); open(fp,'wb').write(b); m=C.parse_p3m(fp); im=Image.open(io.BytesIO(t)); im.load()
                    if m['nrec']!=m['nn']-1 or max(v[5] for v in m['V'])>=32 or min(v[5] for v in m['V'])<0: raise ValueError('esqueleto diferente')
                    P.append(('%d.prt'%k,m,im))
                elif b: bad['sem textura']+=1
                else:
                    for fn in sorted(live.get(k,[])):
                        bone=int(fn[:-4].split('_')[1]); b=sg(X.MODEL,fn); t=sg(X.TEXI,fn[:-4]+'.dds') or sg(X.TEXI,nm+'.dds')
                        if not b or not t: bad['live sem textura']+=1; continue
                        fp=os.path.join(X.SCR,'l.p3m'); open(fp,'wb').write(b); m=dict(X._PP(fp)); par,off=C.skeleton(m); n=len(par); I=((1.0,0,0),(0,1.0,0),(0,0,1.0)); W=C.pose_world(par,off,(0,0.0,[I]*n)); V=[]
                        for x,y,z,u,v,bn in m['V']:
                            A,TT=W[bn]; V.append(tuple(sum(A[r][q]*(x,y,z)[q] for q in range(3))+TT[r] for r in range(3))+(u,v,bone))
                        m['V']=V; im=Image.open(io.BytesIO(t)); im.load(); P.append(('%d_%d.prt'%(k,bone),m,im))
            except Exception as e: bad[str(e)[:40]]+=1; badex.setdefault(str(e)[:40],[]).append(k)
            R_=[]
            for f,m,im in P:
                if w==261: f='a'+f     # adorno: nome proprio, para nao brigar com a mesma malha usada como peca do corpo
                CO.write_prt(out+f,m,im,w); new+=1; size+=os.path.getsize(out+f); R_.append(f)
            done[(k,w)]=R_
        for f in done[(k,w)]: L.append('equip %d %s %d %s'%(i,'-' if d['ch']<0 else d['ch'],w,f))
        if done[(k,w)]: cnt[(src[i],d['slot'])]+=1
    base=[l.rstrip('\n') for l in open(out+'equip.txt',encoding='utf-8')]
    if '# [itens]' in base: base=base[:base.index('# [itens]')]
    open(out+'equip.txt','w',encoding='utf-8',newline='\n').write('\n'.join(base+['# [itens]']+L)+'\n')
    print('itens com modelo novo',sum(cnt.values()),dict(cnt)); print('arquivos novos',new,'MB %.1f'%(size/1e6)); print('falhas',bad,badex)
    fx=collections.Counter(); seen=set()
    for i,ps in E.items():
        d=D.get(i)
        if not d or d['slot'] not in SN+['acessorio'] or src[i]=='necklace': continue
        w=SN.index(d['slot']) if d['slot'] in SN else 261
        for _,_,f in ps:
            if f in seen: continue
            seen.add(f)
            with open(G+f,'r+b') as h:
                h.seek(12); o=struct.unpack('<I',h.read(4))[0]
                if o!=w: h.seek(12); h.write(struct.pack('<I',w)); fx[(d['slot'],o)]+=1
    print('tipo de peca corrigido',sum(fx.values()),dict(fx))
if __name__=='__main__': main()
