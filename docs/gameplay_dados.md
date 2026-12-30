# Dados de gameplay (Floresta dos Elfos) - extraidos dos .lua/.stg decifrados

Fontes: extracted/script/MonsterTemplate.stg, MonsterStat.lua, Enum.stg; extracted/ai/AI_*ElvenForest*.lua, AI_Troll.lua;
extracted/Char_Script/DamageOld.stg, ElesisDamagesTemplate.lua; fan_map/dungeon_elvenforest_1.stg. Gerador: tools/stages_export.py.

## Estagios (dungeon_elvenforest_1; grafo questtilemap)
Progressao 0 -> 1 -> 3 -> 5 -> 4 -> 7 (chefe). Os estagios 2 e 6 sao vazios (aliases). Saida: converted/stages/elvenforest_XX/ (XX = numero do estagio; `next` aponta o seguinte).
| estagio | monstros (spawns) | obs |
|---|---|---|
| 00 | orc x4 (+ wolf aliado ignorado) | inicio |
| 01 | orc x2, throworc x3 | |
| 03 | harpy x2, throworc x3 | harpy com modelo proprio |
| 05 | orc x2, knightorc x2 | |
| 04 | nenhum | sala de passagem (so porta) |
| 07 | troll x1 (Boss=1, Lv14) | chefe; sem plataformas altas; ceu + 2 partes de fundo |

IDs: 858 orc, 859 harpy, 860 knightorc (Orc Warrior), 861 throworc (Orc arremessador), 35 troll (chefe).

## Formula dos stats (stage.txt: `stats <monstro> hp atk speed range sight cooldown`)
- Nivel = `Level` do TGMonsterGenerater (mais comum no estagio), senao `iBaseLevel` do MonsterTemplate.
- hp = `Stat[Lv].Vit * MonID_x.Vit` (MonsterStat.lua; colunas Stat: Exp,SkExp,GP,Atk,Vit; pesos: Exp,SkExp,GP,Atk,Vit,Def,SDef).
- atk (dano por golpe no player) = `Stat[Lv].Atk * MonID_x.Atk * |DAMAGETO_PLAYER|/100` (DamageOld.stg do ataque principal). INTERPRETACAO nao confirmada do motor; ajustar se ficar duro demais.
- speed = fWalkSpeed (un. de mundo/frame) * 400 * 55 (GC roda a 55 ticks/s; 1 un = 400 "px do GC"). px GC tratados 1:1 com px de editor (mesma convencao de fWidth/fHeight ja usada no orc: 70x120).
  Se o jogo ficar rapido/lento demais, a alternativa e 1 un = 213.33 px (fator 0.533).
- range = alcance do ataque corpo a corpo = xoffset + direita do `CheckTargetInRange(off,-l,t,r,-b)` do `Check_Attack01` (px). `range2` = alcance do arremesso (throworc).
- sight = metade direita do `SetTarget(0,-L,T,R,-B)` do `Check_Targeting` (px).
- cooldown = `DelayFrame` do trigger de ataque / 55 (s).
- Troll nao tem animacao de andar (AI fica em Wait e usa JumpAttack): walk = Troll_Wait. Harpy voa (Wait como movimento).

## Valores (Lv do estagio entre parenteses)
| monstro | Lv | hp | atk | speed px/s | range | sight | cooldown s | dano% (DAMAGETO_PLAYER) |
|---|---|---|---|---|---|---|---|---|
| orc (858) | 6 (est.0) / 12 | 1470 / 2310 | ver stage.txt | 121 | 150 | 400 | 3.00 | 24 |
| harpy (859) | 9 | ver stage.txt | | 220 | 300 | 1100 | 3.00 | 17 |
| knightorc (860) | 12 | 3850 | 801 | 132 | 200 | 400 | 3.00 | 23.71 |
| throworc (861) | 12 | 3025 | 962 | 132 | 200 (+500 arremesso) | 400 | 1.82 | 28.45 |
| troll (35, chefe) | 14 | 20351 | 303 | 220 | 360 | 2000 | 1.55 | 15.8 |
Valores exatos por estagio: linhas `stats` de cada stage.txt. Orc: fScale 0.7, 70x120, ataque especial a cada 4 ataques (Orc_SpeacialAttack).

