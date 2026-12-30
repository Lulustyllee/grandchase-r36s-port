#!/usr/bin/env python3
"""Musica de cada estagio, lida dos gatilhos TG_EACTION_SOUND_ONOFF dos .stg originais.
Grava 'bgm <onda> <chave>' em converted/stages/*/stage.txt (e build/game) e as faixas em sound.txt."""
import os,subprocess,re,glob,shutil,sys,collections
R=os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')); os.chdir(R)
MUS={f.lower():f for f in os.listdir('game_data/Music') if f.lower().endswith('.mp3')}
SKIP={'track3.mp3','track4.mp3'}   # vitoria / derrota: a engine toca nas telas proprias
rd=lambda p: open(p,'rb').read().decode('cp949','replace').replace('\r\n','\n')
key=lambda f:'m_'+re.sub(r'[^a-z0-9]+','_',os.path.splitext(f)[0].lower())
stgs={os.path.basename(p).lower():p for p in glob.glob('extracted/fan_map/*.stg')}
cache={}; used={}; miss=collections.Counter()
def musics(stg,n):
    p=stgs.get(stg.lower())
    if not p: return None
    t=cache.setdefault(p,rd(p)); i=t.find('\tstage%d ='%n)
    if i<0: return None
    j=t.find('\tstage%d ='%(n+1),i+1); sect=t[i:j if j>0 else len(t)]
    heads=list(re.finditer(r'\bTrigger\d+\s*=\s*\{?\s*\n\s*\{?\s*TriggerName\s*=\s*"([^"]*)"',sect)); tr=[]
    for k,m in enumerate(heads):
        c=sect[m.start():heads[k+1].start() if k+1<len(heads) else len(sect)]
        c=re.sub(r'--[^\n]*','',c); act=re.search(r'\bActive\s*=\s*(\d+)',c); on=[];mu=[]
        for f in re.finditer(r'FuctionName\s*=\s*"(\w+)"(.*?)\n\s*\},',c,re.S):
            b=f.group(2); o=re.search(r'\bOn\s*=\s*(-?[\d.]+)',b); o=float(o.group(1)) if o else 1.0
            if f.group(1)=='TGTriggerOnOff' and o==1:
                q=re.search(r'TriggerName\s*=\s*"([^"]*)"',b)
                if q: on.append(q.group(1))
            q=re.search(r'FileName\s*=\s*"([^"]+\.mp3)"',b,re.I)
            if q and o==1: mu.append(q.group(1))
        tr.append((m.group(1),int(act.group(1)) if act else 0,on,mu,bool(re.search('죽었음|제거된다|HP가',c))))
    by={a[0]:a for a in tr}; w={a[0]:0 for a in tr if a[1]}; q=list(w)
    while q:
        a=q.pop(0)
        for x in by[a][2]:
            if x in by and x not in w: w[x]=w[a]+1; q.append(x)
    # profundidade 'dura': so conta gatilho que espera monstro morrer; fala/temporizador = ainda e o comeco da sala
    hd={a[0]:int(a[4] and not a[1]) for a in tr if a[1]}; q=list(hd)
    while q:
        a=q.pop(0)
        for x in by[a][2]:
            if x in by and x not in hd: hd[x]=hd[a]+int(by[x][4]); q.append(x)
    out={}
    for a in sorted(tr,key=lambda a:w.get(a[0],999)):
        for f in a[3]:
            f=f.strip(); 
            if f.lower() in SKIP: continue
            if f.lower() not in MUS: miss[f]+=1; continue
            wv=w.get(a[0],max(w.values(),default=0)+1)
            if hd.get(a[0],9)==0: out[0]=MUS[f.lower()]
            else: out.setdefault(wv,MUS[f.lower()])
    return out
