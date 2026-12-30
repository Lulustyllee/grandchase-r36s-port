"""Exporta a arvore de skills do GC (Stage/SkillTree.kom decifrado + Enum.stg + str_Skill@br) para
converted/skills/skills.txt e atlas de icones converted/skills/icons_<char>.tex (GCT1 fmt 0, celulas 48x48).
Uso: python tools/skills_export.py   (precisa de extracted/skilltree, extracted/skillicon, extracted/skillimage,
extracted/strjson/.str_Skill@{br,us}.json, extracted/script/Enum.stg). Formato: docs/gameplay_dados.md."""
import os, re, json, struct, glob, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _br
from PIL import Image
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
OUT = os.environ.get('SK_OUT') or os.path.join(ROOT, 'converted', 'skills')
os.makedirs(OUT, exist_ok=True)
CELL, COLS = 48, 20

enum = {}
for l in open(os.path.join(ROOT, 'extracted/script/Enum.stg'), encoding='latin-1'):
    m = re.match(r'\s*([A-Za-z_]\w*)\s*=\s*(-?\d+)', l)
    if m: enum[m.group(1)] = int(m.group(2))
names = _br.br('.str_Skill')

def load_dds(p):
    b = open(p, 'rb').read()
    h, w = struct.unpack_from('<II', b, 12)
    pf = struct.unpack_from('<I', b, 80)[0]
    if pf & 4: return Image.open(p).convert('RGBA')
    bpp = struct.unpack_from('<I', b, 88)[0]
    if bpp == 24: return Image.frombuffer('RGB', (w, h), b[128:128 + w * h * 3], 'raw', 'BGR').convert('RGBA')
    return Image.frombuffer('RGBA', (w, h), b[128:128 + w * h * 4], 'raw', 'BGRA')
# icones que nao estao em skillicon.kom ficam no .kom do proprio personagem (ResSet/Char_*.kom, Skill_*.kom)
import chars_export as CE
KIDX = {}; KOMS = {}
for l in open(os.path.join(ROOT, 'build', 'kom_index.txt'), encoding='utf-8', errors='replace'):
    q = l.rstrip('\n').split(' | ')
    if len(q) == 2 and q[1].strip().lower().endswith('.dds'): KIDX.setdefault(q[1].strip().lower(), (q[0].strip().replace('\\', '/'), q[1].strip()))
def kom_icon(n):
    h = KIDX.get(n.lower())
    if not h: return None
    rel = h[0].split('game_data/', 1)[-1]
    if rel not in KOMS: KOMS[rel] = CE.KomIdx('sic_' + re.sub(r'\W', '_', rel), [rel])
    d = os.path.join(ROOT, 'extracted', 'skillicon_char'); os.makedirs(d, exist_ok=True); p = os.path.join(d, h[1])
    if not os.path.exists(p): open(p, 'wb').write(KOMS[rel].get(h[1]))
    return p
def find_icon(n):
    return find_icon0(n) or kom_icon(n)
def find_icon0(n):
    for d in ('skillicon', 'skillimage'):
        p = os.path.join(ROOT, 'extracted', d, n)
        if os.path.exists(p): return p
        for f in os.listdir(os.path.join(ROOT, 'extracted', d)):
            if f.lower() == n.lower(): return os.path.join(ROOT, 'extracted', d, f)

def num(tok):
    tok = tok.strip()
    if re.fullmatch(r'-?\d+', tok): return int(tok)
    return enum.get(tok)
def ids(s):
    return [num(t) for t in re.findall(r'[A-Za-z_]\w*|-?\d+', s) if num(t) is not None]
GAPS = dict(X_GAP=63, Y_GAP=63, X_GAP_QUICKSLOT=63, Y_GAP_QUICKSLOT=70, X_GAP_LONG=77, TRUE=1, FALSE=0)
def ev(x):
    try: return int(eval(x, {'__builtins__': {}}, dict(GAPS)))
    except Exception: return 0
def field(c, k, d=None):
    m = re.search(r'(?<![A-Za-z_])' + k + r'\s*=\s*([^,\n]+)', c)
    return m.group(1).strip() if m else d
def listf(c, k):
    m = re.search(r'(?<![A-Za-z_])' + k + r'\s*=\s*\{([^}]*)\}', c)
    return ids(m.group(1)) if m else []

# chars: nome de grupo -> slot
def slot_of(grp, c, passive):
    if 'SlotSkill' in c:
        m = re.search(r'SPECIAL_?(\d)', grp)
        if m: return 'sp' + m.group(1)
        return 'sp1'
    if passive: return 'passiva'
    return 'combo' if 'COMBO' in grp or 'CRITICAL' in grp or 'DOUBLE' in grp else 'passiva'

def atk_for(cid, job, slot):
    if not slot.startswith('sp'): return '-'
    for d in ('%d_%d' % (cid, job), '%d' % cid):
        p = os.path.join(ROOT, 'converted/chars', d, 'char.txt')
        if os.path.exists(p) and ('\natk %s ' % slot) in open(p, encoding='utf-8').read(): return slot
    return '-'

# muitas entradas nao trazem Img: a imagem oficial esta em SkillResource.lua
RES = {}
_t = re.sub(r'--[^\n]*', '', open(os.path.join(ROOT, 'extracted/script/SkillResource.lua'), encoding='latin-1').read())
for _p in re.split(r'(?<![A-Za-z_])ID\s*=\s*(?=SID_)', _t)[1:]:
    _m = re.search(r'(?<![A-Za-z_])Img\w*\s*=\s*"([^"]+)"', _p)
    if _m: RES.setdefault(re.match(r'\w+', _p)[0], _m[1])
