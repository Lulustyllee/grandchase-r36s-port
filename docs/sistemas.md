# Sistemas secundários da build (jul/2022): inventário e dados exportados

Fontes: scripts em claro em `extracted/script/` (KOM `Stage/script.kom`, cp949), textos `extracted/string/.str*@us.json` (de `Stage/string.kom`; `str_ItemName` é o nome de item), telas `extracted/ui_stg/*.stg` (layout; sem lógica). Nada foi lido do .exe.
Todos os exportadores: `python -I tools/<nome>_export.py` (determinísticos, saída texto em `converted/<sistema>/`). Utilitários: `tools/_lua.py` (parser de tabelas Lua; `table`, `dump`), `tools/_sysexp.py`.

## Convenções
- IDs de item: algumas tabelas usam o id real (ex. forja 56500), outras o id sem o zero final (SetItem/Attendance/Daily: 20492 = item 204920). `_sysexp.names()` resolve `id` ou `id*10`.
- Linha `name=` = nome em inglês (us), espaços viram `_`. Ícone de item = `Texture/sbta<id/10:03d>.dds` (128x128; `tools/items_export.py` já converte os de drop).
- Tela `UI_TEXTURE_X` nos .stg = textura `ui_*.dds` em `Texture/ui*.kom` (ver docs/ui.md; conversor `tools/ui_export.py`).
- Atributos (`ATTACK, DEFENCE, VITALITY, SKILL_ATTACK, ...`): enum de 44 valores no topo de `ItemAttributeTable.lua` (nomes usados nas saídas). Valores de efeito = números do depot (porcentagens como no arquivo; unidade exata no HUD = [EST]).

