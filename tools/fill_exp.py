# preenche exp=0 do game/stages/dungeons.txt [EST]; valores reais (Dungeon_ExpGp.lua) nao mudam. Os [EST] seguem as vizinhas do mesmo nivel.
import re,os
P=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))+'/build/game/stages/dungeons.txt'
V={78:(200000,1.4),79:(210000,1.4),80:(230000,1.4),64:(260000,1.4),73:(280000,1.4),74:(300000,1.4),81:(330000,1.4)}
for a,b,v in ((84,90,130),(85,91,260),(86,92,430),(87,93,600),(88,94,850),(89,95,1190)): V[a]=V[b]=(v,1.3)
for g,v in {67:230000,68:300000,69:300000,70:300000,71:300000,75:300000,76:400000,82:330000,102:400000,106:400000}.items(): V[g]=(v,1.4)
out=[]; n=0
for l in open(P,encoding='utf-8',newline=''):
    m=re.search(r'gcid=(\d+) exp=0(?=\s)',l)
    if m and int(m.group(1)) in V:
        v,k=V[int(m.group(1))]; l=l.replace(' exp=0',' exp=%d'%v,1); n+=1; print(m.group(1),v)
        if 'exp_hard=0' in l: l=re.sub(r'exp_hard=0\b','exp_hard=%d'%int(v*k),l)
        elif 'exp_hard=' in l: pass
        else: e=l[len(l.rstrip('\r\n')):]; l=l.rstrip('\r\n')+' exp_hard=%d'%int(v*k)+e
    out.append(l)
open(P,'w',encoding='utf-8',newline='').write(''.join(out)); print(n)