def conv(a,b):   # o mixer toca a 44,1 kHz: reamostra as poucas faixas fora disso
    r=subprocess.run(['ffprobe','-v','error','-select_streams','a','-show_entries','stream=sample_rate','-of','csv=p=0',a],capture_output=True,text=True).stdout.strip().strip(',')
    if r in ('44100',''): shutil.copyfile(a,b)
    else: print('reamostra',a,r); subprocess.run(['ffmpeg','-v','error','-y','-i',a,'-vn','-ar','44100','-b:a','160k',b],check=True)
dirs=sorted(d for d in glob.glob('converted/stages/*/stage.txt') if '_mon' not in d); n=0; none=[]; last={}; rows=[]
for p in dirs:
    nm=os.path.basename(os.path.dirname(p)); pre=nm.rsplit('_',1)[0]; s=open(p,encoding='utf-8').read(); h=re.search(r'\(([^()]*\.stg) stage (\d+)\)',s.split('\n',1)[0])
    mu=musics(h.group(1),int(h.group(2))) if h else None
    if mu is None: none.append(nm+'(sem stg)'); mu={}
    mu=dict(sorted(mu.items())); waves=sorted({int(x) for x in re.findall(r'^spawn .*?wave=(\d+)',s,re.M)})
    top=max(waves,default=0); late=[f for k,f in mu.items() if k>top]
    mu={k:f for k,f in mu.items() if k<=top}
    if len(late)>1 and nm.startswith('landofjudgment'):   # fases da luta: troca pela vida do chefe [INF]
        for k,f in enumerate(late): mu[1000+round(100*(1-(k+1)/(len(late)+1)))]=f
    elif late: mu[999]=late[0]   # depois de limpar a sala
    if mu and min(mu)>0 and pre not in last: mu={0:list(mu.values())[0],**mu}
    if 0 not in mu and pre in last: mu={0:last[pre],**mu}
    if mu: last[pre]=list(mu.values())[-1]
    else: none.append(nm)
    lines=[f'bgm {k} {key(f)}' for k,f in sorted(mu.items())]
    for f in mu.values(): used[key(f)]=f
    rows.append((nm,waves,mu)); n+=bool(mu)
    for q in (p,p.replace('converted','build/game',1)):
        if not os.path.exists(q): continue
        t=open(q,encoding='utf-8').read(); t='\n'.join(l for l in t.rstrip('\n').split('\n') if not l.startswith('bgm '))+'\n'+''.join(l+'\n' for l in lines); open(q,'w',encoding='utf-8',newline='\n').write(t)
# faixas dos menus e continentes conferidas em music.stg (linhas comentadas ignoradas)
ms=re.sub(r'--[^\n]*','',rd('extracted/script/music.stg')); med={int(a):b for a,b in re.findall(r'media(\d+)\s*=\s*\{\s*file\s*=\s*"([^"]+)"',ms)}
fix={'title':19,'world':26,'menu':26,'square':27,'main_theme':0,'bermesiah':45,'elia':46,'xenia':47,'silverland':48,'atum':49,'achaemedia':50,'frost':56,'trivia':64,'coordishop':51,'game_start':14}
for i in (56,64,28,31): print('media',i,med.get(i))
for k,i in fix.items():
    f=MUS.get(med.get(i,'').lower())
    if f: used[k]=f
for base in ('converted/sound','build/game/sound'):
    if not os.path.exists(base+'/sound.txt'): continue
    os.makedirs(base+'/bgm',exist_ok=True)
    for f in set(used.values()):
        if not os.path.exists(f'{base}/bgm/{f}'): conv('game_data/Music/'+f,f'{base}/bgm/{f}')
    L=[l for l in open(base+'/sound.txt',encoding='utf-8').read().split('\n') if l and not l.startswith('bgm m_') and not (l.startswith('bgm ') and l.split()[1] in used)]
    open(base+'/sound.txt','w',encoding='utf-8',newline='\n').write('\n'.join(L+[f'bgm {k} bgm/{f}' for k,f in sorted(used.items())])+'\n')
print('estagios com musica',n,'de',len(dirs),'faixas',len(set(used.values())),'sem:',none[:30],'arquivos inexistentes:',dict(miss))
for r in rows:
    if '-v' in sys.argv: print(*r)