def clean(n):   # a fonte nao tem ideogramas: fica so a parte em portugues
    n = re.sub(r'#c([0-9A-Fa-f]{6}|X)', '', n)   # codigos de cor do jogo
    if not re.search(r'[\u2e80-\u9fff\uac00-\ud7af]', n): return n
    n = re.sub(r'[\u2e80-\u9fff\uac00-\ud7af]+', '', n); n = re.sub(r'\[[\s_]*\]', '', n)
    m = re.fullmatch(r'[\s_]*\[(.+)\][\s_]*', n)
    return (m[1] if m else n).strip('_ ') or n
skills = []
for fn in sorted(glob.glob(os.path.join(ROOT, 'extracted/skilltree/InitSkillTree*.lua'))):
    t = open(fn, encoding='latin-1').read()
    t = re.sub(r'--\[\[.*?--\]\]', '', t, flags=re.S)
    t = re.sub(r'--[^\n]*', '', t)
    parts = re.split(r'(?<![A-Za-z_])ID\s*=\s*(?=SID_)', t)[1:]
    for p in parts:
        sid = re.match(r'\w+', p).group(0)
        if sid not in enum: continue
        grp = field(p, 'GroupID', '')
        passive = field(p, 'Passive') == 'TRUE'
        cid = int(field(p, 'CharType', '-1'))
        job = int(field(p, 'Promotion', '-1'))
        slot = slot_of(grp, p, passive)
        title = field(p, 'TitleID', '-1')
        skills.append(dict(id=enum[sid], sid=sid, char=cid, job=max(job, 0), name=clean(_br.token(names.get(title, sid))),
                           lv=ev(field(p, 'CharLv', '0')), sp=ev(field(p, 'LearnSP', '0')), pre=listf(p, 'PreList'),
                           base=field(p, 'Base') == 'TRUE', slot=slot, img=(field(p, 'Img', '') or '').strip('"') or RES.get(sid) or 'SkillIcon%d.dds' % enum[sid],
                           enable=field(p, 'Enable') == 'TRUE', x=ev(field(p, 'UI_Pos_x', '0')), y=ev(field(p, 'UI_Pos_y', '0')),
                           mana=field(p, 'Mana', '-'), cool=field(p, 'CoolTime', '-')))
# icones: atlas por personagem
bychar = {}
for s in skills: bychar.setdefault(s['char'], []).append(s)
lines = ['# Arvore de skills (tools/skills_export.py). Fonte: Stage/SkillTree.kom (InitSkillTree<char>_<job>.lua, decifrado), Enum.stg, str_Skill@br.',
         '# skill <id> char=<id> job=<n> name=<br> lv=<req> sp=<custo> pre=<id,..|-> slot=<sp1|sp2|sp3|passiva|combo> atk=<atk de converted/chars|-> icon=<tex> u= v= w= h= base=<0|1> mana= cool= ui=<x>,<y> sid=<SID_nome>',
         '# base=1: ja aprendida (no); pre = TODOS os ids precisam estar aprendidos (OrCheck_PreList nao modelado). Pontos de skill por nivel [EST]: ver spp abaixo.',
         '# Ordem do arquivo = ordem da grade da tela skilltree (por char, job; base=1 fora da grade): combo, sp1, sp2, sp3, passiva; depois lv, id.',
         '# spp <nivel_min> <pontos_por_nivel>   [EST: nao ha tabela nos scripts do cliente; servidor decide]',
         'spp 1 1']
nic = 0
for cid in sorted(bychar):
    ORD = {'combo': 0, 'sp1': 1, 'sp2': 2, 'sp3': 3, 'sp4': 4, 'passiva': 5}
    lst = sorted([s for s in bychar[cid] if s['enable']], key=lambda s: (s['job'], s['base'], ORD[s['slot']], s['lv'], s['id']))
    atlas = {}; img = Image.new('RGBA', (CELL * COLS, CELL), (0, 0, 0, 0)); rows = 1
    cells = []
    for s in lst:
        if s['img'] and s['img'] not in atlas:
            p = find_icon(s['img'])
            if p: atlas[s['img']] = (len(atlas), load_dds(p).resize((CELL, CELL), Image.LANCZOS))
    rows = max(1, (len(atlas) + COLS - 1) // COLS)
    img = Image.new('RGBA', (CELL * COLS, CELL * rows), (0, 0, 0, 0))
    for n, (i, im) in atlas.items(): img.paste(im, ((i % COLS) * CELL, (i // COLS) * CELL))
    tex = 'icons_%d.tex' % cid
    open(os.path.join(OUT, tex), 'wb').write(b'GCT1' + struct.pack('<HHI', img.width, img.height, 0) + img.tobytes())
    nic += len(atlas)
    for s in lst:
        a = atlas.get(s['img'])
        u, v = ((a[0] % COLS) * CELL, (a[0] // COLS) * CELL) if a else (0, 0)
        lines.append('skill %d char=%d job=%d name=%s lv=%d sp=%d pre=%s slot=%s atk=%s icon=%s u=%d v=%d w=%d h=%d base=%d mana=%s cool=%s ui=%d,%d sid=%s' % (
            s['id'], s['char'], s['job'], s['name'], s['lv'], s['sp'], ','.join(map(str, s['pre'])) or '-', s['slot'],
            atk_for(s['char'], s['job'], s['slot']), tex if a else '-', u, v, CELL if a else 0, CELL if a else 0, int(s['base']),
            s['mana'], s['cool'], s['x'], s['y'], s.get('grp', '-') if False else s['sid']))
open(os.path.join(OUT, 'skills.txt'), 'w', encoding='utf-8', newline='\n').write('\n'.join(lines) + '\n')
print(len(skills), 'skills', len(bychar), 'chars', nic, 'icones')
