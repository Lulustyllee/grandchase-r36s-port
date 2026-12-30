"""Exporta os EFEITOS de combate dos buffs/passivas da arvore de skills e os dados de MP/evolucao dos pets para
converted/skillfx/skillfx.txt e converted/skillfx/pets.txt (lidos por engine/skillfx.h).

Uso: python tools/skillfx_export.py      (precisa de extracted/script, extracted/Char_Script, extracted/pets, converted/skills/skills.txt)

De onde vem cada numero:
  - stats (ataque, defesa, critico...): BuffInfo.stg, tabela BuffInfo[EGC_x]; DungeonStatAttribute vence StatAttribute (o jogo aqui e dungeon)
  - duracao: Player:SetMagicEffect(EGC_x, segundos) ou MAGIC_TIME do bloco Damage[DT_x] que aplica EGC_x em Char_Script
  - recarga/custo: CoolTimeDungeon/CoolTime do BuffInfo ou SlotSkill (mana=/cool= de skills.txt)
  - passivas "aumenta o dano da habilidade X": razao DAMAGETO_MONSTER entre o DT com e sem a skill
  - Beigas: SetGrowingSkill.stg
A ligacao SID -> EGC e curada a mao (tabela abaixo) porque os scripts fazem isso com if/else espalhado; os VALORES sao sempre lidos dos
arquivos. Cada linha sai com src=real | texto (so na descricao da skill) | est (estimativa) e est=<campos estimados>."""
import os, re, sys, glob, collections
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
CS = os.path.join(ROOT, 'extracted', 'Char_Script')
OUT = os.path.join(ROOT, 'converted', 'skillfx')

def read(p):
    t = open(p, 'rb').read().decode('cp949', 'replace').replace('\r', '')
    t = re.sub(r'--\[\[.*?\]\]', '', t, flags=re.S)
    return re.sub(r'--[^\n]*', '', t)
def block(t, i):            # t[i] logo depois de '{' -> conteudo ate o '}' correspondente
    d, j = 1, i
    while d and j < len(t): d += {'{': 1, '}': -1}.get(t[j], 0); j += 1
    return t[i:j - 1]

# ---------------------------------------------------------------- BuffInfo
BUFF = {}
_t = read(os.path.join(ROOT, 'extracted/script/BuffInfo.stg'))
for m in re.finditer(r'BuffInfo\s*\[\s*EGC_(\w+)\s*\]\s*=\s*\{', _t): BUFF.setdefault(m.group(1), block(_t, m.end()))
SHORT = {}                  # a tabela usa o nome sem 'EFFECT_' (EGC_EFFECT_X -> X, EGC_SKILLEFFECT_X -> SKILLX)
for _k in BUFF: SHORT.setdefault(_k.replace('EFFECT_', ''), _k)
def full(n): return n if n in BUFF else SHORT.get(n, n)
def val(b, key):
    m = re.search(r'(?<!\w)' + key + r'\s*=\s*', b)
    if not m: return None
    s = b[m.end():]
    return block(s, 1) if s[:1] == '{' else re.match(r'[^,\n}]*', s).group(0).strip()
def nums(b, key, lv=0):     # linha lv de { {..}, {..} }
    v = val(b, key)
    if v is None: return None
    rows = re.findall(r'\{([^{}]*)\}', v)
    if not rows: return None
    r = []
    for x in rows[min(lv, len(rows) - 1)].split(','):
        x = x.strip()
        if x: r.append(1.0 if x == 'TRUE' else 0.0 if x == 'FALSE' else float(x))
    return r
FPS = 55.0
STAT = {0: 'atk', 1: 'def', 2: 'hpr', 3: 'mpr', 4: 'maxhp', 7: 'crit', 9: 'mprec', 11: 'coolsub'}
def egc_stats(name, lv=0):
    name = full(name)
    if name not in BUFF: raise SystemExit('EGC inexistente: ' + name)
    b = BUFF[name]; s = collections.OrderedDict()
    a = nums(b, 'DungeonStatAttribute', lv) or nums(b, 'StatAttribute', lv) or []
    for i, v in enumerate(a):
        if i in STAT and v: s[STAT[i]] = v
        elif i == 6 and v: s['healpct' if v >= 5 else 'hpt'] = v    # % do HP: de uma vez (>=5) ou por pulso [EST da unidade pequena]
        elif i == 10 and v: s['mpcost'] = v
        elif i == 12 and v: s['spcost'] = v
    a = nums(b, 'SpeedAttribute', lv) or []
    for i, k in ((1, 'jump'), (8, 'walk'), (9, 'run')):
        if len(a) > i and a[i]: s[k] = a[i]
    a = nums(b, 'MonAttribute', lv) or []
    if len(a) > 1:
        if a[0] != 1: s['matk'] = a[0]
        if a[1] != 1: s['mdef'] = a[1]
    if val(b, 'SuperArmor') == 'TRUE': s['sarm'] = 1
    if val(b, 'HyperArmor') == 'TRUE': s['harm'] = 1
    if val(b, 'SpecialDIsable') == 'TRUE': s['nospec'] = 1
    for k, o in (('MP_RECOVERY_FIX', 'mpfix'), ('REFLECTION_DAMAGE_RATIO', 'reflect'), ('MISSILE_DAMAGE_RESIST', 'mres'),
                 ('CATCH_RESIST', 'cres'), ('CHANGE_MP_INCREASE_RATIO', 'mprec'), ('AddDamageToMonster', 'mdot'), ('DamageToMonster', 'mdot')):
        v = val(b, k)
        if v is not None and re.fullmatch(r'-?[\d.]+', v): s[o] = float(v)
    if any(k in s for k in ('matk', 'mdef', 'mdot')):    # maldicao lancada no INIMIGO: os StatAttribute sao do adversario PvP, nao do usuario
        s = collections.OrderedDict((k, v) for k, v in s.items() if k in ('matk', 'mdef', 'mdot'))
    return s
def egc_cool(name):
    b = BUFF[name]
    for k in ('CoolTimeDungeon', 'CoolTime'):
        v = val(b, k)
        if v and float(v) > 0: return float(v)
    return 0

# ---------------------------------------------------------------- Char_Script: duracoes e danos
SRC = {}
for p in sorted(glob.glob(CS + '/*')):
    f = os.path.basename(p)
    if re.match(r'(Em_|Azit|Square|Coordi)', f) or not f.endswith(('.stg', '.lua')): continue
    SRC[f] = read(p)
DUR = collections.defaultdict(set); DT = {}
for f, t in SRC.items():
    for m in re.finditer(r'SetMagicEffect\w*\s*\(\s*EGC_(\w+)\s*,\s*([\d.]+)', t): DUR[m.group(1)].add(float(m.group(2)))
    for m in re.finditer(r'(?<!\w)Damage\s*\[\s*DT_(\w+)\s*\]\s*=\s*\{', t):
        b = block(t, m.end()); g = val(b, 'MAGIC_TIME')
        d = None
        for k in ('DAMAGETO_MONSTER', 'PhysicAtkMonster'):
            v = val(b, k)
            if v and re.fullmatch(r'-?[\d.]+', v) and float(v): d = abs(float(v)); break
        DT.setdefault(m.group(1), d)
        if g and re.fullmatch(r'[\d.]+', g):
            for k in ('MAGIC_EFF', 'MAGIC_EFF_TO_MONSTER'):
                e = val(b, k)
                if e and e.startswith('EGC_'): DUR[e[4:]].add(float(g))
# templates de dano herdados (tabelas *DamagesTemplate.lua: nome = { ... DAMAGETO_MONSTER = n })
def cond_dmg():
    """if CheckSkill(SID_A) then AddDamage(DT_B) else AddDamage(DT_C): razao real B/C por skill."""
    out = collections.defaultdict(list)
    rx = re.compile(r'if\s*\(?\s*Player:CheckSkill\(\s*(SID_\w+)\s*\)[^\n]*?then\n(.*?)\n\s*else\s*\n(.*?)\n\s*end', re.S)
    for f, t in SRC.items():
        if 'Damages' in f: continue
        for m in rx.finditer(t):
            if m.group(0).count('CheckSkill') > 5 or len(m.group(0)) > 3000: continue
            br = [(m.group(1), None)]
            parts = re.split(r'elseif\s*\(?\s*Player:CheckSkill\(\s*(SID_\w+)\s*\)[^\n]*?then', m.group(2))
            if 'if(' in parts[0].replace(' ', '') and 'end' not in parts[0]: continue
            bodies = [(m.group(1), parts[0])] + [(parts[i], parts[i + 1]) for i in range(1, len(parts) - 1, 2)]
            g = lambda b: [DT.get(x) for x in re.findall(r'AddDamage\w*\(\s*DT_(\w+)', b)]
            base = g(m.group(3))
            for sid, b in bodies:
                for x, y in zip(g(b), base):
                    if x and y: out[sid[4:]].append(x / y)
    return out