## Player
- playertemplate.kom abre agora (extracted/playertemplate/playertemplate0_0.lua = Elesis): so traz velocidades (fWalkSpeed 0.007 = 154 px/s, fRunSpeed 0.015 = 330 px/s, fJumpYSpeed 0.035), NAO traz HP/ataque base (isso vem do servidor). Linha `stats player ... speed=154 run=330`.
- HP/atk continuam estimados: `hp=5500 atk=639` (Lv12: Stat Vit 5500; Atk 6760 x 9.45% PhysicAtkMonster do combo ATK1_1 em ElesisDamagesTemplate.lua). Elesis Lv1 equivalente: hp 1833, atk 181.

## Fallbacks (depot integro)
- Resolvidos: model_harpy.p3m + harpy_wait/attack01/damage_up/die (harpy agora tem harpy.bin/tex proprios; walk = wait, ele voa), Warrior_Orc_Wait/Damage_middle/Die (knightorc com animacoes proprias), throworc completo.
- Sem walk proprio: troll (AI so usa Wait/JumpAttack; walk = Troll_Wait). Hit do troll = Troll_Damage_Up (Troll_Damage_Normal nao e usado no AI).
- Linhas novas no stage.txt: layer_hscale, next, boss, stats, `anim <monstro> atk|hit|die arquivo`. Rodar com `python tools/stages_export.py` (sem -I: Pillow no site-packages do usuario).

---
# Atualizacao (exportador `tools/stages_export.py --all`, 61 dungeons / 296 estagios / 297 de 311 monstros)

## Escala (descoberta nos dados; substitui `layer_hscale 1.5` e o "px 1:1")
- Tile de foothold = 16 px = **0.05 un.** de mundo => **1 un. = 320 px** (x e y). Prova: `LAYER_SIZE_DATA` de quase todas as camadas = `WORLD_WIDTH*0.05 x WORLD_HEIGHT*0.05`, e os previews com 320 px/un. alinham arte e footholds nos tres degraus de CursedGarden/DemensionFrontier. `layer_hscale` agora e sempre 1.
- Tela do GC = 2.0 x 1.5 un. (800x600 a 400 px/un.). O R36S (640x480 a 320 px/un.) mostra exatamente o mesmo campo de visao.
- Triggers (EntranceX/Y), `fWidth/fHeight`, `fWalkSpeed*400`, `CheckTargetInRange`, `SetTarget` estao em **px do GC (400/un.)**: o exportador multiplica por `PXS = 0.8`. Verificado: com 0.8, 875 de 918 spawns ficam 0-24 px acima de um foothold (com 1.0 so 47).
  Afeta no stage.txt: spawn, player_start, gate, larg/alt do monster, speed/range/range2/sight dos stats, `stats player speed/run` (123/264 px/s). A engine deve manter qualquer outra constante em px do GC convertida da mesma forma.

## Layers (`layer tex x y w h sx sy [mov=vx,vy rst=rx,ry]`, ordem do arquivo = fundo -> frente)
- 1a linha: `_frame.tex` (1x1 transparente, tamanho do mundo) so para a engine fixar `worldW/H` = `size` (ela usa o maior x+w das camadas).
- Posicao = `LAYER_X/Y * 320`, tamanho = `PARTS_WIDTH/HEIGHT * 320` (y para cima). Cada parte e recortada a `[0,Bx]x[0,By]` (Bx = m*(mundo-tela)+tela) e a regiao da textura e recortada junto.
- Parallax: `m` = fracao do movimento da camera que a camada acompanha; `sx = 1-m`, tela = `x - cam*(1-sx)` (formula da engine). `m = 1 - CMRADIO_X/Y` quando existe (27 stages); senao `m = (LAYER_SIZE_DATA - tela)/(mundo - tela)` limitado a [0,1] (todas as camadas = tamanho do mundo => m=1).
- Ceu = camada `LAYERTOTAL-1` com parte 2.0x1.5: esticado ao tamanho da camada (`LAYER_SIZE_DATA`), tipicamente 2.0x1.5 => preso a tela (sx=sy=1).
- Partes `SHOW=0` sao omitidas (so aparecem por trigger). `MOVEABLE` (nuvens/trem fantasma) vira `mov=` px/s e `rst=` px (a engine ignora hoje).
- Camadas < GAMEPLAYLAYER (frente do player) saem como `fglayer` (mesmo formato; a engine ignora; desenhar depois dos monstros).
- Previews (camera no player_start, retangulo branco = tela 640x480): `extracted/_gen/previews/<fase>.png`; contact sheet `_sheet.png`. Ceu so aparece na janela (e fixo).

