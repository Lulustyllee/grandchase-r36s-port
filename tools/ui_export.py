"""Exporta HUD e menus do GC a partir de extracted/ui_stg (ui.kom decifrado) e extracted/ui_tex (ui*.kom).
Gera converted/ui/*.tex (GCT1 fmt 0 RGBA8888), hud.txt, menus.txt e previews.
Uso: python tools/ui_export.py"""
import os, sys, re, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _uilib as U
from stg_ui import load
from PIL import Image, ImageDraw
import struct

ROOT = U.ROOT
STG = os.path.join(ROOT, 'extracted', 'ui_stg')
OUT = os.path.join(ROOT, 'converted', 'ui')
os.makedirs(OUT, exist_ok=True)
SW, SH = 1024, 768

HUD_CAPTION = """# HUD de dungeon do Grand Chase (build jul/2022). Fonte: Stage/UI/ui.kom/ui_game_overlay_ui.stg (decifrado) + ui_number.stg.
# Resolucao de referencia: 1024x768 (pixelvalue=1: coordenadas em pixels), y para baixo, origem no canto superior esquerdo.
# elem <id> <tex> <u> <v> <w> <h> <x> <y> <sw> <sh> <ancora> <vis>
#   tex = arquivo .tex em converted/ui (atlas 512x512 RGBA8888); u,v,w,h = retangulo em pixels do atlas;
#   x,y = posicao ABSOLUTA na tela (soma de window_x/y dos pais; ausente -> create_x/y); sw,sh = tamanho na tela (pode diferir de w,h = escala);
#   ancora = lt ct rt lc cc rc lb cb rb (grupo de topo mais proximo; o original escala 1024x768 para a janela);
#   vis = 1 se visivel por padrao (cadeia de pais com visible!=0); 0 = estado alternativo (personagem especifico, popups, etc.).
# text <id> <x> <y> <sw> <sh> <fontSize> <align> <vis>   (rotulos dinamicos; fonte NanumBarunGothicBold/NotoSans, sombra/outline)
# num <tipo> <tex> <u> <v> <cw> <ch> <passo_px> <dw> <dh>  (fonte de digitos: digito d em u + d*passo; desenhado em dw x dh)
# group <nome> <x> <y> <w> <h> <ancora>
"""

POS_ZERO = {'item_socket_management_dlg.window'}   # janela com posicao de runtime (400,300): ancorar no dialogo

def tex_key(idx):
    return idx[len('UI_TEXTURE_'):].lower()

def pos(n):
    x = n.get('window_x', n.get('create_x', 0)) or 0
    y = n.get('window_y', n.get('create_y', 0)) or 0
    return float(x), float(y)

def anchor(x, y, w, h):
    cx, cy = x + w / 2, y + h / 2
    a = 'l' if cx < SW / 3 else ('r' if cx > 2 * SW / 3 else 'c')
    b = 't' if cy < SH / 3 else ('b' if cy > 2 * SH / 3 else 'c')
    if a == 'c' and b == 'c':
        return 'cc'
    return a + b if False else (a + b)

