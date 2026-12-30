"""Regera so as animacoes de especiais em varias etapas cujas etapas tinham numero de ossos diferente (Rin, Ryan 3a classe): escreve player_spN.bin em converted/ e build/game."""
import os,sys,re,struct,tempfile
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import chars_export as X, combat_export as CB, convert as C
from dmgobj_export import n2i
X.idx_init(); T0=tempfile.mkdtemp()
for d in sys.argv[1:]:
    c,_,j=d.partition('_'); c=int(c); j=int(j or 0); X.CHAIN.clear(); X.script_funcs(c); T=X.load_template(c,j); ids=CB.motion_ids(T,n2i,c,j)
    ch=open(os.path.join(X.ROOT,'build','game','chars',d,'char.txt'),encoding='utf-8').read()
    ref=open(os.path.join(X.ROOT,'build','game','chars',d,'player.bin'),'rb').read(16); nb0=struct.unpack_from('<I',ref,12)[0]
    pt=os.path.join(X.ROOT,'converted','chars',d)
    for k in ('sp1','sp2','sp3','sp4'):
        i=ids.get(k,-1); m=re.search(r'^anim %s (\S+)'%k,ch,re.M)
        if i is None or i<0 or not m or i not in X.CHAIN: continue
        b=X.motion_bytes(i); nf,nb,fr=X.frm_split(b); fp=os.path.join(T0,'a.frm'); open(fp,'wb').write(b)
        old=open(os.path.join(pt,m[1]),'rb').read(); onf,onb=struct.unpack_from('<II',old,4)
        # esqueleto do personagem: bind (posicoes) de player.bin
        pb=open(os.path.join(X.ROOT,'build','game','chars',d,'player.bin'),'rb').read(); nv,ni=struct.unpack_from('<II',pb,4); o=16+nv*22+ni*2
        par=[];pos=[]
        for q in range(nb0): z=struct.unpack_from('<h3f',pb,o+14*q); par.append(z[0]); pos.append(z[1:])
        off=[tuple(pos[q][a]-(pos[par[q]][a] if par[q]>=0 else 0) for a in range(3)) for q in range(nb0)]
        nf2,nbf,F=C.parse_frm(fp); idm=((1,0,0),(0,1,0),(0,0,1)); F=[(a,b_,(R[:nb0]+[idm]*(nb0-len(R)))) for a,b_,R in F]
        def write():
            out=b'GCA2'+struct.pack('<IIf',nf2,nb0,C.FPS)
            for f in F:
                W=C.pose_world(par,off,f)
                for q in range(nb0): r,t=W[q]; out+=struct.pack('<12f',*r[0],t[0],*r[1],t[1],*r[2],t[2])
            return out+b'RMX1'+struct.pack('<%df'%nf2,*[f[0] for f in F])
        new=write(); n=min(onf,nf2)*0+min(30,onf); A=struct.unpack_from('<%df'%(12*onb*n),old,16); B=struct.unpack_from('<%df'%(12*onb*n),new,16) if onb==nb0 else (9,)*len(A)
        er=max(abs(p-q) for p,q in zip(A,B)); print(d,k,m[1],'antes',onf,'agora',nf2,'ossos',onb,nb0,'dif max',round(er,4))
        if er<0.02:
            for r in ('converted','build/game'): open(os.path.join(X.ROOT,r,'chars',d,m[1]),'wb').write(new)
