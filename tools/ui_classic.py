"""Telas no estilo 'Classic' (loja, inventario, skilltree, missoes + barra inferior) a partir dos .stg originais.
Gera/substitui blocos em converted/ui/screens_rt.txt (S loja, S inventario, S skilltree, S missoes) + atlas cl_<tela>.tex + previews build/ui_prev/.
Uso: python tools/ui_classic.py   (precisa de ui_texmap.py rodado: converted/ui/texmap.txt)   Gramatica: docs/ui.md."""
import os, sys, re, shutil
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _cl
from _cl import OUT, ROOT, flat, find
from _clscr import Scr
import _clscr
from PIL import Image
PREV = os.path.join(ROOT, 'build', 'ui_prev'); os.makedirs(PREV, exist_ok=True)
WHITE = (255, 255, 255, 255); GOLD = (255, 224, 90, 255); LBL = (226, 232, 245, 255); DIM = (150, 165, 195, 255)

def un(n, pre):
    """(key,u,v,w,h) do estado pre do no (ou None)"""
    k = _cl.texkey(n.get(pre + '_tex_idx'))
    a = [n.get(pre + '_' + q) for q in ('tu1', 'tv1', 'tu2', 'tv2')]
    if not k or None in a or a[2] <= a[0] or a[3] <= a[1]: return None
    return (k, a[0], a[1], a[2] - a[0], a[3] - a[1])
def states(n):
    return (un(n, 'def'), un(n, 'hov') or un(n, 'sel'), un(n, 'sel') or un(n, 'act'))
def byp(els, suffix):
    return [e for e in els if e['path'].endswith(suffix)]
def one(els, suffix):
    r = byp(els, suffix)
    if not r: raise KeyError(suffix)
    return r[0]

CASH = lambda: _cl.stg('ui_cash_shop_scene.stg')['children'][0]
PORT = ['user_info_elisis', 'user_info_lire', 'user_info_arme', 'user_info_las', 'user_info_ryan', 'user_info_ronan', 'user_info_amy', 'user_info_jin'] + ['user_info_%d' % i for i in range(8, 20)]

def frame(S, els, exit_btn=True, chat=True):
    """moldura da janela principal: fundo gc_bg, barra de chat, botoes de janela, Sair"""
    S.els(els, keep=lambda e: e['path'].startswith('cash_shop_scene.main_frame.main_frame_') or (chat and '.back_body.' in e['path'] and e['path'].startswith('cash_shop_scene.main_frame')))
    if exit_btn:
        n = find(CASH(), 'btn_exit')
        st = states(n)
        S.P('fechar', 926, 28, 92, 33, (st[0], st[1], st[2]))
        S.T('Sair', 952, 28, 62, 33, 17, WHITE, 'c', outline=(5, 40, 80, 255))
        S.O('fechar', 'back')

def bottom_bar(S, els, shortcuts=True, sample=True):
    """barra inferior comum (ui_cash_shop_scene.bottomButtons): retrato, Lv/nome, EXP, VP/GP/pontos, 9 atalhos"""
    keep = lambda e: e['path'].startswith('cash_shop_scene.bottomButtons.') and (e['path'].endswith(('.bg', '.vsper', '.vsper_(1)')))
    S.els(els, keep=keep)
    # divisorias (vsper) nao tem textura propria no cache de nomes: desenhar fio
    for x in (360, 600): S.solid((10, 20, 34, 200), x, 728, 2, 34)
    # retrato (IV char) -- icones do lobby como no layout original (charIcons 38x38)
    for i, nm in enumerate(PORT):
        r = byp(els, 'charIcons.' + nm)
        if r:
            e = r[0]; _cl.write_tex(e['key'])
            S.ops.append(dict(k='I', key=e['key'], u=e['u'], v=e['v'], w=e['w'], h=e['h'], x=10, y=726, sw=38, sh=38, var='char', val=i))
    S.T('EXP', 56, 744, 36, 18, 12, (200, 214, 240, 255), 'l')
    S.D('barra_nivel', 56, 723, 42, 20, 'Lv.21' if sample else None, WHITE, 13)
    S.D('barra_nome', 98, 723, 140, 20, 'Kovuzera' if sample else None, WHITE, 13)
    bg = one(els, 'expSlider.bg'); fill = one(els, 'expSlider.area.image')
    S.I(bg['key'], bg['u'], bg['v'], bg['w'], bg['h'], 128.5, 748, 211, 14)
    S.misc.append('BAR barra_exp 130.5 750 120 10 %s.tex %g %g %g %g' % (fill['key'], fill['u'], fill['v'], fill['w'], fill['h']))
    S.D('barra_exp', 128.5, 747, 211, 16, '13.8%' if sample else None, WHITE, 11, 'c')
    # recursos
    for nm, x, y in (('vp', 375, 732), ('gp', 494, 732)):
        e = one(els, 'ResourceGroup.%s.icon' % nm); S.I(e['key'], e['u'], e['v'], e['w'], e['h'], x, y + 1, 20, 18)
    e = one(els, 'ResourceGroup.point.icon'); S.I(e['key'], e['u'], e['v'], e['w'], e['h'], 376, 754, 18, 18)
    e = one(els, 'ResourceGroup.herocoin.icon'); S.I(e['key'], e['u'], e['v'], e['w'], e['h'], 494, 754, 18, 18)
    S.D('barra_vp', 398, 731, 90, 20, '600' if sample else None, WHITE, 13)
    S.D('barra_pt', 398, 753, 90, 20, '1.000' if sample else None, WHITE, 13)
    S.D('barra_gp', 517, 731, 100, 20, '68.214' if sample else None, WHITE, 13)
    S.D('barra_gem', 517, 753, 100, 20, '0' if sample else None, WHITE, 13)
    if shortcuts:
        order = [('inventory', 'inventario', 'goto inventario'), ('skilltree', 'skilltree', 'goto skilltree'), ('mission', 'missoes', 'goto missoes'),
                 ('shop', 'loja', 'goto loja'), ('forge', 'forja', 'goto forja'), ('collection', 'colecao', 'goto colecao_titulo'),
                 ('guild', 'sistemas', 'goto sistemas'), ('gacha', 'gacha', 'goto gacha'), ('menu', 'menu', 'goto menu_esc')]
        for k, nm, act in order:
            b = one(els, 'buttons.btn_' + k); im = one(els, 'buttons.btn_' + k + '.img')
            hv = un(b['node'], 'hov')
            # tile de hover atras + icone na frente (duas partes do mesmo botao)
            S.P('bar_' + nm, b['x'], b['y'], 45, 45, (None, hv, hv))
            S.P('bar_' + nm, im['x'], im['y'], 36, 36, ((im['key'], im['u'], im['v'], im['w'], im['h']), (im['key'], im['u'], im['v'], im['w'], im['h']), None))
            S.O('bar_' + nm, act)
            S.F('bar_' + nm)

def btn9(S, els, prefix, x0=None, label=None, size=17, color=WHITE, outline=None, name=None):
    """botao 9-slice (sizingbox): cada pedaco vira uma parte P do mesmo botao (estados def/hov do .stg)"""
    parts = [e for e in els if e['path'].startswith(prefix + '.') and e['path'].count('.') == prefix.count('.') + 1 and e['key']]
    for e in parts:
        st = states(e['node'])
        S.P(name, e['x'], e['y'], e['sw'], e['sh'], st)
    return parts

# ------------------------------------------------------------------ LOJA (ui_cash_shop_scene.stg)
M4 = 'mission_04'
C = 'cash_shop_scene.'
def tab3(S, x, y, w, kind, var=None, val=None):
    """aba do topo: esquerda 17 + miolo esticado + direita 28 (arte mission_04); kind: n normal, h hover, a ativa"""
    if kind == 'a': L, M, R, h = (0, 279, 17), (12, 279, 5), (24, 279, 29), 34
    elif kind == 'h': L, M, R, h = (51, 245, 17), (65, 245, 3), (77, 245, 28), 31
    else: L, M, R, h = (51, 211, 17), (66, 211, 2), (77, 211, 28), 31
    kw = dict(var=var, val=val)
    S.I(M4, L[0], L[1], L[2], h, x, y, 17, h, **kw)
    S.I(M4, M[0], M[1], M[2], h, x + 17, y, w - 17 - 29, h, **kw)
    S.I(M4, R[0], R[1], R[2], h, x + w - 29, y, 29, h, **kw)
def tab3_hover(S, name, x, y, w):
    S.P(name, x, y, 17, 31, (None, (M4, 51, 245, 17, 31), (M4, 51, 245, 17, 31)))
    S.P(name, x + 17, y, w - 46, 31, (None, (M4, 65, 245, 3, 31), (M4, 65, 245, 3, 31)))
    S.P(name, x + w - 29, y, 29, 31, (None, (M4, 77, 245, 28, 31), (M4, 77, 245, 28, 31)))