def flatten(rootnode, force=frozenset(), only_groups=None, origin=(0, 0), expand=frozenset({'headup_display'}), hide=None):
    hide_re = re.compile(hide) if hide else None
    """Retorna (elems, texts, groups). Elemento = dict."""
    elems, texts, groups = [], [], []
    def rec(n, ox, oy, path, vis, grp, loc=None):
        name = str(n.get('name', n.get('type', '?'))).replace(' ', '_')
        p = path + [name]
        nx, ny = pos(n)
        if '.'.join(p) in POS_ZERO:
            nx = ny = 0
        ax, ay = ox + nx, oy + ny
        v = vis and (n.get('visible', 1) != 0 or n.get('name') in force)
        if loc is True: v = bool(vis)   # variante de idioma escolhida (@br, senao @us)
        elif loc is False: v = False
        if hide_re and hide_re.search('.'.join(p)):
            v = False
        w, h = n.get('width'), n.get('height')
        isstr = lambda t: isinstance(t, str) and t.startswith('UI_TEXTURE_')
        tex = n.get('def_tex_idx') if isstr(n.get('def_tex_idx')) else (n.get('loc_tex_idx') if isstr(n.get('loc_tex_idx')) else None)
        pre = 'def' if isstr(n.get('def_tex_idx')) else 'loc'
        if tex and w and h:
            u1, v1, u2, v2 = (n.get(pre + '_' + k) for k in ('tu1', 'tv1', 'tu2', 'tv2'))
            if None not in (u1, v1, u2, v2) and u2 > u1 and v2 > v1:
                elems.append(dict(id='.'.join(p), tex=tex, u=u1, v=v1, w=u2 - u1, h=v2 - v1, x=ax, y=ay,
                                  sw=w, sh=h, vis=int(v), grp=grp, color=n.get('color')))
        if n.get('type') == 'static' and w and h:
            st = n.get('sub', {}).get('static', {}) or {}
            texts.append(dict(id='.'.join(p), x=ax, y=ay, w=w, h=h, size=st.get('fontSize', 0), align=st.get('align', 0), vis=int(v)))
        nm = [str(c.get('name', '')) for c in n['children']]
        pick = '@br' if '@br' in nm else ('@us' if '@us' in nm else None)
        for c in n['children']:
            cn = str(c.get('name', ''))
            lc = None
            if cn in ('@br', '@us', '@kr', '@cn'):
                lc = (cn == pick) if pick else None
            rec(c, ax, ay, p, v, grp, lc)
    def add_group(c, bx, by, base_path, vis0, gname):
        cx, cy = pos(c)
        rec(c, bx, by, base_path, vis0, gname)
        cw, ch = c.get('width') or 0, c.get('height') or 0
        groups.append(dict(name=gname, x=bx + cx, y=by + cy, w=cw, h=ch, anc=anchor(bx + cx, by + cy, cw, ch)))
    for top in rootnode['children']:
        tx, ty = pos(top)
        tvis = (top.get('visible', 1) != 0)
        tname = str(top.get('name', 'scene')).replace(' ', '_')
        for c in (top['children'] or [top]):
            gname = str(c.get('name', c.get('type'))).replace(' ', '_')
            bx, by = (origin[0] + tx, origin[1] + ty) if c is not top else origin
            if gname in expand:
                cx, cy = pos(c)
                cvis = tvis and (c.get('visible', 1) != 0 or c.get('name') in force)
                for cc in c['children']:
                    sub = gname + '.' + str(cc.get('name', cc.get('type'))).replace(' ', '_')
                    if only_groups is not None and sub not in only_groups:
                        continue
                    add_group(cc, bx + cx, by + cy, [tname, gname], cvis, sub)
                continue
            if only_groups is not None and gname not in only_groups:
                continue
            add_group(c, bx, by, [tname], tvis, gname)
    ganc = {g['name']: g['anc'] for g in groups}
    for e in elems:
        e['anc'] = ganc.get(e['grp'], 'lt')
    return elems, texts, groups

# ---------- texturas ----------
used_tex = {}
unresolved = collections.Counter()
def need_tex(idx):
    k = tex_key(idx)
    fn = U.resolve(k)
    if not fn:
        unresolved[idx] += 1
        return None
    used_tex[k] = fn
    return k + '.tex'

def write_tex(k, fn):
    im = U.load_dds(fn)
    out = os.path.join(OUT, k + '.tex')
    open(out, 'wb').write(b'GCT1' + struct.pack('<HHI', im.width, im.height, 0) + im.tobytes())

_imgcache = {}
def timg(k):
    if k not in _imgcache:
        _imgcache[k] = U.load_dds(used_tex[k]) if k in used_tex else U.load_dds(U.resolve(k))
    return _imgcache[k]

