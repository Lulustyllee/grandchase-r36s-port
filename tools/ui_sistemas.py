"""Telas dos sistemas secundarios (cartas, sockets, sets, runas, forja, Chase, colecao, diaria, presenca, gacha, hero dungeon, VIP...).
Registradas em tools/ui_flow.py (register(F)) e emitidas em converted/ui/screens_rt.txt / flow.txt. Layout = .stg original
(menus.txt, gerado por ui_export.py); o que o cliente desenha por codigo (listas, valores) vira celula (botao 'label_only'),
grade (GRID) ou campo (D) para o engine preencher. Acoes novas: ver docs/ui.md, secao "Sistemas".
Uso: python tools/ui_flow.py (chama register)."""
import os, re

HUB = [  # (rotulo, tela, acoes extras antes do goto)
    ('Cartas (livro)', 'cartas_livro', []), ('Fusão de cartas', 'cartas_fusao', []), ('Sockets', 'socket', []),
    ('Conjuntos (Sets)', 'sets', []), ('Runas', 'runas', []), ('Forja', 'forja', []),
    ('Chase', 'chase', []), ('Títulos', 'colecao_titulo', []), ('Pets (coleção)', 'colecao_pet', []),
    ('Coleção Coordi', 'coordi_colecao', []), ('Missão diária', 'diaria', []), ('Crescimento', 'growth', []),
    ('Presença', 'presenca', []), ('Gacha', 'gacha', []), ('Loja de pontos', 'loja', ['shop_tab gp']),
    ('Hero Dungeon', 'hero_dungeon', []), ('Loja do Herói', 'hero_loja', []), ('VIP', 'vip', []),
]

