# Combate dos personagens (tools/combat_export.py)

`python tools/combat_export.py [--dir 0 --dir 4_3 --dir form_wolf]` (sem args = todos os 73 diretorios de converted/chars, incl. `form_*`; usar `python`, nao `-I`). Rodar DEPOIS de chars_export / forms_export / skillatk_export. Idempotente: remove o proprio bloco (marcador `# --- combat ...` e linhas que comecam por hit/combo/invul/armor/move/freeze/mpgain/mpcost/phys/react) e regrava ao fim do char.txt. `skillatk_export` preserva essas linhas; `chars_export`/`forms_export` regeneram o arquivo (rodar combat de novo). Linhas desconhecidas sao ignoradas pela engine atual.

Fontes (so dados do usuario): `Char_Script/<Nome>*Script.stg` (Player_Action[MID_x] por frame), `*DamagesTemplate.lua` e tabelas `Damage[DT_x]`, `CommonAction.stg`, `MotionEnum.stg`, `playertemplate*.lua`, `script/GlobalConst.stg`, `converted/skills/skills.txt`, .frm dos KOM (so posicao dos nos).

## Unidades
Tudo em px da engine: 1 un de mundo GC = 320 px; velocidade u/tick x 320 x 55 = px/s (17600); aceleracao u/tick^2 x 320 x 55^2 = px/s^2; frames = indice da anim a 55 fps. Eixos: x positivo = a frente (espelhar pelo lado para o qual o personagem olha), y positivo = para cima, origem = pes. Obs: a linha `stats` antiga usa 22000 (valor legado da engine: walk 154); o `phys` abaixo usa 17600 (walk 123, igual ao stage.txt).

## Linhas
- `hit <atk> <f0> <f1> <x> <y> <w> <h> <dmg> <knockx> <knocky> <react> <hitstop> n= box= type= dir= par= dt= [vx= vy= rehit= shake= range=total mpdmg= info=]`
  - f0 = frame do `StartAttack*/AddDamage*`; f1 = `EndAttack` (golpes corpo a corpo; sem EndAttack: ate o proximo hit ou fim da anim [EST]) ou f0+START_LIFE-1 (objeto de dano). Varios hits no mesmo ramo `iFrame == a or iFrame == b` geram uma linha por frame. Todos os hits do script entram (o `hits=` do `atk` trunca em 5). Nome do atk: `atk1..5 dashatk airatk flyatk sp1..3` ou, para golpes de skill, `sk<id>_<slot>[.<seq>]` (id de skills.txt, igual ao `skillatk`).
  - dmg = % do atk, igual ao `atk` (PhysicAtkMonster / DAMAGETO_MONSTER; variante `_MON` e ultimo ramo sem skill).
  - knockx/knocky em px/s (knockx >= 0 = para a frente, knocky > 0 = para cima), de `SetAttackProperty(tipo,dir,x,y)` ou `PUSH_X/Y_TO_MONSTER` (ou `DAMAGE_X/YSPEED`). Valores crus em u/tick no comentario.
  - react: `light` (PAR_SMALL_DAMAGE), `heavy` (PAR_BIG_DAMAGE / MID_COMMON_BIGDAMAGE), `down` (ATTACKTYPE_DOWN, PAR_DOWN/FRONTDOWN*, DAMAGE_MOTION *DOWN_AND_STANDUP), `launch` (dir UP, push y >= 0.015, DAMAGED_BY_FLYATK). Regra de classificacao [EST]; PAR_/type/dir/DAMAGE_MOTION originais ficam em `par= type= dir=`.
  - box=dt: caixa REAL da tabela Damage: x=START_LOCATE_X, y=START_LOCATE_Y, w=START_SCALE_X, h=START_SCALE_X*SCALE_Y_PER_X (x u*320). Ancora (canto inferior-esquerdo, origem nos pes) e [EST] mas e consistente com os alcances da Elesis. `vx/vy` = SPEED_X/Y do projetil, `rehit` = HIT_PER_FRAME, `shake` = EARTH_QUAKE, `info=a,b,c` = args crus de `SetAttackInfo` (semantica desconhecida).
  - box=sweep (golpes `StartAttackPlayerDamageIndex`, 508 hits): o script nao tem caixa (o teste real e arma x monstro no C++). [EST] x=0, w = max(x das maos nos frames ativos)*160 + 0,5*comprimento da arma*160 (limitado a 60..500), y/h = faixa vertical das maos +-0,25 arma. Maos = nos 11/14 do esqueleto de 15 ossos nas rotacoes do .frm; 160 px por un de modelo = [EST] (modelo 0,5x do mundo; arma 0,7 un = 112 px bate com o alcance 95..115 ja usado para a Elesis).
  - hitstop = `SLOW_COUNT` da tabela (frames) quando existe; senao 0 = nao esta nos arquivos.