RATIO = cond_dmg()

# ---------------------------------------------------------------- skills
SK = {}
for l in open(os.path.join(ROOT, 'converted/skills/skills.txt'), encoding='utf-8'):
    if not l.startswith('skill '): continue
    d = dict(x.split('=', 1) for x in l.split()[2:] if '=' in x); d['id'] = int(l.split()[1]); SK[d['sid'][4:]] = d
rows, used, warn = [], collections.defaultdict(set), []
def fnum(x): return ('%.6f' % x).rstrip('0').rstrip('.') or '0'
def sfloat(d, k):
    try: return float(d.get(k, 0))
    except ValueError: return 0.0
def fx(sid, trig, egc=None, dur=0, lv=1, grp=None, req=None, cd=None, cost=None, st=None, est='', src=None, elv=0, job=None, note=''):
    """uma linha de efeito. Dentro de um grupo so vale a linha de maior lv cujo req esteja aprendido."""
    d = SK.get(sid)
    if d is None: warn.append('SID fora da arvore: ' + sid); return
    est = set(x for x in est.split(',') if x); s = collections.OrderedDict()
    if egc:
        egc = full(egc); s.update(egc_stats(egc, elv))
        if dur and dur < 9000 and dur not in DUR[egc] and 'dur' not in est and src != 'real': warn.append('%s: duracao %s nao achada p/ %s (tem %s)' % (sid, dur, egc, sorted(DUR[egc]))); est.add('dur')
    if st: s.update(st)
    if trig == 'buff' or trig == 'cast':
        if cd is None: cd = (egc_cool(egc) if egc else 0) or sfloat(d, 'cool')
        if cost is None: cost = sfloat(d, 'mana')
        if not cd: cd = max(20.0, dur if dur < 9000 else 1.0); est.add('cd')
    chars = int(d['char']); j = int(d['job']) if job is None else job
    if chars >= 10: j = -1
    if src is None: src = 'est' if est and not egc else 'real'
    o = ['fx', str(d['id']), 'trig=' + trig, 'char=%d' % chars, 'job=%d' % j, 'grp=' + (grp or sid), 'lv=%d' % lv]
    if d.get('base') == '1': o.append('base=1')                 # ja aprendida desde o inicio
    if req:
        ids = [str(SK[r]['id']) for r in req.split('|') if r in SK]
        if not ids: return                       # a skill exigida nao esta na arvore desta versao: linha morta
        o.append('req=' + '|'.join(ids))
    if dur: o.append('dur=' + fnum(dur))
    if cd: o.append('cd=' + fnum(cd))
    if cost: o.append('cost=' + fnum(cost))
    for k, v in s.items(): o.append('%s=%s' % (k, v if isinstance(v, str) else fnum(v)))
    o.append('src=' + src)
    if est: o.append('est=' + ','.join(sorted(est)))
    o.append('ref=' + ('EGC_' + egc if egc else note or '-'))
    rows.append((chars, d['id'], ' '.join(o), src, bool(est))); used[chars].add(d['id'])
def lvls(sids, trig, egcs, dur=0, grp=None, **k):
    for i, (a, e) in enumerate(zip(sids, egcs)): fx(a, trig, e, dur, lv=i + 1, grp=grp or sids[0], **k)
P, B = 'passive', 'buff'
T = 'texto'; INF = 99999

# --- barra extra de MP (texto: "1 barra adicional de MP"); so vale na classe da skill
for sid in SK:
    if sid.endswith('HIDDEN_MP4'): fx(sid, P, st={'mpmax': 1}, grp='mp4', src=T, note='texto')
# --- passivas "aumenta o dano da habilidade X": razao real entre os DTs
def stem(sid):
    s = re.sub(r'_(DMG|APDOWN|TIME)(_NORMAL|_SPECIAL)?(_LV\d)?$', '', sid)
    s = re.sub(r'^(DIO|ZERO)\d_', '', s); return s.replace('LUPUS_SPECIAL_', '').replace('LUPUS_NORMAL_', '').replace('LUPUS_', '')
