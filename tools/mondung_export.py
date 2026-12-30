"""Em quais dungeons cada monstro aparece (stages/*/stage.txt) -> stages/_mon/mondung.txt: '<id monstro> <id dungeon>...'"""
import glob,os,re,collections,sys
for R in ('build/game/stages','converted/stages'):
    if not os.path.exists(R+'/dungnames.txt') or not os.path.exists(R+'/_mon/monids.txt'): print('pulei',R); continue
    ids=dict((l.split()[0],int(l.split()[1])) for l in open(R+'/_mon/monids.txt') if len(l.split())==2)
    dg={l.split()[1]:int(l.split()[0]) for l in open(R+'/dungnames.txt',encoding='utf-8') if len(l.split())>=5}
    pre={k.rsplit('_',1)[0]:v for k,v in dg.items()}; m=collections.defaultdict(set)
    for f in glob.glob(R+'/*/stage.txt'):
        d=pre.get(os.path.basename(os.path.dirname(f)).rsplit('_',1)[0])
        if d is None: continue
        for n in re.findall(r'^monster (\S+)',open(f,encoding='utf-8',errors='replace').read(),re.M):
            if n in ids: m[ids[n]].add(d)
    open(R+'/_mon/mondung.txt','w',newline='\n').write(''.join('%d %s\n'%(k,' '.join(map(str,sorted(v)))) for k,v in sorted(m.items())))
    print(R,len(m),'monstros; Golem 53:',m.get(53),'Ente 136:',m.get(136),'Wendy 7:',m.get(7))
