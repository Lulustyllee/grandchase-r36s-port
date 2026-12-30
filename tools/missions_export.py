"""Exporta missoes do GC (extracted/script/InitMission.lua + str_Mission@br + Enum.stg) para converted/missions/missions.txt.
Uso: python tools/missions_export.py. Formato: docs/gameplay_dados.md."""
import os, re, json, sys
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
OUT = os.path.join(ROOT, 'converted', 'missions'); os.makedirs(OUT, exist_ok=True)
t = open(os.path.join(ROOT, 'extracted/script/InitMission.lua'), 'rb').read().decode('cp949', 'replace')
sys.path.insert(0, os.path.join(ROOT, 'tools')); import _br
strs = _br.us('.str_Mission'); strs_br = _br.br('.str_Mission')   # us: filtros [GP]/[CASH]; br: nome exibido
monname = {}
for l in open(os.path.join(ROOT, 'extracted/script/Enum.stg'), encoding='latin-1'):
    m = re.match(r'\s*MON_(\w+)\s*=\s*(\d+)', l)
    if m: monname.setdefault(int(m.group(2)), m.group(1).lower())
dung = {}
for l in open(os.path.join(ROOT, 'converted/stages/dungeons.txt'), encoding='utf-8'):
    p = l.split()
    if p and p[0] == 'dungeon': dung[int(p[1])] = int(p[1])
i = t.index('Submission = {'); j = t.index('Mission = {', i)
def blocks(s): return re.split(r'\n\t\{\r?\n', s)[1:]
def gi(b, k, d='-1'):
    m = re.search(r'(?<![A-Za-z_])' + k + r'\s*=\s*(-?\d+)', b); return int(m.group(1)) if m else int(d)
def gl(b, k):
    m = re.search(r'(?<![A-Za-z_])' + k + r'\s*=\s*\{([^\n]*)\}', b); return [int(x) for x in re.findall(r'-?\d+', m.group(1))] if m else []
cond = {gi(c, 'ID'): c for c in blocks(t[:i])}
subs = {gi(s, 'SubmissionID'): s for s in blocks(t[i:j])}
ms = blocks(t[j:])
clean = lambda s: re.sub(r'\s+', '_', re.sub(r'\\n|[=]', ' ', s)).strip('_')

# ---- nomes dos dungeons (DungeonInfo.DENGEON_NAME -> str@br) e ids dos monstros exportados
gstr = _br.br('.str')
enumd = {}
for l in open(os.path.join(ROOT, 'extracted/script/Enum.stg'), encoding='latin-1'):
    m = re.match(r'\s*(GC_GM_\w+)\s*=\s*(\d+)', l)
    if m: enumd[m.group(1)] = int(m.group(2))
di = open(os.path.join(ROOT, 'extracted/script/DungeonInfo.lua'), 'rb').read().decode('cp949', 'replace'); di = di[di.find('\nDungeonInfo = {'):di.find('DungeonTipList')]
dname = {}
for m in re.finditer(r'DUNGEON_ID\s*=\s*(\w+),.*?DENGEON_NAME\s*=\s*(\d+)', di, re.S):
    if m.group(1) in enumd: dname[enumd[m.group(1)]] = clean(gstr.get(m.group(2), '')) or 'Dungeon_%s' % enumd[m.group(1)]
have = set(dung)
import sys; sys.path.insert(0, os.path.join(ROOT, 'tools'))
import stages_export as S
MNAME, _nm = {}, {}
for l in open(os.path.join(ROOT, 'converted/stages/_mon/names.txt'), encoding='utf-8'):
    q = l.rstrip('\n').split(' ', 2)
    if len(q) == 3: _nm[q[0]] = q[2]
for mid in S.templates():
    try: MNAME[mid] = _nm.get(S.mon_slug(mid), '')
    except Exception: pass
