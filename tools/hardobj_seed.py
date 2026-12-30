# Exporta os objetos que so o executavel cria (tools/dmgobj_export.py so segue os scripts). Saida apenas em build/ag_hard/out e build/ag_hard/data.
import os,re,sys
R=os.path.abspath('.'); sys.path.insert(0,os.path.join(R,'tools')); P=os.path.join(R,'tools','dmgobj_export.py')
s=open(P,encoding='utf-8').read(); s=re.sub(r'^OUTS = .*$','OUTS = [os.path.join(ROOT,"build","ag_hard","out")]',s,flags=re.M)
os.makedirs('build/ag_hard/out/fx/mesh',exist_ok=True); os.makedirs('build/ag_hard/data/fx',exist_ok=True)
G={'__name__':'seed','__file__':P}; exec(compile(s,P,'exec'),G); G['X'].idx_init(); N=G['N2ID']; emit=G['emit']
src=open('engine/harddmg.h',encoding='utf-8').read(); names=set(re.findall(r'"(DT_\w+)"',src))
suf=['','_ICE','_SHINING','_LOVE','_LIFE','_ELIA','_HALLOWEEN','_DARK_DRAGON_RED','_DARK_DRAGON_BLUE']
for b in ['DT_METEO','DT_METEO_CRASH_WAVE','DT_ARME4_SPECIAL2_BLACK','DT_ARME4_SPECIAL2_BLACK_PARTICLE1','DT_ARME4_SPECIAL2_BLACK_PARTICLE2']+['DT_ARME4_SPECIAL3_BLACK'+k for k in('','2','3','4','5')]+['DT_ARME4_SPECIAL3_BLACK_BOOM%d'%k for k in range(1,9)]: names|={b+q for q in suf}
old={l.split()[1] for l in open('converted/fx/dmgobj.txt',encoding='utf-8') if l.startswith('obj ')}
miss=sorted(n for n in names if n not in N); [emit(N[n]) for n in sorted(names) if n in N]
new=[q for n,o in G['ORDERD'] if n not in old for q in o]; add=[n for n,o in G['ORDERD'] if n not in old]
open('build/ag_hard/hardobj.txt','w',newline='\n').write('\n'.join(new)+'\n')
fx=[]
for q in sorted(G['needfx']):
    for e in G['SEQ'][q]:
        t=G['PE'].fx_line(e)
        if t: fx.append(t)
have={l.rstrip('\n') for l in open('converted/fx/dmgfx.txt',encoding='utf-8')}; fx=[l for l in fx if l not in have]
open('build/ag_hard/hardfx.txt','w',newline='\n').write('\n'.join(fx)+'\n')
open('build/ag_hard/data/fx/dmgobj.txt','w',newline='\n',encoding='utf-8').write(open('converted/fx/dmgobj.txt',encoding='utf-8').read()+'\n'.join(new)+'\n')
print('novos objetos',len(add),'linhas fx novas',len(fx),'sem id',miss); print(' '.join(a[3:] for a in add))
import shutil; H='converted/fx_hard'; shutil.copytree('build/ag_hard/out/fx',H,dirs_exist_ok=True); os.makedirs(H+'/mesh',exist_ok=True)   # lido por jin4_stance.py e hardobj_apply.py
for f in('hardobj.txt','hardfx.txt'): shutil.copy2('build/ag_hard/'+f,H)