- `combo <atk> next_from_frame N next=<atk> buffer= input=atk`: em frame >= N, se `Next_Attack_Count == 255` (tecla de ataque pressionada durante o golpe) troca para `next`. `buffer` = `iNextAttackCount` do template (folga de input; 0 em quase todos, 20 em Lire/Arme/Lime).
- `invul <atk> f0 f1 [after=ticks]`: `SetSuper(>=100)` (255 = ate o proximo SetSuper) em f0, fim em f1, `after` = ticks de invulnerabilidade apos o fim. `SetSuper(n<100)` = n ticks. Sem SetSuper de fim = ate o fim da anim [EST].
- `armor <atk> f0 f1 kind=hyper|super`: `SetHyperArmor/SetSuperArmor(true)` ate o `(false)`.
- `move <atk> <frame> x|y <px/s> [add]`: `Player.x_Speed/y_Speed = v` (ou `+=`/`-=` com `add`) no frame; sinal como no script (nao convertido por lado).
- `freeze <atk> <frame> args=`: `StartSpecial(r,g,b)`: cor da ativacao do especial. O cenario e tingido por c/255*205+50 durante 57 ticks (comeca apos 7) e volta +5 por tick; a camera vai a 2x por 10 ticks e segura enquanto o golpe esta ativo (engine: specTick/bgTint).
- `mpgain <barras>`: fAttackMPRecovery (0,011458, GlobalConst) x fManaRecoveryRatioByAttackMon (0,45, template) = 0,005156 por golpe [EST: a composicao e a unidade "barra" sao inferidas]. Regen automatica = so a razao (`fManaAutoRecoveryRatio`).
- `mpcost <atk> <barras> cooldown=<s>`: Mana e CoolTime de SlotSkill (skills.txt) das skills; `sp1..3` base usam a skill de skills.txt com `atk=spN` (senao o N do especial [EST]).
- `phys walk run jumpy jumpx runjumpy runjumpx dashjumpy dashjumpx dbljumpy dbljumpx gravity`: velocidades do template em px/s; `gravity` = Fall_Speed 0.0015 de CommonAction.stg convertido (1452 px/s^2) [EST: valor padrao inferido; nao ha constante de gravidade explicita].
- `react stagger frames= buffer= damagefactor= regen_hp=`: dwStopOnDamage (rigidez ao apanhar, semantica [EST]), iNextAttackCount, fDamagefactor, fIncHP do template.
- `react <nome> motion= id= frames= [invul=f0-f1+Nticks checkdie_frame=]`: reacoes comuns do jogador (CommonAction.stg + duracao do .frm): `damage_light` (id 9, 30 f), `damage_heavy` (10, 35 f), `down` (11: invulneravel f9-43, depois 25 ticks; CheckDie f24), `frontdown` (43: invul f0-65 + 35 ticks, CheckDie f22), `frontfall`, `down_in_sky`/`launched` (caem no chao e vao para `down`), `drop` (invul f0-37). Os motions 9/10 nao tem script: nao ha invulnerabilidade durante o hitstun; duracao = tamanho da anim.

## Cobertura (todos os 73 diretorios: 20 personagens x classes + 5 formas)
3268 hits (2760 com caixa real da tabela Damage, 508 por varredura [EST]), 196 combos, 750 invul, 27 armor, 225 move, 359 freeze, 897 mpcost. Todos os `hits=` dos `atk` existentes aparecem, exceto 5 casos de borda (1_1 airatk, 5_1 sp3, 6_3/7_3/8_2 sp3) em que o parser do chars_export ve frames a mais/menos (ramos com condicao composta); o combat_export traz o conjunto completo.

## NAO esta nos arquivos (precisa de decisao/estimativa da engine)
- Hitbox de golpes de espada/corpo a corpo (so a tabela Damage dos objetos/projeteis tem caixa); hitstop do atacante (so `SLOW_COUNT` quando ha tabela); semantica exata de dwStopOnDamage e de `SetAttackInfo`.
- Cancelamento por dash/pulo, janela de entrada exata do combo e duracao de `Next_Attack_Count`: tudo no executavel (nenhum script de ataque tem condicao de dash/pulo); so a regra `Next_Attack_Count == 255` + frame de troca existe.
- HP/ATK/DEF base, taxa base de regen de MP e valor em barras do ganho por golpe (so as razoes), velocidade de knockback sofrido pelo jogador (vem das tabelas Damage dos monstros, lado monstros), duracao do hitstun alem do tamanho da anim, gravidade explicita.
- `.frm` nao carrega dados de hit/flags: flags dos frames = 0, cauda = 0; o float `a` por frame parece deslocamento visual da raiz (nao usado como lunge).
- Golpes sem `.frm`/script ja listados em docs/chars.md (variantes FURY/transformacao) continuam sem dados.