def modulate(im, color):
    if color is None:
        return im
    c = int(color)
    a, r, g, b = (c >> 24) & 255, (c >> 16) & 255, (c >> 8) & 255, c & 255
    ch = im.split()
    return Image.merge('RGBA', (ch[0].point(lambda x: x * r // 255), ch[1].point(lambda x: x * g // 255),
                                ch[2].point(lambda x: x * b // 255), ch[3].point(lambda x: x * a // 255)))

def render(elems, out, bg=(96, 96, 96), size=(SW, SH), only_vis=True):
    canvas = Image.new('RGBA', size, bg + (255,))
    n = 0
    for e in elems:
        if only_vis and not e['vis']:
            continue
        k = tex_key(e['tex'])
        if not U.resolve(k):
            continue
        im = timg(k)
        crop = im.crop((int(e['u']), int(e['v']), int(e['u'] + e['w']), int(e['v'] + e['h'])))
        if (e['sw'], e['sh']) != crop.size:
            crop = crop.resize((max(1, int(e['sw'])), max(1, int(e['sh']))), Image.BILINEAR)
        crop = modulate(crop, e.get('color'))
        canvas.alpha_composite(crop, (int(round(e['x'])), int(round(e['y'])))) if 0 <= e['x'] < size[0] and 0 <= e['y'] < size[1] else None
        n += 1
    canvas.convert('RGB').save(out)
    return n

def fmt_elem(e):
    f = lambda x: ('%g' % x)
    return 'elem %s %s.tex %s %s %s %s %s %s %s %s %s %d' % (e['id'], tex_key(e['tex']), f(e['u']), f(e['v']), f(e['w']), f(e['h']),
                                                              f(round(e['x'], 1)), f(round(e['y'], 1)), f(e['sw']), f(e['sh']), e['anc'], e['vis'])

def numbers():
    r = load(os.path.join(STG, 'ui_number.stg'))
    lst = r['sub'].get('number_list') or r
    out = []
    for n in lst['children']:
        tex = n.get('tex_idx')
        if not tex or not U.resolve(tex_key(tex)):
            continue
        out.append(dict(type=n['type'], tex=tex, u=n['tu1'] * 512, v=n['tv1'] * 512, cw=(n['tu2'] - n['tu1']) * 512,
                        ch=(n['tv2'] - n['tv1']) * 512, step=n['offset'] * 512, dw=n['width'], dh=n['height']))
    return out

def write_txt(path, caption, blocks, nums=None):
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write(caption)
        for title, (elems, texts, groups) in blocks:
            f.write('\n# ===== %s =====\nscreen %s\n' % (title, title))
            for g in groups:
                f.write('group %s %g %g %g %g %s\n' % (g['name'], g['x'], g['y'], g['w'], g['h'], g['anc']))
            for e in elems:
                if need_tex(e['tex']):
                    f.write(fmt_elem(e) + '\n')
            for t in texts:
                f.write('text %s %g %g %g %g %s %s %d\n' % (t['id'], t['x'], t['y'], t['w'], t['h'], t['size'], t['align'], t['vis']))
        if nums:
            f.write('\n# ===== fontes numericas (ui_number.stg) =====\n')
            for n in nums:
                need_tex(n['tex'])
                f.write('num %s %s.tex %g %g %g %g %g %g %g\n' % (n['type'], tex_key(n['tex']), round(n['u'], 1), round(n['v'], 1),
                                                                round(n['cw'], 1), round(n['ch'], 1), round(n['step'], 2), n['dw'], n['dh']))

def stg(name):
    return load(os.path.join(STG, name))

# ---------------- HUD ----------------
HIDE_BASE = (r'\.SpGauge\.|\.char_face\d+$|headup_display_pet_|headup_disable_pet|\.saving_gauge|\.death_kill|\.rank$|'
             r'headup_display_mp_gauge_ex$|headup_display_mp_ex_|headup_display_mp_gather|headup_display_main_part_4|\.lock_mp4_mark|\.hotkey_\((1|2|3|4)\)$|'
             r'headup_black_mp|skill_type1|headup_item_cursor|bg_remain_special|text_next_tag')
def curated(r, char=0):
    force = frozenset({'headup_display_char%d' % char, 'headup_display_main_part'})
    groups = {'short_cut_slot', 'headup_display.my_head', 'headup_display.on_game_exp_bar'}
    return flatten(r, force=force, only_groups=groups, hide=HIDE_BASE + r'|\.headup_display_char(?!%d$)\d+$' % char)

def hud():
    r = stg('ui_game_overlay_ui.stg')
    nums = numbers()
    allh = flatten(r)
    blocks = [('dungeon_hud_base_elesis', curated(r, 0)), ('game_overlay_ui_completo', allh)]
    write_txt(os.path.join(OUT, 'hud.txt'), HUD_CAPTION, blocks, nums)
    scene = r
    variants = {
        'hud_preview_boss.png': (None, {'boss_hp_bar0', 'boss_alram', 'limited_time'},
            {'boss_hp_bar0', 'boss_alram', 'limited_time'}),
        'hud_preview_dungeon_result.png': (None, {'combo_ui_s6', 'player_rank'}, {'headup_display.combo_ui_s6', 'headup_display.player_rank'}),
        'hud_preview_gate.png': (None, {'system_monster_gate_count', 'subject_list', 'minimap'}, {'system_monster_gate_count', 'subject_list', 'minimap'}),
        'hud_preview_continue.png': (None, {'continue_box', 'continue_box2'}, {'continue_box', 'continue_box2'}),
        'hud_preview_result.png': (None, {'game_result'}, {'game_result'}),
        'hud_preview_questresult.png': (None, {'quest_result_s3'}, {'quest_result_s3'}),
        'hud_preview_countdown.png': (None, {'quest_count_down_3', 'stage_load_complete_sign', 'now_loading'},
            {'quest_count_down_3', 'stage_load_complete_sign', 'now_loading', 'dungeonLoadingTip', 'loading_state_back'}),
        'hud_preview_loading.png': (None, {'dungeonLoadingTip', 'loading_tip_back', 'loading_tip_icon', 'dun_loading_egde0', 'dun_loading_egde1', 'dun_loading_egde2', 'dun_loading_egde3'},
            {'dungeonLoadingTip', 'loading_tip_back', 'loading_tip_icon', 'dun_loading_egde0', 'dun_loading_egde1', 'dun_loading_egde2', 'dun_loading_egde3', 'loading_state_bar0', 'loading_state_back'}),
    }
    for ch in (0, 1, 2, 3, 5, 9, 19):
        el, _, _ = curated(r, ch)
        fn = 'hud_preview.png' if ch == 0 else 'hud_preview_char%d.png' % ch
        print(fn, render(el, os.path.join(OUT, fn)), 'elementos desenhados')
    for fn, (_, force, groups) in variants.items():
        el, _, _ = flatten(r, force=frozenset(force), only_groups=groups)
        cnt = render(el, os.path.join(OUT, fn))
        print(fn, cnt, 'elementos desenhados')
    # preview das fontes numericas
    sheet = Image.new('RGBA', (1024, 24 * len(nums) + 10), (96, 96, 96, 255))
    d = ImageDraw.Draw(sheet)
    for i, n in enumerate(nums):
        k = tex_key(n['tex'])
        im = timg(k)
        d.text((4, 24 * i + 8), n['type'][:22], fill=(255, 255, 0, 255))
        for dg in range(10):
            c = im.crop((int(round(n['u'] + dg * n['step'])), int(round(n['v'])), int(round(n['u'] + dg * n['step'] + n['cw'])), int(round(n['v'] + n['ch']))))
            c = c.resize((max(1, int(n['dw'])), max(1, int(n['dh']))), Image.BILINEAR)
            sheet.alpha_composite(c, (170 + dg * (int(n['dw']) + 4), 24 * i + 2))
    sheet.convert('RGB').save(os.path.join(OUT, 'numbers_preview.png'))
    return allh

# ---------------- MENUS ----------------
MENUS = collections.OrderedDict([
    ('login_titulo', [('ui_login_scene.stg', None)]),
    ('servidor_canal', [('ui_scene_server.stg', None)]),
    ('selecao_personagem', [('ui_scene_char_select.stg', None)]),
    ('mapa_mundi', [('ui_scene_worldmap.stg', None), ('ui_worldmap_container.stg', None)]),
    ('sala_dungeon', [('ui_room_sceneS6.stg', None)]),
    ('loading', [('ui_loading_scene.stg', None)]),
    ('menu_esc', [('ui_esc_menu.stg', None)]),
    ('meu_info', [('ui_my_info_scene.stg', None)]),
    ('mensagem', [('ui_message_box.stg', None)]),
    ('inventario', [('ui_ongame_inven.stg', None)]),
    ('loja', [('ui_gp_shop_scene.stg', None)]),
    # sistemas secundarios (telas originais)
    ('cartas_livro', [('ui_monster_card_book.stg', None)]),
    ('cartas_fusao', [('ui_monster_card_compose.stg', None)]),
    ('socket', [('ui_item_socket_management_dlg.stg', None)]),
    ('cartas_auto', [('ui_card_auto_equip_dlg.stg', None)]),
    ('runas', [('ui_rune_enchant_dlg.stg', None)]),
    ('forja', [('ui_new_forge.stg', None)]),
    ('chase', [('ui_chase_skilltree_dlg.stg', None)]),
    ('colecao', [('ui_collection_wnd.stg', None)]),
    ('coordi_colecao', [('ui_char_collection_dlg.stg', None)]),
    ('diaria', [('ui_dailyquest_dlg.stg', None)]),
    ('growth', [('ui_growth_mission_dlg.stg', None)]),
    ('presenca', [('ui_attendance_calendar.stg', None)]),
    ('gacha', [('ui_gacha_pong_dlg.stg', None)]),
    ('hero_dungeon', [('ui_hero_dungeon_dlg_s6.stg', None)]),
    ('vip', [('ui_vip_reward.stg', None)]),
])
def menus():
    blocks = []
    data = {}
    for scr, files in MENUS.items():
        el_all, tx_all, gr_all = [], [], []
        for f, _ in files:
            r = stg(f)
            el, tx, gr = flatten(r)
            # decide origem: raiz do container (ex.: worldmap_container) ja inclui pos
            el_all += el; tx_all += tx; gr_all += gr
        blocks.append((scr, (el_all, tx_all, gr_all)))
        data[scr] = el_all
    cap = HUD_CAPTION.replace('HUD de dungeon do Grand Chase (build jul/2022). Fonte: Stage/UI/ui.kom/ui_game_overlay_ui.stg (decifrado) + ui_number.stg.',
                              'Menus do Grand Chase (build jul/2022). Fonte: Stage/UI/ui.kom/ui_*.stg (decifrados). Uma secao "screen" por tela.')
    write_txt(os.path.join(OUT, 'menus.txt'), cap, blocks)
    for scr, el in data.items():
        print('menus_preview_%s.png' % scr, render(el, os.path.join(OUT, 'menus_preview_%s.png' % scr)), 'elementos')

if __name__ == '__main__':
    hud()
    menus()
    for k, fn in sorted(used_tex.items()):
        write_tex(k, fn)
    print('texturas exportadas:', len(used_tex))
    print('nao resolvidas:', dict(unresolved))