def tab_small(S, x, y, kind, var=None, val=None, w=67):
    """aba pequena (Category1/2): normal (108,55) ativa (158,55); 23 de altura"""
    u = 158 if kind == 'a' else 108
    kw = dict(var=var, val=val)
    S.I(M4, u, 55, 10, 23, x, y, 10, 23, **kw); S.I(M4, u + 10, 55, 3, 23, x + 10, y, w - 20, 23, **kw); S.I(M4, u + 13, 55, 10, 23, x + w - 10, y, 10, 23, **kw)

SHOP_ICONS = [  # (botao, aba engine, glifo (coluna,linha) em mission_04 u=304+26c v=1+26r, rotulo)
    ('tab_gp', 'gp', (4, 0)), ('tab_weapon', 'weapon', (0, 0)), ('tab_armor', 'armor', (7, 0)), ('tab_set', 'set', (0, 1)),
    ('tab_accessory', 'accessory', (1, 0)), ('tab_training', 'training', (2, 0)), ('tab_pet', 'pet', (5, 0)), ('tab_petitem', 'petitem', (6, 0))]

def glyph(c, r, tint=True):
    im = _cl.atlas(M4).crop((304 + 26 * c, 1 + 26 * r, 304 + 26 * c + 25, 1 + 26 * r + 25))
    return _cl.tint(im, 0xff0d212b) if tint else im

def loja():
    S = Scr('loja'); r = CASH()
    mon = ['cash_shop_scene.Main.ScrollView.view.content.item_(%d).priceGroup.%s' % (i, m) for i in range(12) for m in ('moneyTypeGP', 'moneyTypePoint', 'moneyTypeCash')]
    els = flat(r, show=['cash_shop_scene.Main', 'cash_shop_scene.ShopCharBox.toggle_mine.Active'] + mon, hide=['cash_shop_scene.Main_Rune'])
    frame(S, els)
    # --- abas do topo (Loja de Itens / Visual / Loja GP / Loja de Pontos): IV shop_top 0..3 = aba ativa
    tops = [('top_itens', 'itens', 'Loja de Itens', 14), ('top_visual', 'visual', 'Visual', 226), ('top_gp', 'gp', 'Loja GP', 436), ('top_pontos', 'pontos', 'Loja de Pontos', 648)]
    for i, (b, a, t, x) in enumerate(tops):
        tab3(S, x, 36, 220, 'n'); tab3(S, x, 33, 220, 'a', 'shop_top', i)
    for i, (b, a, t, x) in enumerate(tops):
        tab3_hover(S, b, x, 36, 220); S.T(t, x + 17, 33, 220 - 46, 31, 21, WHITE, 'c'); S.O(b, 'shop_top ' + a)
    S.F(*[t[0] for t in tops])
    # --- abas de icones (Category1): IV shop_aba 0..7 = aba ativa
    for i, (b, a, (gc, gr)) in enumerate(SHOP_ICONS):
        x = 15 + 67.5 * i
        tab_small(S, x, 73, 'n')
        S.ops.append(dict(k='B', img=glyph(gc, gr), x=x + 21, y=73, sw=25, sh=25, var=None, val=None))
        tab_small(S, x, 73, 'a', 'shop_aba', i)
        S.ops.append(dict(k='B', img=glyph(gc, gr, False), x=x + 21, y=73, sw=25, sh=25, var='shop_aba', val=i))
        S.P(b, x, 73, 67, 23, (None, None, None)); S.O(b, 'shop_tab ' + a)
    S.F(*[s[0] for s in SHOP_ICONS])
    # --- painel da lista (Main)
    M = C + 'Main.'
    S.els(els, keep=lambda e: e['path'].startswith(M + 'background.'))
    S.els(els, keep=lambda e: e['path'].startswith(M + 'ScrollView.bg.'))
    # faixa "Todos" (Category2): posicao fixa (o .stg so traz o ponto de animacao)
    tb = {n: one(els, 'Category2.TabBG.' + n) for n in ('left_top', 'top', 'right_top')}
    S.I(M4, tb['left_top']['u'], tb['left_top']['v'], 10, 28, 16, 102); S.I(M4, tb['top']['u'], tb['top']['v'], 8, 28, 26, 102, 591, 28)
    S.I(M4, tb['right_top']['u'], tb['right_top']['v'], 10, 28, 617, 102)
    S.I(M4, 55, 1, 10, 28, 16, 102); S.I(M4, 65, 1, 8, 28, 26, 102, 47, 28); S.I(M4, 73, 1, 10, 28, 73, 102)
    S.T('Todos', 16, 102, 67, 28, 15, WHITE, 'c')
    ITEM = re.compile(r'item_\((\d+)\)')
    cards = {}
    for e in els:
        m = ITEM.search(e['path'])
        if not m or not e['path'].startswith(M + 'ScrollView.view.content') or int(m.group(1)) > 11: continue
        i = int(m.group(1)); rest = e['path'].split(m.group(0) + '.', 1)[-1]
        if rest == 'bg': cards[i] = (e['x'], e['y'])
    skip = ('btnPresent', 'btnZZim', 'btn_preview', 'sale_goods', 'setgoods', 'icon_limit_char', 'item_img', 'icon_time')
    def keepcard(e):
        m = ITEM.search(e['path'])
        if not m or not e['path'].startswith(M + 'ScrollView.view.content') or int(m.group(1)) > 11: return False
        if any(k in e['path'] for k in skip): return False
        return True
    for i in range(12):
        sel = [e for e in els if e['vis'] or 'moneyType' in e['path']]
        for e in els:
            m = ITEM.search(e['path'])
            if not m or int(m.group(1)) != i or not keepcard(e): continue
            if 'moneyType' in e['path']:
                var = 'shop_moeda'; val = 0 if 'GP' in e['path'] else (2 if 'Point' in e['path'] else 1)
                if val == 1 and False: continue
                _cl.write_tex(e['key']); S.I(e['key'], e['u'], e['v'], e['w'], e['h'], e['x'], e['y'], e['sw'], e['sh'], var=var, val=val)
            elif e['vis']:
                S.els([e])
    for i in range(12):
        x, y = cards[i]
        S.P('shop%d' % i, x, y, 302, 64, (None, None, None)); S.O('shop%d' % i, 'buy')
        S.eqs.append(('shop%d' % i, 'any', x - 2, y - 2, 60, 60))
        S.D('shop_nome%d' % i, x + 65.6, y + 1.3, 225, 23); S.D('shop_preco%d' % i, x + 115, y + 35, 70, 20)
    S.F(*['shop%d' % i for i in range(12)])
    # busca + paginacao
    S.els(els, keep=lambda e: e['path'].startswith(M + 'search_bar.'))
    S.T('Escreva o nome do item', 26, 563, 220, 20, 12, (150, 165, 190, 255), 'l', bold=False)
    for k, nm, act in (('btn_first', 'pg_first', 'shop_page first'), ('btn_prev', 'pg_prev', 'inv_page -1'), ('btn_next', 'pg_next', 'inv_page 1'), ('btn_last', 'pg_last', 'shop_page last')):
        e = one(els, 'PageControl.' + k); st = states(e['node']); S.P(nm, e['x'], e['y'], e['sw'], e['sh'], st); S.O(nm, act); S.F(nm)
    S.els(els, keep=lambda e: e['path'].startswith(M + 'PageControl.bg.'))
    S.D('shop_pagina', 440, 564, 70, 23, '1 / 1', WHITE, 13, 'c')
    # --- painel do personagem (ShopCharBox)
    B = C + 'ShopCharBox.'
    S.els(els, keep=lambda e: e['path'].startswith(B + 'background.'))
    S.els(els, keep=lambda e: e['path'].startswith(B + 'Equip.') and e['path'].endswith('.item_layer'))
    S.D('preview_char', 690, 84, 250, 310)
    # slots de equipamento (EQ): armadura 0..5 = elmo armadura calca luva bota manto; arma; acessorios
    arm = sorted([e for e in els if '.ArmorGroup.armorbox_item_(' in e['path'] and e['path'].endswith('.item_layer')], key=lambda e: e['y'])
    wep = sorted([e for e in els if '.WeaponGroup.' in e['path'] and e['path'].endswith('.item_layer')], key=lambda e: e['x'])
    acc = sorted([e for e in els if '.AccesoryGroup.armorbox_item_(' in e['path'] and e['path'].endswith('.item_layer')], key=lambda e: (e['y'], e['x']))
    sl = ['elmo', 'armadura', 'calca', 'luva', 'bota', 'manto']
    for i, e in enumerate(arm[:6]): S.eqs.append(('eq%d' % i, sl[i], e['x'], e['y'], e['sw'], e['sh']))
    S.eqs.append(('eq6', 'arma', wep[0]['x'], wep[0]['y'], wep[0]['sw'], wep[0]['sh']))
    for i, e in enumerate(acc[:5]): S.eqs.append(('eq%d' % (7 + i), 'acessorio', e['x'], e['y'], e['sw'], e['sh']))
    S.F(*['eq%d' % i for i in range(12)])
    for i in range(12): S.O('eq%d' % i, 'equip')
    # checar meu item + remover item
    tm = one(els, 'toggle_mine.Active'); S.I(tm['key'], tm['u'], tm['v'], tm['w'], tm['h'], 657, 403, 30, 30)
    S.T('Checar meu Item', 692, 406, 150, 24, 14, (150, 165, 190, 255), 'l')
    bu = [e for e in els if e['path'].startswith(B + 'btnUnequip.') and e['key']]
    for e in bu: S.P('remover', e['x'], e['y'], e['sw'], e['sh'], states(e['node']))
    S.T('Remover Item', 653, 435, 167, 38, 16, WHITE, 'c', outline=(8, 60, 70, 255)); S.O('remover', 'preview_clear'); S.F('remover')
    # status
    G = B + 'gradeGroup.'
    S.els(els, keep=lambda e: e['path'].startswith(G + 'gradeGroupMin.') and 'LeftText' not in e['path'])
    S.els(els, keep=lambda e: e['path'].startswith(G + 'titleBG.'))
    for gi in range(18):
        ge = one(els, 'gradeABC.grade%d' % gi); S.I(ge['key'], ge['u'], ge['v'], ge['w'], ge['h'], 933, 481, 36, 36, var='rank_grau', val=gi) if True else None
    gt = one(els, 'gradeGroup.grade_title'); S.I(gt['key'], gt['u'], gt['v'], 18, gt['h'], gt['x'], gt['y'], 18, gt['sh'])
    S.T('Status', 676, 484, 100, 24, 15, WHITE, 'l')
    for i, t in enumerate(('Ataque Total', 'Ataque', 'Defesa', 'HP')):
        S.T(t, 663, 518 + 17 * i, 150, 17, 13, (235, 240, 250, 255), 'l')
    for i, (n, v) in enumerate((('stat_total', '7986'), ('stat_atk', '3988'), ('stat_def', '2213'), ('stat_hp', '678'))):
        S.D(n, 875, 518 + 17 * i, 100, 17, v, WHITE, 13)
    # --- carrinho / comprar / carregar VP (Bottom)
    Bt = C + 'Bottom.'
    S.els(els, keep=lambda e: e['path'].startswith(Bt + 'BG.') or e['path'].startswith(Bt + 'ZZimRoot.BG2') or e['path'].startswith(Bt + 'VPGroup.') and 'btnVP' not in e['path'])
    S.els(els, keep=lambda e: e['path'].startswith(Bt + 'ZZimRoot.rects.'))
    S.T('Carrinho', 42, 626, 120, 22, 15, (140, 152, 175, 255), 'l')
    for e in [e for e in els if e['path'].startswith(Bt + 'ZZimRoot.btnBuy.') and e['key']]: S.P('comprar', e['x'], e['y'], e['sw'], e['sh'], states(e['node']))
    S.T('Comprar', 656, 650, 121, 58, 24, (255, 236, 120, 255), 'c', outline=(150, 70, 10, 255)); S.O('comprar', 'buy_cart'); S.F('comprar')
    for e in [e for e in els if e['path'].startswith(Bt + 'VPGroup.btnVP.') and e['key']]: S.I(e['key'], e['u'], e['v'], e['w'], e['h'], e['x'], e['y'], e['sw'], e['sh'])
    S.T('Carregar', 826, 650, 100, 58, 22, WHITE, 'r', outline=(10, 50, 110, 255)); S.T('VP', 928, 650, 50, 58, 22, (255, 224, 70, 255), 'l', outline=(10, 50, 110, 255))
    # barra inferior
    bottom_bar(S, els)
    S.F('fechar')
    # amostras para o preview
    for i in range(12):
        S.sample['shop_nome%d' % i] = ((['Missao do Mercenario - Passo 1 [GP]', 'Mestre das Armas', 'Missao do Vingador - Passo 1 [GP]', 'Missao do Retalhador - Passo 1 [GP]', 'Abrir Habilidade Oculta1', 'O Ultimo Poder (Ninja)'] + ['O Ultimo Poder'] * 6)[i], WHITE, 13, 'l')
        S.sample['shop_preco%d' % i] = (['200', '14.400', '10.000', '18.000'][i % 4] if i < 7 else None, WHITE, 13, 'r') if i < 7 else ('', WHITE, 13, 'l')
    return S, els

