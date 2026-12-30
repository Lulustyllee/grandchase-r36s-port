# Gameplay da Elesis (classe 1) - origem dos valores

Fonte: extracted/Char_Script (Elesis1Script.stg, ElesisStateFunc.lua, ElesisDamagesTemplate.lua, CommonAction.stg, UtilityFuncs.stg, MotionEnum.stg), extracted/script (Enum.stg, SkillResource.lua, GlobalConst.stg, MonsterTemplate.stg). Tabela completa: converted/player_params.txt. Comentarios coreanos em cp949.

## O que NAO existe nos scripts (limite)
Velocidade de andar/correr, impulso e gravidade do pulo, duplo pulo, HP/MP base, hitbox e duracao de hitstun estao no C++ ou em playertemplate.kom (ilegivel/zerado no depot). Estimativas marcadas [EST]:
walk 0.005 u/tick, run 0.010 u/tick (MonsterTemplate.stg fWalkSpeed/fRunSpeed dos monstros do mesmo jogo), pulo y 0.030 (ref. Elesis4Script.stg:388 y_Speed=0.0325), gravidade 0.0015 (CommonAction.stg:149 Fall_Speed). Conversao: px/s = u*55*400 (walk ~110 px/s, run ~220 px/s); com 213,33 px/u multiplicar por 0,533. Nao ha duplo pulo.

## Confirmados
- Combo: 5 golpes, motions 4..8. Encadeia com Z (Fresh_Punch -> Next_Attack_Count=255) e so avanca quando frame >= 18/10/19/20 (golpes 1-4). Hit frames: 8; 5; 11; 14+18; 17. Dano (% do atk): 9.45, 9.45, 9.45, 4.725x2, 9.45. Golpe 5 e ATTACKTYPE_DOWN (derruba, knock x 0.022).
- Corrida: toque duplo na seta -> MID_ELESIS_DASH(12); Z na corrida -> DASHATK(13), hits 8 e 11 (o 2o derruba), 4.09 cada.
- Ar: JUMPATK(14), hit no frame 3, 7.0 (4.55 com skill). Up durante combo -> FLYATK(80), hits 9 e 33, 12.32 e 12.98 (lanca para cima e derruba).
- Reacao: 9 SMALLDAMAGE, 10 BIGDAMAGE, 11 DOWN_AND_STANDUP (invencivel do frame 9 ate 43, depois 25 ticks; CheckDie no frame 24), 18 DOWN_IN_SKY, 43 FRONTDOWN_AND_STANDUP, 64 DAMAGED_BY_FLYATK. Reacoes PAR_* em Enum.stg:4813.
- Especiais: SPECIAL1 Mega Slash (5 hits, 19.734 cada), SPECIAL2 Sword Fire (40.922), SPECIAL3 Critical X (42.02). MP recuperado por golpe 0.011458 (GlobalConst.stg).
- Controles: nomes logicos Fresh_Punch (ataque), Fresh_Up/Down/Left/Right, Fresh_*_Dash (toque duplo), Fresh_Double_X/C, Fresh_Skill_Key, Select_Item. Mapeamento de teclas (Z, X, C) e padrao do GC, nao confirmado em script.

## Motions necessarios (IDs, para motion_char0.kom)
0 WAIT, 1 WALK, 76 RUN, 2 JUMPREADY, 3 JUMP, 4-8 ATK1_1..5, 12 DASH, 13 DASHATK, 14 JUMPATK, 15-17 SPECIAL1-3, 80 FLYATK, 74 STANDUP_AND_ATK, 9 SMALLDAMAGE, 10 BIGDAMAGE, 11 DOWN_AND_STANDUP, 18 DOWN_IN_SKY, 22 DROP, 43 FRONTDOWN_AND_STANDUP, 64 DAMAGED_BY_FLYATK, 23 START, 19 WINPOS, 77 SELECT, 21 ARENA.
