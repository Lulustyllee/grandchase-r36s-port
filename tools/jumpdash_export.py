# acrescenta a moves/*.txt: jdashrun <quadro do Player:Run() na arrancada no ar> e jdashvx <px/s> (velocidade que o script impoe nela). Fonte: Char_Script.
# uso: python jumpdash_export.py <pasta moves> ; rodar depois de runloop_export.py
import re,glob,os,sys
run={}
for f in glob.glob('extracted/Char_Script/*'):
    if not os.path.isfile(f): continue
    s=re.sub(r'--[^\n]*','',open(f,'rb').read().decode('cp949','replace'))
    for b in re.split(r'(?=Player_Action\[)',s)[1:]:
        m=re.match(r'Player_Action\[(\w+)\]',b); k=re.search(r':Run\(\)',b)
        if m and k:
            fr=re.findall(r'iFrame\s*==\s*(\d+)',b[:k.start()])
            if fr: run.setdefault(m[1],int(fr[-1]))
for f in sorted(glob.glob(sys.argv[1]+'/*.txt')):
    if not re.fullmatch(r'\d+(_\d)?\.txt',os.path.basename(f)): continue
    t=open(f,encoding='utf-8',newline='').read(); t0=t; t=re.sub(r'(?m)^(jdashrun|jdashvx) .*\n','',t); add=''
    m=re.search(r'(?m)^role JUMP_DASH (\S+)',t)
    if m and m[1]!='-1':
        if m[1] in run: add+=f'jdashrun {run[m[1]]}   # {m[1]}\n'
        v=re.search(r'(?m)^ev '+m[1]+r' sf speed x ([\d.]+) \| - #',t)
        if v: add+=f'jdashvx {float(v[1])*17600:g}   # {m[1]}\n'
    t=t.rstrip('\n')+'\n'+add
    if t!=t0: open(f,'w',encoding='utf-8',newline='').write(t)
    if add: print(os.path.basename(f),add.strip().replace('\n',' '))
