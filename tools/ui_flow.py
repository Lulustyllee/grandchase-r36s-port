"""Gera converted/ui/flow.txt (fluxo de menus offline p/ controle) + previews flow_preview_<tela>.png.
Le menus.txt/hud.txt (ja exportados por ui_export.py) e os .stg decifrados (estados normal/hover/pressed dos botoes).
Uso: python tools/ui_flow.py   (precisa de extracted/ui_stg, extracted/ui_tex e converted/ui/*.txt)
Formato de flow.txt: ver docs/ui.md (secao "Fluxo offline")."""
import os, sys, struct, re
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import _uilib as U
from stg_ui import load
from PIL import Image, ImageDraw, ImageFont

ROOT = U.ROOT
OUT = os.path.join(ROOT, 'converted', 'ui')
STG = os.path.join(ROOT, 'extracted', 'ui_stg')
FONT = os.path.join(ROOT, 'game_data', 'Fonts', 'NotoSans@us.ttf')
LOADIMG = os.path.join(ROOT, 'extracted', 'ui_tex_dload')   # loadingimageNN.dds (tex_dungeon_loading.kom)

# ---------------- leitura das bases ----------------
def read_section(fn, sec):
    els, cur = [], None
    for l in open(os.path.join(OUT, fn), encoding='utf-8'):
        if l.startswith('screen '):
            cur = l.split()[1]
        elif cur == sec and l.startswith('elem '):
            t = l.split()
            els.append(dict(id=t[1], tex=t[2], u=float(t[3]), v=float(t[4]), w=float(t[5]), h=float(t[6]),
                            x=float(t[7]), y=float(t[8]), sw=float(t[9]), sh=float(t[10]), vis=int(t[12])))
    return els

_nodes = {}
def nodes(stgfile):
    """id -> no do .stg, com a mesma regra de nomes de ui_export.flatten."""
    if stgfile in _nodes:
        return _nodes[stgfile]
    r = load(os.path.join(STG, stgfile))
    m = {}
    def rec(n, p):
        p = p + [str(n.get('name', n.get('type', '?'))).replace(' ', '_')]
        m.setdefault('.'.join(p), n)
        for c in n['children']:
            rec(c, p)
    for top in r['children']:
        tn = str(top.get('name', 'scene')).replace(' ', '_')
        if top['children']:
            for c in top['children']:
                rec(c, [tn])
        else:
            rec(top, [])
    # container da hud: headup_display e expandido (mesmo caminho)
    _nodes[stgfile] = m
    return m

def uv(n, pre):
    """(tex,u,v,w,h) do estado pre (def/hov/sel/act/loc) do no, ou None."""
    t = n.get(pre + '_tex_idx') or n.get('def_tex_idx') or n.get('loc_tex_idx')
    if not isinstance(t, str) or not t.startswith('UI_TEXTURE_'):
        return None
    a = [n.get(pre + '_' + k) for k in ('tu1', 'tv1', 'tu2', 'tv2')]
    if None in a or a[2] <= a[0] or a[3] <= a[1]:
        return None
    return (t[11:].lower() + '.tex', a[0], a[1], a[2] - a[0], a[3] - a[1])

def match(pref, i):
    if pref.endswith('*'):
        return i.startswith(pref[:-1])
    return i == pref or i.startswith(pref + '.')

# ---------------- texturas derivadas ----------------
def write_tex_img(name, im):
    im = im.convert('RGBA')
    open(os.path.join(OUT, name + '.tex'), 'wb').write(b'GCT1' + struct.pack('<HHI', im.width, im.height, 0) + im.tobytes())

def make_play_blank():
    """Botao Play sem o texto (a arte tem 'Play' gravado): copia uma coluna sem texto sobre a regiao do texto.
    Estados empilhados: normal (0,0) hover (0,51) pressed (0,102), 133x48 cada."""
    at = U.load_dds(U.resolve('ui_login_dlgbox_login_bt'))
    sheet = Image.new('RGBA', (133, 150), (0, 0, 0, 0))
    for i, v in enumerate((137, 188, 239)):
        c = at.crop((378, v, 511, v + 48))
        col = c.crop((22, 0, 23, 48))
        for x in range(22, 112):
            c.paste(col, (x, 0))
        sheet.paste(c, (0, i * 51))
    write_tex_img('login_play_blank', sheet)

def make_tex(key):
    """exporta uma textura de UI (atlas) que o ui_export nao gerou"""
    if not os.path.exists(os.path.join(OUT, key + '.tex')):
        write_tex_img(key, U.load_dds(U.resolve(key)))

def make_loading(n):
    im = Image.open(os.path.join(LOADIMG, 'loadingimage%02d.dds' % n)).convert('RGBA')
    write_tex_img('loadingimage%02d' % n, im)

# ---------------- definicao das telas ----------------
P_MAP = 'worldmap_scene.ui_worldmap_container.stg.worldmap_container'
P_CS = 'char_select_scene.char_info_frame'
P_ROOM = 'room_scene_s6'
P_OV = 'game_overlay_ui'
SCREENS = []
ZERO_POS = {'item_socket_management_dlg.window'}   # posicao de runtime (400,300) ignorada: ver ui_export.POS_ZERO

def screen(**k):
    k.setdefault('hide', []); k.setdefault('show', []); k.setdefault('place', {}); k.setdefault('extra', [])
    k.setdefault('labels', []); k.setdefault('buttons', []); k.setdefault('focus', []); k.setdefault('on', []); k.setdefault('fields', []); k.setdefault('iv', []); k.setdefault('over', []); k.setdefault('sliders', []); k.setdefault('extra_on', []); k.setdefault('grids', []); k.setdefault('eqs', []); k.setdefault('pv', [])
    SCREENS.append(k)
    return k

# 1) titulo
screen(name='titulo', base='menus.txt:login_titulo', stg='ui_login_scene.stg',
       hide=['login_scene.login_dlg.login_bt', 'login_scene.login_dlg.find_pass_bt', 'login_scene.login_dlg.find_id_bt',
             'login_scene.login_dlg.join_bt', 'login_scene.login_dlg.checkbox_save_id', 'login_scene.login_dlg.save_id',
             'login_scene.login_dlg.btn_vk_id', 'login_scene.login_dlg.btn_vk_pw', 'login_scene.login_dlg.background2',
             'login_scene.black_window', 'login_scene.login_error_dlg',
             'login_scene.login_event_dlg', 'login_scene.button_event', 'login_scene.button_shop', 'login_scene.button_home'],
       extra=[('play_blank', 'login_play_blank.tex', 0, 0, 133, 48, None, None, 133, 48)],   # x,y = os do login_bt
       labels=[('play_blank', 'Pressione A', 19)],
       buttons=[dict(name='play', id='play_blank', explicit=[('login_play_blank.tex', 0, 0, 133, 48), ('login_play_blank.tex', 0, 51, 133, 48), ('login_play_blank.tex', 0, 102, 133, 48)]),
                dict(name='sair', id='login_scene.button_exit', tree=False)],
       focus=['play', 'sair'],
       on=[('play', 'goto selecao_personagem'), ('sair', 'exit')])

# 2) selecao de personagem
cs_hide = ['char_select_scene.main_frame.main_frame_minimize', 'char_select_scene.main_frame.main_frame_maximize',
           'char_select_scene.main_frame.main_frame_close', 'char_select_scene.main_frame.main_frame_age_limit',
           P_CS + '.character_window', P_CS + '.info_title', P_CS + '.info_title_matching', P_CS + '.info_title_rank',
           P_CS + '.rank', P_CS + '.exp_gaugebar', P_CS + '.exp_gauge', P_CS + '.no_guild', P_CS + '.nochar1',
           P_CS + '.nochar2', P_CS + '.btn_vdepot', P_CS + '.char_select_disable', P_CS + '.charempty']
cs_place, cs_show = {}, []
CHAR_NAMES = ['Elesis', 'Lire', 'Arme', 'Las', 'Ryan', 'Ronan', 'Amy', 'Jin', 'Sieg', 'Mari', 'Dio', 'Zero', 'Ley', 'Lupus',
              'Rin', 'Asin', 'Lime', 'Edel', 'Beigas', 'Uno']
def portraits():
    """retrato grande de cada personagem (headup_display_char<N> do HUD): n -> (tex,u,v,w,h)"""
    r = {}
    for l in open(os.path.join(OUT, 'hud.txt'), encoding='utf-8'):
        m = re.match(r'elem \S*headup_display_char(\d+) (\S+) (\S+) (\S+) (\S+) (\S+)', l)
        if m and int(m.group(1)) not in r:
            r[int(m.group(1))] = (m.group(2),) + tuple(float(x) for x in m.groups()[2:])
    return r