def stage_lv(first):   # sem lv em Dungeon_ExpGp: nivel do monstro mais forte
    import glob; v = [1]
    for f in glob.glob(os.path.join(ROOT, 'converted/stages', re.sub(r'_\d+$', '_*', first), 'stage.txt')): v += [int(x) for x in re.findall(r' lv=(\d+)', open(f, encoding='utf-8', errors='replace').read())]
    return str(max(v))
def goal_of(sid):   # submissao -> (tipo, alvo, modo, n, nome)
    s = subs.get(sid)
    if not s: return None
    cp = s[s.find('Completion = '):]; cnt = max(1, gi(cp, 'Count', '1'))
    if gi(cp, 'ItemID') == 8880: return ('gem', 0, -1, 1, 'Gem')
    for c in gl(s, 'Condition'):
        cc = cond.get(c)
        if not cc: continue
        mk, md, lr = gi(cc, 'MonsterKill'), gi(cc, 'Mode'), gl(cc, 'MonLevelRange')
        if md >= 0 and md not in have: continue   # modo sem fase exportada (PvP, evento)
        if mk >= 0 and mk in monname: return ('kill', mk, md, cnt, clean(MNAME.get(mk, '')) or monname[mk])
        if lr and lr[0] >= 0: return ('level', max(lr), md, cnt, 'monsters')
        if md >= 0 and gi(cc, 'Kill') < 0: return ('clear' if re.search(r'Win\s*=\s*TRUE', cc) else 'play', md, md, cnt, dname.get(md, '?'))
    return None
M = {gi(m, 'ID'): m for m in ms}
tkey = lambda m: re.search(r'TitleID = "([^"]*)"', m).group(1)
title = lambda m: strs.get(tkey(m), '')
title_br = lambda m: strs_br.get(tkey(m), '')
chainof = lambda i: gi(M[i], 'ChainMissionID') if i in M else -1
prev = {}
for i in M:
    if chainof(i) > 0: prev.setdefault(chainof(i), i)
def chain(i):
    o = []
    while i in M and i not in o: o.append(i); i = chainof(i)
    return o
# ---- liberacao de classes (InitJobMissionGuide) e personagens (missoes NewChar "[GP]")
CH = dict(ELESIS=0, LIRE=1, ARME=2, LAS=3, RYAN=4, RONAN=5, AMY=6, JIN=7, SIEG=8, MARI=9, DIO=10, ZERO=11, LEY=12, LUPUS=13, RIN=14, ASIN=15, LIME=16, EDEL=17)
guide = open(os.path.join(ROOT, 'extracted/script/InitJobMissionGuide.lua'), 'rb').read().decode('cp949', 'replace')
unlock, U = [], set()
for c, lv, cash, _, gp, _, job in re.findall(r'^\s*\{\s*(\w+),\s*(\d+),\s*(\d+),\s*(\w+),\s*(\d+),\s*(\w+),\s*(\d+)\s*\}', guide, re.M):
    unlock.append('unlock job %d %s lv=%s start=%s' % (CH[c.upper()], job, lv, gp)); U.update(chain(int(gp)))
newchar = {}
for i in M:
    nc = gi(M[i], 'NewChar')
    if nc >= 0 and title(M[i]).startswith('[GP]'):
        r = i
        while r in prev: r = prev[r]
        newchar[nc] = r; U.update(chain(r))
