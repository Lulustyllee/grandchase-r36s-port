#!/usr/bin/env python3
"""Troca so os NOMES (en -> pt-BR) nos .txt de converted/ cujos exportadores tambem refazem modelos/texturas:
items, potions, coordi, cash_items, pets, skills, sysitems (items e strings) e chars/*/char.txt. Nao muda ids, ordem nem outros campos.
Mesmo resultado que os exportadores ja editados. Idempotente. Uso: python tools/ptbr_patch.py"""
import glob, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _br
CV = os.path.join(_br.ROOT, 'converted')
N = _br.items(); EN = {int(k): v.strip() for k, v in _br.us('.str_ItemName').items() if k.isdigit()}
SK = _br.br('.str_Skill')

def patch(rel, fn):
    p = os.path.join(CV, rel); raw = open(p, 'rb').read().decode('utf-8'); nl = '\r\n' if '\r\n' in raw else '\n'
    L = raw.replace('\r\n', '\n').split('\n'); O = [l if l.startswith('#') else fn(l) for l in L]
    if O != L: open(p, 'wb').write(nl.join(O).encode('utf-8'))
    print('%-28s %6d linhas, %6d trocadas' % (rel, len(L) - 1, sum(a != b for a, b in zip(L, O))))

def positional(kw, tag):          # "<kw> <id> <nome> ..."
    def f(l):
        m = re.match(kw + r' (\d+) (\S+)(.*)$', l)
        if not m: return l
        i = int(m[1]); nm = _br.token(N[i]) if i in N else m[2]; rest = re.sub(r' tag=\S+$', '', m[3])
        return '%s %d %s%s%s' % (kw, i, nm, rest, _br.shop_tag(EN.get(i, m[2])) if tag else '')
    return f
def setname(l, nm): return re.sub(r' name=\S+', lambda _: ' name=' + nm, l, count=1)

COORDI_US = {}
def coordi(l):
    m = re.match(r'set (\d+) .*? parts=(\S+)', l)
    if not m: return l
    i = int(m[1]); nm = N.get(i) or N.get(int(m[2].split(',')[0].split(':')[1]) * 10)
    return setname(l, _br.token(nm)) if nm else l
def pet(l):
    m = re.match(r'pet .* item=(\d+)', l); nm = N.get(int(m[1])) if m else None
    return setname(l, _br.pet(nm)) if nm else l

def skill_titles():               # SID -> TitleID, das mesmas arvores que skills_export le
    T = {}
    for fn in sorted(glob.glob(os.path.join(_br.ROOT, 'extracted/skilltree/InitSkillTree*.lua'))):
        t = open(fn, encoding='latin-1').read(); t = re.sub(r'--\[\[.*?--\]\]', '', t, flags=re.S); t = re.sub(r'--[^\n]*', '', t)
        for p in re.split(r'(?<![A-Za-z_])ID\s*=\s*(?=SID_)', t)[1:]:
            m = re.search(r'(?<![A-Za-z_])TitleID\s*=\s*([^,\n]+)', p); c = re.search(r'(?<![A-Za-z_])CharType\s*=\s*(-?\d+)', p); j = re.search(r'(?<![A-Za-z_])Promotion\s*=\s*(-?\d+)', p)
            if m: T.setdefault((re.match(r'\w+', p)[0], c[1] if c else '-1', str(max(int(j[1]), 0)) if j else '0'), []).append(m[1].strip())
    return T
ST = skill_titles()
def skill(l):
    m = re.match(r'skill \d+ char=(-?\d+) job=(\d+) .* sid=(\w+)', l)
    if not m: return l
    ts = ST.get((m[3], m[1], m[2]), []); us = _br.us('.str_Skill'); cur = re.search(r' name=(\S+)', l)[1]
    ts = [t for t in ts if cur in (us.get(t, '').replace(' ', '_'), _br.token(us.get(t, '')), _br.token(SK.get(t, '')))] or ts
    if len({SK.get(t) for t in ts}) > 1: print('  titulo ambiguo', m[3], ts)
    return setname(l, _br.token(SK[ts[0]])) if ts and SK.get(ts[0]) else l

def ui_names():                   # nomes de personagem/dungeon pre-renderizados (lbl_nc_*, lbl_nd_*) e a largura/posicao deles em screens_rt.txt
    import ui_flow as F
    D = F.br_dungeons(); miss = set()
    def line(l):
        m = re.match(r'(IV char|IVS dungeon) (\S+) lbl_(\S+)\.tex 0 0 (\d+) (\d+) (\S+) (\S+) \d+ \d+$', l)
        if not m or not m[3].startswith(('nc_', 'nd_')): return l
        nm = _br.CHARS[int(m[2])] if m[1] == 'IV char' else D.get(m[2])
        if not nm: miss.add(m[2]); return l
        tw, th, x, y = int(m[4]), int(m[5]), float(m[6]), float(m[7])
        h = next(h for h in range(8, 200) if int(max(12, int(h * 0.6)) * 1.5) + 6 == th)
        return '%s %s %s' % (m[1], m[2], F._name_tex(m[3], nm, x + tw / 2, y - (h - th) / 2, 0, h))
    patch('ui/screens_rt.txt', line)
    def dl(l):
        p = l.split(None, 4)
        return ' '.join(p[:4] + [D[p[1]]]) if len(p) == 5 and p[0] == 'DG' and p[1] in D else l
    patch('ui/dungeon_list.txt', dl); print('texturas de nome', len(F._NAME_DONE), 'sem nome br', sorted(miss))

def main():
    patch('items/items.txt', positional('item', True)); patch('items/potions.txt', positional('potion', False))
    patch('coordi/cash_items.txt', positional('cash', True)); patch('coordi/coordi.txt', coordi)
    patch('pets/pets.txt', pet); patch('skills/skills.txt', skill); patch('sysitems/items.txt', positional('item', False))
    import sys_icons_export as SI
    print('strings', SI.strings(os.path.join(CV, 'sysitems', 'strings.txt')))
    for d in sorted(os.listdir(os.path.join(CV, 'chars'))):
        m = re.match(r'(\d+)(_\d+)?$', d)
        if m and int(m[1]) < 20 and os.path.exists(os.path.join(CV, 'chars', d, 'char.txt')):
            patch('chars/%s/char.txt' % d, lambda l: 'name ' + _br.CHARS[int(m[1])] if l.startswith('name ') else l)
    ui_names()
if __name__ == '__main__': main()