def register(F):
    nodes, uv, screen = F.nodes, F.uv, F.screen

    def _pos(n):
        return float(n.get('window_x', n.get('create_x', 0)) or 0), float(n.get('window_y', n.get('create_y', 0)) or 0)

    def ap(stg, nid):
        """(x, y, w, h) absoluto (1024x768) do no `nid` (mesma regra do ui_export.flatten)."""
        nd = nodes(stg)
        r = F.load(os.path.join(F.STG, stg))
        segs = nid.split('.')
        x = y = 0.0
        for top in r['children']:
            if str(top.get('name', 'scene')).replace(' ', '_') == segs[0]:
                if top['children']:
                    x, y = _pos(top)
                break
        for i in range(2, len(segs) + 1):
            k = '.'.join(segs[:i])
            if k in F.ZERO_POS:
                continue
            px, py = _pos(nd[k]); x += px; y += py
        n = nd[nid]
        return x, y, float(n.get('width') or 0), float(n.get('height') or 0)

    def nine(stg, pre, x, y, w, h, tag, state='def'):
        """botao 9-slice de tamanho w x h com a arte de um KD3DButton (pre.left_top ...): lista `over`."""
        nd = nodes(stg)
        g = lambda p: uv(nd[pre + '.' + p], state)
        lt, t, rt, l, c, r_, lb, b, rb = (g(p) for p in ('left_top', 'top', 'right_top', 'left', 'center', 'right', 'left_bottom', 'bottom', 'right_bottom'))
        cw, ch = lt[3], lt[4]; rw = rt[3]; bh = lb[4]
        o = []
        def add(k, q, xx, yy, ww, hh):
            if q is None: return
            o.append(('%s_%s' % (tag, k), q[0], q[1], q[2], q[3], q[4], xx, yy, ww, hh))
        add('c', c, x + cw, y + ch, w - cw - rw, h - ch - bh)
        add('t', t, x + cw, y, w - cw - rw, ch); add('b', b, x + cw, y + h - bh, w - cw - rw, bh)
        add('l', l, x, y + ch, cw, h - ch - bh); add('r', r_, x + w - rw, y + ch, rw, h - ch - bh)
        add('lt', lt, x, y, cw, ch); add('rt', rt, x + w - rw, y, rw, ch); add('lb', lb, x, y + h - bh, cw, bh); add('rb', rb, x + w - rw, y + h - bh, rw, bh)
        return o

    BTN_STG, BTN_BLUE, BTN_ORANGE = 'ui_card_auto_equip_dlg.stg', 'card_auto_equip_dlg.btnNo', 'card_auto_equip_dlg.btnYes'
    _tags = {}
    def sbtn(x, y, w, h, text, size=15, orange=False):
        """fundo de botao (arte original, 9-slice) + rotulo; devolve (over, label)."""
        k = '%d_%d' % (x, y)
        return (nine(BTN_STG, BTN_ORANGE if orange else BTN_BLUE, x, y, w, h, 'sb' + k),
                ('@xy %g %g %g %g' % (x, y, w, h), text, size))

    def cells(prefix, x, y, w, h, n, dy=0, cols=1, dx=0):
        return [('%s%d' % (prefix, i), x + (i % cols) * dx, y + (i // cols) * dy, w, h) for i in range(n)]

    def sysscreen(name, sec, stg, hide=(), show=(), place=None, labels=(), fields=(), cl=(), tb=(), on=(), grids=(), iv=(), over=(), focus=None, pv=(), sliders=()):
        btns = [dict(name=n, id='@xy %g %g %g %g' % (x, y, w, h), nostate=True) for (n, x, y, w, h) in cl]
        for b in tb:
            n, i = b[0], b[1]
            btns.append(dict(name=n, id=i, tree=(b[2] if len(b) > 2 else False)))
        foc = list(focus) if focus is not None else [c[0] for c in cl] + [b[0] for b in tb]
        return screen(name=name, base='menus.txt:' + sec, stg=stg, hide=list(hide), show=list(show), place=place or {}, labels=list(labels),
                      fields=list(fields), buttons=btns, focus=foc, on=list(on), grids=list(grids), iv=list(iv), over=list(over), pv=list(pv), sliders=list(sliders))

    def fld(*a):
        return a

    def hub_btn(name):   # botao de retorno padrao
        return []

    # -------------------------------------------------------------- hub
    PH = F._panel_hide
    over, labels, cl, on = [], [('@xy 334 172 136 24', 'Sistemas', 18)], [], []
    BW, BH = 172, 34
    colx = [222, 410, 618]
    for i, (rot, tela, pre) in enumerate(HUB):
        x, y = colx[i % 3], 200 + (i // 3) * 40
        o, lb = sbtn(x, y, BW, BH, rot, 14)
        over += o; labels.append(lb); cl.append(('sys%d' % i, x, y, BW, BH))
        for a in pre:
            on.append(('sys%d' % i, a))
        on.append(('sys%d' % i, 'goto ' + tela))
    sysscreen('sistemas', 'inventario', 'ui_ongame_inven.stg', hide=PH, over=over, labels=labels, cl=cl,
              tb=[('fechar', F.INV + '.btnClose')], on=on + [('fechar', 'back')])

    # -------------------------------------------------------------- cartas: livro
    S = 'ui_monster_card_book.stg'; B = 'monster_card_book'
    gx, gy = ap(S, B + '.monster_card_contents0')[:2]
    cb_hide = [B + '.monster_card_contents%d.%s' % (i, k) for i in range(15) for k in ('monstercard_plus', 'monstercard_percent', 'monstercard_comma', 'monstercard_minus', 'monstercard_lv')]
    cb_hide += [B + '.monster_card_img_view23']
    cc = [('card%d' % i,) + tuple(ap(S, B + '.monster_card_contents%d' % i)) for i in range(15)]
    tb = ([('slot%d' % i, B + '.slot_filter_btn%d' % i) for i in range(5)] + [('grade%d' % i, B + '.grade_filter_btn%d' % i) for i in range(5)]
          + [('own%d' % i, B + '.own_filter_btn%d' % i) for i in range(2)] + [('prev', B + '.pre_page_btn'), ('next', B + '.next_page_btn'), ('fechar', B + '.close_btn')])
    sysscreen('cartas_livro', 'cartas_livro', S, hide=cb_hide, cl=cc, tb=tb,
              grids=[('card', gx, gy, 5, 3, 138.5, 177.5)],
              fields=[fld('cartas_total', 291, 699, 208, 21), fld('cartas_pagina', 509, 699, 208, 21), fld('card_info', 170, 748, 690, 20)],
              on=[('card%d' % i, 'card_view') for i in range(15)] + [('slot%d' % i, 'card_filter slot %d' % i) for i in range(5)]
                 + [('grade%d' % i, 'card_filter grade %d' % i) for i in range(5)] + [('own%d' % i, 'card_filter own %d' % i) for i in range(2)]
                 + [('prev', 'card_page -1'), ('next', 'card_page 1'), ('fechar', 'back'), ('_prev', 'card_page -1'), ('_next', 'card_page 1')])

    # -------------------------------------------------------------- cartas: fusao
    S = 'ui_monster_card_compose.stg'; B = 'monster_card_compose_dlg'
    mc = [('mat%d' % i,) + tuple(ap(S, '%s.materialContainer.material_item_wnd%02d' % (B, i))) for i in range(7)]
    ic = [('inv%d' % i,) + tuple(ap(S, '%s.invenCardContainer.inven_item_wnd%02d' % (B, i))) for i in range(7)]
    chk = [('mixf%d' % i,) + tuple(ap(S, '%s.InvenFilterContainer.item_check_btn%d' % (B, i))) for i in range(4)]
    chk = [(n, x - 4, y - 4, w + 40, h + 8) for (n, x, y, w, h) in chk]
    cf_hide = [B + '.InvenFilterContainer.item_check_btn%d.check' % i for i in range(4)]
    for k in ('materialContainer.material_item_wnd%02d', 'invenCardContainer.inven_item_wnd%02d'):
        for i in range(7):
            cf_hide += ['%s.%s.%s' % (B, k % i, n) for n in ('monstercard_plus', 'monstercard_percent', 'monstercard_comma', 'monstercard_minus', 'monstercard_lv')]
    cf_iv = [('mixf%d' % i, 1, ('elem', B + '.InvenFilterContainer.item_check_btn%d.check' % i)) for i in range(4)]
    sysscreen('cartas_fusao', 'cartas_fusao', S, hide=cf_hide + [B + '.monster_card_roulette', B + '.item_img_on'], cl=mc + ic + chk,
              tb=[('fundir', B + '.btn_ok'), ('prev', B + '.btn_prev_page'), ('next', B + '.btn_next_page'), ('fechar', B + '.btn_cancel')],
              grids=[('mat', mc[0][1], mc[0][2], 7, 1, 115, 150), ('inv', ic[0][1], ic[0][2], 7, 1, 115, 150)],
              iv=cf_iv,
              fields=[fld('mix_pontos', 322, 141, 200, 20), fld('mix_faixa', 500, 141, 220, 20), fld('mix_resultado', 322, 600, 380, 24), fld('cartas_pagina', 386, 693, 176, 24), fld('card_info', 105, 732, 800, 24)],
              on=[('mat%d' % i, 'card_unmix %d' % i) for i in range(7)] + [('inv%d' % i, 'card_pick %d' % i) for i in range(7)]
                 + [('mixf%d' % i, 'card_filter_mix %d' % i) for i in range(4)]
                 + [('fundir', 'card_fuse'), ('prev', 'card_page -1'), ('next', 'card_page 1'), ('fechar', 'back'), ('_prev', 'card_page -1'), ('_next', 'card_page 1')])

    # -------------------------------------------------------------- sockets
    S = 'ui_item_socket_management_dlg.stg'; B = 'item_socket_management_dlg'
    bx, by = ap(S, B + '.window')[:2]
    sk_hide = [B + '.window.tabToggleGroup', B + '.window.header', B + '.window.static_Title_(1)', B + '.window.MainPanel',
               B + '.grid', B + '.action_btn*', B + '.condition_info_back', B + '.background', B + '.scroll_bar']
    sk_over, sk_lab = [], [('@xy %g %g 360 26' % (bx + 120, by + 18), 'Sockets de cartas', 20)]
    for i, (t, ax) in enumerate([('Inserir carta', 235), ('Remover (gema)', 235)]):
        pass
    gx, gy = bx + 40, 50 + 320
    over_btn, lb1 = sbtn(bx + 60, 587, 220, 40, 'Inserir carta', 15, True)
    over_btn2, lb2 = sbtn(bx + 320, 587, 220, 40, 'Remover (gema)', 15)
    CS = 'ui_collection_wnd.stg'
    frame = nine(CS, 'collection_wnd.MainBG', 212, 50, 600, 668, 'skfr')
    xo, xl = sbtn(772, 62, 28, 28, 'X', 14)
    sysscreen('socket', 'cartas_auto', S, hide=['*'], over=frame + xo + over_btn + over_btn2, labels=[xl, sk_lab[0], lb1, lb2, ('@xy %g 192 360 24' % (bx + 120), 'Slots do equipamento', 14)],
              cl=[('fechar', 772, 62, 28, 28), ('eqitem', 212 + 252, 50 + 206, 96, 96)] + cells('scard', bx + 38, 50 + 320, 94, 122, 5, 0, 5, 98)
                 + cells('ssock', bx + 90, 50 + 330 - 150, 80, 80, 5, 0, 5, 92),
              fields=[fld('socket_item', 212 + 188, 50 + 158, 225, 21), fld('socket_desc', 212 + 37, 50 + 115, 525, 24), fld('socket_slots', bx + 60, 50 + 480, 480, 22),
                      fld('socket_carta', bx + 60, 50 + 508, 480, 22), fld('socket_pagina', bx + 230, 50 + 635, 140, 22)],
              grids=[('scard', bx + 38, 50 + 320, 5, 1, 98, 122)],
              on=[('eqitem', 'socket_pick_item')] + [('scard%d' % i, 'socket_pick_card %d' % i) for i in range(5)] + [('ssock%d' % i, 'socket_pick_slot %d' % i) for i in range(5)]
                 + [('fechar', 'back'), ('_prev', 'socket_page -1'), ('_next', 'socket_page 1')])

    # -------------------------------------------------------------- auto-equip de cartas
    S = 'ui_card_auto_equip_dlg.stg'; B = 'card_auto_equip_dlg'
    sysscreen('cartas_auto', 'cartas_auto', S, hide=[B + '.clickGuard', B + '.InfoAfter'],
              labels=[('@xy 450 241 360 36', 'Equipar cartas automaticamente', 18), ('@xy 460 503 160 40', 'Sim', 18), ('@xy 640 503 160 40', 'Não', 18)],
              fields=[fld('auto_info', 480, 349, 300, 70), fld('auto_resultado', 450, 418, 360, 60)],
              tb=[('sim', B + '.btnYes', True), ('nao', B + '.btnNo', True)],
              on=[('sim', 'card_auto_equip'), ('sim', 'back'), ('nao', 'back')], focus=['sim', 'nao'])

    # -------------------------------------------------------------- sets (sem tela propria no depot: moldura do inventario)
    SR_X, SR_Y, SR_W, SR_H = 222, 200, 371, 34
    set_over = [('setback%d' % r, 'ui_ogi.tex', 384, 372, 52, 52, SR_X, SR_Y + r * (SR_H + 2), SR_W, SR_H) for r in range(6)]
    sysscreen('sets', 'inventario', 'ui_ongame_inven.stg', hide=PH, over=set_over,
              labels=[('@xy 334 172 136 24', 'Conjuntos', 18), ('@xy 640 193 150 20', 'Bônus do set', 14)]
                     + [('@xy 618 %d 95 22' % (ln - 6), nm, 14) for ln, nm in zip((221, 250, 302, 332, 362, 392, 422), ('Peças', 'Total', '2 peças', '3 peças', '4 peças', '5 peças', '6 peças'))],
              cl=cells('set', SR_X, SR_Y, SR_W, SR_H, 6, SR_H + 2),
              tb=[('prev', F.INV + '.btnPrev'), ('next', F.INV + '.btnNext'), ('fechar', F.INV + '.btnClose')],
              fields=[fld('set_pecas', 717, 215, 92, 22), fld('set_total', 717, 244, 92, 22), fld('set_b2', 717, 296, 92, 22), fld('set_b3', 717, 326, 92, 22),
                      fld('set_b4', 717, 356, 92, 22), fld('set_b5', 717, 386, 92, 22), fld('set_b6', 717, 416, 92, 22), fld('set_nome', 232, 425, 360, 22),
                      fld('set_texto', 232, 450, 360, 22), fld('set_pagina', 717, 448, 92, 22)]
                     + [fld('set_nome%d' % r, SR_X + 6, SR_Y + r * (SR_H + 2), SR_W - 80, SR_H) for r in range(6)]
                     + [fld('set_cont%d' % r, SR_X + SR_W - 74, SR_Y + r * (SR_H + 2), 68, SR_H) for r in range(6)],
              on=[('set%d' % r, 'set_view') for r in range(6)] + [('prev', 'set_page -1'), ('next', 'set_page 1'), ('fechar', 'back'), ('_prev', 'set_page -1'), ('_next', 'set_page 1')],
              pv=[('txt', SR_X + 8, SR_Y + 7 + r * (SR_H + 2), 13, t) for r, t in enumerate(['Knight Set   3/5', 'Dragon Set   1/6'])])

    # -------------------------------------------------------------- runas
    S = 'ui_rune_enchant_dlg.stg'; B = 'ui_rune_enchant_dlg'
    t = ap(S, B + '.sub_back.inner.topGroup.targetItem')
    sysscreen('runas', 'runas', S, hide=[B + '.tooltips', B + '.ButtonGroup', B + '.btnHelp', B + '.sub_back.inner.bottomGroup.counterGroup', B + '.sub_back.inner.topGroup.levelRoot'],
              labels=[('@xy 292 78 440 36', 'Aprimorar Runa', 22), ('@xy 454 650 220 40', 'Aprimorar', 20)],
              cl=[('runa', t[0] - 6, t[1] - 6, 92, 92), ('runa_ant', t[0] - 110, t[1] + 14, 44, 44), ('runa_prox', t[0] + 144, t[1] + 14, 44, 44)]
                 + cells('rune_nv', 262, 356, 120, 28, 4, 0, 4, 126),
              tb=[('aprimorar', B + '.sub_back.inner.actionGroup.buttonRun'), ('fechar', B + '.btn_close')],
              fields=[fld('rune_nome', 232, 124, 560, 22), fld('rune_nivel', 232, 305, 560, 22), fld('rune_efeito1', 262, 350, 500, 24), fld('rune_efeito2', 262, 382, 500, 24),
                      fld('rune_efeito3', 262, 414, 500, 24), fld('rune_set', 266, 466, 500, 22), fld('rune_pedra', 360, 543, 130, 24), fld('rune_exp', 232, 500, 560, 22),
                      fld('rune_custo', 330, 650, 130, 30)],
              on=[('runa', 'rune_pick'), ('runa_ant', 'rune_prev'), ('runa_prox', 'rune_next'), ('aprimorar', 'rune_enchant'), ('fechar', 'back'), ('_prev', 'rune_prev'), ('_next', 'rune_next')]
                 + [('rune_nv%d' % i, 'rune_pick') for i in range(4)])
    # (os 4 rune_nv* acima so existem para focar as linhas de efeito; ver docs/ui.md)

    # -------------------------------------------------------------- forja
    S = 'ui_new_forge.stg'; B = 'new_forge_dlg'; CR = B + '.new_forge_item_creation_dlg'; BK = B + '.new_forge_item_breakup_dlg'; CF = B + '.new_forge_item_crafting_dlg'
    lx, ly = ap(S, CR + '.creation_recipe_bar')[:2]
    sc_ = ap(S, CR + '.scroll')
    craft_hide = [CF + '.material_item', CF + '.result_item_back', CF + '.state0', CF + '.state1', CF + '.state2']
    def forge_common(extra_hide, tab_on):
        return [('make_tab', B + '.create_btn'), ('brk_tab', B + '.breakup_btn')]
    forge_cl_common = lambda: [('cnt_del',) + tuple(ap(S, CF + '.item_count_del')), ('cnt_add',) + tuple(ap(S, CF + '.item_count_add')),
                              ('cnt_min',) + tuple(ap(S, CF + '.item_count_min')), ('cnt_max',) + tuple(ap(S, CF + '.item_count_max'))]
    sysscreen('forja', 'forja', S, hide=[BK, CF + '.material_item', CF + '.result_item_back', CF + '.state0', CF + '.state1', CF + '.state2', B + '.create_btn', B + '.sel_breakup_btn'],
              show=[CR], labels=[('@xy 590 546 100 20', 'Quantidade', 13)],
              cl=cells('rec', lx, ly, 311, 34, 14, 34) + forge_cl_common(),
              tb=[('desmontar', B + '.breakup_btn')] + [('filtro%d' % i, CR + '.slot_filter_btn%d' % i) for i in range(6)] + [('ord%d' % i, CR + '.recipe_sort_btn%d' % i) for i in range(4)]
                 + [('iniciar', CF + '.start_btn'), ('pausar', CF + '.stop_btn'), ('fechar', B + '.close_btn')],
              fields=[fld('forge_item', 470, 120, 300, 24), fld('forge_qtd', 570 + 12, 468, 87, 20), fld('forge_gp', 480, 104, 87, 20), fld('forge_custo', 660, 104, 87, 20), fld('forge_pagina', 120, 700, 200, 20),
                      fld('forge_desc', 470, 540, 320, 80), fld('forge_estado', 470, 640, 320, 24)]
                     + [fld('rec_nome%d' % r, lx + 4, ly + r * 34, 230, 34) for r in range(14)] + [fld('rec_gp%d' % r, lx + 236, ly + r * 34, 72, 34) for r in range(14)],
              on=[('rec%d' % r, 'forge_pick %d' % r) for r in range(14)] + [('cnt_del', 'forge_count -1'), ('cnt_add', 'forge_count 1'), ('cnt_min', 'forge_count min'), ('cnt_max', 'forge_count max'),
                  ('desmontar', 'goto forja_desmontar')] + [('filtro%d' % i, 'forge_filter %d' % i) for i in range(6)] + [('ord%d' % i, 'forge_sort %d' % i) for i in range(4)]
                 + [('iniciar', 'forge_make'), ('pausar', 'forge_cancel'), ('fechar', 'back'), ('_prev', 'forge_page -1'), ('_next', 'forge_page 1')],
              grids=[('rec', lx, ly, 1, 14, 311, 34)])
    bkx, bky = ap(S, BK + '.background')[:2]
    brk_over = [('brkb%d' % i, 'ui_forge00.tex', 413, 2, 89, 90, bkx + 8 + (i % 4) * 82, bky + 8 + (i // 4) * 70, 62, 62) for i in range(0)]
    sysscreen('forja_desmontar', 'forja', S, hide=[CR, CF + '.material_item', CF + '.result_item_back', CF + '.state0', CF + '.state1', CF + '.state2', B + '.breakup_btn', B + '.sel_create_btn',
                                              CF + '.create_item_back0', CF + '.create_item_back1', CF + '.create_item_back2', CF + '.create_item_back3', CF + '.static_cost_title'],
              show=[BK, B + '.sel_breakup_btn'],
              labels=[('@xy 60 540 270 26', 'Selecione itens para desmontar', 13), ('@xy 410 440 360 26', 'Materiais obtidos', 14)],
              cl=cells('brk', bkx + 6, bky + 6, 62, 62, 40, 66, 5, 66) + [('cnt_del',) + tuple(ap(S, CF + '.item_count_del')), ('cnt_add',) + tuple(ap(S, CF + '.item_count_add'))],
              tb=[('criar', B + '.create_btn'), ('iniciar', CF + '.start_btn'), ('pausar', CF + '.stop_btn'), ('fechar', B + '.close_btn')],
              grids=[('brk', bkx + 6, bky + 6, 5, 8, 66, 66)],
              fields=[fld('forge_item', 470, 120, 300, 24), fld('forge_qtd', 582, 468, 87, 20), fld('forge_pagina', 120, 700, 200, 20), fld('forge_desc', 420, 480, 360, 100), fld('forge_estado', 470, 640, 320, 24)],
              on=[('brk%d' % i, 'forge_breakup_pick %d' % i) for i in range(40)] + [('cnt_del', 'forge_count -1'), ('cnt_add', 'forge_count 1'), ('criar', 'goto forja'),
                  ('iniciar', 'forge_breakup'), ('pausar', 'forge_cancel'), ('fechar', 'back'), ('_prev', 'forge_page -1'), ('_next', 'forge_page 1')])
    # remove a lista de rec de preview se nao houver espaco (apenas registro)

    # -------------------------------------------------------------- Chase
    S = 'ui_chase_skilltree_dlg.stg'; B = 'ui_chase_skilltree_dlg'
    ml = ap(S, B + '.main.layout')
    chs_cl, chs_f, chs_on = [], [], []
    for c in range(3):
        t0 = ap(S, '%s.main.layout.Type_(%d)' % (B, c)); l0 = ap(S, '%s.main.layout.Type_(%d).layout' % (B, c)); rs = ap(S, '%s.main.layout.Type_(%d).btnReset' % (B, c))
        for r in range(5):
            i = c * 5 + r
            chs_cl.append(('chs%d' % i, l0[0], l0[1] + r * 70, 212, 66))
            chs_f += [fld('chs_nome%d' % i, l0[0] + 56, l0[1] + r * 70 + 4, 150, 28), fld('chs_lv%d' % i, l0[0] + 56, l0[1] + r * 70 + 34, 150, 26)]
            chs_on.append(('chs%d' % i, 'chase_up'))
        chs_cl.append(('reset%d' % c, rs[0], rs[1], 70, 22)); chs_on.append(('reset%d' % c, 'chase_reset %d' % c))
        chs_f.append(fld('chase_tipo%d' % c, t0[0], t0[1], 244, 36))
    chs_over = []
    for c in range(3):
        l0 = ap(S, '%s.main.layout.Type_(%d).layout' % (B, c))
        for r in range(5):
            chs_over.append(('chsback%d_%d' % (c, r), 'ui_ogi.tex', 384, 372, 52, 52, l0[0], l0[1] + r * 70, 212, 66))
    pg = ap(S, B + '.skillPage')
    ob = []
    labels = [('@xy 80 54 864 36', 'Árvore de Chase', 22)]
    for i in range(6):
        o, lb = sbtn(pg[0] + i * 35, pg[1], 30, 30, '+' if i == 5 else str(i + 1), 13)
        ob += o; labels.append(lb); chs_cl.append(('chpg%d' % i, pg[0] + i * 35, pg[1], 30, 30)); chs_on.append(('chpg%d' % i, 'chase_page %d' % i))
    sysscreen('chase', 'chase', S, hide=[B + '.btnHelp', B + '.tooltips', B + '.levelRoot.expSlider', B + '.levelRoot.chaseLevelMarkLarge'], over=chs_over + ob,
              labels=labels + [('@xy 156 134 120 34', 'Pontos', 15)],
              cl=chs_cl, tb=[('fechar', B + '.btn_close')],
              fields=chs_f + [fld('chase_nivel', 182, 133, 150, 18), fld('chase_pct', 422, 133, 93, 18), fld('chase_pontos', 661, 134, 120, 34), fld('chase_item', 790, 134, 102, 34),
                              fld('chase_desc', 205, 136, 300, 50), fld('chase_exp', 181, 152, 334, 12), fld('chase_info', 110, 650, 800, 50)],
              grids=[('chs', ap(S, B + '.main.layout.Type_(0).layout')[0], ap(S, B + '.main.layout.Type_(0).layout')[1], 3, 5, 261, 70)],
              on=chs_on + [('fechar', 'back'), ('_prev', 'chase_page -1'), ('_next', 'chase_page 1')])

    # -------------------------------------------------------------- colecao (titulo / pet / carta) + coordi
    S = 'ui_collection_wnd.stg'; B = 'collection_wnd'
    CRX, CRY = 118, 185
    tabs = [('Títulos', 'colecao_titulo'), ('Pets', 'colecao_pet'), ('Cartas', 'colecao_carta'), ('Coordi', 'coordi_colecao')]
    def colecao(name, view, tabidx, tipo, pagelabel):
        ov, lbs, cl, on = [], [('@xy 185 44 651 43', {'titulo': 'Coleção de Títulos', 'pet': 'Coleção de Pets', 'carta': 'Coleção de Cartas'}[tipo], 22)], [], []
        for i, (rot, tela) in enumerate(tabs):
            x, y, w, h = 110 + i * 120, 106, 116, 32
            o, lb = sbtn(x, y, w, h, rot, 14, orange=(i == tabidx)); ov += o; lbs.append(lb)
            cl.append(('tab%d' % i, x, y, w, h)); on.append(('tab%d' % i, 'goto ' + tela if i != tabidx else 'coll_tab ' + tipo))
        rows = cells('col', CRX, CRY, 780, 40, 9, 42)
        ov += [('colback%d' % r, 'ui_ogi.tex', 384, 372, 52, 52, CRX, CRY + r * 42, 780, 40) for r in range(9)]
        ob, lb = sbtn(110 + 4 * 120 + 40, 106, 120, 32, 'Equipar (X)', 13, True) if tipo == 'titulo' else (None, None)
        bt = []
        if tipo == 'titulo':
            o, lb = sbtn(600, 598, 180, 40, 'Equipar', 15, True); ov += o; lbs.append(lb); bt.append(('colequip', 600, 598, 180, 40)); on.append(('colequip', 'coll_equip'))
            o, lb = sbtn(400, 598, 180, 40, 'Remover', 15); ov += o; lbs.append(lb); bt.append(('colunequip', 400, 598, 180, 40)); on.append(('colunequip', 'coll_unequip'))
        on += [('col%d' % r, 'coll_pick') for r in range(9)] + [('fechar', 'back'), ('_prev', 'coll_page -1'), ('_next', 'coll_page 1')]
        o1, l1 = sbtn(120, 648, 100, 30, '< Ant.', 13); o2, l2 = sbtn(230, 648, 100, 30, 'Prox. >', 13)
        ov += o1 + o2; lbs += [l1, l2]
        bt += [('colprev', 120, 648, 100, 30), ('colnext', 230, 648, 100, 30)]; on += [('colprev', 'coll_page -1'), ('colnext', 'coll_page 1')]
        sysscreen(name, 'colecao', S, hide=[B + '.' + v for v in ('commonView.tabToggleGroup', 'emoticonView', 'titleView', 'petView', 'monsterCardView', 'monsterCardComposeView', 'commonHeader')] + ['emoticon_wnd*'],
                  over=ov, labels=lbs, cl=cl + rows + bt, tb=[('fechar', B + '.btn_close')],
                  fields=[fld('coll_nome', 118, 560, 780, 24), fld('coll_desc', 118, 588, 480, 50), fld('coll_efeito', 118, 618, 480, 24), fld('coll_progresso', 340, 648, 300, 30),
                          fld('coll_estado', 790, 560, 108, 24), fld('coll_pagina', 460, 648, 100, 30)]
                         + [fld('col_nome%d' % r, CRX + 8, CRY + r * 42, 560, 40) for r in range(9)] + [fld('col_estado%d' % r, CRX + 580, CRY + r * 42, 196, 40) for r in range(9)],
                  grids=[('col', CRX, CRY, 1, 9, 780, 42)], on=on, focus=[c[0] for c in cl + rows + bt] + ['fechar'])
    colecao('colecao_titulo', 'titleView', 0, 'titulo', 'Títulos')
    colecao('colecao_pet', 'petView', 1, 'pet', 'Pets')
    colecao('colecao_carta', 'monsterCardView', 2, 'carta', 'Cartas')

    S = 'ui_char_collection_dlg.stg'; B = 'char_collection_dlg'
    ov, lbs, cl, on = [], [('@xy 57 67 938 40', 'Coleção Coordi (Chase Coordi)', 22)], [], []
    for i in range(6):
        x, y, w, h = 70 + i * 140, 106, 134, 34
        o, lb = sbtn(x, y, w, h, 'Temporada %d' % (i + 1), 13); ov += o; lbs.append(lb); cl.append(('cctab%d' % i, x, y, w, h)); on.append(('cctab%d' % i, 'coordi_tab %d' % i))
    cc_cells = cells('cc', 78, 150, 168, 236, 10, 244, 5, 178)
    ov += [('ccback%d' % i, 'ui_ogi.tex', 384, 372, 52, 52, 78 + (i % 5) * 178, 150 + (i // 5) * 244, 168, 236) for i in range(10)]
    o, lb = sbtn(78, 650, 200, 40, 'Prêmio do conjunto', 14, True); ov += o; lbs.append(lb); cl.append(('ccclaim', 78, 650, 200, 40))
    o, l1 = sbtn(620, 650, 100, 40, '< Ant.', 13); ov += o; lbs.append(l1); cl.append(('ccprev', 620, 650, 100, 40))
    o, l2 = sbtn(730, 650, 100, 40, 'Prox. >', 13); ov += o; lbs.append(l2); cl.append(('ccnext', 730, 650, 100, 40))
    sysscreen('coordi_colecao', 'coordi_colecao', S, hide=[B + '.TabGroup', B + '.DlgContainer'], over=ov, labels=lbs, cl=cl + cc_cells,
              tb=[('fechar', B + '.btnClose')],
              fields=[fld('cc_progresso', 290, 656, 300, 28), fld('cc_bonus', 290, 690, 650, 24), fld('cc_nome', 840, 156, 140, 24), fld('cc_pagina', 520, 656, 90, 28)]
                     + [fld('cc_nome%d' % i, 78 + (i % 5) * 178, 150 + (i // 5) * 244 + 206, 168, 28) for i in range(10)],
              grids=[('cc', 78, 150, 5, 2, 178, 244)],
              on=on + [('cc%d' % i, 'coordi_view') for i in range(10)] + [('ccclaim', 'coordi_claim'), ('ccprev', 'coordi_page -1'), ('ccnext', 'coordi_page 1'), ('fechar', 'back'), ('_prev', 'coordi_tab -1'), ('_next', 'coordi_tab 1')],
              focus=[c[0] for c in cl + cc_cells] + ['fechar'])

    # -------------------------------------------------------------- missao diaria
    S = 'ui_dailyquest_dlg.stg'; B = 'gc_dailyquest'
    qx, qy = ap(S, B + '.QuestList.ScrollView')[:2]
    dq_over = [('dqback%d' % r, 'ui_ogi.tex', 384, 372, 52, 52, qx, qy + r * 66, 356, 64) for r in range(8)]
    o1, l1 = sbtn(qx, 142, 170, 28, 'Personagem', 13, orange=True); o2, l2 = sbtn(qx + 180, 142, 170, 28, 'Conta', 13)
    sysscreen('diaria', 'diaria', S, hide=[B + '.ing_(1)', B + '.QuestList.tabToggleGroup', B + '.QuestList.QuestTitleGroup', B + '.QuestList.ScrollView',
                                           B + '.QuestDetail.SubQuestDeco.model_NPC', B + '.QuestDetail.RewardContainer.NormalRewardGroup', B + '.QuestDetail.SubQuestProgress.subPointTemplate'],
              over=dq_over + o1 + o2, labels=[('@xy 106 39 811 43', 'Missão Diária', 22), l1, l2, ('@xy 522 566 376 24', 'Recompensas', 13)],
              cl=[('dqtab0', qx, 142, 170, 28), ('dqtab1', qx + 180, 142, 170, 28)] + cells('dq', qx, qy, 356, 64, 8, 66),
              tb=[('completar', B + '.QuestDetail.btn_complete', True), ('fechar', B + '.btn_close')],
              grids=[('dq', qx, qy, 1, 8, 356, 66)],
              fields=[fld('dq_nome', 522, 109, 376, 33), fld('dq_progresso', 527, 150, 366, 20), fld('dq_barra', 527, 203, 334, 12), fld('dq_info', 527, 238, 266, 83), fld('dq_estado', 812, 238, 71, 77),
                      fld('dq_npc', 533, 354, 354, 82), fld('dq_exp', 558, 540, 132, 17), fld('dq_gp', 731, 540, 110, 17), fld('dq_recompensa', 515, 566, 130, 57), fld('dq_pagina', 200, 705, 200, 20)]
                     + [fld('dq_nome%d' % r, qx + 8, qy + r * 66 + 4, 270, 30) for r in range(8)] + [fld('dq_estado%d' % r, qx + 280, qy + r * 66 + 4, 72, 56) for r in range(8)]
                     + [fld('dq_prog%d' % r, qx + 8, qy + r * 66 + 36, 270, 24) for r in range(8)],
              on=[('dqtab0', 'daily_tab 0'), ('dqtab1', 'daily_tab 1')] + [('dq%d' % r, 'daily_pick %d' % r) for r in range(8)] + [('completar', 'claim_daily'), ('fechar', 'back'), ('_prev', 'daily_page -1'), ('_next', 'daily_page 1')])

    # -------------------------------------------------------------- growth mission
    S = 'ui_growth_mission_dlg.stg'; B = 'ui_growth_mission_dlg'
    gx, gy = ap(S, B + '.main_mission.ScrollView.view.content')[:2]
    gm_over = [('gmback%d_%d' % (c, r), 'ui_ogi.tex', 384, 372, 52, 52, gx + c * 438, gy + r * 62, 428, 58) for c in range(2) for r in range(9)]
    sysscreen('growth', 'growth', S, hide=[B + '.main_mission.NoMission', B + '.main_mission.ScrollView.view'], over=gm_over,
              labels=[('@xy 31 39 966 43', 'Missões de Crescimento', 22)],
              cl=cells('gm', gx, gy, 428, 58, 18, 62, 2, 438), tb=[('fechar', B + '.btn_close')],
              grids=[('gm', gx, gy, 2, 9, 438, 62)],
              fields=[fld('gm_pagina', 440, 700, 140, 20), fld('gm_vp', 80, 700, 220, 20), fld('gm_info', 620, 700, 330, 20)]
                     + [fld('gm_nome%d' % i, gx + (i % 2) * 438 + 6, gy + (i // 2) * 62 + 4, 300, 28) for i in range(18)]
                     + [fld('gm_prog%d' % i, gx + (i % 2) * 438 + 6, gy + (i // 2) * 62 + 30, 300, 24) for i in range(18)]
                     + [fld('gm_recomp%d' % i, gx + (i % 2) * 438 + 312, gy + (i // 2) * 62 + 4, 112, 50) for i in range(18)],
              on=[('gm%d' % i, 'growth_claim %d' % i) for i in range(18)] + [('fechar', 'back'), ('_prev', 'growth_page -1'), ('_next', 'growth_page 1')])

    # -------------------------------------------------------------- presenca (calendario)
    S = 'ui_attendance_calendar.stg'; B = 'attendance_calendar'
    dx, dy = ap(S, B + '.day_box')[:2]
    pa = ap(S, B + '.perfect_attendance_box'); ms = ap(S, B + '.month_all_check_button')
    at_iv = [('monthdone', 1, ('elem', B + '.month_check'))]
    sysscreen('presenca', 'presenca', S, hide=[B + '.day_box', B + '.perfect_attendance_box', B + '.month_check', B + '.mark01'] + [B + '.month_static%d' % i for i in range(1, 13)],
              iv=at_iv + [('mes', i, ('elem', B + '.month_static%d' % i)) for i in range(1, 13)],
              labels=[('@xy 286 63 455 30', 'Presença diária', 20)] + [('@xy %g %g 47 20' % (dx + i * 47.6 - 3, 220), n, 12) for i, n in enumerate(['Dom', 'Seg', 'Ter', 'Qua', 'Qui', 'Sex', 'Sáb'])],
              cl=cells('att', dx, dy, 46, 60, 35, 62, 7, 47.6) + [('perfeita', pa[0], pa[1], pa[2], pa[3])],
              tb=[('mensal', B + '.month_all_check_button'), ('fechar', B + '.exit_button')],
              grids=[('att', dx, dy, 7, 5, 47.6, 62)],
              fields=[fld('att_mesano', 387, 127, 288, 26), fld('att_tempo', 368, 187, 125, 20), fld('att_pontos', 617, 187, 103, 20)]
                     + [fld('att_dia%d' % i, dx + (i % 7) * 47.6 + 2, dy + (i // 7) * 62 + 2, 20, 16) for i in range(35)],
              on=[('att%d' % i, 'attendance_claim') for i in range(35)] + [('perfeita', 'attendance_perfect'), ('mensal', 'attendance_month'), ('fechar', 'back'), ('_prev', 'attendance_month_page -1'), ('_next', 'attendance_month_page 1')])

    # -------------------------------------------------------------- gacha
    S = 'ui_gacha_pong_dlg.stg'; B = 'gacha_pong_dlg'
    ok = ap(S, B + '.ok_btn'); rl = ap(S, B + '.reward_list')
    sysscreen('gacha', 'gacha', S, hide=[B + '.back_machine1', B + '.back_machine2', B + '.ok_btn_img1', B + '.ok_btn_img2', B + '.tooltip_img'],
              iv=[('gacha', 1, ('elem', B + '.back_machine1')), ('gacha', 2, ('elem', B + '.back_machine2'))],
              cl=[('puxar', ok[0], ok[1], ok[2], ok[3]), ('lista', rl[0], rl[1], rl[2], rl[3])],
              tb=[('comprar', B + '.buy_btn'), ('fechar', B + '.close_btn')],
              fields=[fld('gacha_total', 553, 245, 84, 19), fld('gacha_premios', 553, 267, 84, 19), fld('gacha_moedas', 302, 163, 136, 22), fld('gacha_lista', 363, 155, 185, 20),
                      fld('gacha_item', 380, 345, 120, 24), fld('gacha_dica', 200, 556, 165, 43), fld('gacha_resultado', 240, 640, 300, 30)],
              on=[('puxar', 'gacha_pull'), ('lista', 'gacha_list 1'), ('comprar', 'gacha_buy'), ('fechar', 'back'), ('_prev', 'gacha_list -1'), ('_next', 'gacha_list 1')])

    # -------------------------------------------------------------- hero dungeon: info / recompensa / loja
    S = 'ui_hero_dungeon_dlg_s6.stg'; B = 'hero_dungeon_info_s6_dlg'
    hx, hy = ap(S, B + '.hero_slot00')[:2]
    hi_hide = ['hero_dungeon_reward_s6_dlg', 'hero_dungeon_shop_s6_dlg', B + '.opentime_box']
    hero_over = [('herback%d' % r, 'ui_ogi.tex', 384, 372, 52, 52, hx, hy + r * 32, 564, 31) for r in range(11)]
    sysscreen('hero_dungeon', 'hero_dungeon', S, hide=hi_hide, over=hero_over, labels=[],
              cl=[('hero%d' % r, hx, hy + r * 32, 564, 31) for r in range(11)],
              tb=[('esq', B + '.btn_left'), ('dir', B + '.btn_right'), ('fechar', B + '.btn_close')],
              fields=[fld('hero_pagina', 380, 572, 100, 22), fld('hero_info', 230, 604, 560, 40)]
                     + [fld('hero_nome%d' % r, hx + 6, hy + r * 32, 360, 31) for r in range(11)] + [fld('hero_estado%d' % r, hx + 380, hy + r * 32, 180, 31) for r in range(11)],
              on=[('hero%d' % r, 'pick_hero %d' % r) for r in range(11)] + [('hero%d' % r, 'goto sala_dungeon') for r in range(11)]
                 + [('esq', 'hero_page -1'), ('dir', 'hero_page 1'), ('fechar', 'back'), ('_prev', 'hero_page -1'), ('_next', 'hero_page 1')])
    B = 'hero_dungeon_reward_s6_dlg'
    sysscreen('hero_recompensa', 'hero_dungeon', S, hide=['hero_dungeon_info_s6_dlg', 'hero_dungeon_shop_s6_dlg'], labels=[('@xy 473 126 192 23', 'Recompensas', 18)],
              cl=[('rw%d' % i,) + tuple(ap(S, '%s.itemslot%02d' % (B, i))) for i in range(6)],
              tb=[('ok', B + '.btn_ok'), ('fechar', B + '.btn_close')],
              grids=[('rw', 265, 211, 3, 2, 164, 185)],
              fields=[fld('rw_desc', 270, 178, 482, 34)] + [fld('rw_nome%d' % i, 265 + (i % 3) * 164 + 8, 211 + (i // 3) * 185 + 130, 150, 40) for i in range(6)],
              on=[('ok', 'back'), ('fechar', 'back')] + [('rw%d' % i, 'hero_reward_view') for i in range(6)])
    B = 'hero_dungeon_shop_s6_dlg'
    hp = ap(S, B + '.hero_shop_panel'); hs = ap(S, B + '.hero_shop_side_panel')
    sysscreen('hero_loja', 'hero_dungeon', S, hide=['hero_dungeon_info_s6_dlg', 'hero_dungeon_reward_s6_dlg', B + '.btn_tab0', B + '.btn_tab1'],
              labels=[],
              cl=cells('hl', hp[0] + 6, hp[1] + 62, 160, 190, 6, 190, 3, 170) + [('tabh0', 117, 137, 141, 31), ('tabh1', 256, 137, 150, 31)],
              tb=[('fechar', B + '.btn_close')],
              grids=[('hl', hp[0] + 6, hp[1] + 62, 3, 2, 170, 190)],
              fields=[fld('hero_moedas', 360, 200, 130, 20), fld('hero_lista', hs[0] + 8, hs[1] + 90, 280, 100), fld('hero_upg_info', hs[0] + 8, hs[1] + 380, 300, 40), fld('hero_pagina', 215, 641, 120, 22)]
                     + [fld('hl_nome%d' % i, hp[0] + 6 + (i % 3) * 170 + 6, hp[1] + 62 + (i // 3) * 190 + 120, 150, 28) for i in range(6)]
                     + [fld('hl_preco%d' % i, hp[0] + 6 + (i % 3) * 170 + 30, hp[1] + 62 + (i // 3) * 190 + 154, 100, 22) for i in range(6)],
              on=[('hl%d' % i, 'hero_buy') for i in range(6)] + [('tabh0', 'hero_tab 0'), ('tabh1', 'hero_tab 1'), ('fechar', 'back'), ('_prev', 'hero_page -1'), ('_next', 'hero_page 1')])

    # -------------------------------------------------------------- VIP
    S = 'ui_vip_reward.stg'; B = 'vip_reward'
    pe = [ap(S, B + '.sizing_period_background%d' % i) for i in range(4)]
    sysscreen('vip', 'vip', S, hide=[B + '.sizing_period_background_lock*', B + '.btn_view_benefit0', B + '.img_period_string'],
              cl=[('vip%d' % i, pe[i][0], pe[i][1], pe[i][2], pe[i][3]) for i in range(4)],
              tb=[('aba_novo', B + '.btn_new_user_off'), ('aba_vip', B + '.btn_vip_user_off'), ('confirmar', B + '.btn_confirm'), ('fechar', B + '.btn_close')],
              iv=[('vip_aba', 0, ('elem', B + '.btn_new_user')), ('vip_aba', 1, ('elem', B + '.btn_vip_user'))],
              fields=[fld('vip_sobre', 309, 163, 392, 54), fld('vip_compra', 627, 229, 68, 20), fld('vip_final', 604, 261, 90, 22)]
                     + [fld('vip_beneficio%d' % i, 337, 261 + i * 0, 175, 16) for i in range(1)]
                     + [fld('vip_periodo%d' % i, 300, pe[i][1] + 9, 56, 18) for i in range(4)] + [fld('vip_texto%d' % i, 373, pe[i][1] + 9, 341, 17) for i in range(4)],
              on=[('vip%d' % i, 'vip_claim %d' % i) for i in range(4)] + [('aba_novo', 'vip_tab 0'), ('aba_vip', 'vip_tab 1'), ('confirmar', 'vip_claim'), ('fechar', 'back')])