for sid, r in sorted(RATIO.items()):
    if sid not in SK or not re.search(r'DMG|APDOWN|SOULSHACKLES_TIME', sid): continue
    k = sorted(r)[len(r) // 2]
    if not 1.0 < k < 4: continue
    c = SK[sid]['char']; st = stem(sid)
    tg = [str(d['id']) for n, d in SK.items() if d['char'] == c and st in n and d['slot'].startswith('sp') and 'DMG' not in n]
    m = re.search(r'LV(\d)$', sid)
    fx(sid, P, st={'dmg': k, 'tgt': '|'.join(tg) or ('dash' if 'DASH' in sid else 'crit' if 'CRI' in sid else 'jump' if 'JUMP' in sid else 'atk')}, lv=int(m.group(1)) if m else 1, grp='dmg_' + st, note='DT_razao(%d_golpes)' % len(r))

# razoes que os scripts escondem atras de PARENT/variavel: +5% por nivel [EST] (mesma escada do nivel 2 real do Corte Triplo e do Lupus)
_have = {int(r[2].split()[1]) for r in rows}
for sid, d in SK.items():
    m = re.match(r'(ZERO1_(TRIPLEBASH|GRANX))_DMG_SPECIAL_LV(\d)$', sid)
    if m and d['id'] not in _have:
        tg = [str(x['id']) for n, x in SK.items() if m.group(2) in n and x['slot'].startswith('sp') and 'DMG' not in n]
        fx(sid, P, st={'dmg': 1 + .05 * int(m.group(3)), 'tgt': '|'.join(tg)}, lv=int(m.group(3)), grp='dmg_' + m.group(2), est='dmg', note='texto')

# ===== 0 Elesis
fx('ELESIS1_HYPER_ARMOR_LV1', B, 'ELESIS_HYPER_ARMOR', 10)
fx('ELESIS1_HYPER_ARMOR_LV2', B, 'ELESIS_HYPER_ARMOR', 15, lv=2, grp='ELESIS1_HYPER_ARMOR_LV1', st={'hpcost': 10}, est='dur,hpcost', src=T)
for i, d in ((1, 5), (2, 5), (3, 7)): fx('ELESIS1_SUPER_BERSERK_LV%d' % i, 'hurtmany', 'SKILLELESIS1_BERSERK', d, lv=i, grp='el_bers', est='' if d == 5 else 'dur', src='real' if d == 5 else T, cd=10)
fx('ELESIS1_SPECIAL_DEFFENCE', B, 'ELESIS_DEFENCE_BUFF', 1)
fx('ELESIS1_SPECIAL_ATK4', B, 'ELESIS_PROVOKE', 10, cd=20, est='cd')
fx('ELESIS1_SPECIAL_4', 'cast', 'ELESIS1_SPECIAL4_CHANGE_MODE', 20)
# ===== 1 Lire
fx('LIRE1_MOVE_SPEEDUP', B, 'SKILLMOVE_SPEEDUP', 15); fx('LIRE1_MP_REGEN_SPEEDUP', B, 'SKILLMP_REGEN_SPEED', 10)
fx('LIRE1_SHOT_SPEEDUP', B, 'SKILLSHOT_SPEEDUP', 10, st={'aspd': 0.3}, est='aspd')
for i in (1, 2, 3): fx('LIRE1_DAMAGE_AMPLIFIER_LV%d' % i, B, dur=10, lv=i, grp='li_amp', st={'mdef': 0.8696}, est='dur,cd', src=T, note='texto_15pct')
# ===== 2 Arme
fx('ARME1_CHANGE_HP_TO_MP', B, dur=0, cd=5, cost=0, st={'hpcost': 20, 'mpadd': 0.48}, est='mpadd,cd', src='real', note='ChangeHpToMp(0.2,0.16)')
for i, v in ((1, .1), (2, .2), (3, .3)): fx('ARME1_SPIRIT_RECOVERY_LV%d' % i, 'hurtmany', lv=i, grp='ar_spirit', cd=5, st={'mpadd': v}, est='mpadd,cd', note='texto')
fx('ARME1_WHITE1_PROTECTIONFIRE_LV1', B, 'ARME_PROTECTION_FIRE_L2', 3, grp='ar_fire'); fx('ARME1_WHITE1_PROTECTIONFIRE_LV2', B, 'ARME_PROTECTION_FIRE_L2', 5, lv=2, grp='ar_fire')
fx('ARME1_BLACK1_FEAR_LV1', 'cast', 'SKILL_FEAR_LV1', 10, est='dur'); fx('ARME1_BLACK1_FEAR_LV2', 'cast', 'SKILL_FEAR_LV2', 10, est='dur')
fx('ARME1_WHITE1_BASE_MGSHIELD_LV2', B, 'ARME_COMMON_SHIELD', 5, est='dur')
fx('ARME2_WHITE_BASE_SEPCIAL2', 'cast', 'ARME_COMMON_SHIELD', 5, est='dur')
fx('ARME3_BLACK_BASE_SEPCIAL2', 'cast', 'ARME_PROTECTION_FIRE_L2', 5)
fx('ARME1_WHITE3_BASE_CURE_LV2', 'cast', st={'healpct': 30}, est='healpct', note='texto')
fx('ARME1_BLACK1_BLOODPEST', 'cast', st={'mpadd': 0.5}, est='mpadd', note='texto')
# ===== 3 Lass
fx('LAS1_SHADOW', B, 'SKILL_HIDE', 20, st={'hide': 1}, job=-1); fx('LAS1_SUPER_SPEED', B, 'SKILL_LAS_MOVE_SPEEDUP', 10, job=-1)
fx('LAS1_SUPER_JUMP', B, 'SKILL_LAS_SUPER_JUMP', 10, st={'jumpmul': 1.3}, est='jumpmul,cd', job=-1)
fx('LAS1_STUN_SURIKEN', B, 'SKILL_STUN_SURIKEN', 10); fx('LAS3_BASE_SEPCIAL1', 'cast', 'SKILL_HIDE', 10, st={'hide': 1}, src='texto')
# ===== 4 Ryan
fx('RYAN1_LEOPARD_IMAGE', B, 'RYAN_MOVE_SPEEDUP', 10)
fx('RYAN1_STRONGLY_LIFE_FORCE_LV1', B, 'RYAN_STRONGLY_LIFE_FORCE_LV1', 60, grp='ry_life', st={'revchance': 20, 'revhp': 20})
fx('RYAN1_STRONGLY_LIFE_FORCE_LV2', B, 'RYAN_STRONGLY_LIFE_FORCE_LV2', 90, lv=2, grp='ry_life', st={'revchance': 50, 'revhp': 30})
fx('RYAN1_WILD_HOWLING', B, 'RYAN_WILD_HOWLING', 5, st={'mstun': 1}, cd=10, src=T)
fx('RYAN1_WOLF_TIME_EXTENSION', P, st={'formdur': 45}, src=T, note='texto')
fx('RYAN_NEPHILLIM_FORM', 'cast', 'NEPHILLIM_ARMOR_ME', 30, st={'sarm': 1}, est='dur')
# ===== 5 Ronan
for i in range(1, 6): pass
fx('RONAN1_WHITE1_HOLYBLESS_LV3', 'cast', 'RONAN_MAGIC_SWORD', 25, st={'stack': 5})
fx('RONAN1_WHITE1_HOLYBLESS_LV3', 'cast', 'RONAN_HOLY_LV3_SHIELD', 7, grp='ro_holyshield')
for n, e, x in (('FIRELY', 'FIRE', {'mdot': -2.0}), ('LIGHTNING', 'LIGHTNING', {'mdot': -2.0}), ('CURSE', 'DARK', {}), ('BLOODY', 'BLOOD', {'drain': 0.02})):
    fx('RONAN1_ENCHANT_' + n, B, 'RONAN_%s_ENCHANT' % e, 15, grp='ro_ench_' + n, st=x, est=','.join(x))
fx('RONAN1_RUNESHIELD', B, dur=6, cd=6, cost=0, st={'shield': 1}, est='dur', src=T, note='texto_6s')
fx('RONAN1_RENEW_RUNE_SHIELD_2', B, 'RONAN_BARRIER', 6, st={'def': 800}, est='dur,def')
fx('RONAN3_WHITE_SEPCIAL2', 'cast', 'RONAN3_COMMON_SHIELD', 10); fx('RONAN3_SPECIAL_4', 'cast', 'RONAN3_SPECIAL4_BUF', 10); fx('RONAN4_SPECIAL_4', 'cast', 'RONAN4_SPECIAL4_BUFF', 15)
fx('RONAN1_RENEW_MAGIC_SWORD_MODE', P, st={'atk': 0.1}, est='atk', note='analogia_EGC_RONAN2_SPEAR_MODE')
# ===== 6 Amy
for i in (1, 2, 3): fx('AMY1_MODECHANGE_LV%d' % i, P, 'AMY1_DANCING_BUFF', elv=i - 1, lv=i, grp='am_mode')
for i, a in ((1, 5), (2, 10)): fx('AMY1_BUFFTIME_LV%d' % i, P, st={'buffdur': a}, lv=i, grp='am_time', note='BuftTime_5/10/15_dungeon')
for i in (1, 2, 3):
    if 'AMY1_SPECIAL_DANCE2_FEVERTIME_LV%d' % i in SK: fx('AMY1_SPECIAL_DANCE2_FEVERTIME_LV%d' % i, 'cast', 'AMY1_FEVER_TIME_BUFF', 30 if i == 3 else 20, grp='am_fever', lv=i)
for i, s in enumerate(('AMY1_SPECIAL_DANCE3_FANSERVICE', 'AMY1_SPECIAL_DANCE3_FANSERVICE_LV2')): fx(s, 'cast', 'AMY_FAN_SERVICE', 5, elv=i, lv=i + 1, grp='am_fan', est='dur')
for i, s in enumerate(('AMY1_SPECIAL_DANCE1_DIVINEMESSAGE_LV1', 'AMY1_SPECIAL_DANCE1_DIVINEMESSAGE_LV2')): fx(s, 'cast', st={'healpct': 15}, est='healpct', note='texto', grp='am_pot', lv=i + 1)
for s in SK:
    if s.startswith('AMY1_SPECIAL_DANCE3_LOVINGYOU'): fx(s, 'cast', 'AMY1_GODDESS_BUFF', 10, est='dur', grp='am_love')
    if s.startswith('AMY1_SPECIAL_DANCE') and 'HOLY' in s: fx(s, 'cast', 'AMY_HOLY_DANCE', 20, grp='am_holy')
    if s.startswith('AMY1_BLESSING_LV'): fx(s, P, st={'nodebuff': 1}, src=T, note='texto', grp='am_bless', lv=int(s[-1]))
# ===== 7 Jin
fx('JIN1_GUMGANG_LV1', B, 'SKILL_JIN_RENEW_KUMKANG_DUNGEON', INF, st={'toggle': 1, 'drain': 0.01, 'excl': 'jin'}, cd=1, cost=0)
fx('JIN1_GYUHWA_LV1', B, 'SKILL_JIN_RENEW_KYUHWA_DUNGEON', INF, st={'toggle': 1, 'excl': 'jin'}, cd=1, cost=0)
for i in (1, 2, 3):
    fx('JIN1_BUNNING_DROP_TIME_LV%d' % i, P, st={'furydrop': 1 - .15 * i}, est='furydrop', lv=i, grp='ji_drop', note='texto')
    fx('JIN1_BUNNING_KEEP_TIME_LV%d' % i, P, st={'furykeep': 1 + .2 * i}, est='furykeep', lv=i, grp='ji_keep', note='texto')
    if i < 3: fx('JIN1_BUNNING_USE_LV%d' % i, P, st={'furyuse': 1 - .15 * i}, est='furyuse', lv=i, grp='ji_use', note='texto')
fx('JIN1_SPECIAL_4', 'cast', 'JIN1_SPECIAL4_BUFF', 15); fx('JIN4_SPECIAL_4', 'cast', 'JIN4_SPECIAL4_BUFF', 20)
# ===== 8 Sieghart (arvore de furia vale em todas as classes: os scripts das 4 classes checam)
fx('SIEG1_FURY_TYPE_B_LV1', P, 'SIEG1_SKILL_SILENT_FURY', grp='si_silent', job=-1); fx('SIEG1_FURY_TYPE_B_LV2', P, 'SIEG1_SKILL_SILENT_FURY', grp='si_silent', lv=2, job=-1); fx('SIEG1_FURY_TYPE_B_LV3', P, 'SIEG1_SKILL_SILENT_FURY', grp='si_silent', lv=3, job=-1)
for s in ('SIEG1_FURY_TYPE_B_LV2', 'SIEG1_FURY_TYPE_B_LV3'): fx(s, B, dur=0, cd=20, cost=0, grp='si_heal', lv=int(s[-1]), st={'healpct': 10}, est='cd', src='real', job=-1, note='consome_furia')
fx('SIEG1_FURY_TYPE_A_LV1', 'combo', 'SIEG_FURY', 10, grp='si_fury', job=-1, st={'count': 30}, est='count', cd=20); fx('SIEG1_FURY_TYPE_A_LV2', 'combo', 'SIEG_FURY', 10, grp='si_fury', lv=2, job=-1, st={'count': 22}, est='count', cd=20)
fx('SIEG1_FURY_TYPE_A_LV3', 'combo', 'SIEG_FURY', 10, grp='si_fury', lv=3, job=-1, st={'count': 22}, est='count', cd=20)
fx('SIEG1_BERSERK_LV1', 'hurtmany', dur=0.5, cd=10, st={'mstun': 1}, est='dur,cd', grp='si_bers', src=T, note='texto', job=-1)
fx('SIEG1_BERSERK_LV2', 'hurtmany', 'SKILLELESIS1_BERSERK', 3, cd=10, st={'inv': 1}, est='cd', grp='si_bers', lv=2, src='real', job=-1)
fx('SIEG1_LIVING_FREE', B, 'SIEG1_SKILL_LIVING_FREE', 4, st={'inv': 1, 'root': 1}, job=-1)
fx('SIEG1_UNIQUE_JUMP', P, st={'jumpmul': 1.15}, est='jumpmul', note='texto', job=-1)
for i, d in ((1, 4), (2, 7)):
    if 'SIEG1_CASH_MATCH_SPECIAL3_LV%d' % i in SK: fx('SIEG1_CASH_MATCH_SPECIAL3_LV%d' % i, 'cast', 'SIEG1_SKILL_CASH_SPECIAL3_BUFF', d, lv=i, grp='si_cash')
fx('SIEG3_SPECIAL_4', 'cast', 'SIEG3_SPECIAL4_BUFF', 15); fx('SIEG4_SPECIAL_4', 'cast', 'SIEG4_SPECIAL4_BUFF', 10)
# ===== 9 Mari
fx('MARI_COMMON_MANA_SHIELD_LV1', B, 'MARI1_MANASHIELD', 10, st={'mshield': 2.0}, cd=20, est='cd', job=-1, grp='ma_sh'); fx('MARI_COMMON_MANA_SHIELD_LV2', B, 'MARI1_MANASHIELD', 10, st={'mshield': 1.5}, cd=20, est='cd', lv=2, job=-1, grp='ma_sh')
fx('MARI1_SKILLTREE_WDW', B, 'MARI1_WDW', 20, st={'wdw': 1}); fx('MARI1_SPECIAL_4', 'cast', 'MARI1_SPECIAL4_BUFF', 20, st={'atk': 0.2}, est='atk'); fx('MARI2_SPECIAL_4', 'cast', 'MARI2_SPECIAL4_BUFF', 15, st={'atk': 0.2}, est='atk')
# ===== 10 Dio
for i in range(1, 6):
    fx(('DIO1' if i < 3 else 'DIO2') + '_AP_SPEED_LV%d' % i, P, st={'mprec': .04 * i}, est='mprec', lv=i, grp='di_aps', note='analogia_EDEL1_MP_RECOVERY')
    fx(('DIO1' if i < 4 else 'DIO2') + '_AP_START_LV%d' % i, 'start', st={'mpadd': .2 * i}, est='mpadd', lv=i, grp='di_apst', note='texto')
    fx('DIO2_LIFEKEEP_NORMAL_LV%d' % i, 'cast', 'DIO_LIFEKEEP', 99, lv=i, grp='di_life', st={'hpcostcur': 50, 'revchance': 100, 'revhp': 20 + 6 * i}, est='revhp')
    fx('DIO2_LIFEKEEP_NORMAL_LV%d' % i, 'cast', 'DIO_LIFEKEEP', 99, lv=i + 10, grp='di_life', req='DIO4_VANAGLORIA_STRONG_2', st={'hpcostcur': 30, 'revchance': 100, 'revhp': 20 + 6 * i}, est='revhp')
fx('DIO4_VANAGLORIA_STRONG_1', 'castof', 'DIO4_LIFE_KEEP_MISSILE_DMG_RESIST', 99, st={'tgt': '|'.join(str(SK['DIO2_LIFEKEEP_NORMAL_LV%d' % i]['id']) for i in range(1, 6))})
fx('DIO4_VANAGLORIA_STRONG_2', P, st={'flag': 'lifekeep30'}, note='HP_50_para_30pct')
fx('DIO1_MOVE_LV1', P, 'DIO_SPEED_UP')
fx('DIO2_ONRUSH_APDOWN_LV1', P, st={'costmul': 0.62, 'tgt': '|'.join(str(d['id']) for n, d in SK.items() if n.startswith('DIO1_ONRUSH_SPECIAL'))}, note='MP_-0.05_para_-0.031')
for m_, e_ in (('POWER', 'atk'), ('TIME', 'coolsub'), ('SPELL', 'mpcost')):
    b_ = 'DIO3_%s_MARBLE' % m_
    if b_ not in SK: continue
    fx(b_, 'combo', b_, 10, st={'count': 5}, est='dur', cd=1, grp='di_' + m_)
    for i in (1, 2, 3):
        fx(b_ + '_UPGRADE_LV%d' % i, 'combo', b_ + '_UPGRADE_LV%d' % i, 10, lv=i + 1, req=b_, grp='di_' + m_, st={'count': 5}, est='dur', cd=1)
        fx(b_ + '_TIME_LV%d' % i, 'mod', st={'adddur': 2 * i, 'tgtgrp': 'di_' + m_}, est='adddur', lv=i, grp='di_t' + m_, note='texto')
bs = '|'.join(str(d['id']) for n, d in SK.items() if d['char'] == '10' and 'BLACKSPACE' in n and d['slot'].startswith('sp')) or '-1'
fx('DIO4_IRA_STRONG_1', 'castof', 'DIO4_BLACKSPACE_SHIELD', 5, st={'tgt': bs}); fx('DIO4_IRA_STRONG_2', 'castof', 'DIO4_BLACKSPACE_SHIELD_TYPE2', 5, st={'tgt': bs})
cs_ = '|'.join(str(d['id']) for n, d in SK.items() if d['char'] == '10' and re.search('COOLSPIRAL|BULL_NORMAL', n) and d['slot'].startswith('sp')) or '-1'
fx('DIO4_INVIDIA_STRONG_1', 'castof', 'DIO4_COOLSPIRAL_SPEED_UP', 10, st={'tgt': cs_}, est='tgt')
eo = '|'.join(str(d['id']) for n, d in SK.items() if d['char'] == '10' and 'EATOFF' in n and d['slot'].startswith('sp')) or '-1'
for i, h, a in ((1, 5, .4), (2, 10, .8)):
    fx('DIO4_GULA_STRONG_1_LV%d' % i, 'castof', st={'tgt': eo, 'healpct': h}, lv=i, grp='di_gulah', note='ABSORB_HP_TO_MAXHP')
    fx('DIO4_GULA_STRONG_2_LV%d' % i, 'castof', st={'tgt': eo, 'mpadd': a}, lv=i, grp='di_gulam', note='DUNGEON_DRAIN_MP')
    fx('DIO4_AVARICIA_STRONG_2_LV%d' % i, 'hit', 'DIO4_HAND_TYPE2_DMG_BUFF', 3, lv=i, grp='di_avar', est='dur')
fx('DIO4_DEVIL_PASSIVE_LV1', 'idle', 'DIO4_DEVIL_PASSIVE_CRITICAL_RATIO_UP', 5); fx('DIO4_DEVIL_PASSIVE_LV3', 'combo', 'DIO4_DEVIL_PASSIVE_LV3', 3, st={'count': 3}, est='count'); fx('DIO4_WEAPON_PASSIVE_LV1', 'idle', 'DIO4_WEAPON_PASSIVE_RECOVERY_HP', 5)
fx('DIO4_WEAPON_PASSIVE_LV3', 'hurt', 'COMMON_SUPER_ARMOR_BUFF', 3, cd=10, est='dur,cd', src=T)
# ===== 11 Zero
for i in range(1, 6): fx('ZERO1_DS_LV%d' % i, P, 'ZERO_DEF_STANCE_LV%d' % i, lv=i, grp='ze_ds', est='cond')      # no jogo so na postura defensiva
fx('ZERO4_DS_DEFFENCE_UP', B, 'ZERO4_DS_DEFFENCE_UP', 5, cd=15, est='dur,cd'); fx('ZERO4_STANCE_CATCH_RESIST', P, 'ZERO4_STANCE_CATCH_RESIST')
for m_, base in (('SS', 'mpdrain'), ('OS', 'reflect'), ('DS', 'maxhp')):
    fx('ZERO2_INCREASE_NORMAL_LV1', 'cast', 'ZERO2_INCREASE_' + m_, 10, grp='ze_inc' + m_, src='real', note='BuffTime=10')
    for i in (1, 2):
        e = 'ZERO2_INCREASE_%s_LV%d' % (m_, i)
        fx('ZERO2_INCREASE_%s_NORMAL_LV%d' % (m_, i), 'castof', e, 10, lv=i + 1, req='ZERO2_INCREASE_NORMAL_LV1', grp='ze_inc' + m_, st={'tgt': str(SK['ZERO2_INCREASE_NORMAL_LV1']['id'])}, src='real')
for i, a in ((1, 2), (2, 4), (3, 6)): fx('ZERO2_INCREASE_TIME_NORMAL_LV%d' % i, 'mod', st={'adddur': a, 'tgtgrp': 'ze_inc'}, lv=i, grp='ze_time', note='BuffTime_12/14/16')
fx('ZERO2_AMID_NORMAL_LV1', 'cast', 'ZERO2_AMID_BUFF', 5, st={'inv': 1}); fx('ZERO3_AMID_COOLTIME_DECREASE', P, st={'coolmul': .8, 'tgt': str(SK['ZERO2_AMID_NORMAL_LV1']['id'])}, est='coolmul', note='texto')
fx('ZERO3_INCREASE_SS_REINFORCEMENT', 'castof', 'ZERO_SS_ATK_UP_BUFF', 5, st={'tgt': str(SK['ZERO2_INCREASE_NORMAL_LV1']['id'])}, est='tgt'); fx('ZERO3_INCREASE_DS_REINFORCEMENT', 'castof', 'ZERO_DS_RESIST_CATCH_BUFF', 5, st={'tgt': str(SK['ZERO2_INCREASE_NORMAL_LV1']['id'])}, est='tgt')
fx('ZERO3_INCREASE_OS_REINFORCEMENT', 'castof', dur=5, st={'mpcost': .9, 'tgt': str(SK['ZERO2_INCREASE_NORMAL_LV1']['id'])}, est='dur,mpcost', note='texto')
fx('ZERO3_DOMINATION_OF_GRANDARK', 'combo', 'ZERO_DOMINATION_OF_GRANDARK', 10, st={'count': 30}, est='dur,count', cd=20)
fx('ZERO4_FATAL_HP_RECORVERY', 'lowhp', dur=1, cd=1, st={'hprate': 1.0, 'thr': .2}, est='hprate,thr', note='texto')
fx('ZERO1_OS_MOVE_LV1', P, st={'walk': .001, 'run': .001}, est='walk,run', lv=1, grp='ze_mv', note='texto')
for i, s in enumerate(('ZERO3_SS_MOVE_LV2', 'ZERO3_DS_PASSIVE_MOVE_UP_LV1', 'ZERO3_DS_PASSIVE_MOVE_UP_LV2', 'ZERO3_OS_PASSIVE_MOVE_UP_LV1', 'ZERO3_OS_PASSIVE_MOVE_UP_LV2')):
    fx(s, P, st={'walk': .002 if s[-1] == '2' else .0015, 'run': .002 if s[-1] == '2' else .0015}, est='walk,run', lv=3 if s[-1] == '2' else 2, grp='ze_mv', note='texto')
for s, h, m2, lv, rq in (('ZERO1_LOSS_HP_NORMAL_LV1', 5, 0, 1, None), ('ZERO2_ORCHID_HP_NORMAL_LV1', 3, 0, 1, None), ('ZERO1_LOSS_AP_NORMAL_LV1', 0, .2, 1, None), ('ZERO2_ORCHID_AP_NORMAL_LV1', 0, .1, 1, None),
                        ('ZERO1_LOSS_HP_NORMAL_LV1', 7.5, 0, 2, 'ZERO2_ABSORB_LV1'), ('ZERO1_LOSS_HP_NORMAL_LV1', 10, 0, 3, 'ZERO2_ABSORB_LV2'), ('ZERO1_LOSS_AP_NORMAL_LV1', 0, .25, 2, 'ZERO2_ABSORB_LV1'), ('ZERO1_LOSS_AP_NORMAL_LV1', 0, .35, 3, 'ZERO2_ABSORB_LV2'),
                        ('ZERO2_ORCHID_HP_NORMAL_LV1', 3.5, 0, 2, 'ZERO2_ABSORB_LV1'), ('ZERO2_ORCHID_HP_NORMAL_LV1', 4, 0, 3, 'ZERO2_ABSORB_LV2'), ('ZERO2_ORCHID_AP_NORMAL_LV1', 0, .3, 3, 'ZERO2_ABSORB_LV2')):
    fx(s, 'cast', st={'healpct': h} if h else {'mpadd': m2}, lv=lv, req=rq, note='ABSORB_HP_TO_MAXHP/DRAIN_MP')
for i in (1, 2): fx('ZERO2_ABSORB_LV%d' % i, P, st={'flag': 'absorb%d' % i}, lv=i, grp='ze_abs', note='ver_LOSS/ORCHID')
# ===== 12 Ley
for i, d in ((1, 5), (2, 7)): fx('LEY01_INSPIRE_LV%d' % i, 'cast', 'LEY_SKILL_INSPIRE', d, lv=i, grp='le_ins')
def ids_(rx): return '|'.join(str(d['id']) for n, d in SK.items() if d['char'] == '12' and re.search(rx, n) and d['slot'].startswith('sp')) or '-1'
for n, rx, d in (('GAROUILLE', 'LEY01_GAROUILLE_SPECIAL', 60), ('MERRY', 'LEY02_BASTION_SPECIAL', 60), ('HAUNT', 'LEY3_SUMMON_HAUNT', 20), ('JEEVES', 'LEY4_SUMMON_JEEVES', 60)):
    fx('LEY4_SUMMON_BUFF', 'castof', 'LEY4_SUMMON_%s_PLUS_BUFF' % n, d, st={'tgt': ids_(rx)}, grp='le_' + n)
fx('LEY4_SUMMON_DECREASE_MP', P, st={'costmul': .8, 'tgt': ids_('LEY01_GAROUILLE_SPECIAL|LEY02_BASTION_SPECIAL|SUMMON_HAUNT|SUMMON_JEEVES')}, est='costmul', note='texto')
# ===== 13 Lupus (valores ausentes do cliente: analogia com a Edel, que tem a mesma escada de 4 niveis)
for i in range(1, 5):
    fx('LUPUS_MP_%d' % i, P, st={'mprec': .04 * i}, est='mprec', lv=i, grp='lu_mp', note='analogia_EDEL1_MP_RECOVERY')
    fx('LUPUS_SPEED_%d' % i, P, st={'walk': .0005 * i, 'run': .0005 * i}, est='walk,run', lv=i, grp='lu_sp', note='analogia_EDEL1_SPEED_UP')
fx('LUPUS_JUMP', P, st={'jumpmul': 1.1}, est='jumpmul', note='texto')
# ===== 14 Rin
fx('RIN_COMMON_RAGE_START', 'lowhp', 'RIN_RAGE_MODE_BUFF', 1, st={'thr': .2}, grp='ri_rage', src='real'); fx('RIN_COMMON_RAGE_HP_UP', 'lowhp', 'RIN_RAGE_MODE_BUFF', 1, st={'thr': .3}, lv=2, req='RIN_COMMON_RAGE_START', grp='ri_rage', src='real')
fx('RIN2_GOOD_UNIQUE_BUFF_1', 'cast', 'RIN2_GODDESS_UNIQUE_BUFF', 15); fx('RIN3_GOOD_UNIQUE_SKILL_2', 'cast', 'RIN2_GODDESS_UNIQUE_TEAM_BUFF', 15); fx('RIN3_GOOD_UNIQUE_SKILL_3', 'cast', 'RIN2_GODDESS_UNIQUE_SKILL_TEAM_SHIELD', 3)
fx('RIN2_GOOD_UNLIMITED_SPELL', 'cast', 'RIN2_GODDESS_UNLIMITED_SPELL', 5, st={'costmul': 0}, est='costmul'); fx('RIN2_EVIL_SURVIVAL_SKILL', 'cast', 'RIN2_EVIL_SURVIVAL_SKILL_BUFF', 2.1, st={'inv': 1})
fx('RIN3_EVIL_CHARGING_SKILL', B, 'RIN3_EVIL_CHARGING_INCREASE_ATK_LV3', 10, st={'hpcost': 5}, est='hpcost,cd'); fx('RIN2_EVIL_SPECIAL3_STRONG', 'castof', 'RIN3_EVIL_STRONG_SPECIAL3_AURA', 3, st={'tgt': str(SK['RIN2_EVIL_SPECIAL3']['id'])})
fx('RIN3_EVIL_STRONG_WEAPON', 'cast', 'RIN3_EVIL_STRONG_WEAPON_MONSTER_DMG', 10, src='real')
fx('RIN2_SELECT_GODDESS', P, st={'maxhp': .05}, est='maxhp', grp='ri_sel', note='texto_por_membro'); fx('RIN2_SELECT_EVIL', 'combo', st={'count': 20, 'healpct': 1}, est='count', cd=1, grp='ri_sel2', src='real', note='DT_RIN_EVIL_MARBLE_HP_DRAIN')
fx('RIN4_FORM_PASSIVE_SKILL_1_TYPE_A', 'castof', 'RIN4_FORM_PASSIVE1_TYPE_A_BUFF', 30, st={'tgt': str(SK['RIN4_CHANGE_FORM']['id'])}); fx('RIN4_FORM_PASSIVE_SKILL_3_TYPE_B', 'castof', 'RIN4_FORM_PASSIVE3_TYPE_B_BUFF', 30, st={'tgt': str(SK['RIN4_CHANGE_FORM']['id'])})
fx('RIN4_FORM_PASSIVE_SKILL_2_TYPE_A', 'hit', st={'healpct': .3}, note='ABSORB_HP_TO_MAXHP_0.003'); fx('RIN4_FORM_PASSIVE_SKILL_2_TYPE_B', 'hit', st={'mpadd': .001}, note='DRAIN_MP_0.001')
fx('RIN4_FORM_PASSIVE_SKILL_3_TYPE_A', 'mod', st={'adddur': 5, 'tgtgrp': 'RIN4_FORM'}, note='30_para_35s'); fx('RIN4_FORM_DEFFENCE_SKILL_TYPE_B', B if not SK['RIN4_FORM_DEFFENCE_SKILL_TYPE_B']['slot'].startswith('sp') else 'cast', 'RIN4_FORM_DEFFENCE_REFLECT_DAMAGE', 10)
fx('RIN4_FORM_UNIQUE_SKILL_1_TYPE_B', 'cast', 'RIN4_FORM_EVIL_SHOCK_SPEED_UP', 10)
# ===== 15 Asin
hs = 'ASIN_HIDDEN_SKILL_BUFF_'
for n, e in (('DEFFENCE', 'DEFFENCE'), ('OFFENCE', 'OFFENCE'), ('SPEED', 'SPEED')):
    s = 'ASIN_NORMAL_%s_BUFF' % n
    fx(s, 'cast', 'ASIN_%s_LV1' % e, 10, src='real', note='fTime=10'); fx(s, 'cast', 'ASIN_%s_LV2' % e, 10, lv=2, req=hs + 'STRONG|' + hs + 'BONUS', src='real')
al = '|'.join(str(SK['ASIN_NORMAL_%s_BUFF' % n]['id']) for n in ('DEFFENCE', 'OFFENCE', 'SPEED'))
fx(hs + 'BONUS', 'castof', 'ASIN_ADDTION_BUFF', 10, st={'tgt': al}); fx(hs + 'TIME', 'mod', st={'adddur': 5, 'tgtgrp': 'ASIN_NORMAL_'}, grp='as_time', note='fTime_15'); fx(hs + 'STRONG', 'mod', st={'adddur': 5, 'tgtgrp': 'ASIN_NORMAL_'}, grp='as_time', lv=2, note='fTime_15')
fx('ASIN_NORMAL_UNBEATABLE', 'cast', 'ASIN1_MP_RECOVERY_LV3', 2, st={'inv': 1}); fx('ASIN_SUPER_HIDDEN_UNBEATABLE_BUFF', 'cast', 'ASIN1_ULTIMATE_BUFF', 10)
for i, e in enumerate(('DEF_DOWN', 'SPEED_DOWN', 'MP_REGEN_STOP')):      # nivel 2 e 3 somam as maldicoes anteriores (texto da skill)
    fx('ASIN_HIDDEN_SKILL_THRUST_%d' % (i + 1), 'cast', 'ASIN1_DEBUFF_' + e, 5, grp='as_thrust', st=[{}, {'mdef': .95}, {'mdef': .95, 'matk': .97}][i])
fx('ASIN2_UNIQUE_SKILL1', 'cast', 'ASIN2_UNIQUE_SKILL1', 10, st={'nocrash': 1}); fx('ASIN2_UNIQUE_SKILL_UPGRADE', 'castof', 'ASIN2_UNIQUE_SKILL1_UPGRADE', 10, st={'tgt': str(SK['ASIN2_UNIQUE_SKILL1']['id'])}); fx('ASIN2_UNIQUE_SKILL2', 'cast', 'ASIN2_UNIQUE_SKILL2_FOR_MONSTER', 10, est='dur')
fx('ASIN2_HP_RECOVERY', B, dur=0, cost=2, cd=30, st={'healpct': 10, 'maxhpfrac': .5}, est='cd', src='real', note='10pct_HP_por_2_barras')
fx('ASIN_HIDDEN_SKILL_SPECIAL_POWER_UP', P, st={'spdmg': .1}, est='spdmg', note='texto'); fx('ASIN_HIDDEN_ABILITY_UP', P, st={'atk': .05, 'def': .05, 'maxhp': .05}, est='atk,def,maxhp', note='texto')
for n in ('CS', 'DCS', 'DS', 'JS'):
    fx('ASIN2_%s_ASSIST_SKILL_TYPE1' % n, 'hit', st={'healpct': 1.0}, cd=1, est='cd', src='real', grp='as_a1', note='ABSORB_HP_TO_MAXHP_0.01'); fx('ASIN2_%s_ASSIST_SKILL_TYPE2' % n, 'hit', st={'mpadd': .001}, cd=1, est='cd', src='real', grp='as_a2', note='DRAIN_MP_0.001')
# ===== 16 Lime: auras (toggle; so uma da mesma familia por vez) + berserker
OF, DE, AS, HA = 'LIME_NORMAL_AURA_OFFENCE', 'LIME_NORMAL_AURA_DEFENSE', 'LIME_NORMAL_AURA_ASSISTANT', 'LIME_HIDDEN_AURA'
tg = lambda **k: dict({'toggle': 1, 'excl': 'aura'}, **k)
fx(OF, 'cast', 'LIME_OFFENSE_AURA', INF, st=tg(mpfix=0)); fx(OF, 'cast', 'LIME_OFFENSE_AURA_ATK_UP', INF, lv=2, req=OF + '_UP', st=tg(mpfix=0))
fx(DE, 'cast', 'LIME_DEFENSE_AURA', INF, st=tg(mpfix=0)); fx(DE, 'cast', 'LIME_DEFENSE_AURA_DEF_UP', INF, lv=2, req=DE + '_UP', st=tg(mpfix=0))
fx(AS, 'cast', 'LIME_ASSITANT_AURA', INF, st=tg()); fx(AS, 'cast', 'LIME_ASSITANT_AURA_SP_MANA_DOWN', INF, lv=2, req=AS + '_SP_MANA_DOWN', st=tg()); fx(AS, 'cast', 'LIME_ASSITANT_AURA_MP_RECOVERY_UP', INF, lv=3, req=AS + '_MP_RECORVERY_UP', st=tg())
for a, e1, e2 in ((OF, 'LIME_OFFENSE_AURA_SIZEUP', 'LIME_OFFENSE_AURA_ATK_UP_SIZEUP'), (DE, 'LIME_DEFENSE_AURA_SIZEUP', 'LIME_DEFENSE_AURA_DEF_UP_SIZEUP'), (AS, 'LIME_ASSITANT_AURA_SIZEUP', 'LIME_ASSITANT_AURA_MP_RECOVERY_UP_SIZEUP')):
    if HA in SK: fx(a, 'cast', e1, INF, lv=4, req=HA, st=tg(**({} if a == AS else {'mpfix': 0}))); fx(a, 'cast', e2, INF, lv=5, req=HA, st=tg(req2=str(SK.get(a + ('_MP_RECORVERY_UP' if a == AS else '_UP'), {}).get('id', -1)), **({} if a == AS else {'mpfix': 0})))
au = lambda a: str(SK[a]['id'])
for s, e, a in ((OF + '_CRITICAL_UP', 'LIME_OFFENSE_AURA_CRITICAL_UP', OF), (DE + '_SHEILD', 'LIME_DEFENSE_AURA_SHEILD', DE)):
    fx(s, 'castof', e, 10, st={'tgt': au(a)})
fx(DE + '_HP_RECOVERY', 'castof', 'LIME_DEFENSE_AURA_HP_RECOVERY', INF, st={'tgt': au(DE), 'while': au(DE)}); fx(OF + '_CONTINUE', 'castof', 'LIME_OFFENSE_AURA_CONTINOUS_DMG', INF, st={'tgt': au(OF), 'while': au(OF), 'mdot': -1.0}, est='mdot')
for s in (OF + '_UP', DE + '_UP', AS + '_SP_MANA_DOWN', AS + '_MP_RECORVERY_UP', HA):
    if s in SK: fx(s, P, st={'flag': 'aura'}, note='melhora_a_aura')
for n, e in (('ATTACK', 'OFFENSE'), ('DEFFENSE', 'DEFFENCE'), ('MOVE', 'MOVE')):
    x = {'ATTACK': {'aspd': .2}, 'DEFFENSE': {'def': .1}, 'MOVE': {'walk': .002, 'run': .004}}[n]
    fx('LIME2_SELF_AURA_' + n, 'cast', 'LIME2_SELF_AURA_DECREASE_MANA_RECOVERY', INF, st=tg(**x), est=','.join(x))
fx('LIME_NORMAL_ARMOR', 'cast', 'LIME_HYPER_ARMOR', 10); fx('LIME_SPECIAL_2', 'cast', 'LIME_SPECIAL2_BUFF', 10)
BK = 'LIME2_BERSERKER'
fx(BK, 'cast', BK + '_LV1', 10); fx(BK, 'cast', BK + '_LV2', 10, lv=2, req=BK + '_PLUS_LV1'); fx(BK, 'cast', BK + '_LV1', 15, lv=3, req=BK + '_PLUS_LV2'); fx(BK, 'cast', BK + '_LV3', 10, lv=4, req=BK + '_PLUS_LV3')
for i in (1, 2, 3):
    if BK + '_PLUS_LV%d' % i in SK: fx(BK + '_PLUS_LV%d' % i, P, st={'flag': 'berserker'}, note='melhora_o_Berserk')
fx('LIME_NORMAL_FATAL_SUPER_ARMOR', 'lowhp', 'LIME_FATAL_SUPER_ARMOR', 1, st={'thr': .2}, est='thr', src='real')
fx('LIME_NORMAL_ABILITY_UP', P, st={'atk': .05, 'def': .05, 'maxhp': .05}, est='atk,def,maxhp', note='texto')
fx('LIME_HIDDEN_SPECIAL_4', 'cast', dur=30, st={'revchance': 100, 'revhp': 30}, est='dur,revhp', note='texto', src=T)
fx('LIME_NORMAL_KILL_BUFF', 'kill', st={'healpct': 2}, src=T, note='texto_2pct')
fx('LIME_NORMAL_CATCH_DEFENSE', P, 'LIME_DECREASE_CATCHED_DAMAGE'); fx('LIME_NORMAL_AGGRESSIVE_TIME', 'mod', st={'adddur': 5, 'tgtgrp': 'LIME_NORMAL_AGGRESSIVE'}, src=T, note='texto_15s')
for i in (2, 3): fx('LIME2_SELF_AURA_DEFFENSE_PLUS_LV%d' % i, B, 'LIME2_MANASHIELD', 10, lv=i, grp='lm_sh', st={'mshield': 2.0}, est='mshield')
fx('LIME_NORMAL_AGGRESSIVE', 'cast', dur=10, st={'aggro': 1}, src=T, note='texto_10s')
# ===== 17 Edel
for i in range(1, 5):
    fx('EDEL1_MOVE_SPEED_UP_LV%d' % i, P, 'EDEL1_SPEED_UP_LV%d' % i, lv=i, grp='ed_sp'); fx('EDEL1_INCREASE_MP_RECOVERY_LV%d' % i, P, 'EDEL1_MP_RECOVERY_LV%d' % i, lv=i, grp='ed_mp')
for n in SK:
    m = re.match(r'EDEL2_\w*CRITICAL\w*LV(\d)$', n)
    if m: fx(n, P, 'EDEL2_PASSIVE_INCREASE_CRITICAL_LV' + m.group(1), lv=int(m.group(1)), grp='ed_cr')
fx('EDEL1_BERSERKER', 'hurtmany', 'EDEL1_BERSERKER_HYPER_ARMOR', 5, cd=10, est='cd', src='real')
fx('EDEL1_SHADOW_STEP_NORMAL', P, st={'run': .001}, est='run', note='texto')
for i, e in ((1, 'EDEL1_UNIQUE_SKILL1_MON_DEBUFF'), (2, 'EDEL1_UNIQUE_SKILL2_MON_DEBUFF'), (3, 'EDEL1_UNIQUE_SKILL3_MON_DEBUFF')): fx('EDEL1_UNIQUE_SKILL_TYPE%d' % i, 'cast', e, max(DUR[full(e)] or [5]))
fx('EDEL2_SPECIAL_TYPE_C_1', 'cast', 'EDEL2_SPECIAL_C_MP_RECOVERY', 7, st={'hurtmp': .1}, est='hurtmp'); fx('EDEL2_SPECIAL_TYPE_C_2', 'cast', st={'coolnow': 7}, src=T, note='texto'); fx('EDEL2_SPECIAL_TYPE_C_3', 'cast', 'EDEL2_SPECIAL_C_REFLECT_DMG', 7)
fx('EDEL1_UPGRADE_SPECIAL1_TYPE1', 'cast', st={'healpct': 5}, note='ABSORB_HP_TO_MAXHP_0.05')
# ===== 18 Beigas (SetGrowingSkill.stg: tudo real)
gs = {}
for m in re.finditer(r'SkillID\s*=\s*SID_(BEIGAS\w+)(.*?)\n\s*\}', SRC.get('SetGrowingSkill.stg') or read(os.path.join(CS, 'SetGrowingSkill.stg')), re.S):
    gs[m.group(1)] = {k: float(v) for k, v in re.findall(r'(\w+)\s*=\s*(-?[\d.]+)', m.group(2))}
G = 'BEIGAS1_GROWING_SKILL_'; g = lambda n, k: gs[G + n].get(k, 0)
fx(G + 'A_TYPE1', P, st={'crit': g('A_TYPE1', 'CriticalRate') / 100, 'critdmg': g('A_TYPE1', 'CriticalDamage') / 100}, note='SetGrowingSkill'); fx(G + 'A_TYPE2', 'multihit', dur=g('A_TYPE2', 'BuffTime'), st=dict({'count': g('A_TYPE2', 'Value')}, **egc_stats('EFFECT_BEIGAS_INCREASE_ATK_GS_1_2') if 'EFFECT_BEIGAS_INCREASE_ATK_GS_1_2' in BUFF else {'count': 3, 'atk': .03}), note='SetGrowingSkill')
for n, tr in (('A_TYPE3', 'crit'), ('B_TYPE3', 'lowhp')):
    e = 'EFFECT_BEIGAS_MP_RECOVERY_GS_' + ('1_3' if n[0] == 'A' else '2_3'); s = egc_stats(e)
    fx(G + n, tr, dur=3 if tr == 'crit' else 1, st=dict(s, **({'thr': g(n, 'Value')} if tr == 'lowhp' else {})), note='SetGrowingSkill/EGC_' + e)
fx(G + 'B_TYPE1', P, st={'uniqcool': 1 + g('B_TYPE1', 'UniqueCoolTime'), 'spcool': 1 + g('B_TYPE1', 'SpecialCoolTime')}, note='SetGrowingSkill'); fx(G + 'B_TYPE2', P, st={'coolmul': 1 + g('B_TYPE2', 'CoolTime'), 'spdmg': g('B_TYPE2', 'DamageRate')}, note='SetGrowingSkill')
fx(G + 'C_TYPE1', P, st={'coolmul': 1 + g('C_TYPE1', 'CoolTime'), 'mpcost': 1 + g('C_TYPE1', 'MP')}, note='SetGrowingSkill'); fx(G + 'C_TYPE2', P, st={'mpcost': 1 + g('C_TYPE2', 'MP'), 'spdmg': g('C_TYPE2', 'DamageRate')}, note='SetGrowingSkill')
fx(G + 'C_TYPE3', P, st={'mpcost': 1 + g('C_TYPE3', 'MP'), 'casthp': -g('C_TYPE3', 'HP') * 100}, note='SetGrowingSkill')
fx('BEIGAS1_SPECIAL_TYPE5_LV2', 'cast', 'BEIGAS_BARRIER', 6, st={'inv': 1}, src='real', note='InitSuper=6')
fx('BEIGAS1_SPECIAL_TYPE5_LV3', 'cast', 'EFFECT_BEIGAS_SPECIAL_TYPE5_LV3_DEBUFF', 5, est='dur')
# ===== 19 Uno
for s in ('UNO1_HP_SPECIAL4',): fx(s, 'cast', 'UNO1_SPECIAL4_CHANGE_MODE', 60)

# ---------------------------------------------------------------- saida
os.makedirs(OUT, exist_ok=True)
rows.sort(key=lambda r: (r[0], r[1]))
real = collections.Counter(); est = collections.Counter(); txt = collections.Counter(); best = {}
for c, i, _, s, e in rows:
    k = 2 if s == 'est' else 1 if (s == 'texto' or e) else 0
    best[(c, i)] = min(best.get((c, i), 9), k)
nones = collections.defaultdict(list)
for n, d in SK.items():
    if d['id'] not in used[int(d['char'])] and not d['slot'].startswith('sp') and d['slot'] != 'combo': nones[int(d['char'])].append(d['id'])
with open(os.path.join(OUT, 'skillfx.txt'), 'w', encoding='utf-8', newline='\n') as f:
    f.write('# gerado por tools/skillfx_export.py; formato e integracao em docs/skillfx.md\n'
            '# src=real: valor lido de BuffInfo/Char_Script | texto: descricao da skill | est: estimativa. est=<campos> lista o que foi estimado na linha\n')
    b0 = read(os.path.join(ROOT, 'extracted', 'playertemplate', 'playertemplate0_0.lua')) if os.path.exists(os.path.join(ROOT, 'extracted/playertemplate/playertemplate0_0.lua')) else ''
    f.write('base walk=0.007 run=0.015 jump=0.035 fps=55 hpregen=1.375\n')
    for r in rows: f.write(r[2] + '\n')
    for c in sorted(nones): f.write('move %d %s\n' % (c, ' '.join(map(str, sorted(nones[c])))))

# ---------------------------------------------------------------- pets
gc = read(os.path.join(ROOT, 'extracted/script/GlobalConst.stg'))
k = lambda n: float(re.search(n + r'\s*=\s*([\d.]+)', gc).group(1))
pt = []
for p in sorted(glob.glob(os.path.join(ROOT, 'extracted/pets/pettemplate/PET_*.stg'))):
    for t in open(p, encoding='latin-1').read().split('SPetTemplate()')[1:]:      # um template por forma (iPromotion 0 = base, 1 = evoluido)
      fld = lambda n, d=0, t=t: float((re.search(r'template\.' + n + r'\s*=\s*(-?[\d.]+)', t) or [0, d])[1])
      pt.append(dict(id=int(fld('iPetID')), prom=int(fld('iPromotion')), maxevo=int(fld('iMaxEvolutionLevel')), evoconst=fld('fEvolutionConst'), goods=int(fld('dwGoodsID')), gp=int(fld('SkillGP')), cash=int(fld('SkillCash')), file=os.path.basename(p)[:-4]))
ps = re.sub(r'--[^\n]*', '', open(os.path.join(ROOT, 'extracted/script/PetSkill.lua'), encoding='latin-1').read())
reg = {}
for m in re.finditer(r'\[\s*(\d+)\s*\]\s*=\s*\{([^{}]*)\}|PetSkill\s*\[\s*(\d+)\s*\]\s*=\s*([^\n]+)', ps):
    v = re.findall(r'0\.\d+', m.group(2) or m.group(4) or '')
    if v: reg[int(m.group(1) or m.group(3))] = float(v[-1])
have = {x['id'] * 100 + x['prom']: x for x in pt}; prs = {}
for l in open(os.path.join(ROOT, 'converted/pets/pets.txt'), encoding='utf-8'):
    m = re.match(r'pet (\d+)(?:_(\d+))? .*?mp_regen=([\d.]+)', l)
    if m: prs[int(m.group(1)) * 100 + int(m.group(2) or 0)] = float(m.group(3))
with open(os.path.join(OUT, 'pets.txt'), 'w', encoding='utf-8', newline='\n') as f:
    f.write('# gerado por tools/skillfx_export.py. pet <id> prom=<forma> maxevo= evoconst= regen=<barras/tick> evo=<1 se a forma evoluida existe em converted/pets/<id>_1>\n'
            '# petconst: GlobalConst.stg (real). petitem: textos dos itens (real). petexp: curva de experiencia [EST], nao existe no cliente\n')
    f.write('petconst onhit=%s mprec=%s atkrate=%s\n' % (fnum(k('fAttackMPRecovery')), fnum(k('fPetMPRecovery')), fnum(k('fPetAttackRate'))))
    f.write('petitem 42370 evolve minlv=0\npetitem 42390 evolve minlv=0\npetitem 43480 evolve minlv=20\npetitem 43490 evolve minlv=40\npetitem 42380 regress minlv=0\npetitem 38850 feed satiety=3000\npetitem 38860 feed satiety=6000\n')
    f.write('petexp base=5 pow=1.6 maxlv=60 killrate=1 evolv=20 est=1\n')
    for key in sorted(have):
        x = have[key]
        f.write('pet %d prom=%d maxevo=%d evoconst=%s regen=%s evo=%d item=%d name=%s\n' % (x['id'], x['prom'], x['maxevo'], fnum(x['evoconst']), fnum(prs.get(key, 0.00071)), int(x['id'] * 100 + 1 in prs), x['goods'] * 10, x['file']))

names = 'Elesis Lire Arme Lass Ryan Ronan Amy Jin Sieghart Mari Dio Zero Ley Lupus Rin Asin Lime Edel Beigas Uno'.split()
print('char        cobertas  real  parcial/texto  est  | passivas que so liberam golpe/movimento')
for c in range(20):
    v = [k for (a, i), k in best.items() if a == c]
    print('%-10s %6d %6d %8d %8d   | %d' % (names[c], len(v), v.count(0), v.count(1), v.count(2), len(nones[c])))
print('total', len(best), 'linhas', len(rows), 'pets', len(have), 'com evolucao', sum(1 for x in have if x % 100 == 0 and x + 1 in prs))
print('regen por tick:', collections.Counter(prs.values()))
for w in sorted(set(warn)): print('AVISO', w)