## Triggers / spawns
- Parser unico de `TriggerN` (Event/Condition/Action). Geradores de monstro: `TGMonsterGenerater` e `TG_EACTION_MON_GENNER` (`TGInfinityMonsterGen` so liga o modo infinito e nao traz coordenadas: ignorado). Linha: `spawn <monstro> x y right|left wave=N lv=N boss=0|1 prob=P`.
- `wave` = profundidade na cadeia de `TGTriggerOnOff` (On=1) a partir dos triggers `Active=1` (0 = ja no inicio). Sugestao: onda N+1 so quando a onda N morreu (e o padrao `TGKillMaster`). `prob` = PROBABILITY (<100: chance de gerar).
- `room passage` = estagio sem nenhum gerador de monstro (so porta/objetos): 21 estagios. Estagios sem spawn: 74 -> 23 (21 sao `room passage`; os outros 2, `karuelborder_03` e `kungjivillage_00`, so tem NPC aliado/objeto).
- `eNPC`: `NPC_AGAINST`=1 e inimigo (agora exportado), `NPC_OUR`=2 aliado (ignorado). O regex de `Mesh = {` aceitava so 1 espaco (perdia monstros como os da OrdealTower e do UndergroundTunnel).
- Monstros ainda sem modelo (14): objetos de cenario cujo p3m e so esqueleto (`swamp_flies.p3m`, `*center*`, sinalizadores).

## Monstros que antes falhavam
- Varios AI_*.lua nao tinham sido extraidos (extracted/ai tinha 711 de 792 arquivos; idem script/ e Char_Script/); reextraidos. Rodar `kom_extract.py game_data/Stage/AI/ai.kom --out extracted/ai --decrypt` se faltar.
- `.frm` com nos a mais/menos que a malha (ex.: Statue 36 nos, Wait 35): nos extras ficam no FIM; `convert.build` trunca ou completa com identidade (tolerancia 4 nos).
- p3m com 2 ossos/pesos 0.5 e bytes de osso nao usados = 0 (model_paradom, model_pumpkin): `convert._valid(..., relaxed=True)`. Usa so o primeiro osso.
- hit/die/atk faltantes: busca ampliada (qualquer acao com DAMAGE/HIT, DIE/DEAD, ATTACK/SKILL/SPECIAL...).

## Dano dos monstros (revisado)
- Bug: o regex pegava a linha comentada `--DAMAGETO_PLAYER = -7.0` antes do valor real (troll 303 -> 134). Comentarios `--` agora sao removidos de Damage*.stg e dos AI.
- `atk` = `Stat[Lv].Atk * MonID.Atk * media(DAMAGETO_PLAYER dos AddDamage* do Func do ataque primario)/100` = dano **por golpe**; `hits=N` na linha `stats` = quantos AddDamage o ataque tem (troll: 3). Troll Lv14 volta a atk=303 hits=3. Valores sao calibrados para o nivel do monstro; os chefes de alto nivel (ex.: jurior 34666) exigem escalar o player junto (HP 5500 e Lv12).
- `lv=` na linha `stats` = nivel usado.

