# Loja de Cash / Coordi Shop (layout original) e dados exportados

Fontes (arquivos do usuario): `extracted/ui_stg/ui_coordi_shop_scene.stg` (Coordi Shop), `ui_coordi_catalog_dlg.stg`, `ui_coordi_view_dlg.stg`,
`ui_cash_shop_scene.stg` ("K-Ching Shop"), `script/CoordiShopInfo.stg`, `Texture/Catalog.kom` (Catalog_1..9.dds). Imagem de referencia: `build/coordi_shop_ref.png`
(gerada por `tools/coordi_shop_layout.py`; retangulos amarelos = textos dinamicos; a cena de Cash usa texturas por indice numerico, sem imagem de referencia).
Resolucao base 1024x768, pixelvalue=1, y para baixo.

## Dados exportados
- `converted/equip/equip.txt` + `<id/10>.prt`: `equip <id> <char|-> <slot 0..6> <arquivo>`; `fixes.txt`: correcoes de slot/char provadas pelos dados (tools/equip_export.py).
- `converted/coordi/cash_items.txt`, `cash_icons.tex`, `cash/<id/10>.prt` (tools/cash_export.py). `price=[EST]` em todas as linhas: precos nao existem no cliente.
  Linha: `cash <id> <nome> src=table|pointshop|ambos char= slot= atk= def= hp= crit= price=[EST] icon=<tex> u= v= w=40 h=40 part=<slot>:<arquivo|->`.
- Conjuntos Coordi: `converted/coordi/coordi.txt` (tools/coordi_export.py).

## Coordi Shop (cena `coordi_shop_scene`) - elementos e posicoes (x,y absolutos; w x h)
Moldura global (`main_frame`: GC_BG1/2/3 + barra superior com botoes `match/my_info/shop/coordi_shop/skilltree`, 90x51 em y=17: x=98,362,186,274,450 (aba ativa Coordishop)).
- `background` 989x679 @ (1,87) (textura nshop, 9-slice, oculto por padrao; o fundo visivel e o das paineis `shop`).
- `hot_coordi_item` (destaque "This Month's HOT Items"): frame codishop (4,63,282x121) esticado 361x155 @ (45,96); `item_back_default` 96x96 @ (69,133); linhas de preco 0/1:
  `price_back0/1` 202x26 @ (175,167)/(175,194); `cash_icon0/1` (codishop 317,166 15x14) 20x18 @ (215,172)/(215,198); `btn_buy0/1` (shop 35,423 35x20) 37x22 @ (338,169)/(338,196);
  textos: `static_item_name` (173,139,200x18), `static_period0/1` (179,175/202), `static_price0/1` (237,176/199, 86x24); `coordi_preview_button` (room 220,362 50x50) 32x32 @ (100,169);
  setas `btn_hot_coordi_prev` (codishop 291,54 23x39) 30x49 @ (14,147), `btn_hot_coordi_next` (292,94) 30x50 @ (407,147).
- NPC: `npc_background` 520x149 @ (447,99) (9-slice), `npc_img` (codishop 350,1 160x153) @ (850,89), `static_npc_say` (462,115,350x62), `btn_catalog` ("See Catalog", codishop 202,366 173x28) @ (463,208).
  Falas: `CoordiShopInfo.stg` COORDI_NPC_INFO: GREETING {8604,100}, RANDOM {8603:40,8605/8607/8608/8609:15}, CLICK {8606:50,8610:50} (numeros = string ids; texto em str).
- Filtros: `search_bar` 276x22 @ (20,276) (botao lupa codishop 288,136 19x19 @ (303,278), texto `search_desc` (26,283)); `item_combobox` 176x32 @ (330,273) e `sort_combobox` @ (504,273)
  (combobox_left/center/right = codishop 367/378/402,158; popup 143x120 oculto; texto `main_static` (340|514,283,136x20)).
- Abas: `btn_armor_default/active` (Outfits) 133x31 @ (23,311); `btn_accessary_default/active` (Accessories) @ (159,311) (default: codishop 136,1 / 1,1; active: ui_game43_text 374,380 / 374,414).
- Grade 2x3 `coordi_item_box0..5`: origens (20,343) (359,343) (20,462) (359,462) (20,581) (359,581); cada caixa 339x119: fundo 9-slice ui_game31 (357,315) ate 22+293+22 x 22+73+22;
  `item_back_default` (codishop 434,158 75x75) 96x96 @ +(9,12); `item_back_active` (432,236 77x78) 99x100 @ +(8,11) (selecao); `name_background` 9-slice ui_game34 (328,2) 8px @ +(110,13) 217x25;
  `price_background` ui_game34 @ +(110,40) 216x59; `price_back0/1` @ +(116,46)/(116,74) 203x26; `cash_icon0/1` @ +(158,50)/(158,78) 20x18; `btn_buy0/1` @ +(281,48)/(281,76) 37x22;
  textos (relativos a caixa): `static_item_name` +(116,18) 175x18; `static_period0/1` +(121,53/81) 26x24; `static_price0/1` +(184,55/81) 64x24. Duas linhas = dois periodos/precos (period0/1).