PORT = portraits()
cs_iv, cs_btn = [], []
for i in range(20):
    c = '%s.char%d' % (P_CS, i)
    x = 225 + (i % 10) * 64
    y = 506 + (i // 10) * 68
    cs_place[c] = (x, y)
    cs_hide += [c + '.new_icon', c + '.cash_icon', c + '.lock_icon', c + '.disable_icon']
    cs_show += [c]
    cs_btn.append(dict(name='char%d' % i, parts=[(c, 'hov', None)]))
    cs_iv.append(('char', i, ('rect', 'character_create01.tex', 5, 5, 66, 66, x - 3, y - 3, 66, 66)))   # moldura de selecionado
    t, u, v, w, h = PORT[i]
    cs_iv.append(('char', i, ('rect', t, u, v, w, h, 240 + (238 - w * 2.2) / 2, 215, w * 2.2, h * 2.2)))   # retrato grande
cs_hide += [P_CS + '.char_select_focus']
screen(name='selecao_personagem', base='menus.txt:selecao_personagem', stg='ui_scene_char_select.stg',
       hide=cs_hide, show=cs_show, place=cs_place, iv=cs_iv,
       fields=[('nome_char', 556, 177, 274, 34)],
       buttons=cs_btn + [dict(name='confirmar', id=P_CS + '.btn_confirm', tree=False),
                dict(name='voltar', id=P_CS + '.btn_move_channel', tree=False)],
       focus=['char%d' % i for i in range(20)] + ['confirmar', 'voltar'],
       on=[('char%d' % i, 'select_char %d' % i) for i in range(20)] + [('confirmar', 'goto mapa_mundi'), ('voltar', 'goto titulo')])

# 3) mapa-mundi: hub (mapa_mundi = map03, escolha de continente) + 1 tela por continente (mapa_<nome>)
mp_hide = ['worldmap_container', P_MAP + '.map*', P_MAP + '.worldmap_vitality', P_MAP + '.worldbillboardchat', P_MAP + '.3buttons',
           P_MAP + '.new_continent', P_MAP + '.background_black', P_MAP + '.background',
           'worldmap_scene.main_frame.main_frame_minimize', 'worldmap_scene.main_frame.main_frame_maximize',
           'worldmap_scene.main_frame.main_frame_close', 'worldmap_scene.main_frame.main_frame_age_limit',
           'worldmap_scene.match_button', 'worldmap_scene.guild_match_button', 'worldmap_scene.just_in_time_btn',
           'worldmap_scene.growthMission', 'worldmap_scene.dailyQuest', 'worldmap_scene.bottomButtons',
           'worldmap_scene.chat_box_s6', 'worldmap_scene.attendance']
DUNGEONS = {}   # (map, icon) -> (id, nome)
# continente: (id de tela, mapNN, ordem em wmap12/continent_base_img)
CONTINENTS = [('serdin', 0, 0), ('kanavan', 9, 1), ('silverland', 4, 2), ('ellia', 1, 3), ('xenia', 2, 4),
              ('alcubra', 5, 5), ('archimedia', 6, 6), ('frost', 7, 7), ('trivia', 8, 8)]   # World Harrier (map10): sem arte no depot
# (mapNN, icone) -> (slug, nome). id da dungeon = slug + '_00' (= diretorio do 1o estagio em converted/stages), ou o id que
# aparecer em converted/stages/dungeons.txt (gerado por outro agente) cuja linha contenha o slug.
_DG = {
 0: ['trialforest|Trial Forest', 'ordealtower|Trial Tower', 'serdinoutside|Outer Wall of Serdin', 'carrybeach|Kerrie Beach', 'orcstemple|Orc Temple', 'gorgosdungeon|Gorgos\' Dungeon'],
 9: ['elvenforest|Elven Forest', 'oathgorge|Gorge of Oaths', 'obilivionswamp|Marsh of Oblivion', 'forgattenbarrows|Forsaken Barrows', 'forgattencity|Forgotten City', 'gaikozscastle|Gaikoz\'s Castle'],
 4: ['whisperingwoods|The Whispering Woods', 'silverknights|Ruins of the Silver Knights', 'lakedawn|Lake Aurora', 'kingguangsfen|King Guang\'s Fen', 'islandofnature|Primeval Island', 'kingfangslair|King Fang\'s Lair', 'victorfortress|Victor\'s Fortress'],
 1: ['patuseissea|Partusay\'s Sea', 'kamikiscastle|Kamiki\'s Castle', 'templeoffire|Temple of Fire', 'hellbridge|Hell Bridge', 'kazeazescastle|Kaze\'aze\'s Castle', 'castulunderfloor|Kastulle Ruins Bottom Floor', 'castuloverfloor|Kastulle Ruins Upper Floor', 'newworld|Battle for Bermesiah', 'infinityelia|Dimension\'s Door'],
 2: ['xeniaborder|Xenia Border', 'templeofcuatal|Temple of Cuatal', 'valstrath|Valstrath', 'wyrmsmaw|The Wyrm\'s Maw', 'landofjudgment|Altar of Judgment', 'towerofextinction|Temple of Destruction', 'lifewoodland|Forest of Life', 'fortressofascension|Fortress of Ascension', 'infinityxenia|Dimension\'s Door'],
 5: ['goblinlaborcamp|Goblin Work Site', 'undergroundtunnel|Underpass of Lost Hope', 'kungjivillage|Kungji Village', 'miragedesert|Sands of Illusion', 'desertedtown|Deserted Town', 'racanyon|Ra Canyon', 'seth|Seth\'s Pyramid', 'infinityatum|Dimension\'s Door'],
 6: ['hammersreach|Hammer\'s Reach', 'underhammer|Under Hammer', 'thunderhammer|Thunder Hammer', 'relicsofkounat|Relics of Kounat', 'karuelborder|Zeruel Border', 'karuel|Zeruel', 'kounatscollapse|Kounat\'s Collapse', 'infinityarchimedia|Dimension\'s Door'],
 7: ['cursedgarden|Cursed Garden', 'soiledbasement|Contaminated Basement', 'specterhallways|Spectral Corridor', 'betreayersatelier|Traitor\'s Art Room', 'darklibrary|Dark Library', 'arachnesnest|Arachne\'s Nest'],
 8: ['goliathshabitat|Goliath Habitat', 'ancientgolemsgrave|Ancient Golem Ruins', 'shadowforest|Shadow Forest', 'lacertashuntingfield|Lacerta Hunting Ground', 'groundofdespair|Land of Despair', 'demensionfrontier|Dimension\'s End'],
}
def _real_ids():
    fn = os.path.join(ROOT, 'converted', 'stages', 'dungeons.txt')
    return [l.strip() for l in open(fn, encoding='utf-8')] if os.path.exists(fn) else []
_RI = _real_ids()
_ALIAS = {'forgattenbarrows': 16, 'whisperingwoods': 39, 'kingguangsfen': 43, 'kingfangslair': 45, 'kamikiscastle': 20,
          'newworld': 27, 'lifewoodland': 49, 'racanyon': 79, 'seth': 80, 'hammersreach': 58, 'underhammer': 60,
          'relicsofkounat': 64, 'kounatscollapse': 81, 'karuel': 74, 'karuelborder': 73}
def _nz(x): return re.sub(r'[^a-z0-9]', '', x.lower())
def _dg_id(slug):
    rows = [l.split() for l in _RI if l.startswith('dungeon ')]
    want = _ALIAS.get(slug)
    for r in rows:
        if (want is not None and int(r[1]) == want) or (want is None and _nz(r[2]) == slug):
            return r[4]
    return None
for _m, _l in _DG.items():
    for _i, _e in enumerate(_l):
        _sl, _nm = _e.split('|')
        DUNGEONS[(_m, _i)] = (_dg_id(_sl), _nm)

# ligacoes reais (DungeonInfo.lua, WORLDMAP_INFO) exportadas por tools/maplinks_export.py: vencem a tabela por nome acima
MAPLINKS = {}
_mf = os.path.join(ROOT, 'converted', 'stages', 'maplinks.txt')
if os.path.exists(_mf):
    for _l in open(_mf, encoding='utf-8'):
        _p = _l.split()
        if len(_p) >= 3 and _l[0] != '#': MAPLINKS[(_p[0], _p[1])] = None if _p[2] == '-' else _p[2]
W3 = P_MAP + '.map03'
wm_buttons, wm_show = [], [W3 + '.background']
for (cn, mm, k) in CONTINENTS:
    c = '%s.continent_base_img%d' % (W3, k)
    wm_show.append(c + '.base_name')
    wm_buttons.append(dict(name='cont_' + cn, parts=[(c + '.base_name', None, None)]))
screen(name='mapa_mundi', base='menus.txt:mapa_mundi', stg='ui_scene_worldmap.stg', hide=mp_hide, show=wm_show,
       labels=[('@xy 205 690 170 34', 'Inventário', 20), ('@xy 385 690 100 34', 'Loja', 20), ('@xy 495 690 100 34', 'Skills', 20), ('@xy 605 690 120 34', 'Missões', 20), ('@xy 735 690 150 34', 'Sistemas', 20)],
       buttons=wm_buttons + [dict(name='voltar', id=P_MAP + '.worldmap_button', tree=False),
                dict(name='inventario', id='@xy 205 690 170 34', nostate=True), dict(name='loja', id='@xy 385 690 100 34', nostate=True),
                dict(name='skills', id='@xy 495 690 100 34', nostate=True), dict(name='missoes', id='@xy 605 690 120 34', nostate=True), dict(name='sistemas', id='@xy 735 690 150 34', nostate=True)],
       focus=['cont_' + c[0] for c in CONTINENTS] + ['voltar', 'inventario', 'loja', 'skills', 'missoes', 'sistemas'],
       on=[('cont_' + c[0], 'goto mapa_' + c[0]) for c in CONTINENTS] + [('voltar', 'goto selecao_personagem'), ('inventario', 'goto inventario'), ('loja', 'goto loja'), ('skills', 'goto skilltree'), ('missoes', 'goto missoes'), ('sistemas', 'goto sistemas')])

def continent_screen(idx):
    cn, mm, k = CONTINENTS[idx]
    M = '%s.map%02d' % (P_MAP, mm)
    hide = list(mp_hide); show = [M + '.background', M + '.title'] + [M + '.map_path%02d' % i for i in range(1)]
    hide += [M + '.gpshop']
    btns, foc, on = [], [], []
    nd = nodes('ui_scene_worldmap.stg')
    icons = sorted(i for i in nd if re.fullmatch(re.escape(M) + r'\.map_icon\d+', i))
    def has(i):
        return i in nd and uv(nd[i], 'def') is not None and nd[i].get('def_tex_idx')
    img = {}
    for ic in icons:
        a = ic + '.active_img' if has(ic + '.active_img') else (ic + '.base_img' if has(ic + '.base_img') else None)
        img[ic] = a
        if a is None:
            hide += [ic + '.active_img', ic + '.base_img', ic + '.hover_img']
            show += [ic + '.icon_name']
            continue
        hide += [ic + '.mission_icon', ic + '.epic_icon0', ic + '.epic_icon1', ic + '.epic_icon2', ic + '.hover_img',
                 ic + '.base_img' if a.endswith('active_img') else ic + '.active_img']
        show += [a, ic + '.icon_name']
    for ic in icons:
        n = int(ic[-2:]); nm = 'd%02d' % n
        hv = ic + '.hover_img' if has(ic + '.hover_img') else 'hov'
        parts = [(img[ic], hv, None)] if img[ic] else []
        if has(ic + '.icon_name'):
            parts.append((ic + '.icon_name', 'hov', None))
        btns.append(dict(name=nm, parts=parts))
        foc.append(nm)
        did = MAPLINKS.get(('mapa_' + cn, nm)) or DUNGEONS.get((mm, n), (None, ''))[0]
        if did:
            on.append((nm, 'pick_dungeon ' + did))
        else:
            print('SEM DUNGEON:', cn, nm, DUNGEONS.get((mm, n), ('', '?'))[1]); continue
        on.append((nm, 'goto sala_dungeon'))
    btns.append(dict(name='voltar', id=P_MAP + '.worldmap_button', tree=False)); foc.append('voltar')
    on.append(('voltar', 'goto mapa_mundi'))
    prv = CONTINENTS[(idx - 1) % len(CONTINENTS)][0]; nxt = CONTINENTS[(idx + 1) % len(CONTINENTS)][0]
    on += [('_prev', 'goto mapa_' + prv), ('_next', 'goto mapa_' + nxt)]
    screen(name='mapa_' + cn, base='menus.txt:mapa_mundi', stg='ui_scene_worldmap.stg', hide=hide, show=show,
           buttons=btns, focus=foc, on=on)
for _i in range(len(CONTINENTS)):
    continent_screen(_i)

# 4) sala
RS = P_ROOM + '.user_panel.user_slot_panel_4'
RD = P_ROOM + '.dungeon_panel'
rm_hide = [P_ROOM + '.main_frame.main_frame_minimize', P_ROOM + '.main_frame.main_frame_maximize', P_ROOM + '.main_frame.main_frame_close',
           P_ROOM + '.main_frame.main_frame_age_limit', P_ROOM + '.room_title.lock_mark', P_ROOM + '.room_title.premium_gc_club',
           P_ROOM + '.room_title.option_button', P_ROOM + '.room_title.country_group', P_ROOM + '.room_title.gc_blog',
           P_ROOM + '.room_title.gc_club', P_ROOM + '.room_title.golden_ticket',
           P_ROOM + '.bottomButtons', P_ROOM + '.room_chat_box_s6', P_ROOM + '.worldbillboardchat', P_ROOM + '.match_panel',
           'user_info_popup', P_ROOM + '.room_button_panel.room_start_button.slider', P_ROOM + '.room_button_panel.room_invite_button', P_ROOM + '.room_button_panel.room_ready_button',
           RD + '.add_mission_btn', RD + '.mission_alarm', RD + '.herodungeon_ticket_ui', RD + '.labyrinth_container',
           RD + '.world_dungeon_room_sub_info_s6', RD + '.sel_dungeon_btn', RD + '.dungeon_mission_info', RD + '.back.dungeon_mission',
           RD + '.dungeon_play_info', RD + '.dungeon_boss_info_s6.rank_img', RD + '.dungeon_sub_info_s6.btn_set_0', RD + '.dungeon_sub_info_s6.btn_set_1',
           RD + '.dungeon_sub_info_s6.btn_set_2', RD + '.dungeon_sub_info_s6.btn_set_3.check', RD + '.dungeon_sub_info_s6.btn_set_3.dungeon_level_btn_event_hell', RD + '.dungeon_sub_info_s6.btn_set_3.dungeon_level_btn_hell', RD + '.dungeon_sub_info_s6.btn_set_3.close_wnd_2', RD + '.dungeon_sub_info_s6.btn_set_3.close_wnd_3', RD + '.dungeon_sub_info_s6.btn_set_3.close_wnd_hell', RD + '.dungeon_sub_info_s6.btn_set_3.close_wnd_event_hell', RD + '.dungeon_sub_info_s6.backgroup.title',
           P_ROOM + '.user_panel.user_slot_panel_6', RS + '.user_slot0', RS + '.myback1', RS + '.myback2', RS + '.myback3']
for s_ in (1, 2, 3):
    rm_hide += ['%s.user_slot%d' % (RS, s_)]
BS3 = RD + '.dungeon_sub_info_s6.btn_set_3'
rm_show = [RS + '.user_slot0.char_img.line', RS + '.user_slot0.host_mark', BS3, BS3 + '.dungeon_level_btn_1', BS3 + '.dungeon_level_btn_2', BS3 + '.dungeon_level_btn_3']
rm_hide += [RS + '.user_slot0.char_img.char%d' % i for i in range(20)]
rm_iv = [('char', i, ('elem', RS + '.user_slot0.char_img.char%d' % i)) for i in range(20)]
rm_iv += [('diff', i, ('check', BS3 + '.dungeon_level_btn_%d' % (i + 1))) for i in range(3)]
screen(name='sala_dungeon', base='menus.txt:sala_dungeon', stg='ui_room_sceneS6.stg',
       hide=rm_hide, show=rm_show, iv=rm_iv,
       labels=[('@xy 718 656 180 58', 'Start', 26)],
       fields=[('nome_dungeon', 20, 29, 500, 26)],
       buttons=[dict(name='dif%d' % i, parts=[(BS3 + '.dungeon_level_btn_%d' % (i + 1), 'hov', None)]) for i in range(3)] +
               [dict(name='start', id=P_ROOM + '.room_button_panel.room_start_button', tree=True),
                dict(name='sair_sala', id=P_ROOM + '.main_frame.btn_exit', tree=False)],
       focus=['dif0', 'dif1', 'dif2', 'start', 'sair_sala'],
       on=[('dif%d' % i, 'set_difficulty %d' % i) for i in range(3)] + [('start', 'goto loading_dungeon'), ('sair_sala', 'goto mapa_mundi')])

# 5) loading de dungeon (Elven Forest = loadingimage06 em tex_dungeon_loading.kom)
LB = P_OV + '.loading_state_bar0'
screen(name='loading_dungeon', base='hud.txt:game_overlay_ui_completo', stg='ui_game_overlay_ui.stg',
       hide=[P_OV, LB + '.char_icon*', P_OV + '.loading_state_back'], show=[P_OV + '.dun_loading_egde0', P_OV + '.dun_loading_egde1', P_OV + '.dun_loading_egde2',
             P_OV + '.dun_loading_egde3', P_OV + '.loading_tip_back', P_OV + '.loading_tip_icon', P_OV + '.now_loading',
             LB, LB + '.char_icon0'],
       extra=[('loading_img_elvenforest', 'loadingimage06.tex', 0, 0, 512, 512, 0, 0, 1024, 768)],
       fields=[('tip_texto', 300, 647, 410, 100), ('barra_progresso', 844, 102, 163, 2), ('nome_dungeon', 300, 560, 424, 40)],
       on=[('_auto', 'start_dungeon')])

# 6a) menu ESC (in-game)
screen(name='menu_esc', base='menus.txt:menu_esc', stg='ui_esc_menu.stg',
       hide=['esc_menu_dlg.change_server'],
       labels=[('@xy 431 363 149 33', 'Inventário', 18), ('@xy 431 484 72 30', 'Skills', 15), ('@xy 508 484 72 30', 'Missões', 15), ('@xy 431 508 149 24', 'Sistemas', 15)],
       buttons=[dict(name='trocar_personagem', id='esc_menu_dlg.change_char', tree=False),
                dict(name='skills', id='@xy 431 484 72 30', nostate=True), dict(name='missoes', id='@xy 508 484 72 30', nostate=True), dict(name='sistemas', id='@xy 431 508 149 24', nostate=True),
                dict(name='inventario', id='@xy 431 363 149 33', nostate=True),
                dict(name='opcoes', id='esc_menu_dlg.change_option', tree=False),
                dict(name='sair_jogo', id='esc_menu_dlg.exit_game', tree=False),
                dict(name='fechar', id='esc_menu_dlg.btn_close', tree=False)],
       focus=['trocar_personagem', 'inventario', 'opcoes', 'sair_jogo', 'skills', 'missoes', 'sistemas', 'fechar'],
       on=[('sistemas', 'goto sistemas'), ('skills', 'goto skilltree'), ('missoes', 'goto missoes'), ('trocar_personagem', 'goto selecao_personagem'), ('inventario', 'goto inventario'), ('opcoes', 'goto opcoes'), ('sair_jogo', 'exit'), ('fechar', 'back')])

# 6a2) opcoes (volume BGM/SFX): moldura do menu ESC + trilhas de volume (gage do ui_option.stg)
_esc = {e['id']: e for e in read_section('menus.txt', 'menu_esc')}
OX, OY = _esc['esc_menu_dlg.title']['x'] - 89, _esc['esc_menu_dlg.title']['y'] - 20
TX, TW = OX + 41, 139
def _track(y):
    return [('trk_l%d' % y, 'ui_option.tex', 436, 102, 5, 13, TX, y, 5, 13),
            ('trk_c%d' % y, 'ui_option.tex', 440, 102, 24, 13, TX + 5, y, TW - 10, 13),
            ('trk_r%d' % y, 'ui_option.tex', 463, 102, 5, 13, TX + TW - 5, y, 5, 13)]
screen(name='opcoes', base='menus.txt:menu_esc', stg='ui_esc_menu.stg',
       hide=['esc_menu_dlg.title', 'esc_menu_dlg.change_char', 'esc_menu_dlg.change_server', 'esc_menu_dlg.change_option', 'esc_menu_dlg.exit_game'],
       over=_track(OY + 108) + _track(OY + 178),
       labels=[('@xy %g %g 174 26' % (OX + 24, OY + 14), 'Opções', 18), ('@xy %g %g 174 26' % (OX + 24, OY + 70), 'Música (BGM)', 16),
               ('@xy %g %g 174 26' % (OX + 24, OY + 140), 'Efeitos (SFX)', 16)],
       sliders=[('bgm', TX, OY + 102, TW, 25, 'ui_option.tex', 418, 120, 12, 19), ('sfx', TX, OY + 172, TW, 25, 'ui_option.tex', 418, 120, 12, 19)],
       buttons=[dict(name='fechar', id='esc_menu_dlg.btn_close', tree=False)],
       focus=['bgm', 'sfx', 'fechar'],
       on=[('fechar', 'back')])

# 6a3) game over / continuar (continue_box do overlay)
CB = P_OV + '.continue_box'
screen(name='game_over', base='hud.txt:game_overlay_ui_completo', stg='ui_game_overlay_ui.stg',
       hide=[P_OV, CB + '.continue_wait', CB + '.user_info_bonus'], show=[CB],
       labels=[('@xy 261 400 512 50', 'Fim de jogo', 34), ('@xy 275 558 170 36', 'Continuar', 22), ('@xy 610 558 150 36', 'Desistir', 22)],
       buttons=[dict(name='continuar', id='@xy 275 558 170 36', nostate=True), dict(name='desistir', id='@xy 610 558 150 36', nostate=True)],
       focus=['continuar', 'desistir'],
       on=[('continuar', 'continue_game'), ('desistir', 'goto resultado_dungeon')])

# 6b) resultado / clear da dungeon (quest_result_s3)
QR = P_OV + '.quest_result_s3'
screen(name='resultado_dungeon', base='hud.txt:game_overlay_ui_completo', stg='ui_game_overlay_ui.stg',
       hide=[P_OV, QR + '.quest_result_title.@kr', QR + '.quest_result_title.@us', QR + '.quest_result_title.@cn',
             QR + '.clear_new_record', QR + '.damage_rank_new_record', QR + '.quest_level_hell', QR + '.quest_level_event_hell',
             QR + '.level_text', QR + '.bonus_box_select', QR + '.bonus_box_select_s4', QR + '.bonus_box_s6',
             QR + '.quest_result_end_back', QR + '.bonus_server', QR + '.bonus_pc_room', QR + '.bonus_event',
             QR + '.bonus_guild', QR + '.gp_exp.chaseExp', QR + '.bonus_item', QR + '.bonus_all_stage_clear', QR + '.z_key'],
       show=[QR, QR + '.quest_result_title.@br'], place={QR + '.quest_result_title.@br': (560, 121)},
       labels=[('@xy 633 636 342 24', 'Pressione A para continuar', 18)],
       fields=[('dificuldade_estrelas', 820, 204, 120, 33), ('tempo_clear', 760, 267, 237, 35), ('melhor_tempo', 760, 310, 237, 32),
               ('rank_dano', 760, 369, 237, 32), ('melhor_rank', 760, 408, 237, 32), ('pontos', 758, 470, 237, 40), ('exp', 758, 541, 237, 34), ('gp', 758, 582, 237, 34)],
       buttons=[dict(name='continuar', explicit=[('shop.tex', 0, 0, 1, 1)], id='@xy 633 636 342 24', nostate=True)],
       focus=['continuar'],
       on=[('continuar', 'goto mapa_mundi')])


# 7) inventario / equipamento e loja (itens offline; dados em converted/items/items.txt)
INV = 'ongame_inventory'
_inv_hide = [INV + '.wndTitle', INV + '.rankBack', INV + '.btnGradeDefault*', INV + '.btnGradeActive*', INV + '.comboItem']
_inv_hide += [INV + '.itemSlot%d.%s' % (i, k) for i in range(14) for k in ('newIcon', 'hotIcon', 'active')]
_inv_hide += [INV + '.charImg%d' % i for i in range(14, 19)]
# slots de equipamento (ui_ogi equipSlot0..11): nome do slot do items.txt
EQ_SLOTS = ['elmo', 'armadura', 'calca', 'luva', 'bota', 'manto', 'arma', 'acessorio', 'acessorio', 'acessorio', 'acessorio', 'acessorio']
EQ_POS = [(230, 203), (230, 255), (230, 307), (282, 203), (282, 255), (291, 307), (481, 203), (481, 255), (472, 307), (533, 203), (533, 255), (533, 307)]
IV_X, IV_Y, CW, CH = 222, 396, 53, 55
def _cells(name, x, y, cols, rows):
    return [dict(name='%s%d' % (name, r * cols + c), id='@xy %g %g 52 52' % (x + c * CW, y + r * CH), nostate=True) for r in range(rows) for c in range(cols)]
def _stat_labels(titulo, total=True):
    L = [('@xy 640 273 150 20', 'Item', 14)]
    names = ['ATK', 'DEF'] if total else []
    for ln, nm in zip((221, 250), names): L.append(('@xy 618 %d 95 22' % (ln - 6), nm, 14))
    for ln, nm in zip((302, 332, 362, 392, 422, 452), ('Slot', 'ATK', 'DEF', 'HP', 'Nível', 'Preço')): L.append(('@xy 618 %d 95 22' % (ln - 6), nm, 14))
    return L + [('@xy 618 490 95 22', 'HP', 14), ('@xy 618 515 95 22', 'GP', 14)]
_stat_fields = [('stat_atk', 717, 215, 92, 22), ('stat_def', 717, 244, 92, 22), ('item_slot', 717, 296, 92, 22), ('item_atk', 717, 326, 92, 22),
                ('item_def', 717, 356, 92, 22), ('item_hp', 717, 386, 92, 22), ('item_lv', 717, 416, 92, 22), ('item_preco', 717, 446, 92, 22),
                ('stat_hp', 717, 490, 92, 22), ('gp', 717, 515, 92, 22), ('nome_char', 640, 193, 150, 20), ('item_nome', 232, 372, 290, 22)]
_inv_cells = _cells('inv', IV_X, IV_Y, 7, 2)
_eq_cells = [dict(name='eq%d' % i, id='@xy %g %g 51 51' % EQ_POS[i], nostate=True) for i in range(12)]
screen(name='inventario', base='menus.txt:inventario', stg='ui_ongame_inven.stg', hide=_inv_hide,
       labels=[('@xy 334 172 136 24', 'Inventário', 18)] + _stat_labels('Status') + [('@xy 490 509 100 24', 'Equipar (A)', 13), ('@xy 225 509 100 24', 'Vender (X)', 13)],
       grids=[('inv', IV_X, IV_Y, 7, 2, CW, CH)], eqs=[('eq%d' % i, EQ_SLOTS[i]) + EQ_POS[i] + (51, 51) for i in range(12)],
       fields=_stat_fields,
       buttons=_eq_cells + _inv_cells + [dict(name='fechar', id=INV + '.btnClose', tree=False), dict(name='prev', id=INV + '.btnPrev', tree=False),
                dict(name='next', id=INV + '.btnNext', tree=False)],
       focus=['eq%d' % i for i in range(12)] + ['inv%d' % i for i in range(14)] + ['prev', 'next', 'fechar'],
       on=[('inv%d' % i, 'equip') for i in range(14)] + [('eq%d' % i, 'equip') for i in range(12)] + [('prev', 'inv_page -1'), ('next', 'inv_page 1'), ('fechar', 'back'), ('_sell', 'sell')])

# loja: tela ORIGINAL ui_gp_shop_scene.stg (abas, 12 cartoes 4x3, paginacao, carteira, painel de detalhes). Estoque por aba = engine.
GS = 'gp_shop_scene'
SHOP_TABS = [('pointitem', 'gp'), ('armor', 'armor'), ('set', 'set'), ('weapon', 'weapon'), ('accessory', 'accessory'), ('training', 'training'),
             ('pet', 'pet'), ('pet_item', 'petitem')]
CARD_W, CARD_H, CARD_X, CARD_Y, CARD_PX, CARD_PY = 158, 142, 44, 228, 158, 150
_cards = [(CARD_X + (i % 4) * CARD_PX, CARD_Y + (i // 4) * CARD_PY) for i in range(12)]
_shop_over = []
for _i, (cx, cy) in enumerate(_cards):
    for _k, (u, v, ox, oy) in enumerate([(2, 2, 0, 0), (83, 2, 79, 0), (2, 72, 0, 67), (83, 72, 79, 67)]):
        _shop_over.append(('cardbg%d_%d' % (_i, _k), 'nshop.tex', u, v, 79, 67, cx + ox, cy + oy, 79, 67))
    for _k, (u, v, ox, oy) in enumerate([(3, 145, 0, 0), (83, 145, 77, 0), (3, 168, 0, 21), (83, 168, 77, 21)]):
        _shop_over.append(('cardsub%d_%d' % (_i, _k), 'nshop.tex', u, v, 77, 21, cx + 2 + ox, cy + 92 + oy, 77, 21))
    _shop_over.append(('cardmoney%d' % _i, 'nshop_text.tex', 3, 252, 17, 12, cx + 3, cy + 122, 17, 12))
    _shop_over.append(('cardbuy%d' % _i, 'nshop_text.tex', 2, 186, 35, 20, cx + 120, cy + 120, 35, 20))
_shop_cells = [dict(name='shop%d' % i, id='@xy %g %g %d %d' % (cx, cy, CARD_W, CARD_H), nostate=True) for i, (cx, cy) in enumerate(_cards)]
_UI = GS + '.user_info_view.'
_loja_hide = ([GS + '.' + n for n in ('welcomeback_btn', 'match_button', 'my_info_button', 'coordi_shop_btn', 'shop_button', 'guild_match_button',
                                      'worldmap_button', 'skilltree_button', 'just_in_time_btn', 'worldbillboardchat', 'accessory2_tab',
                                      'item_combobox', 'sort_combobox', 'search_bar', 'pointitem_toggle', 'cashItem_toggle',
                                      'shop_item_box.box_item', 'shop_item_box.set_item')]
              + [GS + '.main_frame.main_frame_' + n for n in ('minimize', 'maximize', 'close', 'age_limit')]
              + [_UI + n for n in ('guild_mark_bg', 'user_info_gem', 'user_info_cri', 'user_info_gp_change', 'user_info_point', 'user_info_herocoin',
                                   'user_info_bonus', 'red_card', 'yellow_card', 'show_virtual_cash', 'cash_charge_btn', 'gash_img', 'match_info',
                                   'baduser_info', 'exp_gaugebar', 'exp_gauge', 'gauge_title', 'user_info_seperator4', 'gp_static')]
              + [_UI + 'player_grade_' + n for n in ('holy', 'royal', 'mercenary', 'vagabond')]
              + [_UI + n for n in ('user_info_elisis', 'user_info_lire', 'user_info_arme', 'user_info_las', 'user_info_ryan', 'user_info_ronan',
                                   'user_info_amy', 'user_info_jin')] + [_UI + 'user_info_%d' % n for n in range(8, 20)])
_PORT_IDS = ['elisis', 'lire', 'arme', 'las', 'ryan', 'ronan', 'amy', 'jin'] + [str(n) for n in range(8, 20)]
_loja_iv = [('char', i, ('elem', _UI + 'user_info_' + n)) for i, n in enumerate(_PORT_IDS)]
_loja_btn = _shop_cells + [dict(name='tab_' + t[1], id=GS + '.' + t[0] + '_tab', tree=False) for t in SHOP_TABS] + [
    dict(name='moeda', id='@xy 265 78 105 22', nostate=True),
    dict(name='pg_first', id=GS + '.shop_item_box.PageControl.btn_first', tree=False), dict(name='pg_prev', id=GS + '.shop_item_box.PageControl.btn_prev', tree=False),
    dict(name='pg_next', id=GS + '.shop_item_box.PageControl.btn_next', tree=False), dict(name='pg_last', id=GS + '.shop_item_box.PageControl.btn_last', tree=False),
    dict(name='fechar', id=GS + '.exit_btn', tree=False)]
_loja_rows = [('Slot', 490), ('ATK', 516), ('DEF', 542), ('HP', 568), ('Nível', 594), ('Preço', 620)]
screen(name='loja', base='menus.txt:loja', stg='ui_gp_shop_scene.stg', hide=_loja_hide, over=_shop_over, iv=_loja_iv,
       labels=[('@xy 712 %d 100 22' % (y - 3), t, 14) for t, y in _loja_rows] + [('@xy 266 78 105 22', 'GP', 13)],
       grids=[('shop', CARD_X, CARD_Y - 29, 4, 3, CARD_PX, CARD_PY)],
       fields=[('gp', 721, 359, 77, 20), ('cash', 905, 325, 80, 26), ('shop_moeda', 268, 82, 82, 20), ('shop_pagina', 308, 739, 52, 20),
               ('item_nome', 708, 453, 276, 22), ('item_slot', 830, 487, 150, 22), ('item_atk', 830, 513, 150, 22), ('item_def', 830, 539, 150, 22),
               ('item_hp', 830, 565, 150, 22), ('item_lv', 830, 591, 150, 22), ('item_preco', 830, 617, 150, 22)],
       buttons=_loja_btn,
       focus=['tab_' + t[1] for t in SHOP_TABS] + ['moeda'] + ['shop%d' % i for i in range(12)] + ['pg_first', 'pg_prev', 'pg_next', 'pg_last', 'fechar'],
       on=[('tab_' + t[1], 'shop_tab ' + t[1]) for t in SHOP_TABS] + [('moeda', 'shop_tab money')] + [('shop%d' % i, 'buy') for i in range(12)]
          + [('pg_first', 'shop_page first'), ('pg_prev', 'inv_page -1'), ('pg_next', 'inv_page 1'), ('pg_last', 'shop_page last'), ('fechar', 'back'), ('_sell', 'sell')])

# ---- arvore de skills e missoes (offline) ----
def make_skill_state():
    """skill_state.tex: 52x52 x3. 0 = bloqueado (escurece), 1 = disponivel (moldura dourada), 2 = aprendido (moldura verde + check)."""
    im = Image.new('RGBA', (156, 52), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    d.rectangle((2, 2, 49, 49), fill=(0, 0, 0, 150))
    d.rectangle((52 + 1, 1, 52 + 50, 50), outline=(255, 215, 0, 255), width=3)
    d.rectangle((104 + 1, 1, 104 + 50, 50), outline=(80, 230, 90, 255), width=3)
    d.line((104 + 33, 36, 104 + 38, 41, 104 + 47, 29), fill=(80, 230, 90, 255), width=4)
    write_tex_img('skill_state', im)
make_skill_state()
SK_COLS, SK_ROWS, SK_X, SK_Y = 7, 4, 222, 200
_sk_cells = _cells('sk', SK_X, SK_Y, SK_COLS, SK_ROWS)
_sk_back = [('skback%d' % i, 'ui_ogi.tex', 384, 372, 52, 52, SK_X + (i % SK_COLS) * CW, SK_Y + (i // SK_COLS) * CH, 52, 52) for i in range(SK_COLS * SK_ROWS)]
_sk_state = [('skc%d' % i, v, ('rect', 'skill_state.tex', 52 * v, 0, 52, 52, SK_X + (i % SK_COLS) * CW, SK_Y + (i // SK_COLS) * CH, 52, 52))
             for i in range(SK_COLS * SK_ROWS) for v in (0, 1, 2)]
_panel_hide = _inv_hide + [INV + '.equipBack'] + [INV + '.equipSlot%d' % i for i in range(12)] + [INV + '.itemSlot*']
def _rows(names):
    return [('@xy 618 %d 95 22' % (ln - 6), nm, 14) for ln, nm in zip((221, 250, 302, 332, 362, 392, 422, 452), names)]
def _pv_skills():
    """so preview: icones de converted/skills (Elesis, 1a pagina) com estados de exemplo; o engine desenha em runtime."""
    rows, n = [], 0
    sp = os.path.join(ROOT, 'converted', 'skills', 'skills.txt')
    if not os.path.exists(sp): return rows
    for l in open(sp, encoding='utf-8'):
        if not l.startswith('skill '): continue
        kv = dict(x.split('=', 1) for x in l.split()[2:] if '=' in x)
        if kv['char'] != '0' or kv['job'] != '0' or kv['base'] == '1': continue
        i = n; n += 1
        if i >= SK_COLS * SK_ROWS: break
        x, y = SK_X + (i % SK_COLS) * CW, SK_Y + (i // SK_COLS) * CH
        if kv['icon'] != '-': rows.append(('img', '../skills/' + kv['icon'], int(kv['u']), int(kv['v']), 48, 48, x + 2, y + 2, 48, 48))
        rows.append(('img', 'skill_state.tex', 52 * (i % 3), 0, 52, 52, x, y, 52, 52))
    return rows
screen(name='skilltree', base='menus.txt:inventario', stg='ui_ongame_inven.stg', hide=_panel_hide, over=_sk_back, iv=_sk_state,
       labels=[('@xy 334 172 136 24', 'Skills', 18)] + _rows(['Pontos SP', 'Nível', 'Nível req.', 'Custo SP', 'Estado', 'Pré-req.', 'Página', ''])
              + [('@xy 618 490 190 22', 'Aprender (A)', 13)],
       grids=[('sk', SK_X, SK_Y, SK_COLS, SK_ROWS, CW, CH)],
       fields=[('sp_livre', 717, 215, 92, 22), ('nivel_char', 717, 244, 92, 22), ('sk_lv', 717, 296, 92, 22), ('sk_sp', 717, 326, 92, 22),
               ('sk_estado', 717, 356, 92, 22), ('sk_pre', 717, 386, 92, 22), ('sk_pagina', 717, 416, 92, 22), ('sk_nome', 232, 440, 290, 22), ('nome_char', 640, 193, 150, 20)],
       buttons=_sk_cells + [dict(name='fechar', id=INV + '.btnClose', tree=False), dict(name='prev', id=INV + '.btnPrev', tree=False),
                dict(name='next', id=INV + '.btnNext', tree=False)],
       focus=['sk%d' % i for i in range(SK_COLS * SK_ROWS)] + ['prev', 'next', 'fechar'],
       on=[('sk%d' % i, 'learn') for i in range(SK_COLS * SK_ROWS)] + [('prev', 'skill_page -1'), ('next', 'skill_page 1'), ('fechar', 'back')],
       pv=_pv_skills())

MIS_ROWS, MIS_X, MIS_Y, MIS_W, MIS_H = 6, 222, 200, 371, 34
_mis_cells = [dict(name='mis%d' % r, id='@xy %g %g %g %g' % (MIS_X, MIS_Y + r * (MIS_H + 2), MIS_W, MIS_H), nostate=True) for r in range(MIS_ROWS)]
_mis_back = [('misback%d' % r, 'ui_ogi.tex', 384, 372, 52, 52, MIS_X, MIS_Y + r * (MIS_H + 2), MIS_W, MIS_H) for r in range(MIS_ROWS)]
screen(name='missoes', base='menus.txt:inventario', stg='ui_ongame_inven.stg', hide=_panel_hide, over=_mis_back,
       labels=[('@xy 334 172 136 24', 'Missões', 18)]
              + _rows(['Nível', 'Ativas', 'Completas', 'Progresso', 'Recomp. EXP', 'Recomp. GP', 'Página', '']) + [('@xy 618 462 190 26', 'Aceitar (A)', 13), ('@xy 618 490 190 26', 'Entregar (X)', 13)],
       fields=[('nivel_char', 717, 215, 92, 22), ('mis_ativas', 717, 244, 92, 22), ('mis_completas', 717, 296, 92, 22), ('mis_prog', 717, 326, 92, 22),
               ('mis_exp', 717, 356, 92, 22), ('mis_gp', 717, 386, 92, 22), ('mis_pagina', 717, 416, 92, 22), ('mis_nome', 232, 425, 360, 22),
               ('mis_meta', 232, 450, 360, 22), ('mis_recomp', 232, 475, 360, 22), ('nome_char', 640, 193, 150, 20)]
              + [('mis_nome%d' % r, MIS_X + 6, MIS_Y + r * (MIS_H + 2), MIS_W - 110, MIS_H) for r in range(MIS_ROWS)]
              + [('mis_estado%d' % r, MIS_X + MIS_W - 100, MIS_Y + r * (MIS_H + 2), 94, MIS_H) for r in range(MIS_ROWS)],
       buttons=_mis_cells + [dict(name='aceitar', id='@xy 618 462 190 26', nostate=True), dict(name='entregar', id='@xy 618 490 190 26', nostate=True),
                dict(name='fechar', id=INV + '.btnClose', tree=False), dict(name='prev', id=INV + '.btnPrev', tree=False), dict(name='next', id=INV + '.btnNext', tree=False)],
       focus=['mis%d' % r for r in range(MIS_ROWS)] + ['aceitar', 'entregar', 'prev', 'next', 'fechar'],
       on=[(('mis%d' % r), a) for r in range(MIS_ROWS) for a in ('accept', 'complete')] + [('aceitar', 'accept'), ('entregar', 'complete'),
           ('prev', 'mis_page -1'), ('next', 'mis_page 1'), ('fechar', 'back')],
       pv=[('txt', MIS_X + 8, MIS_Y + 7 + r * (MIS_H + 2), 13, t) for r, t in enumerate(['Knight Master\'s Trials I   [aceita]', 'Knight Master\'s Trials II   [disponivel]', "A Member's Qualifications I   [completa]", 'Savior Mission   [bloqueada Lv30]'])])

import ui_sistemas
ui_sistemas.register(sys.modules[__name__])

# ---------------- montagem ----------------
def resolve_elems(sc):
    fn, sec = sc['base'].split(':')
    els = read_section(fn, sec)
    byid = {}
    for e in els:
        byid.setdefault(e['id'], e)
    counts = {}
    out = []
    for e in els:
        best, vis = -1, e['vis']
        for kind, lst in (('hide', sc['hide']), ('show', sc['show'])):
            for p in lst:
                if match(p, e['id']):
                    L = len(p.rstrip('*')) + (0.5 if kind == 'show' else 0)   # mais especifico vence; empate -> show
                    if L > best:
                        best, vis = L, (0 if kind == 'hide' else 1)
        e = dict(e)
        e['vis'] = vis
        if '.background.back3' in e['id'] and e['x'] == 652 and e['y'] == 512:
            e['x'] = 0       # bug do exportador (create_x usado no lugar de window_x ausente)
        if e['id'] in sc['place']:
            e['x'], e['y'] = sc['place'][e['id']]
        out.append(e)
    for p in sc['hide'] + sc['show']:
        counts[p] = sum(1 for e in els if match(p, e['id']))
    return out, byid, counts

def mkelem(id, tex, u, v, w, h, x, y, sw, sh):
    return dict(id=id, tex=tex, u=u, v=v, w=w, h=h, x=x, y=y, sw=sw, sh=sh, vis=1)

def build():
    imgcache = {}
    def tim(t):
        if t not in imgcache:
            b = open(os.path.join(OUT, t), 'rb').read()
            w, h = struct.unpack_from('<HH', b, 4)
            imgcache[t] = Image.frombuffer('RGBA', (w, h), b[12:12 + w * h * 4], 'raw', 'RGBA', 0, 1)
        return imgcache[t]
    lines = ['# Fluxo de menus offline (controle: direcional + A/B + Start). Gerado por tools/ui_flow.py. Ver docs/ui.md.',
             '# screen <nome> <arquivo.txt:secao>   -- base (elem/group/text em 1024x768, ver cabecalho de menus.txt)',
             '# stg <arquivo.stg>                   -- layout original (estados de botao vieram dele)',
             '# hide <prefixo_id> / show <prefixo_id> -- prefixo = id inteiro ou ate um ".", "*" no fim = prefixo cru; mais especifico vence',
             '# place <id> <x> <y>                  -- reposiciona o elemento (absoluto 1024x768)',
             '# elem <id> <tex> <u> <v> <w> <h> <x> <y> <sw> <sh> 1  -- elemento extra, desenhado ANTES da base (fundo)',
             '# label <x> <y> <w> <h> <fontSize> <texto>  -- texto centralizado desenhado pelo engine (NotoSans@us)',
             '# field <nome> <x> <y> <w> <h>        -- area de valor dinamico (numeros/texto) preenchida pelo engine',
             '# button <nome> <id> <x> <y> <w> <h> normal <tex u v w h> hover <tex u v w h> pressed <tex u v w h>',
             '#   varias linhas com o mesmo <nome> = partes do mesmo controle (trocam de estado juntas); sem hover = sem arte de hover',
             '# focus_order <b1> <b2> ...           -- ordem do direcional (cima/baixo/esq/dir seguem a lista; A confirma)',
             '# on <botao> goto <tela> | start_dungeon <id> | exit | back   ("_auto" = ao terminar o loading; back = fecha a tela)',
             '']
    report = []
    for sc in SCREENS:
        els, byid, counts = resolve_elems(sc)
        nd = nodes(sc['stg'])
        lines += ['', 'screen %s %s' % (sc['name'], sc['base']), 'stg %s' % sc['stg']]
        for p in sc['hide']:
            lines.append('hide ' + p)
            if counts[p] == 0:
                report.append('%s: hide sem efeito: %s' % (sc['name'], p))
        for p in sc['show']:
            lines.append('show ' + p)
            if counts[p] == 0:
                report.append('%s: show sem efeito: %s' % (sc['name'], p))
        for i, (x, y) in sc['place'].items():
            lines.append('place %s %g %g' % (i, x, y))
        extras = []
        for ex in sc['extra']:
            i, t, u, v, w, h, x, y, sw, sh = ex
            if x is None:   # herda a posicao do login_bt
                b = byid['login_scene.login_dlg.login_bt']; x, y = b['x'], b['y']
            e = mkelem(i, t, u, v, w, h, x, y, sw, sh)
            extras.append(e)
            lines.append('elem %s %s %g %g %g %g %g %g %g %g 1' % (i, t, u, v, w, h, x, y, sw, sh))
        overs = [mkelem(*o) for o in sc['over']]
        sc['_over'] = overs
        for e in overs:
            lines.append('over %s %s %g %g %g %g %g %g %g %g' % (e['id'], e['tex'], e['u'], e['v'], e['w'], e['h'], e['x'], e['y'], e['sw'], e['sh']))
        allel = {e['id']: e for e in extras}
        for e in els:
            allel.setdefault(e['id'], e)
        # labels
        labels = []
        for (ref, text, size) in sc['labels']:
            if ref.startswith('@xy'):
                _, x, y, w, h = ref.split(); x, y, w, h = map(float, (x, y, w, h))
            else:
                if ref in allel:
                    b = allel[ref]; x, y, w, h = b['x'], b['y'], b['sw'], b['sh']
                else:   # container: caixa que envolve os filhos
                    ch = [e for i, e in allel.items() if i.startswith(ref + '.')]
                    x = min(e['x'] for e in ch); y = min(e['y'] for e in ch)
                    w = max(e['x'] + e['sw'] for e in ch) - x; h = max(e['y'] + e['sh'] for e in ch) - y
                if sc['name'] == 'selecao_personagem':
                    pass
            labels.append((x, y, w, h, size, text))
            lines.append('label %g %g %g %g %d %s' % (x, y, w, h, size, text))
        for f in sc['fields']:
            lines.append('field %s %g %g %g %g' % f)
        sc['_iv'] = []
        for (var, val, spec) in sc['iv']:
            if spec[0] == 'rect':
                r = spec[1:]
            elif spec[0] == 'elem':
                if spec[1] not in allel:
                    report.append('%s: iv sem elemento %s' % (sc['name'], spec[1])); continue
                e = allel[spec[1]]; r = (e['tex'], e['u'], e['v'], e['w'], e['h'], e['x'], e['y'], e['sw'], e['sh'])
            else:   # check: marca de selecionado sobre o botao
                e = allel[spec[1]]; r = ('dungeon_n.tex', 208, 265, 27, 24, e['x'] + e['sw'] / 2 - 13.5, e['y'] - 4, 27, 24)
            sc['_iv'].append((var, val, r))
            lines.append('iv %s %d %s %g %g %g %g %g %g %g %g' % ((var, val) + tuple(r)))
        for sl in sc['sliders']:
            lines.append('slider %s %g %g %g %g %s %g %g %g %g' % sl)
        for g in sc['grids']:
            lines.append('grid %s %g %g %d %d %g %g' % g)
        # botoes
        btn = {}   # nome -> lista de partes (elem, normal, hover, pressed)
        for b in sc['buttons']:
            parts = []
            if b.get('nostate'):
                x, y, w, h = map(float, b['id'].split()[1:])
                btn[b['name']] = [dict(id=b['id'], x=x, y=y, w=w, h=h, n=None, hv=None, pr=None)]
                lines.append('button %s %s %g %g %g %g' % (b['name'], 'label_only', x, y, w, h))
                continue
            if 'explicit' in b:
                e = allel[b['id']]
                n, hv, pr = b['explicit']
                parts.append(dict(id=e['id'], x=e['x'], y=e['y'], w=e['sw'], h=e['sh'], n=n, hv=hv, pr=pr))
            elif 'parts' in b:
                for (i, hov, prs) in b['parts']:
                    e = allel[i]; node = nd[i]
                    nrm = uv(node, 'def') or uv(node, 'loc')
                    if hov is None:
                        hv = None
                    elif hov in ('hov', 'sel', 'act'):
                        hv = uv(node, hov)
                    else:
                        hv = uv(nd[hov], 'def')
                    pr = hv
                    parts.append(dict(id=i, x=e['x'], y=e['y'], w=e['sw'], h=e['sh'], n=nrm, hv=hv, pr=pr))
            else:
                ids = [b['id']]
                if b.get('tree'):
                    ids += [i for i in allel if i.startswith(b['id'] + '.')]
                for i in ids:
                    if i not in allel or i not in nd or not allel[i]['vis']:
                        continue
                    e = allel[i]; node = nd[i]
                    nrm = uv(node, 'def') or uv(node, 'loc')
                    hv = uv(node, 'hov') if 'hov_tu1' in node else (uv(node, 'act') if 'act_tu1' in node else None)
                    pr = uv(node, 'sel') if 'sel_tu1' in node else hv
                    if nrm is None:
                        continue
                    parts.append(dict(id=i, x=e['x'], y=e['y'], w=e['sw'], h=e['sh'], n=nrm, hv=hv, pr=pr))
            if not parts:
                report.append('%s: botao sem partes: %s' % (sc['name'], b['name']))
            btn[b['name']] = parts
            for p in parts:
                s = 'button %s %s %g %g %g %g' % (b['name'], p['id'], p['x'], p['y'], p['w'], p['h'])
                for kw, st in (('normal', p['n']), ('hover', p['hv']), ('pressed', p['pr'])):
                    if st:
                        s += ' %s %s %g %g %g %g' % ((kw,) + tuple(st))
                lines.append(s)
        if sc['focus']:
            lines.append('focus_order ' + ' '.join(sc['focus']))
        for b, a in sc['on']:
            lines.append('on %s %s' % (b, a))
        render(sc, els, extras, labels, btn, tim)
    open(os.path.join(OUT, 'flow.txt'), 'w', encoding='utf-8', newline='\n').write('\n'.join(lines) + '\n')
    open(os.path.join(OUT, 'screens_rt.txt'), 'w', encoding='utf-8', newline='\n').write('\n'.join(RT) + '\n')
    for r in report:
        print('AVISO', r)

RT = []   # runtime plano para o engine (converted/ui/screens_rt.txt)
_NAME_DONE = {}
def br_dungeons():   # id do 1o estagio -> nome oficial pt-BR (tools/missions_export.py)
    fn = os.path.join(ROOT, 'converted', 'stages', 'dungnames.txt')
    return {p[1]: p[4].replace('_', ' ') for p in (l.split() for l in open(fn, encoding='utf-8')) if len(p) == 5}
def _name_tex(key, text, x, y, w, h):
    size = max(12, int(h * 0.6)); f = ImageFont.truetype(FONT, size)
    tw = int(ImageDraw.Draw(Image.new('RGBA', (1, 1))).textlength(text, font=f)) + 8; th = int(size * 1.5) + 6
    if key not in _NAME_DONE:
        im = Image.new('RGBA', (tw, th), (0, 0, 0, 0))
        ImageDraw.Draw(im).text((4, 2), text, font=f, fill=(255, 255, 255, 255), stroke_width=2, stroke_fill=(90, 40, 0, 255))
        write_tex_img('lbl_' + key, im); _NAME_DONE[key] = 1
    return 'lbl_%s.tex 0 0 %d %d %g %g %d %d' % (key, tw, th, x + (w - tw) / 2, y + (h - th) / 2, tw, th)
def emit_runtime(sc, els, extras, labels, btn):
    RT.append('S %s' % sc['name'])
    def img(e):
        RT.append('I %s %g %g %g %g %g %g %g %g' % (e['tex'], e['u'], e['v'], e['w'], e['h'], e['x'], e['y'], e['sw'], e['sh']))
    btnids = {p['id'] for parts in btn.values() for p in parts}
    for e in extras:
        if e['id'] not in btnids: img(e)
    for e in els:
        if e['vis'] and e['id'] not in btnids: img(e)
    for e in sc.get('_over', []): img(e)
    for nm, parts in btn.items():
        for p in parts:
            st = lambda q: ('%s %g %g %g %g' % tuple(q)) if q else '-'
            RT.append('P %s %g %g %g %g %s %s %s' % (nm, p['x'], p['y'], p['w'], p['h'], st(p['n']), st(p['hv']), st(p['pr'])))
    for k, (x, y, w, h, size, text) in enumerate(labels):   # texto pre-renderizado com a fonte do jogo
        f = ImageFont.truetype(FONT, int(size)); tw = int(ImageDraw.Draw(Image.new('RGBA', (1, 1))).textlength(text, font=f)) + 8
        th = int(size * 1.5) + 6; im = Image.new('RGBA', (tw, th), (0, 0, 0, 0))
        ImageDraw.Draw(im).text((4, 2), text, font=f, fill=(255, 255, 255, 255), stroke_width=2, stroke_fill=(90, 40, 0, 255))
        nm = 'label_%s_%d' % (sc['name'], k); write_tex_img(nm, im); nm += '.tex'
        RT.append('T %s 0 0 %d %d %g %g %d %d' % (nm, tw, th, x + (w - tw) / 2, y + (h - th) / 2, tw, th))
    for (var, val, r) in sc.get('_iv', []):
        RT.append('IV %s %d %s %g %g %g %g %g %g %g %g' % ((var, val) + tuple(r)))
    for sl in sc['sliders']:
        RT.append('SL %s %g %g %g %g %s %g %g %g %g' % sl)
    for g in sc['grids']:
        RT.append('GRID %s %g %g %d %d %g %g' % g)
    for q in sc['eqs']:
        RT.append('EQ %s %s %g %g %g %g' % q)
    if sc['focus']: RT.append('F ' + ' '.join(sc['focus']))
    # vizinhos do direcional por geometria: N <botao> <cima> <baixo> <esq> <dir>  ('-' = nenhum)
    geo = {}
    for nm, parts in btn.items():
        if parts:
            geo[nm] = (min(p['x'] for p in parts), min(p['y'] for p in parts), max(p['x'] + p['w'] for p in parts), max(p['y'] + p['h'] for p in parts))
    for sl in sc['sliders']:
        geo[sl[0]] = (sl[1], sl[2], sl[1] + sl[3], sl[2] + sl[4])
    if len(sc['focus']) > 2:
        for nm in sc['focus']:
            if nm not in geo: continue
            cx, cy = (geo[nm][0] + geo[nm][2]) / 2, (geo[nm][1] + geo[nm][3]) / 2
            res = []
            for dx, dy in ((0, -1), (0, 1), (-1, 0), (1, 0)):
                best, bn = 1e18, '-'
                for o in sc['focus']:
                    if o == nm or o not in geo: continue
                    ox_, oy_ = (geo[o][0] + geo[o][2]) / 2 - cx, (geo[o][1] + geo[o][3]) / 2 - cy
                    pr, pp = ox_ * dx + oy_ * dy, abs(ox_ * dy) + abs(oy_ * dx)
                    if pr > 4 and pr + 2 * pp < best: best, bn = pr + 2 * pp, o
                res.append(bn)
            RT.append('N %s %s' % (nm, ' '.join(res)))
    for b, a in sc['on']: RT.append('O %s %s' % (b, a))
    for f in sc['fields']: RT.append('D %s %g %g %g %g' % f)
    # nomes dinamicos pre-renderizados com a fonte do jogo: IV char <id> (personagem) e IVS dungeon <id> (dungeon escolhida)
    for f in sc['fields']:
        nm, x, y, w, h = f
        if nm == 'nome_char':
            for cid in range(20):
                cf = os.path.join(ROOT, 'converted', 'chars', str(cid), 'char.txt')
                if not os.path.exists(cf): continue
                n = next((l.split(None, 1)[1].strip() for l in open(cf, encoding='utf-8') if l.startswith('name ')), None)
                if n: RT.append('IV char %d %s' % (cid, _name_tex('nc_%d' % cid, n, x, y, w, h)))
        if nm == 'nome_dungeon':
            dl = os.path.join(OUT, 'dungeon_list.txt')
            if os.path.exists(dl):
                for l in open(dl, encoding='utf-8'):
                    p_ = l.split(None, 4)
                    if len(p_) == 5 and p_[0] == 'DG': RT.append('IVS dungeon %s %s' % (p_[1], _name_tex('nd_%s_%d' % (p_[1], int(h)), p_[4].strip(), x, y, w, h)))

def render(sc, els, extras, labels, btn, tim):
    emit_runtime(sc, els, extras, labels, btn)
    canvas = Image.new('RGBA', (1024, 768), (0, 0, 0, 255))
    focus = {}
    if sc['focus']:
        for p in btn.get(sc['focus'][0], []):
            focus[p['id']] = p
    def draw(e, st=None):
        t, u, v, w, h = (e['tex'], e['u'], e['v'], e['w'], e['h']) if st is None else st
        try:
            im = tim(t)
        except Exception:
            return
        c = im.crop((int(u), int(v), int(u + w), int(v + h)))
        if (e['sw'], e['sh']) != c.size:
            c = c.resize((max(1, int(e['sw'])), max(1, int(e['sh']))), Image.BILINEAR)
        canvas.alpha_composite(c, (int(round(e['x'])), int(max(0, round(e['y']))))) if 0 <= e['x'] < 1024 and e['y'] < 768 else None
    for e in extras:
        draw(e)
    for e in els:
        if not e['vis']:
            continue
        if e['id'] in focus and focus[e['id']]['hv']:
            draw(e, focus[e['id']]['hv'])
        else:
            draw(e)
    for e in sc.get('_over', []):
        draw(e)
    # partes extra de botoes (ex.: hover_img nao visivel) nao sao desenhadas; botoes sem hover recebem moldura
    d = ImageDraw.Draw(canvas)
    for i, p in focus.items():
        if not p['hv']:
            d.rectangle((p['x'] - 2, p['y'] - 2, p['x'] + p['w'] + 2, p['y'] + p['h'] + 2), outline=(255, 220, 0, 255), width=3)
    # botao com hover em outra elemento (mapa): desenha o hover por cima
    for nm in sc['focus'][:1]:
        for p in btn.get(nm, []):
            if p['hv'] and p['id'] not in {e['id'] for e in els if e['vis']}:
                draw(dict(tex=p['hv'][0], u=0, v=0, w=0, h=0, x=p['x'], y=p['y'], sw=p['w'], sh=p['h']), p['hv'])
    for (var, val, r) in sc.get('_iv', []):
        if val == 0:
            draw(dict(tex=r[0], u=0, v=0, w=0, h=0, x=r[5], y=r[6], sw=r[7], sh=r[8]), r[:5])
    for sl in sc['sliders']:
        draw(dict(tex=sl[5], u=0, v=0, w=0, h=0, x=sl[1] + 0.7 * (sl[3] - sl[8]), y=sl[2] + 3, sw=sl[8], sh=sl[9]), sl[5:10])
    for q in sc.get('pv', []):   # so preview (conteudo dinamico de exemplo)
        if q[0] == 'img':
            draw(dict(tex=q[1], u=0, v=0, w=0, h=0, x=q[6], y=q[7], sw=q[8], sh=q[9]), q[1:6])
        else:
            d.text((q[1], q[2]), q[4], font=ImageFont.truetype(FONT, q[3]), fill=(255, 255, 255, 255), stroke_width=1, stroke_fill=(0, 0, 0, 255))
    for (x, y, w, h, size, text) in labels:
        f = ImageFont.truetype(FONT, int(size))
        tw = d.textlength(text, font=f)
        d.text((x + (w - tw) / 2, y + (h - size) / 2 - 2), text, font=f, fill=(255, 255, 255, 255), stroke_width=2, stroke_fill=(90, 40, 0, 255))
    canvas.convert('RGB').save(os.path.join(OUT, 'flow_preview_%s.png' % sc['name']))

if __name__ == '__main__':
    make_play_blank()
    make_loading(6)
    make_tex('ui_option')
    CN = {'serdin': 'Serdin', 'kanavan': 'Kanavan', 'silverland': 'Silver Land', 'ellia': 'Ellia', 'xenia': 'Xenia',
          'alcubra': 'Alcubra', 'archimedia': 'Archimedia', 'frost': 'Ile de Frost', 'trivia': 'Trivia'}
    L = ['# lista de dungeons do mapa-mundi (gerado por tools/ui_flow.py). CN <tela> <continente>; DG <id> <tela_continente> <botao> <nome...>',
         '# id = acao pick_dungeon (diretorio do 1o estagio em converted/stages). Botao = nome do botao na tela mapa_<continente>.']
    BRN = br_dungeons()
    for (cn, mm, k) in CONTINENTS:
        L.append('CN mapa_%s %s' % (cn, CN[cn]))
        for (m2, i), (did, nm) in sorted(DUNGEONS.items()):
            if m2 == mm:
                L.append('DG %s mapa_%s d%02d %s' % (did, cn, i, BRN.get(did, nm)))
    open(os.path.join(OUT, 'dungeon_list.txt'), 'w', encoding='utf-8', newline='\n').write('\n'.join(L) + '\n')
    build()   # depois da lista acima: emit_runtime le dungeon_list.txt para desenhar o nome de cada fase
    import glob, shutil
    os.makedirs(os.path.join(OUT, 'previews'), exist_ok=True)
    for f in glob.glob(os.path.join(OUT, 'flow_preview_*.png')):
        shutil.copy(f, os.path.join(OUT, 'previews', os.path.basename(f)))
    import ui_classic; ui_classic.patch()   # telas Classic (loja/inventario/skilltree/missoes)
    print('ok')