# ------------------------------------------------------------------ INVENTARIO (ui_new_inventory_scene.stg)
INV = lambda: _cl.stg('ui_new_inventory_scene.stg')['children'][0]
K = 'KGCNewInventory.'
_cash_els = None
def cash_els():
    global _cash_els
    if _cash_els is None: _cash_els = flat(CASH(), hide=['cash_shop_scene.Main_Rune'])
    return _cash_els
def tab_inv(S, e3, x, y, w, kind_var=None, val=None, active=False):
    """aba de 3 pedacos (newinventory_bg, cor 0xffb5c3d6): def (inativa) ou sel (ativa)"""
    for e in e3:
        st = un(e['node'], 'sel' if active else 'def')
        im = _cl.atlas(st[0]).crop((int(st[1]), int(st[2]), int(st[1] + st[3]), int(st[2] + st[4])))
        im = _cl.tint(im, e['color'])
        nm = e['path'].rsplit('.', 1)[1]
        dx = {'left_top': 0, 'top': 10, 'right_top': w - 10}[nm]; dw = {'left_top': 10, 'top': w - 20, 'right_top': 10}[nm]
        S.ops.append(dict(k='B', img=im, x=x + dx, y=y, sw=dw, sh=25, var=kind_var, val=val))

def inventario():
    S = Scr('inventario'); r = INV()
    hide = [K + n for n in ('RuneInvenRoot', 'SellRoot', 'RuneDecomposeRoot', 'PopupRoot')]
    els = flat(r, show=[K + 'MyInfoRoot.TabView0', K + 'InvenRoot.ScrollView.bg'], hide=hide)
    ce = cash_els()
    frame(S, ce)
    S.T('Inventário', 14, 22, 300, 44, 28, WHITE, 'l', outline=(10, 20, 40, 255))
    # --- painel esquerdo: abas + moldura + equipamento
    MI = K + 'MyInfoRoot.'
    for ti in range(4):
        e3 = [e for e in els if e['path'].startswith(MI + 'MyInfo_Tab_Group.tab_(%d).' % ti) and e['path'].rsplit('.', 1)[1] in ('left_top', 'top', 'right_top')]
        tab_inv(S, e3, 20 + 80 * ti, 80, 80, active=(ti == 0))
        ic = one(els, 'MyInfo_Tab_Group.tab_(%d).icon' % ti)
        if ic['key']: S.I(ic['key'], ic['u'], ic['v'], ic['w'], ic['h'], 20 + 80 * ti + 27, 81, 25, 25)
    S.els(els, keep=lambda e: e['path'].startswith(MI + 'background.'))
    arm = sorted([e for e in els if e['path'].startswith(MI + 'TabView0.ArmorGroup.') and e['path'].endswith('.item_layer')], key=lambda e: e['y'])
    wep = sorted([e for e in els if e['path'].startswith(MI + 'TabView0.WeaponGroup.') and e['path'].endswith('.item_layer')], key=lambda e: e['x'])
    acc = sorted([e for e in els if e['path'].startswith(MI + 'TabView0.AccesoryGroup.') and e['path'].endswith('.item_layer')], key=lambda e: (e['x'], e['y']))
    pot = [e for e in els if e['path'].startswith(MI + 'TabView0.PotionGroup.') and e['path'].endswith('.item_layer')]
    emo = [e for e in els if e['path'].startswith(MI + 'TabView0.EmoticonGroup.') and e['path'].endswith('.item_layer')]
    for e in arm + wep + acc + pot + emo: S.els([e])
    sl = ['elmo', 'armadura', 'calca', 'luva', 'bota', 'manto']
    for i, e in enumerate(arm[:6]): S.eqs.append(('eq%d' % i, sl[i], e['x'], e['y'], 50, 50))
    S.eqs.append(('eq6', 'arma', wep[0]['x'], wep[0]['y'], 50, 50))
    for i, e in enumerate(acc[:5]): S.eqs.append(('eq%d' % (7 + i), 'acessorio', e['x'], e['y'], 40, 40))
    S.D('preview_char', 100, 122, 290, 320)
    # painel de status (gradeGroupMin) + grau
    G = MI + 'TabView01.PlayerInfoGroup.gradeGroup.'
    S.els(els, keep=lambda e: e['path'].startswith(G + 'gradeGroupMin.'))
    gt = one(els, 'PlayerInfoGroup.gradeGroup.grade_title'); S.I(gt['key'], gt['u'], gt['v'], 18, gt['h'], gt['x'], gt['y'], 18, gt['sh'])
    S.T('Status', 52, 455, 100, 24, 15, WHITE, 'l')
    for gi in range(18):
        ge = one(els, 'TabView3.gradeGroup.gradeABC.grade%d' % gi) if gi < 0 else one(cash_els(), 'gradeABC.grade%d' % gi)
        S.I(ge['key'], ge['u'], ge['v'], ge['w'], ge['h'], 176, 466, 36, 36, var='rank_grau', val=gi)
    rows = ('Ataque Total', 'Ataque', 'Defesa', 'HP', 'VP')
    for i, t in enumerate(rows): S.T(t, 34, 502 + 22 * i, 110, 20, 13, (235, 240, 250, 255), 'l')
    for i, (n, v) in enumerate((('stat_total', '7986'), ('stat_atk', '3988'), ('stat_def', '2213'), ('stat_hp', '678'), ('cash', '600'))): S.D(n, 148, 502 + 22 * i, 95, 20, v, WHITE, 13)
    # caixas de detalhe (Titulo/PvP/Guilda no original) -> item selecionado
    for grp, lab in (('TitleGroup', 'Item selecionado'), ('PvPGroup', 'Atributos'), ('GuildGroup', 'Nível / Preço')):
        S.els(els, keep=lambda e, g=grp: e['path'].startswith(MI + 'TabView01.' + g + '.background2.'))
    S.T('Item selecionado', 266, 452, 200, 22, 13, (210, 222, 245, 255), 'l'); S.D('item_nome', 262, 475, 222, 22, 'Espada de Treino', WHITE, 13)
    S.T('Atributos', 266, 511, 120, 20, 13, (210, 222, 245, 255), 'l')
    for i, (n, t, v) in enumerate((('item_atk', 'ATK', '35'), ('item_def', 'DEF', '12'), ('item_hp', 'HP', '80'))):
        S.T(t, 268 + i * 76, 539, 34, 20, 12, DIM, 'l'); S.D(n, 300 + i * 76, 539, 44, 20, v, WHITE, 12)
    S.T('Nível', 266, 578, 60, 20, 12, DIM, 'l'); S.D('item_lv', 322, 578, 40, 20, '1', WHITE, 12)
    S.T('Preço', 366, 578, 60, 20, 12, DIM, 'l'); S.D('item_preco', 420, 578, 66, 20, '400', WHITE, 12)
    S.D('item_slot', 380, 511, 104, 20, 'arma', GOLD, 12)
    S.D('nome_char', 30, 112, 200, 20)
    # --- painel direito: abas de filtro + grade 6x6
    RB = K + 'RightBody.'
    S.els(els, keep=lambda e: e['path'].startswith(RB + 'background.'))
    tabs = [('itab_todos', 'all', 0), ('itab_equip', 'equip', 54), ('itab_acc', 'acc', 108), ('itab_uso', 'use', 162), ('itab_pet', 'pet', 216), ('itab_etc', 'etc', 270), ('itab_runa', 'rune', 353), ('itab_visual', 'coordi', 419)]
    for i, (b, a, dx) in enumerate(tabs):
        w = 66 if i >= 6 else 54
        e3 = [e for e in els if e['path'].startswith(K + 'Inventory_Tab_Group.tab_(%d).' % i) and e['path'].rsplit('.', 1)[1] in ('left_top', 'top', 'right_top')]
        tab_inv(S, e3, 514 + dx, 80, w); tab_inv(S, e3, 514 + dx, 80, w, 'inv_aba', i, True)
        ic = [e for e in els if e['path'] == K + 'Inventory_Tab_Group.tab_(%d).icon' % i]
        if ic and ic[0]['key']:
            e = ic[0]; S.I(e['key'], e['u'], e['v'], e['w'], e['h'], 514 + dx + (w - 25) / 2, 81, 25, 25)
        else: S.T('Todos' if i == 0 else 'Runas', 514 + dx, 80, w, 25, 12, WHITE, 'c')
        S.P(b, 514 + dx, 80, w, 25, (None, None, None)); S.O(b, 'inv_tab ' + a)
    S.F(*[t[0] for t in tabs])
    # cabecalho (ordenar / busca / capacidade)
    S.els(els, keep=lambda e: e['path'].startswith(K + 'InvenRoot.itemlist_combobox.combobox_main') or e['path'].startswith(K + 'InvenRoot.inventory_capacity.') or e['path'].startswith(K + 'InvenRoot.search_bar.'))
    S.T('Ordenar', 520, 109, 120, 22, 12, WHITE, 'l'); S.T('Escreva o nome do item', 696, 109, 160, 22, 11, (150, 165, 190, 255), 'l', bold=False)
    S.D('inv_cap', 870, 109, 136, 22, '12/60', WHITE, 12, 'c')
    S.els(els, keep=lambda e: e['path'].startswith(K + 'InvenRoot.ScrollView.bg.'))
    fr = {}
    for e in els:
        m = re.search(r'InvenRoot\.ScrollView\.view\.content\.item_\((\d+)\)\.item_frame$', e['path'])
        if m and int(m.group(1)) < 36: fr[int(m.group(1))] = e
    for i in range(36):
        e = fr.get(i); x, y = 514 + 80 * (i % 6), 136 + 80 * (i // 6)
        im = _cl.tint(_cl.atlas(e['key']).crop((int(e['u']), int(e['v']), int(e['u'] + e['w']), int(e['v'] + e['h']))), 0xff55648a)
        S.ops.append(dict(k='B', img=im, x=x, y=y, sw=78, sh=78, var=None, val=None))
    S.grids.append(('inv', 514, 136, 6, 6, 80, 80))
    S.F(*['inv%d' % i for i in range(36)])
    for i in range(36): S.O('inv%d' % i, 'equip')
    for i in range(12): S.O('eq%d' % i, 'equip')
    S.F(*['eq%d' % i for i in range(12)])
    # ordenacao do original: botoes de acao (Vender / Deposito)
    A = RB + 'inventory_actionButtons.'
    S.els(els, keep=lambda e: e['path'].startswith(A + 'background.'))
    for nm, x in (('btn_sell', 520), ('btn_depot', 603)):
        for e in [e for e in els if e['path'].startswith(A + nm + '.') and e['key']]:
            S.baked_el(e) if e.get('color') else S.els([e])
    S.T('Vender (X)', 520, 621, 79, 22, 11, WHITE, 'c'); S.T('Depósito', 603, 621, 79, 22, 11, WHITE, 'c')
    S.P('vender', 520, 621, 79, 22, (None, None, None)); S.O('vender', 'sell'); S.O('_sell', 'sell'); S.F('vender')
    # paginacao (prev/next) em vez da barra de rolagem
    for nm, x, u, act in (('prev', 740, 273, 'inv_page -1'), ('next', 862, 399, 'inv_page 1')):
        S.P(nm, x, 650, 40, 23, (('nshop', u, 3, 61, 23), ('nshop', u, 28, 61, 23), ('nshop', u, 53, 61, 23))); S.O(nm, act)
    S.F('prev', 'next')
    S.I('nshop', 208, 81, 34, 13, 780, 650, 34, 13); S.I('nshop', 242, 81, 2, 13, 814, 650, 48, 13); S.I('nshop', 245, 81, 34, 13, 862 - 8, 650, 34, 13)
    S.D('inv_pagina', 790, 653, 60, 20, '1 / 2', WHITE, 12, 'c')
    # carteira
    S.els(els, keep=lambda e: e['path'].startswith(RB + 'ResourceGroup.background2.'))
    g = one(els, 'ResourceGroup.gp.icon'); S.I(g['key'], g['u'], g['v'], g['w'], g['h'], 534, 682, 21, 18)
    v = one(ce, 'ResourceGroup.vp.icon'); S.I(v['key'], v['u'], v['v'], v['w'], v['h'], 720, 682, 22, 18)
    S.D('gp', 560, 681, 130, 20, '68.214', WHITE, 13); S.D('cash', 748, 681, 130, 20, '600', WHITE, 13)
    bottom_bar(S, ce)
    S.F('fechar')
    S.sample['nome_char'] = ('', WHITE, 12, 'l')
    return S, els


# ------------------------------------------------------------------ SKILLTREE (ui_skilltree.stg)
def pager(S, x, y, prev_act, next_act, d_name, sample='1 / 3', w=122):
    """botoes < pagina > (arte nshop) -> botoes prev/next + campo D"""
    for nm, xx, u, act in (('prev', x, 273, prev_act), ('next', x + w + 40, 399, next_act)):
        S.P(nm, xx, y, 40, 23, (('nshop', u, 3, 61, 23), ('nshop', u, 28, 61, 23), ('nshop', u, 53, 61, 23))); S.O(nm, act)
    S.F('prev', 'next')
    S.I('nshop', 208, 81, 34, 13, x + 44, y, 34, 13); S.I('nshop', 242, 81, 2, 13, x + 78, y, w - 76, 13); S.I('nshop', 245, 81, 34, 13, x + w + 6, y, 34, 13)
    S.D(d_name, x + 44, y + 3, w - 4, 20, sample, WHITE, 12, 'c')

def skilltree():
    S = Scr('skilltree'); r = _cl.stg('ui_skilltree.stg')['children'][0]
    els = flat(r, show=[], hide=['SkilltreeDlg.commandField'])
    ce = cash_els(); frame(S, ce)
    P = 'SkilltreeDlg.'
    S.T('Árvore de Habilidades', 14, 22, 420, 44, 26, WHITE, 'l', outline=(10, 20, 40, 255))
    S.els(els, keep=lambda e: e['path'].startswith(P + 'window_frame.') or e['path'].startswith(P + 'skillViewBG.') or e['path'].startswith(P + 'window_frame_right.') or e['path'].startswith(P + 'window_frame_right_title.'))
    # abas (5 no original): so a primeira ativa = linha de habilidades do personagem
    for ti in range(1):
        e3 = [e for e in els if e['path'].startswith(P + 'group_Tabs.tab_(%d).' % ti) and e['path'].rsplit('.', 1)[1] in ('left_top', 'top', 'right_top')]
        tab_inv(S, e3, 18.5 + 170 * ti, 175, 170, active=(ti == 0))
    S.T('Habilidades', 18, 175, 170, 25, 13, WHITE, 'c'); S.T('Habilidades', 906 + 22, 175, 70, 25, 11, WHITE, 'l')
    # painel superior: personagem / pontos SP (paineis teal do original)
    def panel(x, y, w, h):
        for e in els:
            if e['path'].startswith(P + 'frame_left_lower.') and e['key']:
                pass
        parts = {n: one(els, 'frame_left_lower.' + n) for n in ('left_top', 'top', 'right_top', 'left', 'center', 'right', 'left_bottom', 'bottom', 'right_bottom')}
        lt, rt, lb = parts['left_top'], parts['right_top'], parts['left_bottom']
        cl, cr, ct, cb = lt['sw'], rt['sw'], lt['sh'], lb['sh']
        geo = {'left_top': (x, y, cl, ct), 'top': (x + cl, y, w - cl - cr, ct), 'right_top': (x + w - cr, y, cr, ct), 'left': (x, y + ct, cl, h - ct - cb), 'center': (x + cl, y + ct, w - cl - cr, h - ct - cb),
               'right': (x + w - cr, y + ct, cr, h - ct - cb), 'left_bottom': (x, y + h - cb, cl, cb), 'bottom': (x + cl, y + h - cb, w - cl - cr, cb), 'right_bottom': (x + w - cr, y + h - cb, cr, cb)}
        for n, (gx, gy, gw, gh) in geo.items():
            e = dict(parts[n]); e.update(x=gx, y=gy, sw=gw, sh=gh, vis=True, color=0xff2d5c76); S.els([e])
    panel(19, 104, 273, 54); panel(350, 104, 219, 54)
    S.els(els, keep=lambda e: e['path'].startswith(P + 'upper_char_frame_(1).'))
    S.T('Personagem', 27, 108, 140, 20, 12, DIM, 'l'); S.D('nome_char', 27, 128, 190, 24, 'Elesis', WHITE, 16)
    S.T('Nível', 228, 108, 50, 20, 12, DIM, 'l'); S.D('nivel_char', 228, 128, 56, 24, '30', WHITE, 16)
    S.T('Pontos de habilidade (SP)', 358, 108, 205, 20, 12, DIM, 'l'); S.D('sp_livre', 358, 128, 200, 24, '12', GOLD, 16)
    # quatro slots rapidos (decoracao do original, canto superior direito)
    sb = sorted([e for e in els if e['path'].startswith(P + 'skillSlotBox') and e['vis'] and e['key'] and e['y'] < 170 and e['sw'] > 40], key=lambda e: e['x'])
    for e in sb[:4]: S.els([e])
    # grade de habilidades 7x4 (28/pagina): quadro 80x80 por celula + estado (IV skc<i>)
    GX, GY, CW_, CH_ = 102, 254, 100, 100
    S.grids.append(('sk', GX, GY, 7, 4, CW_, CH_))
    for i in range(28):
        x, y = GX + (i % 7) * CW_ + 10, GY + (i // 7) * CH_ + 10
        im = _cl.tint(_cl.atlas('newinventory_bg').crop((1, 124, 123, 246)), 0xff2a3a55)
        S.ops.append(dict(k='B', img=im, x=x, y=y, sw=80, sh=80, var=None, val=None))
        for v in (0, 1, 2): S.I('skill_state', 52 * v, 0, 52, 52, x, y, 80, 80, var='skc%d' % i, val=v)
    S.F(*['sk%d' % i for i in range(28)])
    for i in range(28): S.O('sk%d' % i, 'learn')
    # painel direito: habilidade selecionada
    S.T('Selecionada', 912, 212, 90, 20, 12, DIM, 'c')
    S.D('sk_nome', 910, 236, 94, 62, 'Golpe Duplo', WHITE, 13)
    for i, (t, n, v) in enumerate((('Nível req.', 'sk_lv', '5'), ('Custo SP', 'sk_sp', '2'), ('Estado', 'sk_estado', 'Disponível'), ('Pré-req.', 'sk_pre', '-'))):
        S.T(t, 912, 304 + 52 * i, 90, 18, 11, DIM, 'l'); S.D(n, 910, 322 + 52 * i, 94, 24, v, WHITE, 12)
    S.D('sk_pagina_txt', 0, 0, 0, 0)
    pager(S, 400, 668, 'skill_page -1', 'skill_page 1', 'sk_pagina')
    S.fields.remove(('sk_pagina_txt', 0, 0, 0, 0))
    S.T('A: aprender', 130, 670, 180, 22, 13, GOLD, 'l')
    bottom_bar(S, ce); S.F('fechar')
    return S, els

# ------------------------------------------------------------------ MISSOES = "Desafios" (ui_mission_s4_dlg.stg)
BADGES = {}
def badge(t):
    """selo de tipo da missao em portugues (a arte do depot traz o texto em ingles): cor amostrada da arte + texto"""
    if t in BADGES: return BADGES[t]
    src = {0: (366, 397), 1: (315, 417), 2: (366, 417), 3: (315, 397)}[t]
    at = _cl.atlas('misson_02'); col = at.getpixel((src[0] + 4, src[1] + 8)); txt = ['Normal', 'Personagem', 'Épico', 'Evento'][t]
    from PIL import ImageDraw
    im = Image.new('RGBA', (96, 34), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    d.rounded_rectangle((0, 0, 95, 33), 14, fill=(255, 255, 255, 255)); d.rounded_rectangle((3, 3, 92, 30), 12, fill=col)
    f = _clscr.font(17); tw = d.textlength(txt, font=f); sz = 17
    while tw > 86 and sz > 9: sz -= 1; f = _clscr.font(sz); tw = d.textlength(txt, font=f)
    d.text(((96 - tw) / 2, 17 - sz * 0.62), txt, font=f, fill=(255, 255, 255, 255), stroke_width=1, stroke_fill=(0, 0, 0, 160))
    BADGES[t] = im; return im

def missoes():
    S = Scr('missoes', bg=(25, 30, 44, 255)); r = _cl.stg('ui_mission_s4_dlg.stg')['children'][0]
    els = flat(r)
    ce = cash_els()
    P = 'gc_mission_ui_s4.'
    bad = ('displayRoot', 'item_active_frame', '.select', 'item_img', 'reddot', 'new_mark', 'complate_mark', 'character_get_info', 'NoMission', 'equippreview', 'icon_limit')
    def ok(e): return e['vis'] and not any(b in e['path'] for b in bad)
    S.els(els, keep=lambda e: ok(e) and e['path'].startswith(P + 'MainBG.'))
    S.els(els, keep=lambda e: ok(e) and (e['path'].startswith(P + 'main_mission.MainPanel.') or e['path'].startswith(P + 'main_mission.InnerPanel_0.') or e['path'].startswith(P + 'main_mission.MissionTitleGroup.')))
    S.T('Desafios', 106, 38, 816, 44, 30, (255, 233, 110, 255), 'c', outline=(20, 30, 60, 255))
    # fechar
    cl = one(els, 'btn_close'); st = states(cl['node'])
    S.P('fechar', 873 + 106 - 106 + 0, 42, 28, 28, st) if False else None
    # abas Todos / Comum / Personagem / Evento (IV mis_aba)
    for i, t in enumerate(('Todos', 'Comum', 'Personagem', 'Evento')):
        x = 135 + 88 * i
        tab3(S, x, 108, 100, 'n'); tab3(S, x, 105, 100, 'a', 'mis_aba', i)
    for i, (t, a) in enumerate((('Todos', 'all'), ('Comum', 'common'), ('Personagem', 'char'), ('Evento', 'event'))):
        x = 135 + 88 * i
        tab3_hover(S, 'mtab_' + a, x, 108, 100); S.T(t, x + 6, 105, 88, 31, 14, WHITE, 'c'); S.O('mtab_' + a, 'mis_tab ' + a); S.F('mtab_' + a)
    S.T('NV', 134, 144, 52, 26, 13, WHITE, 'c'); S.T('Assunto', 188, 144, 220, 26, 13, WHITE, 'c'); S.T('Progresso', 410, 144, 75, 26, 12, WHITE, 'c')
    # linhas da lista (6 por pagina)
    for rr in range(6):
        y = 172 + 34 * rr
        bg = one(els, 'missionElement_%d.background' % rr); S.I(bg['key'], bg['u'], bg['v'], bg['w'], bg['h'], bg['x'], bg['y'], bg['sw'], bg['sh'])
        for t in range(4):
            tg = one(els, 'missionElement_%d.type_%d' % (rr, t)); S.ops.append(dict(k='B', img=badge(t), x=tg['x'], y=tg['y'], sw=tg['sw'], sh=tg['sh'], var='mis_tipo%d' % rr, val=t))
        S.P('mis%d' % rr, 132, y, 353, 34, (None, None, None)); S.O('mis%d' % rr, 'accept'); S.O('mis%d' % rr, 'complete')
        S.D('mis_nv%d' % rr, 134, y, 40, 34, '18', WHITE, 13, 'c'); S.D('mis_nome%d' % rr, 233, y, 190, 34, ['Segunda Missão de Classe', 'Sondar o Cemitério', 'Complicado, mas útil', '', '', ''][rr], GOLD if rr == 0 else WHITE, 13)
        S.D('mis_estado%d' % rr, 405, y, 80, 34, ['', '', '', '', '', ''][rr], WHITE, 12, 'c')
    S.F(*['mis%d' % i for i in range(6)])
    for nm in ('ThumbBtn', 'UpBtn', 'DownBtn'):
        e = one(els, 'scrollBar.' + nm); S.I(e['key'], e['u'], e['v'], e['w'], e['h'], e['x'], e['y'], e['sw'], e['sh'])
    # painel direito
    S.els(els, keep=lambda e: ok(e) and (e['path'].startswith(P + 'sub_mission.MainPanel.') or e['path'].startswith(P + 'sub_mission.InnerPanel_Info.') or e['path'].startswith(P + 'sub_mission.MainMissionTitle.')))
    S.els(els, keep=lambda e: ok(e) and e['path'].startswith(P + 'sub_mission.SubMissionInfoBox.') and ('BGSubMissionTitle' not in e['path']) and ('BGCharComment' in e['path']))
    S.els(els, keep=lambda e: ok(e) and e['path'].startswith(P + 'sub_mission.RewardContainer.') and ('BG_Reward' in e['path'] or 'BG_BaseReward' in e['path'] or 'BG_NormalReward' in e['path'] or 'BG_SelectlReward' in e['path'] or e['path'].endswith('.background') or 'background_exp' in e['path'] or 'background_gp' in e['path']))
    S.D('mis_nome', 530, 112, 372, 28, 'Segunda Missão de Classe: Mercenário [GP]', WHITE, 14, 'c')
    S.D('mis_meta', 534, 152, 360, 200, 'Derrote Oak de Pedra Zumbi (0/8)', GOLD, 14)
    S.T('Premiação Normal', 532, 524, 120, 40, 12, DIM, 'l'); S.T('Recompensa Selecionável', 532, 584, 120, 40, 11, DIM, 'l')
    S.D('mis_exp', 570, 481, 120, 24, '0', WHITE, 14); S.D('mis_gp', 742, 481, 120, 24, '0', WHITE, 14); S.D('mis_recomp', 659, 518, 226, 48, 'Poção de HP x2', WHITE, 12)
    S.D('mis_prog', 0, 0, 0, 0); S.fields.pop()
    # botoes
    for nm, x, w, t, a in (('aceitar', 522, 95, 'Aceitar', 'accept'), ('entregar', 620, 180, 'Entregar', 'complete')):
        e3 = [e for e in els if e['path'].startswith(P + 'sub_mission.btn_complete') and e['key']]
        S.P(nm, x, 646, w, 40, (None, None, None)); S.O(nm, a)
        S.ops.append(dict(k='B', img=_cl.tint(_cl.atlas(M4).crop((453, 394, 511, 452)), 0xffffffff).resize((w, 40)), x=x, y=646, sw=w, sh=40, var=None, val=None))
        S.T(t, x, 646, w, 40, 17, WHITE, 'c', outline=(70, 40, 10, 255))
    S.F('aceitar', 'entregar')
    pager(S, 560, 700, 'mis_page -1', 'mis_page 1', 'mis_pagina', '1 / 1', 100)
    S.F('fechar')
    # fechar (X)
    xb = [e for e in els if e['path'] == P + 'btn_close' or e['path'].startswith(P + 'btn_close.')]
    st = states(one(els, 'btn_close')['node']) if xb else (None, None, None)
    S.P('fechar', 873, 42, 28, 28, st) if st[0] else None
    S.O('fechar', 'back')
    return S, els

def run(only=None):
    out = {}
    S, els = loja(); S.preview(os.path.join(PREV, 'loja.png'), focus='shop2', extra={'shop_top': 2, 'shop_aba': 0, 'char': 0, 'rank_grau': 12}); out['loja'] = S.write()
    S, els = inventario(); S.preview(os.path.join(PREV, 'inventario.png'), focus='inv2', extra={'inv_aba': 0, 'char': 0, 'rank_grau': 12}); out['inventario'] = S.write()
    S, els = skilltree(); S.preview(os.path.join(PREV, 'skilltree.png'), focus='sk9', extra={'char': 0, 'rank_grau': 12, 'skc1': 1, 'skc2': 2, 'skc3': 1, 'skc8': 1, 'skc9': 1, 'skc10': 2}); out['skilltree'] = S.write()
    S, els = missoes(); S.preview(os.path.join(PREV, 'missoes.png'), focus='mis1', extra={'mis_aba': 0, 'mis_tipo0': 1, 'mis_tipo1': 2, 'mis_tipo2': 0}); out['missoes'] = S.write()
    return out

# ------------------------------------------------------------------ mesclagem em blocos existentes (mapas etc.)
def split_block(lines):
    """agrupa linhas de um bloco S por tipo (ordem do engine)"""
    order = ['I', 'IV', 'P', 'T', 'BAR', 'GRID', 'EQ', 'F', 'O', 'D']
    return order
def merge_block(old, add):
    """old/add: linhas sem cabecalho. Mantem I/IV na ordem de desenho, depois P,T,misc,GRID,EQ,F(fundido),O,D"""
    def kind(l):
        k = l.split(' ', 1)[0]
        return 'I' if k in ('I', 'IV') else k
    ks = ['I', 'P', 'T', 'BAR', 'GRID', 'EQ', 'F', 'O', 'D']
    b = {k: [] for k in ks}; other = []
    for l in old + add:
        if not l.strip(): continue
        k = kind(l)
        if k == 'N': continue
        if k == 'F' and b['F']: b['F'][0] += ' ' + l[2:]; continue
        if k in ('O', 'D') and l in b[k]: continue
        (b[k] if k in b else other).append(l)
    out = []
    for k in ks: out += b[k]
    return out + other

NAVN = ('inventario', 'loja', 'skills', 'missoes', 'sistemas')
def map_bar():
    S = Scr('bar_mapa'); bottom_bar(S, cash_els())
    lines = S.write()
    S.preview(os.path.join(PREV, 'bar_mapa.png'), focus='bar_loja', extra={'char': 0})
    return lines[1:]
def fix_map(name, old):
    """remove a faixa de navegacao antiga (y~690) e as linhas N, acrescenta a barra classica; voltar abaixo da faixa de dicas"""
    res = []
    for l in old:
        t = l.split(' ')
        k = t[0]
        if k == 'N': continue
        if k == 'P' and t[1] in NAVN: continue
        if k == 'T' and t[1].startswith('label_%s_' % name): continue
        if k == 'O' and t[1] in NAVN: continue
        if k == 'F': t = [x for x in t if x not in NAVN and x != 'mis']; l = ' '.join(t)
        if (k == 'P' and t[1] == 'voltar') or (k == 'I' and t[1] == 'mainbutton_text.tex' and t[7] == '17'):
            idx = 6 if k == 'I' else 3
            if k == 'P': t[3] = '28'
            else: t[7] = '28'
            l = ' '.join(t)
        res.append(l)
    return res

def patch():
    """Substitui/ajusta blocos S em converted/ui/screens_rt.txt (rodar APOS ui_flow.py; idempotente)."""
    out = run()
    f = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'converted', 'ui', 'screens_rt.txt'))
    L = open(f, encoding='utf-8').read().split('\n')
    blocks = []   # [nome, linhas]
    for l in L:
        if l.startswith('S '): blocks.append([l[2:].strip(), []])
        elif blocks: blocks[-1][1].append(l)
    extra = EXTRA()
    bar = map_bar()
    res = []
    for nm, ls in blocks:
        if nm in out: ls = out[nm][1:]
        elif nm.startswith('mapa_') and not any('cl_bar_mapa.tex' in x for x in ls):
            ls = merge_block(fix_map(nm, ls), bar)
        elif nm in extra:
            ls = extra[nm](ls)
        res.append('S ' + nm); res += [x for x in ls if x != '' ]
    open(f, 'w', encoding='utf-8', newline='\n').write('\n'.join(res) + '\n')
    print('patch ok', list(out), 'mapas+', [b[0] for b in blocks if b[0].startswith('mapa_')])
def flatbtn(S, name, x, y, w, h, label, size=18, kind='blue'):
    cols = {'blue': ((150, 185, 225, 255), (52, 84, 130, 255), (86, 130, 190, 255)), 'orange': ((255, 225, 120, 255), (222, 138, 36, 255), (250, 190, 70, 255)),
            'green': ((190, 230, 110, 255), (110, 150, 30, 255), (150, 195, 50, 255))}[kind]
    S.solid(cols[0], x, y, w, h); S.solid(cols[1], x + 2, y + 2, w - 4, h - 4); S.solid(cols[2], x + 2, y + 2, w - 4, (h - 4) // 2)
    S.P(name, x, y, w, h, (None, None, None))
    S.T(label, x, y, w, h, size, WHITE, 'c', outline=(10, 20, 40, 255))

def _strip(ls, drop_p=(), drop_i=(), drop_t=(), drop_o=()):
    res = []
    for l in ls:
        t = l.split(' ')
        if '_ext.tex' in l or l.startswith('D preview_char '): continue
        if t[0] == 'P' and t[1] in drop_p: continue
        if t[0] in ('I', 'IV') and any(l.startswith(q) for q in drop_i): continue
        if t[0] == 'T' and t[1] in drop_t: continue
        res.append(l)
    return res

def selecao(old):
    S = Scr('selecao_ext')
    ls = _strip(old, drop_p=('voltar', 'confirmar'))
    # textos em ingles da arte: cobre e reescreve
    S.solid((26, 32, 40, 255), 190, 160, 300, 36); S.T('Escolher personagem', 192, 158, 300, 24, 17, WHITE, 'l'); S.T('O personagem escolhido entrará no jogo', 192, 176, 300, 18, 12, (110, 170, 215, 255), 'l')
    S.solid((26, 32, 40, 255), 30, 40, 70, 28)
    flatbtn(S, 'voltar', 18, 42, 83, 27, 'Voltar', 15)
    flatbtn(S, 'confirmar', 450, 666, 130, 34, 'Confirmar', 17, 'orange')
    S.D('preview_char', 230, 200, 330, 270)
    for i, l in enumerate(ls):   # grade de retratos centralizada no painel (vazava 26 px a direita)
        t = l.split(' ')
        if t[0] == 'IV' and t[1] == 'char' and t[3] == 'character_create01.tex' and int(float(t[8])) in range(222, 799): t[8] = str(int(t[8]) - 26)
        elif t[0] == 'P' and t[1][:4] == 'char' and t[1][4:].isdigit() and int(t[2]) in range(225, 802): t[2] = str(int(t[2]) - 26)
        ls[i] = ' '.join(t)
    return merge_block(ls, S.write()[1:])

def menu_esc(old):
    S = Scr('menu_ext')
    ls = _strip(old, drop_p=('trocar_personagem', 'opcoes', 'sair_jogo', 'inventario', 'skills', 'missoes', 'sistemas', 'fechar'), drop_i=('I logout.tex 153 108', 'I dungeon_n.tex'),
                drop_t=('label_menu_esc_0.tex', 'label_menu_esc_1.tex', 'label_menu_esc_2.tex', 'label_menu_esc_3.tex'))
    S.T('Menu', 454, 280, 103, 30, 20, WHITE, 'c', outline=(10, 30, 70, 255))
    flatbtn(S, 'trocar_personagem', 431, 318, 149, 32, 'Trocar personagem', 15, 'green')
    flatbtn(S, 'inventario', 431, 354, 149, 32, 'Inventário', 16)
    flatbtn(S, 'opcoes', 431, 390, 149, 32, 'Opções', 16)
    flatbtn(S, 'skills', 431, 426, 72, 30, 'Skills', 14)
    flatbtn(S, 'missoes', 508, 426, 72, 30, 'Missões', 14)
    flatbtn(S, 'sistemas', 431, 460, 149, 30, 'Sistemas', 15)
    flatbtn(S, 'sair_jogo', 431, 494, 149, 32, 'Sair do jogo', 16)
    flatbtn(S, 'fechar', 589, 279, 18, 18, 'X', 13)
    S.F('trocar_personagem', 'inventario', 'opcoes', 'skills', 'missoes', 'sistemas', 'sair_jogo', 'fechar')
    # F antigo sai: o novo e a ordem
    ls = [l for l in ls if not l.startswith('F ')]
    ls = [l for l in ls if not (l.startswith('I ') and False)]
    return merge_block(ls, S.write()[1:])

def game_over(old):
    S = Scr('gameover_ext')
    S.solid((0, 0, 0, 150), 0, 360, 1024, 330)
    S.T('Fim de jogo', 262, 395, 500, 56, 42, WHITE, 'c', outline=(120, 60, 0, 255))
    S.T('Use um Bônus de Ressurreição para continuar', 212, 470, 600, 34, 24, (160, 240, 255, 255), 'c', outline=(0, 70, 110, 255))
    S.T('1 Bônus de Ressurreição será consumido ao reviver.', 212, 612, 600, 22, 15, WHITE, 'c')
    S.T('Com um Anel Natal, o bônus não é consumido.', 212, 634, 600, 22, 15, WHITE, 'c')
    ls = _strip(old, drop_p=('continuar', 'desistir'), drop_i=('I ui_game17.tex',), drop_t=('label_game_over_0.tex', 'label_game_over_1.tex', 'label_game_over_2.tex'))
    ls = [l for l in ls if not l.startswith('F ')]
    flatbtn(S, 'continuar', 292, 540, 200, 44, 'Continuar', 22, 'orange')
    flatbtn(S, 'desistir', 532, 540, 200, 44, 'Desistir', 22)
    S.F('continuar', 'desistir')
    return merge_block(ls, S.write()[1:])

def EXTRA():
    return {'sala_dungeon': lambda ls: sala(ls)[1:]}


# ------------------------------------------------------------------ SALA DA DUNGEON (ui_room_sceneS6.stg)
def keep_old(lines, kinds):
    return [l for l in lines if l.split(' ', 1)[0] in kinds]
def sala(old):
    """old = linhas antigas do bloco (guarda D/IVS/IV char/IV diff do engine)"""
    R = 'room_scene_s6.'
    sc = _cl.stg('ui_room_sceneS6.stg')['children'][0]
    els = flat(sc, show=[R + 'back'], hide=[R + 'worldbillboardchat', R + 'room_chat_box_s6'])
    S = Scr('sala_dungeon')
    pf = lambda e, *ps: any(e['path'].startswith(R + p) for p in ps)
    def keep(e):
        p = e['path'][len(R):]
        if p.startswith('main_frame.') and not p.startswith(('main_frame.btn_exit', 'main_frame.main_frame_age')): return True
        if p.startswith(('back.background', 'room_title.background')): return True
        if p.startswith('user_panel.user_slot_panel_4.back.user_back'): return True
        if p.startswith('user_panel.user_slot_panel_4.user_slot0.myback.') or p.startswith('user_panel.user_slot_panel_4.user_slot0.char_img.line'): return not p.endswith('linesel')
        if p.startswith(('dungeon_panel.back.back_dun.', 'dungeon_panel.back.back_bottom.', 'dungeon_panel.back.back_class.', 'dungeon_panel.back.back_mission.')): return True
        if p.startswith('dungeon_panel.dungeon_sub_info_s6.backgroup.back_slot'): return True
        if p.startswith('room_button_panel.room_button_panel_back'): return True
        return False
    # nada de .stg chat (back_body): so barra superior; usar main_frame
    S.els(els, keep=keep)
    # retrato do jogador (IV char) como o engine ja faz + titulo
    for l in old:
        if l.startswith('IV char ') and ' 26 87 42 42' in l: S.misc.append(l)
    S.T('Líder', 20, 134, 62, 20, 12, GOLD, 'c')
    for i, (x, y) in enumerate(((356, 77), (17, 322), (356, 322))):
        S.T('Vaga aberta', x + 80, y + 105, 180, 30, 20, (150, 170, 205, 255), 'c')
    S.T('Dificuldade e itens', 730, 286, 250, 22, 14, WHITE, 'l')
    S.T('Missões', 730, 487, 250, 22, 14, WHITE, 'l')
    S.T('Dungeon selecionada', 728, 82, 270, 22, 14, WHITE, 'l')
    # botoes de dificuldade (3): normal/dificil/expert, ativo = IV diff
    for i, (x, w, t) in enumerate(((735, 84, 'Normal'), (820, 85, 'Difícil'), (904, 84, 'Expert'))):
        S.solid((52, 66, 92, 255), x, 395, w, 30)
        S.solid((120, 168, 28, 255), x, 395, w, 30)
        S.ops[-2]['var'] = None
        S.ops[-1]['var'] = 'diff'; S.ops[-1]['val'] = i
        S.P('dif%d' % i, x, 395, w, 30, (None, (M4, 51, 245, 3, 31), (M4, 51, 245, 3, 31)))
        S.T(t, x, 395, w, 30, 16, WHITE, 'c', outline=(10, 20, 40, 255))
        S.O('dif%d' % i, 'set_difficulty %d' % i)
    S.F('dif0', 'dif1', 'dif2')
    # Iniciar (laranja, 9-slice do .stg) + Sair
    for e in els:
        if e['path'].startswith(R + 'room_button_panel.room_start_button.') and e['key']:
            S.P('start', e['x'], e['y'], e['sw'], e['sh'], states(e['node']))
    S.T('Iniciar', 718, 656, 180, 58, 26, WHITE, 'c', outline=(120, 60, 0, 255))
    S.O('start', 'goto loading_dungeon'); S.F('start')
    n = find(_cl.stg('ui_room_sceneS6.stg')['children'][0], 'main_frame.btn_exit'); st = states(n)
    S.P('sair_sala', 926, 28, 92, 33, st); S.T('Sair', 952, 28, 62, 33, 17, WHITE, 'c', outline=(5, 40, 80, 255))
    S.O('sair_sala', 'goto mapa_mundi'); S.F('sair_sala')
    S.D('nome_dungeon', 20, 29, 500, 26)
    bottom_bar(S, cash_els())
    for l in old:
        if l.startswith(('IVS ', 'IV diff', 'IV char')) and 'ui_' in l and ' 26 87 ' in l: pass
    # IVS (nome da dungeon) e check do engine
    S.misc += [l for l in old if l.startswith('IVS ')]
    out = S.write()
    S.preview(os.path.join(PREV, 'sala_dungeon.png'), focus='dif0', extra={'diff': 0, 'char': 0})
    return out

def orange9(S, name, x, y, w, h):
    """botao laranja 9-slice (arte mission_04 do room_start_button), estados do .stg"""
    R = 'room_scene_s6.room_button_panel.room_start_button.'
    sc = _cl.stg('ui_room_sceneS6.stg')['children'][0]
    nodes = {k: find(sc, 'room_button_panel.room_start_button.' + k) for k in ('left_top', 'top', 'right_top', 'left', 'center', 'right', 'left_bottom', 'bottom', 'right_bottom')}
    c = 10
    geo = dict(left_top=(x, y, c, c), top=(x + c, y, w - 2 * c, c), right_top=(x + w - c, y, c, c), left=(x, y + c, c, h - 2 * c), center=(x + c, y + c, w - 2 * c, h - 2 * c),
               right=(x + w - c, y + c, c, h - 2 * c), left_bottom=(x, y + h - c, c, c), bottom=(x + c, y + h - c, w - 2 * c, c), right_bottom=(x + w - c, y + h - c, c, c))
    for k, n in nodes.items():
        S.P(name, *geo[k], states(n))

def resultado():
    G = 'game_overlay_ui.quest_result_s3'
    r = _cl.stg('ui_game_overlay_ui.stg')['children'][0]
    els = flat(r, show=[G], hide=[])
    els = [e for e in els if e['path'].startswith(G + '.')]
    dx = -268
    S = Scr('resultado_dungeon', bg=(8, 14, 24, 255))
    # moldura principal: re-layout 9-slice (largura real = conteudo + margens)
    x0, y0, W, H = 515, 86, 535, 607
    pieces = {'left_top': (x0, y0, 78, 67), 'top': (x0 + 78, y0, W - 156, 67), 'right_top': (x0 + W - 78, y0, 78, 67), 'left': (x0, y0 + 67, 78, H - 134),
              'center': (x0 + 78, y0 + 67, W - 156, H - 134), 'right': (x0 + W - 78, y0 + 67, 78, H - 134), 'left_bottom': (x0, y0 + H - 67, 78, 67),
              'bottom': (x0 + 78, y0 + H - 67, W - 156, 67), 'right_bottom': (x0 + W - 78, y0 + H - 67, 78, 67)}
    for e in els:
        if e['path'].startswith(G + '.background_main.'):
            k = e['path'].split('.')[-1]
            if k in pieces: e['x'], e['y'], e['sw'], e['sh'] = pieces[k]
    def keep(e):
        p = e['path'][len(G) + 1:]
        if p.startswith('background_main.'): return True
        if p.startswith(('contents_background', 'contents_back_sub')) and not p.endswith('.title'): return True
        if p.startswith(('quest_rank_star_bg', 'time_minute_sign')): return True
        return False
    S.els(els, keep=keep, dx=dx)
    CY = (60, 220, 255, 255); OUT = (0, 50, 80, 255)
    S.T('Resultados', 364, 100, 300, 50, 38, WHITE, 'c', outline=(0, 120, 170, 255))
    X = lambda v: v + dx
    for t, y, h in (('Dificuldade', 184, 78), ('Tempo de clear', 256, 104), ('Ranking de dano', 357, 99), ('Bônus', 456, 73), ('EXP', 529, 38), ('GP', 571, 62)):
        pass
    S.T('Dificuldade', X(570), 204, 180, 34, 24, CY, 'l', outline=OUT)
    S.T('Tempo de clear', X(570), 285, 185, 34, 22, CY, 'l', outline=OUT)
    S.T('Ranking de dano', X(570), 384, 185, 34, 20, CY, 'l', outline=OUT)
    S.T('Bônus', X(572), 478, 180, 34, 24, CY, 'l', outline=OUT)
    S.T('EXP', X(572), 541, 120, 34, 24, CY, 'l', outline=OUT)
    S.T('GP', X(572), 585, 120, 34, 24, CY, 'l', outline=OUT)
    for t, y in (('Tempo', 268), ('Melhor tempo', 311), ('Rank', 370), ('Melhor rank', 409)):
        S.T(t, X(768), y, 120, 26, 15, (200, 225, 245, 255), 'l')
    # campos dinamicos (mesmos nomes de antes)
    for nm, x, y, w, h, smp in (('dificuldade_estrelas', 820, 204, 120, 33, None), ('tempo_clear', 760, 267, 237, 35, '02:31'), ('melhor_tempo', 760, 310, 237, 32, '01:58'),
                                ('rank_dano', 760, 369, 237, 32, 'S'), ('melhor_rank', 760, 408, 237, 32, 'SS'), ('pontos', 758, 470, 237, 40, '+1.250'),
                                ('exp', 758, 541, 237, 34, '+3.400'), ('gp', 758, 582, 237, 34, '+1.200')):
        S.D(nm, X(x) + (60 if nm not in ('dificuldade_estrelas',) else 0), y, w - (60 if nm != 'dificuldade_estrelas' else 0), h, smp, WHITE, 18, 'r')
    orange9(S, 'continuar', X(633) + 20, 640, 300, 40)
    S.T('Continuar', X(633) + 20, 640, 300, 40, 22, WHITE, 'c', outline=(120, 60, 0, 255))
    S.O('continuar', 'goto mapa_mundi'); S.F('continuar')
    out = S.write()
    S.preview(os.path.join(PREV, 'resultado_dungeon.png'), focus='continuar')
    return out

def EXTRA():
    return {'sala_dungeon': lambda ls: sala(ls)[1:], 'resultado_dungeon': lambda ls: resultado()[1:], 'selecao_personagem': selecao, 'menu_esc': menu_esc, 'game_over': game_over}
if __name__ == '__main__':
    patch()