- Paginacao: `page_display_back` 9-slice nshop @ (197,721) 321x28; `btn_first/prev/next/end_page` 61x23 @ (199|261|393|455, 723) (nshop 210|273|399|336, 3); `static_current_page` (329,728,50x22).
- Painel de preview `coordi_char_view` @ (711,264) 306x446 (9-slice `shop` 44,368 de 9px); botoes `btn_dress` (codishop 4,188 112x32) @ (752,665) = "Current Outfit", `btn_disrobe` (118,188) @ (866,665) = "Remove All"; `btn_char_select` oculto @ (958,668).
- Catalogo (`ui_coordi_catalog_dlg`): janela 760x559 @ (132,105); imagem de pagina = `Catalog_<n>.dds` (756x519 RGBA, ordem em COORDI_CATALOG_INFO: 9,8,7,6,5,3,4,1,2); `btn_prev/next` (codishop 5|89,290 83x21) @ (199|764,634);
  `btn_exit` 12x12 @ (873,111); `btn_page0..9` digitos ui_calendar (y=247) @ x=310+46*n, y=638.
- Visualizacao (`ui_coordi_view_dlg`): texturas ui_avatar (506 slots de avatar), heroshop00, ui_game34: janela de "provar" o conjunto no personagem.
- Listas em CoordiShopInfo.stg: `BASE_COORDI_ITEM` (roupa base), `REMOVE_PARTS_COORDI_ITEM` (partes ocultadas por coordi), `TRANSPARENT_COORDI_ITEM` (coordi "invisivel", mostra o equipamento).

## Cena de Cash ("K-Ching Shop", `cash_shop_scene`)
Abas Category0 @ (16,37) 5 toggles 180x31 (cada +175 em x): `tab_cash`, `tab_codi`, `tab_rune`, `tab_gp`, `tab_point`. Subabas Category1 @ (17,72) e Category2 (9 abas 67x23/28, +67.5 em x).
`Main` @ (8,94) 629x500 (9-slice textura 206): `search_bar` 282x22 @ +(13,471), `ScrollView` 619x450 @ +(5,35) (view 609x413), `PageControl` 306x28 @ +(308,468) (first/prev/next/last 40x23).
`ShopCharBox` @ (633,72) 397x696: moldura 372x533, `character_window` 320x320 @ +(36,10), grupos Equip/Codi (Armor 50x312, Weapon 102x102, Accessory), botoes `btnUnequip` 167x38 @ (20,363), `btnZZim` 165x38 @ (204,363), `gradeGroup` @ (18,408).
`Bottom` @ y=609 (1024x115): lista de carrinho `ZZimRoot` (rects 641x54 @ (20,41), `btnBuy` 121x58 @ (656,39)), `VPGroup` @ (798,12) 216x95 (`btnVP` 192x58: Virtual Cash). `bottomButtons` @ y=723 (45 px), `ResourceGroup` (vp, gp, point, herocoin, gem, cash) @ x=374. `btn_exit` 92x33 @ (926,28).
Precisa saldo: `cash`, `vp` (Virtual Cash), `gp`, `point` (Point Shop), `herocoin`, `gem`; textos de preco sao dinamicos.

## Secao pronta para tools/ui_flow.py (cena `coordi_shop`, base = ui_coordi_shop_scene.stg)
Gerar com `X.flatten(load('ui_coordi_shop_scene.stg'))` (ui_export) e esconder: `background.*` (vis=0 no stg), `item_combobox.combobox_popup*`, `sort_combobox.combobox_popup*`,
`coordi_char_view.btn_char_select`, `hot_coordi_item.item_back_active`, `coordi_item_box*.item_back_active` (so no item selecionado), `btn_accessary_active`, `worldbillboardchat*`.
Preencher (slots de dados): 6 caixas por pagina com `coordi.txt`/`cash_items.txt` filtrados por personagem e aba (Outfits = slot conjunto; Accessories = slot acessorio/manto), icone 96x96 dentro de `item_back_default` (+4,+4 de margem),
nome em `static_item_name`, precos `price=[EST]` em `static_price0/1` e periodo em `static_period0/1`; preview do personagem na area `coordi_char_view` (306x446 @ 711,264) usando as pecas .prt; `btn_dress`/`btn_disrobe` = vestir/tirar tudo.
Navegacao sugerida: Cima/baixo/esq/dir move o cursor nas caixas (2x3), A compra/prova, L1/R1 troca aba Outfits/Accessories, L2/R2 pagina, B volta; `item_back_active` marca a caixa selecionada.
