# TGObjectGenerater Type=2 (JumpZone) das dungeon_*.stg e portas internas (TGGateObjectGennerater Type=1, pares pela mesma Direction) -> linhas "warp <x1> <y1> <x2> <y2>" e "jumpzone <x> <y> <vel px/s>" nos stage.txt
import re,glob,os
SRC={os.path.basename(f).lower():f for f in glob.glob('extracted/fan_map/dungeon_*.stg')}; cache={}
def blocks(n):
    if n not in cache:
        s=open(SRC[n],'rb').read().decode('cp949','replace'); p=[(m.start(),int(m[1])) for m in re.finditer(r'(?m)^\s*stage(\d+)\s*=',s,re.I)]
        cache[n]={k:s[a:(p[i+1][0] if i+1<len(p) else len(s))] for i,(a,k) in enumerate(p)}
    return cache[n]
tot=0
for root in('converted/stages','build/game/stages'):
    for f in glob.glob(root+'/*/stage.txt'):
        t=open(f,encoding='utf-8',newline='').read(); m=re.search(r'\((dungeon_.*?\.stg) stage (\d+)\)',t)
        t=re.sub(r'(?m)^(?:jumpzone|warp) .*\n','',t); z=set(); d={}
        if m and m[1].lower() in SRC:
            b=blocks(m[1].lower()).get(int(m[2]),'')
            for q in re.finditer(r'"TGObjectGenerater",(.*?)\n\s*\}',b,re.S):
                g=lambda k:(re.search(r'\b'+k+r'\s*=\s*(-?[\d.]+)',q[1]) or [0,None])[1]
                if g('Type')=='2' and g('Generate')=='1' and g('Property'): z.add((round(float(g('EntranceX'))*.8,1),round(float(g('EntranceY'))*.8,1),round(float(g('Property'))*17600)))
            for q in re.finditer(r'"TGGateObjectGennerater",(.*?)\n\s*\}',b,re.S):
                g=lambda k:(re.search(r'\b'+k+r'\s*=\s*(-?[\d.]+)',q[1]) or [0,None])[1]
                if g('Type')=='1' and g('Generate')=='1': d.setdefault(g('Direction'),{})[g('Slot')]=(round(float(g('EntranceX'))*.8,1),round(float(g('EntranceY'))*.8,1))
        elif 0: pass
        if z: t=t.rstrip('\n')+'\n'+''.join('jumpzone %g %g %g\n'%q for q in sorted(z)); tot+=root[0]=='b'
        w=[tuple(x.values()) for x in d.values() if len(x)==2 and len(set(x.values()))==2]; odd=[x for x in d.values() if len(x)!=2]
        if w: t=t.rstrip('\n')+'\n'+''.join('warp %g %g %g %g\n'%(a+b) for a,b in w)
        if root[0]=='b' and (w or odd): print('PORTAS',os.path.basename(os.path.dirname(f)),w,'sem par' if odd else '',odd)
        open(f,'w',encoding='utf-8',newline='').write(t)
        if z and root[0]=='b': print(os.path.basename(os.path.dirname(f)),sorted(z)[:6])
print(tot,'fases com trampolim')
