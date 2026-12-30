# acrescenta a moves/*.txt: runloop/walkloop <quadros do ciclo> (detectado no .frm) e dashrun <quadro do Player:Run()> (Char_Script)
import re,glob,os,struct,numpy as np
run={}
for f in glob.glob('extracted/Char_Script/*'):
    if not os.path.isfile(f): continue
    s=re.sub(r'--[^\n]*','',open(f,'rb').read().decode('cp949','replace'))
    for b in re.split(r'(?=Player_Action\[)',s)[1:]:
        m=re.match(r'Player_Action\[(\w+)\]',b); k=re.search(r':Run\(\)',b)
        if m and k:
            fr=re.findall(r'iFrame\s*==\s*(\d+)',b[:k.start()])
            if fr: run.setdefault(m[1],int(fr[-1]))
def cyc(p):
    a=open(p,'rb').read(); n,nb=struct.unpack_from('<II',a,4); M=np.frombuffer(a,'<f4',n*nb*12,16).reshape(n,-1)
    st=np.median([np.sqrt(((M[i]-M[i+1])**2).mean()) for i in range(n-1)]) or 1
    d=[(np.sqrt(((M[0]-M[k])**2).mean())/st,k) for k in range(16,n)]
    b=min(d) if d else (9,0); return (b[1] if b[0]<1.0 else 0),n
for g in ('converted/','build/game/'):
    for f in sorted(glob.glob(g+'moves/*.txt')):
        t=open(f,encoding='utf-8',newline='').read(); t=re.sub(r'(?m)^(runloop|walkloop|dashrun) .*\n','',t); add=''
        for r,k in (('RUN','runloop'),('WALK','walkloop')):
            m=re.search(r'(?m)^role '+r+r' (\S+).*?anim=(\S+)',t); p=m and 'build/game/'+m[2]
            if p and os.path.exists(p) and os.path.isfile(p):
                c,n=cyc(p)
                if c: add+=f'{k} {c}   # de {n}\n'
        m=re.search(r'(?m)^role DASH (\S+)',t)
        if m and m[1] in run: add+=f'dashrun {run[m[1]]}   # {m[1]}\n'
        open(f,'w',encoding='utf-8',newline='').write(t.rstrip('\n')+'\n'+add)
        if g[0]=='b': print(os.path.basename(f),add.replace('\n',' '))
