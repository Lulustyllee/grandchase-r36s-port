# gera game/stages/_mon/dunglv.txt: "gcid nivel nivel ..." = niveis dos monstros que nascem em cada dungeon (linhas spawn dos stage.txt)
import os,re,glob
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))+'/build/game/stages/'
out={}
for l in open(R+'dungeons.txt',encoding='utf-8'):
    p=l.split()
    if len(p)<5 or p[0]!='dungeon': continue
    m=re.search(r'gcid=(\d+)',l); g=int(m.group(1)) if m else int(p[1]); base=p[4][:-2]; s=out.setdefault(g,set())
    for n in range(100):
        f=R+base+'%02d/stage.txt'%n
        if os.path.exists(f):
            for q in open(f,encoding='utf-8',errors='replace'):
                if q.startswith('spawn '):
                    m=re.search(r' lv=(\d+)',q)
                    if m: s.add(int(m.group(1)))
with open(R+'_mon/dunglv.txt','w',newline='\n') as f:
    for g in sorted(out):
        if out[g]: f.write(' '.join(map(str,[g]+sorted(out[g])))+'\n')
print(len(out),[g for g in out if not out[g]]); print(open(R+'_mon/dunglv.txt').read()[:900])