for c in range(20): unlock.append('unlock char %d start=%s' % (c, newchar.get(c, '-')))
rows, miss = [], []
for m in ms:
    mid = gi(m, 'ID')
    if (gi(m, 'NewChar') >= 0 or gi(m, 'ChangeJob') >= 0) and mid not in U: continue   # variantes antigas/pagas: so as do guia
    if '(CASH)' in title(m).upper() or '[CASH]' in title(m).upper(): continue
    g = None
    for sid in gl(m, 'Submissions'):
        g = goal_of(sid)
        if g: break
    dg = gi(m, 'DungeonID')
    if not g and dg in have: g = ('clear', dg, dg, 1, dname.get(dg, '?'))
    if not g or g[0] == 'gem':
        if mid in U: miss.append(mid)
        continue
    lr = gl(m, 'LevelRange'); cl = gi(m, 'CorrectLevel')
    lv = lr[0] if lr and lr[0] >= 0 else (cl if cl >= 0 else 1)
    q = re.search(r'RewardItem = \{(.*)\}', m)
    ri = ['%s:%d' % (a, min(20, max(1, int(b)))) for a, b in re.findall(r'\{(\d+),\s*(-?\d+)', q.group(1))] if q else []
    rows.append('mission %d name=%s char=%s lv=%d goal=%s:%d:%d mode=%d tname=%s promo=%d job=%d newchar=%d reward_exp=%d reward_gp=%d items=%s next=%s chained=%d excl=%s' % (
        mid, clean(title_br(m)) or 'mission_%d' % mid, gi(m, 'CharType') if gi(m, 'CharType') >= 0 else '-', lv, g[0], g[1], g[3], g[2], g[4], gi(m, 'Promotion'),
        gi(m, 'ChangeJob'), gi(m, 'NewChar'), gi(m, 'EXP', '0'), gi(m, 'GP', '0'), ','.join(ri) or '-', chainof(mid) if chainof(mid) > 0 else '-', 1 if mid in prev else 0,
        ','.join(str(x) for x in gl(m, 'InvalidCompleteMission') if x != mid) or '-'))
ids = {int(r.split()[1]) for r in rows}
rows = [re.sub(r' next=(\d+)', lambda k: k.group(0) if int(k.group(1)) in ids else ' next=-', r) for r in rows]
L = ['# Missoes (tools/missions_export.py). Fonte: script/InitMission.lua, InitJobMissionGuide.lua, str_Mission@br, Enum.stg.',
     '# goal=<tipo>:<alvo>:<n>  kill:<MON id> | clear:<gcid> | play:<gcid> (vencer nao e exigido) | level:<+-niveis> (qualquer monstro nessa faixa). mode = dungeon exigido (-1 qualquer).',
     '# promo = classe exigida; job = classe liberada; newchar = personagem liberado; chained=1: so aparece pela missao anterior (next).',
     '# unlock job <char> <classe> lv= start=<1a missao> ; unlock char <char> start=<1a missao|->']
open(os.path.join(OUT, 'missions.txt'), 'w', encoding='utf-8', newline='\n').write('\n'.join(L + unlock + rows) + '\n')
# ---- slug do monstro -> id (o nome do tipo termina no id, mas e ambiguo: kazeaze2+24)
import sys; sys.path.insert(0, os.path.join(ROOT, 'tools'))
import stages_export as S
MD = os.path.join(ROOT, 'converted/stages'); out = []
for mid in S.templates():
    try: sl = S.mon_slug(mid)
    except Exception: continue
    if os.path.exists(os.path.join(MD, '_mon', sl + '.bin')): out.append('%s %d' % (sl, mid))
open(os.path.join(MD, '_mon', 'monids.txt'), 'w', newline='\n').write('\n'.join(out) + '\n')
nl = []
for l in open(os.path.join(MD, 'dungeons.txt'), encoding='utf-8'):
    p = l.split()
    if p and p[0] == 'dungeon':
        k = re.search(r' lv=(\d+)', l); nl.append('%s %s %s %s %s' % (p[1], p[4], p[3], k.group(1) if k else stage_lv(p[4]), dname.get(int(p[1]), p[2])))
open(os.path.join(MD, 'dungnames.txt'), 'w', encoding='utf-8', newline='\n').write('\n'.join(nl) + '\n')
print(len(ms), 'missoes,', len(rows), 'exportadas; de liberacao sem objetivo:', miss, '| monstros com id:', len(out), '| dungeons:', len(nl))