## Chefes: `bossatk <monstro> id=<ESTADO> anim=<arq GCA2> range= dmg= cooldown= proj=0|1 summon=<tipo|-> hits=N`
- Fonte: AI_*.lua. Uma linha por acao cujo `Func` chama `AddDamage*` ou `SummonMonster` (ATTACKxx, SPECIAL, JUMPATTACK...). 430 linhas em 85 estagios; a anim de cada ataque esta em `_mon/<slug>_<id>_anim.bin`.
- `range` = alcance (px engine) da checagem `Check_<Atk>` que faz `SetState(<id>)` (`CheckTargetInRange`: offset + direita); `cooldown` = `DelayFrame`/55 dessa checagem. Sem checagem propria (ex.: estados disparados por outro ataque) usa o alcance/cooldown do ataque primario.
- `dmg` = atk absoluto por golpe (formula acima); `dmg=0` com `summon` = so invoca. `proj=1` quando usa `AddDamageWithSpeed/Angle/LocateAngle/LocateDirect` (projetil/area); `summon` = nome do `MON_*` em minusculo, sem prefixo (varios separados por virgula).
- Nao exportado: posicoes dos projeteis (args de `AddDamageWithSpeed`), frames exatos do golpe (`iFrame == N` no Func), super armor, EarthQuake.

## Skills e missoes (offline)
**Skills** - `python tools/skills_export.py` -> `converted/skills/skills.txt` + `icons_<char>.tex` (atlas GCT1 fmt 0, celulas 48x48, 20 colunas). Fontes: `Stage/SkillTree.kom` (65 `InitSkillTree<char>_<job>.lua`, cifrados: extrair com `kom_extract.py --decrypt` para `extracted/skilltree/`), `Enum.stg` (SID_*/CID_*), `str_Skill@us` (nomes; `Stage/string.kom` -> `extracted/strjson/`), icones `Texture/skillicon.kom` + `skillimage.kom` (DDS 64x64 BGRA).
`skill <id> char=<cid> job=<n> name=<en> lv=<req> sp=<custo> pre=<id,..|-> slot=<combo|sp1..sp4|passiva> atk=<sp1..sp3 de converted/chars/<cid>/char.txt|-> icon=<atlas|-> u= v= w= h= base=<0|1> mana= cool= ui=<x>,<y> sid=<SID_*>`.
Regras: `pre` = ids que precisam estar aprendidos (OrCheck_PreList de 28 skills nao modelado); `base=1` = no ja aprendido (fora da grade); `lv` = CharLv; `sp` = LearnSP; `mana` (barras) e `cool` (s) = SlotSkill. `atk` so liga sp1..sp3 quando o char.txt tem esse atk (so chars/jobs ja exportados). 1583 skills, 20 chars; icone `-` = sem DDS no depot. Pontos de skill por nivel: linha `spp 1 1` = [EST] (nao ha tabela no cliente; o servidor decide).
**Missoes** - `python tools/missions_export.py` -> `converted/missions/missions.txt`. Fonte: `script/InitMission.lua` (Mission/Submission/Condition, cp949), `str_Mission@us`, `Enum.stg` (MON_*), `converted/stages/dungeons.txt`.
`mission <id> name=<en> char=<cid|-> lv=<req> goal=<kill:<monstro>:<n>|clear:<dungeon_id>:<n>> reward_exp= reward_gp= reward_item=<id|-> next=<id|-> dungeon=<id|->`. `kill`: monstro = MON_* minusculo (slime, ent, basilisk...), n = Completion.Count (missoes de item dropado: kills ~ n [EST]); `clear`: DungeonID do script (id de dungeons.txt). `lv` = LevelRange[0] ou CorrectLevel; `next` = ChainMissionID (so se exportada). Versoes (CASH) e missoes sem objetivo mapeavel sao omitidas: 4316 de 9126 (2806 kill, 1510 clear). EXP/GP do script sao 0 na maioria (servidor decide).