## Tabela de sistemas
| Sistema | Na build | Dados do cliente | Offline | Exportado |
|---|---|---|---|---|
| Cartas de monstro / Hero card (dupla de personagens) + Fusão de cartas + Livro de cartas + auto-equip | sim | monster_card_list.lua, InitMonsterCardMix.lua, ItemTable/ItemAttributeTable | sim | `cards_export.py` |
| Sockets (cartas em equipamento) | sim | ItemSocketTable.lua | sim | `cards_export.py` (sockets.txt) |
| Set de equipamento (bônus por nº de peças) | sim | SetItem.stg | sim | `sets_export.py` |
| Coordi set / coleção de Coordi por temporada ("Chase Coordi Collection") | sim | CoordiSetItem.stg, CoordiSeasonSetItem.stg | parcial (stats do bônus são do servidor) | `sets_export.py` |
| Atributos de item (random/fixo) | sim | ItemAttributeTable.lua | sim | `attributes_export.py` |
| Runas (T1-T5, set de runas, enchant, exp, loja) | sim | RuneSetOptionInfo.stg | sim | `rune_export.py` |
| Forja / Fabricação (receitas) | sim | InitManufacture.lua | sim | `forge_export.py` |
| Chase (nível de conta + skills de Chase) | sim | ChaseSystem.lua | sim | `chase_export.py` |
| Títulos + Coleção de Pets | sim | collection_missionlist.lua | sim (títulos dão HP/confusão/arena) | `titles_export.py` |
| Missão diária, Growth Mission, Attendance, VIP, Gacha, Loja de pontos | sim | DailyQuest, GrowthMission, NewAttendanceMission, VipFinalReward, GachaItemList, PointItem | sim (reset por data local) | `progress_export.py` |
| Hero Dungeon / Infinity Dungeon / EXP-GP por dungeon | sim | DungeonInfo.lua, InfinityDungeonInfo.lua, Dungeon_ExpGp.lua | sim | `herodungeon_export.py` |
| Agit (casa) | sim | Agit*.stg, ResSet/AzitCommonData.kom | sim (só decoração) | `agit_export.py` |
| Pets extras (skills, hyper skill, costume) | sim | PetSkill.lua, PetEquipSkill.stg, PetCostume.stg | sim | `petextra_export.py` |
| Enchant (+N) | sim | InitEnchant.lua (só ações de falha), EnchantEffect.stg (partículas) | sim; taxas de sucesso NÃO estão no cliente | não exportado (ver abaixo) |
| Minigames (Balloon, StoneDrop, TreeDrop) | sim | `extracted/minigame/*.lua` (extraído com `kom_extract --decrypt`) | sim | não exportado (scripts Lua prontos) |
| Buffs (BuffInfo.stg: stats por nível, partículas, HUD) | sim | BuffInfo.stg (390 KB), SetHeroItemAbility.lua | sim | não exportado (necessário p/ set de gacha/hero) |
| Eventos (Bingo, Puzzle, Quiz, Lottery, Sphinx, plant tree, gawibawibo, calendário...) | sim (UI em ui_stg) | EventScript.stg, EventMinigameInfo.stg, PuzzleKeyList.stg ... | maioria depende de servidor | não |
| Emoticons, Ego item (itens animados), Desbloqueio de selo (Seal bead), Level down, Breakup (desmontar), Bind | sim | EmoticonList.stg, EgoItemList.stg, ui_item_*.stg | sim | não |
| Coordi (look): fusão/composição/upgrade | sim | InitLookEquip.lua (2 MB), ui_coordi_*.stg | sim | não (só sets) |
| Guilda, Amigos, Ranking, PvP/Match, Square, Cash shop, Replay, Mail, Nickname | sim | Guild*, rankerreward.stg ... | NÃO (servidor) | descartado |
| "Hero Collection" (Bermesiah's Hero Collection, strings 14573-14579 e 17418-17426) | UI existe (ui_collection_wnd.stg = abas Título/Pet/Emoticon/Carta/Chase Coordi) | números dos efeitos NÃO estão nos arquivos (servidor); só títulos e pets | parcial | via `titles_export.py` |

## Detalhe e regras

### Cartas (`converted/cards/`)
- `cards.txt`: `card <id> gradetbl= tier=<0 normal,1 raro,2 épico,3 lendário> pair=<1 = carta de dupla de heróis, ex. 799700 "Lire & Lass"> attr=<AttributeNum> show= effects=ATTR:valor,... name=`. 549 cartas. `tier` vem de ItemTable col2 (GradeTableID 1,2=normal; 3=raro; 4=épico; 5=lendário). `effects` = ItemAttributeTable[attr] (FIXED, 1 stat por carta). `show=1` entra no livro (ui_monster_card_book). Ícone: sbta<id/10>.
- Regra de uso: carta é "socketada" no equipamento (botão Socket no item); o equipamento tem N sockets abertos conforme grade (sockets.txt); stats da carta somam ao equipamento; retirar exige Socket Gem (strings 5817, 9660 etc.). Auto-equip (`ui_card_auto_equip_dlg`) coloca as cartas na ordem do equipamento atual.
- `card_mix.txt` (fusão): `mix_min/mix_max` (2-7 cartas); `point grade= pts=` (normal 1, raro 2, épico 4, lendário 8); soma dos pontos cai numa `range min max groups=<grupo:peso%>` -> sorteia o grupo -> `group <n> <cartaid:peso%...>` sorteia a carta resultante (grupo 1 = normais..., 7 = lendárias 69-80Lv). Consome as cartas de material.
- `sockets.txt`: `default_grade <grade 0-3>` e `item_table 1`: linhas `tipo(0 aberto,1 fechado,2 aleatório),quantidade,chance%`. Grade g => g sockets abertos com 100%; 1 fechado 100% (qtd 0 = nenhum), aleatório 20%.
- Telas: `ui_monster_card_book.stg` (tex MONSTER_CARD, MONSTER_CARD_TEXT00), `ui_monster_card_compose.stg` (fusão; UI_GAME43/34), `ui_card_auto_equip_dlg.stg`, `ui_item_socket_management_dlg.stg`.

### Sets (`converted/sets/`)
- `sets.txt`: `set <i> name_id= name= parts=<ids> bonus=<N>:<ATTR=valor+ATTR=valor>;<N>:...` (1289 sets, 1067 com bônus). Regra: contar peças equipadas pertencentes ao mesmo `set`; aplicar todo `bonus` com N <= contagem (acumulativo, texto "Set item: X (n/m)" string 5755). ATTR = ATTRTYPE_* de SetItem.stg (ATK_POINT, DEF_POINT, HP_POINT, SPECIAL_ATK_POINT, HP_DRAIN_RATE, CRITICAL_ATTACK_RATE, COUNTER_DEF, ARENA_ABSENCE_TIME...). Campos extras: `GACHASETITEM/ACCESSORYS/WEAPON/BUFF` (set de gacha: acessórios/armas que ativam buff EGC_EFFECT_GACHASET_*), `SQUAREMOTION/EFF_ENUM/CHEERUPMOTION` (só visual da praça).
- `coordi_sets.txt` (partes, SEQUENCE de partícula, MOTION_ID), `coordi_season.txt` (`season <n> items=...`: coletar todas as peças da temporada dá stats; tela `ui_char_collection_dlg.stg`, tex UI_FORGE00/MISSION_04, 8 MB de layout; valores = servidor).

### Atributos / runas / forja / chase
- `attributes/attributes.txt`: `attr <num> grade= type=FIXED|RANDOM|SELECTIVE list=NOME:valor:chance%` (3364 de 3388 tabelas; 24 com layout fora do padrão). RANDOM sorteia `AttributeNum` atributos da lista (dedup); FIXED aplica todos.
- `runes/runes.txt`: tabelas de `RuneSetOptionInfo.stg` (uma linha por entrada): RUNE_SET_INFO (opção, EquipCount, Conditions), RUNE_MAX_STAT, FIRST_STAT_BY_SLOT, FIRST/SECOND_STAT_RATE por tier T1-T5, ENCHANT_LEVEL_ABILITY (multiplicador por +0..+10), RUNE_EXP (exp por nível por tier), RUNE_TO_BLACKSTONE, RUNE_SHOP (GP/VP). UI: `ui_rune_enchant_dlg.stg`.
- `forge/forge.txt`: `recipe <i> {ItemID,Count,Period,Grade,Price(GP),Material={id,qtd,...},IsLook,IsEvent} name=` (1560). Forjar = pagar GP + consumir materiais. UI: `ui_new_forge.stg` (UI_FORGE00), `ui_item_creation_dlg.stg`.
- `chase/chase.txt`: `skill {skillID,skillNameID,groupID,statType,statValue,maxLevel}` (13 skills: ATK +10/nível até 200, DEF +6, HP x0.005, MP inicial, dano de skill, boss, custo MP, cooldown, EXP/GP %...) e `exp <i> {nível, exp para o nível}` (até ~lv 1000+). statType = `ABILITY_*` numérico (lista no topo de ChaseSystem.lua). UI: `ui_chase_skilltree_dlg.stg`.

### Progressão (`converted/progress/`)
- `daily_quest.txt` (OwnerType 0 personagem/1 conta, StartLevel, CycleMin 1440, SubQuest {0 jogar modo|1 limpar modo, id}), `growth_mission.txt` (cadeia PrevID; Type Level/Equip/SkillPoint/SellItem/ChampionMode...; RewardVP + item), `attendance.txt` (30 dias), `vip.txt`, `gacha.txt`, `point_shop.txt`. Telas: ui_dailyquest_dlg, ui_growth_mission_dlg, ui_attendance_calendar (UI_ATTENDANCE), ui_vip_reward, ui_gacha_pong_dlg.
- `titles/titles.txt`: `title <id> prev= mission= extra= hp_recovery= confuse_dec= arena_time=` (título liberado pela missão; bônus acumulam pela cadeia prev) e `pet_group` (pets da coleção).

### Dungeon / Agit / Pets extra
- `herodungeon/dungeon_info.txt` (DUNGEON_TYPE_NORMAL/HERO/EVENT/RELAY/RAID/INFINITY/WORLD; LIMIT_LEVEL, HELL_MODE, nomes), `infinity.txt` (stages, `RANK_SCORE_INFO` F..SS, boss por rank, regen), `exp_gp.txt`. Telas: ui_hero_dungeon_dlg_s6 (HEROSHOP00), ui_herodungeon_season5_dlg, ui_infinity_guide_dlg.
- `agit/*.txt`: objetos (id, textura azit<id>.dds, footholds, empilhável), NPCs, brownie, fairy tree, mapas, dados/pulo/bandeira. Telas ui_agit_overlay/ui_agit_shop (UI AZIT_01). Modelos em ResSet/AzitCommonData.kom e Texture/AgitMap|AgitObject.kom.
- `petextra/petextra.txt`: skills de pet, hyper skill por item equipado, costumes.

## O que ficou de fora
Enchant (taxas de sucesso/custo são do servidor; só `InitEnchant.lua` com a ação de falha por nível: +0..+2 falha = sucesso; +3..+5 ação 1 (comentário: "queda a partir de 3->4"); +6..+8 ação 4 (comentário: "reset a partir de 6->7"); significado numérico exato das ações = [EST]), BuffInfo, Coordi look/fusão (InitLookEquip.lua), Ego items, eventos, minigames (scripts em `extracted/minigame/`), emoticons. Hero Collection: valores do servidor. PvP/guilda/ranking/amigos descartados.
