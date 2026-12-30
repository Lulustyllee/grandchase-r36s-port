"""Pergaminhos de classe, 4a barra de MP e skill de 4 barras -> <game>/scrolls/{scrolls.txt,icons.tex}.
Fontes: InitJobMissionGuide.lua, InitSkillMission.lua, SkillScroolList.lua, InitMission.lua, str_ItemName@br, Texture/sbta. Precos [EST] (vinham do servidor).
Uso: python tools/scrolls_export.py [pasta do jogo]  (depois de missions_export e skills_export)"""
import os,re,sys
T=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,T); ROOT=os.path.dirname(T); os.chdir(ROOT)
import _br, icon_resolve as R, icons_fix as F
from PIL import Image
GAME=sys.argv[1] if len(sys.argv)>1 else 'build/game'; O=os.path.join(GAME,'scrolls'); os.makedirs(O,exist_ok=True)
rd=lambda f:open('extracted/script/'+f,'rb').read().decode('cp949','replace')
N=_br.br('.str_ItemName'); CN=['Elesis','Lire','Arme','Lass','Ryan','Ronan','Amy','Jin','Sieghart','Mari','Dio','Zero','Ley','Lupus','Rin','Azin','Holy','Edel','Veigas','Uno']
sk={}
for l in open(GAME+'/skills/skills.txt',encoding='utf-8'):
    m=re.match(r'skill (\d+) char=(\d+) job=(\d+) name=\S+ lv=(\d+).* slot=(\S+)',l)
    if m: sk[int(m[1])]=(int(m[2]),int(m[3]),int(m[4]),m[5],l.split('sid=')[-1].strip())
mp4={}   # personagem -> skills da 4a barra (uma por classe)
for k,v in sk.items():
    if 'MP4' in v[4] or k in (980,1021,1106,1110,1244,1587,1589,1706): mp4.setdefault(v[0],[]).append(k)
uni={}
for l in open(GAME+'/missions/missions.txt',encoding='utf-8'):
    m=re.match(r'unlock job (\d+) (\d+) lv=(\d+) start=(\d+)',l)
    if m: uni[int(m[4])]=(int(m[1]),int(m[2]),int(m[3]))
raw=rd('InitMission.lua'); mids=set(map(int,re.findall(r'\n\t\tID = (\d+)',raw)))
rows=[];cells=[];seen={};mis=[]
def add(i,name,kind,cur,ch,job,lv,price,sell,**kw):
    r=R.find(i) or R.find(kw.get('alt',0)); c=F.cell(r[0]) if r else None
    if c is None: print('sem icone',i,name); return
    if r[0] not in seen: seen[r[0]]=len(cells); cells.append(c)
    n=seen[r[0]]; x=' '.join('%s=%s'%(k,v) for k,v in kw.items() if k!='alt')
    rows.append('scroll %d %s kind=%s cur=%s char=%d job=%d lv=%d price=%d sell=%d u=%d v=%d %s'%(i,re.sub(r'\s+','_',name.strip()),kind,cur,ch,job,lv,price,sell,n%25*40,n//25*40,x))
vp=lambda s:s.replace('[CASH]','[VP]')
G=re.findall(r'^\s*\{\s*\w+,\s*\d+,\s*(\d+),\s*\w+,\s*(\d+),',rd('InitJobMissionGuide.lua'),re.M)
for cash,gp in G:
    c,j,lv=uni[int(gp)]
    add(int(gp),N[gp],'mission','gp',c,j,lv,(0,10000,30000,60000)[j],1,mis=gp)
    add(int(cash),vp(N[cash]),'class','vp',c,j,lv,2000,1,alt=int(gp))
s=re.sub(r'(?m)^\s*--(?!-?\[\[|\]\]).*$','',rd('InitSkillMission.lua'))
SM=[(int(a)//100,int(b),c) for a,b,c in re.findall(r'\{\s*(\d+),\s*(\d+)\s*,\s*(GP|CASH)',s)]
SC={}
for a,b in re.findall(r'\{\s*(\d+),\s*(\d+)\s*\}',rd('SkillScroolList.lua')): SC.setdefault(int(b),[]).append(int(a))
def reward(i):
    b=raw[raw.index('\n\t\tID = %d,'%i):]; m=re.search(r'RewardItem = \{\{(\d+)',b[:1500]); return int(m[1]) if m else 0
done=set()
for sid,(c,j,lv,slot,_) in sorted(sk.items(),key=lambda q:(q[1][:3],q[0])):
    ism=sid in mp4.get(c,[]) and j==0
    if not ism and slot!='sp4': continue
    g=[a for a,b,k in SM if b==sid and k=='GP' and a in mids]; v=[a for a,b,k in SM if b==sid and k=='CASH' and a in mids]; it=SC.get(sid,[])
    learn=','.join(map(str,sorted(mp4[c]))) if ism else str(sid)
    who='('+CN[c]+')'
    if not ism and g:
        q=re.search(r'\(.*\)',N.get(str(g[0]),'')); who=q[0] if q else who
    if g and it:   # missao por GP: entrega o pergaminho da skill
        i=g[0]; nm=('Abrir Habilidade Oculta ' if ism else 'O Último Poder ')+who; rw=next((r for r in map(reward,g) if r in it),it[0])
        add(i,nm+' [GP]','mission','gp',c,j,lv,15000 if ism else 20000,1,mis=i,alt=rw,learn=learn)
        mis.append('mission %d name=%s char=%d lv=%d goal=level:10:%d mode=-1 tname=monsters promo=-1 job=-1 newchar=-1 reward_exp=0 reward_gp=0 items=%d:1 next=- chained=0 excl=-'%(i,re.sub(r'\s+','_',nm+' [GP]'),c,lv,260 if ism else 800,rw))
        if v and v[0] not in done: done.add(v[0]); add(v[0],nm+' [VP]','skill','vp',c,j,lv,1000 if ism else 1500,1,alt=rw,learn=learn)
        add(rw,N.get(str(rw),nm),'skill','gp',c,j,lv,2000,0,alt=i,learn=learn)
    elif it: add(it[0],N.get(str(it[0]),'Pergaminho da Habilidade Suprema'),'skill','vp',c,j,lv,3000,1,learn=learn)
    else:
        w=[a for a,b,_ in SM if b==sid]
        if w: add(w[0],N.get(str(w[0]),'Pergaminho da Habilidade Suprema'),'skill','vp',c,j,lv,3000,1,learn=learn)
        else: print('sem pergaminho',sid,sk[sid])
im=Image.new('RGBA',(1000,40*((len(cells)+24)//25)))
for n,c in enumerate(cells): im.paste(c.resize((40,40)) if c.size!=(40,40) else c,(n%25*40,n//25*40))
F.write_tex(im,os.path.join(O,'icons.tex'))
open(os.path.join(O,'scrolls.txt'),'w',encoding='utf-8',newline='\n').write('# gerado por tools/scrolls_export.py. kind: mission (inicia missao) | class (libera a classe) | skill (aprende). sell=0: so por recompensa. precos [EST]\n'+'\n'.join(rows+mis)+'\n')
import collections
print(len(rows),'pergaminhos',len(mis),'missoes',len(cells),'icones',collections.Counter(re.search(r'kind=(\S+) cur=(\S+)',r).group(0) for r in rows)); print('classes sem sp4:',[k for k in {(v[0],v[1]) for v in sk.values()} if not any(' char=%d job=%d '%k in r and 'learn=' in r for r in rows)])