## Valores reais (EXP/stats do player, mapa, pets)
**1. EXP por nivel e stats base/por nivel do personagem: NAO EXISTEM no cliente.** Busca em script/*.lua|stg, Char_Script, playertemplate (ExpTable, LevelExp, NeedExp, LevelUp, CharStat, Growth, base stat): nada. O cliente so recebe nivel/exp/HP/ATK do servidor; playertemplate traz so velocidades/motions (ver "Player"). Por isso `converted/progress/exp.txt` e `stats.txt` NAO foram gerados (inventar quebraria a regra "guiado pelos dados"); manter [EST]. O que existe no cliente: EXP/GP/SP por monstro (`MonsterStat.lua`, Stat[Lv].Exp/SkExp/GP) e EXP por dungeon/dificuldade (`Dungeon_ExpGp.lua`, ja em dungeons.txt), `LIMIT_LEVEL` por dungeon (DungeonInfo.lua) e `nWeaponChangeLV = 45` (GlobalConst.stg). Crit/DEF do player tambem so no servidor (fDamagefactor=1 no template).

**2. Mapa -> dungeon (REAL):** `DungeonInfo.lua` -> `WORLDMAP_INFO = { {WORLDMAP_x, icone, passo} }` por `DUNGEON_ID` (GC_GM_QUESTn, valor em Enum.stg = gcid de dungeons.txt); ids WORLDMAP_* em etc.stg (0 serdin, 1 elia, 2 xenea, 4 silverland, 5 atum, 6 achaemedia, 7 flosland, 8 devildom, 9 canavan, 10 harrier). Icone N = botao dNN da tela do continente (ordem map_iconNN do ui_scene_worldmap.stg). Gerador: `python tools/maplinks_export.py` -> `converted/stages/maplinks.txt` (`tela botao dungeon_dir gcid`, 62 ligacoes). Diferencas contra o palpite de ui_flow.py: icone 0 de silverland/ellia/xenia/alcubra/archimedia passam a ter dungeon (todos os icones 0 antes "sem dungeon" eram reais: o dado tem entradas de 2 campos `{mapa, icone}`); xenia d00-d07 antes sem dungeon agora preenchidos; ellia d07 = mesias_final (nao new_world, que e xenia d00); alcubra d04 = thief. Restam `-`: Dimension's Door (infinity, gcid 98-101: ellia d08, xenia d08, alcubra d07, archimedia d07), sem estagios convertidos. World Harrier (map10, gcid 85-96) e Canavan "WORLDMAP_BERMESIA" (QUEST65 privada) nao tem tela no depot. Falta aplicar maplinks.txt em tools/ui_flow.py (hoje usa `_DG`/`_ALIAS` por nome).

**3. Pets (REAL):** `python tools/pets_info.py` -> `converted/pets/<id>/pet.txt` (137 arquivos). `evolve max= promo= const= to=`: `iMaxEvolutionLevel` (0/1; so 9 pets evoluem: Luna, Fairy, Seet, Pepe, Gon, Ninko, Slim, Buzzy, BlackAngel/SmallMaid via iPromotion=1), `to` = dir da forma evoluida (`<id>_1`), `fEvolutionConst` (=2 em 7 pets). `skill_lv`: NAO ha skill por nivel do pet. O unico "nivel" de skill e o item de skill comprado: `SkillGP`/`SkillCash` (ids de item; comentarios de PetSkill.lua: 100 usos com GP, 500 com Cash), `SkillAwakeningGP/Cash` (Elesis, Bakunawa) e `PetHyperSkillInfo` (PetEquipSkill.stg: Hyper -> Normal); `regen` = PetSkill[SkillGP] (MP por frame). Nivel/exp/fome do pet: servidor (o cliente so tem falas `PET_MENT_LEVELUP`).

## Formulas de stat e dano (medidas no exe; engine/stats.h)
- Heroi base: AP = 200 + 100 L, DP = 200 + 60 L, HP = 200 + 10 L; equipamento soma por cima.
- Heroi -> monstro: golpe * AP / 100 * 1,4 * (1 - Def). Monstro -> heroi: |DAMAGETO_PLAYER| * AP do monstro * 1,2 / DP.
- Substitui as estimativas `hp=5500 atk=639` das secoes acima. Continuam [EST]: curva de EXP e o pool de atributos dos itens (30 + 228 L + L^2/8).
