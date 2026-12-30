# IA dos monstros (AI_*.lua -> IR executavel)

Fonte: `extracted/ai/AI_*.lua` (791 scripts, decifrados) + `MonsterTemplate.stg` (monstro -> `strAIFileName`/`strInitFunc`).
Conversor: `python tools/ai_export.py [--motions]` (rodar SEM `-I`: usa numpy/Pillow do usuario via stages_export). `--motions` exporta as animacoes que faltam (~2 min, `_mon/` cresceu para ~600 MB; o R36S so precisa dos monstros da fase carregada).
Marca [EST] = inferido (nao ha como ler o motor original); o resto sai literal do lua.

## 1. Como a IA funciona (descoberto nos scripts)

Cada AI e uma maquina de estados dirigida por **frame de animacao** (55 fps logicos, `FPS=55`):

- `ActionList` = lista de estados `{ID, Motion(.frm), Func, Trigger{...}, EnableMoveCheck, MoveFailFunc, IsFallDownMotion}`.
- A cada frame de logica, a engine chama `Func(monIdx, iFrame)` do estado atual (`iFrame` = frame da animacao do estado, a partir de 0). E la que ficam: velocidades (`SetSpeedX`), super armor no frame <=1, **frame do golpe** (`if iFrame==80 then AddDamage(DT_x)`), som, e **fim do estado** (`iFrame >= GetLastFrame() -> SetState("WAIT")`). Estados de queda/morte travam no ultimo frame (`SetFrameLock(true)`).
- `Trigger` = decisoes periodicas (`AICheckFrame`, `DelayFrame`, `AIFunc`). Cada `AIFunc` e um "Check_*" que testa a condicao e, se valida, faz `SetState(...)` + `ResetDelay()`. Exemplos (Floresta):
  - `Check_Targeting`: `SetTarget(0,-400,300,400,-300)` (caixa de visao 400x300 px GC em volta; true -> `TurnToTarget`).
  - `Check_ReleaseTarget`: `CheckTargetInRange(0,-1100,900,1100,-900)==false -> ReleaseTarget`.
  - `Check_Walk`: tem alvo e fora de `(0,-1,1,1,-1)` -> `TurnToTarget; SetState("WALK")`. `Check_Stop` (no WALK): alvo dentro de `(0,-140,360,140,-400)` -> para.
  - `Check_Attack01` Orc: alvo em `(70,-80,50,80,-100)` -> `AddCountValue(1); SetState("ATTACK01")`; `Check_SpecialAttack`: alvo em `(90,-90,50,90,-100)` **e** `GetCountValue()>=4` -> contador a 0, `SPECIAL_ATTACK` (a cada 4 golpes normais).
  - `Check_HighJump`/`JumpDown`: alvo em caixa acima `(0,-300,1000,300,100)` / abaixo `(0,-300,-50,300,-1000)` e ambos no chao -> pulo com `SetSpeedX/Y` calculados do delta ate o alvo (formula no `OrcElvenForest_Jump`) e `SetNoCheckContact(n)`.
  - `Check_Idle`: sem alvo -> `IDLE` (patrulha: anda; `IdleMoveFail` inverte `SetIsRight`); `Check_Idle_Stop`: `FloatRand()<0.5` -> para.
- **Probabilidades**: `FloatRand()` (0..1) em `if FloatRand() < p` (ex.: `OnDamage`: 5% de revidar com ATTACK01 se estiver no chao e nao caindo).
- **Callbacks** (`CallBack{Land,Die,Damage}`): `Land` (tocou o chao: JUMP->JUMP_LANDING, DOWN_*->..._LANDING com `SetDownDelay(40+rand*50)`), `Die` (HP<=0: `TurnToTarget; SetState("DIE")` exceto se ja em estado de queda), `Damage` (tomou dano: `AddCountValue`, amortece speed, 5% revide, encadeia DOWN_UP01/02 em combo no ar).
- **Reacoes** (`Init<Mon>`: `RegistReaction(ATTACKTYPE_x, ATTACKDIR_y, "ESTADO")`): qual estado entrar conforme o tipo/direcao do golpe recebido (NORMAL up/middle/down -> DAMAGE_*, DOWN -> DOWN_*, HOLD/STONECURSE/ICECURSE -> estados proprios). Constantes ja resolvidas para numeros (Enum.stg: ATTACKTYPE_NORMAL=0, DOWN=1, STONECURSE=2, HOLD=5...; DIR UP/MIDDLE/DOWN/NORMAL = 0/1/2/3).
- Queda: `DOWN_UP01 -> (speedY<0) DOWN_UP02 -> Land -> DOWN_UP_LANDING -> trigger CheckStandup (HP>0 e DownDelay==0) -> STANDUP -> WAIT`; HP<=0 vira `DIE_LANDING`.
- Troll (sem WALK): WAIT + `Check_Attack01 (check 25 delay 85)`, `Attack02`, `JumpAttack` (+`Process_Jump`); ataques com AddDamage em varios frames (Attack01: DT_MONSTER_TROLL01_01 no frame 110, SetSpeedX andando para frente 104-110). Harpy voa (`SetFly`): `MOVE_UP/MOVE_DOWN` ajustam speedY, ataque `ATTACK01` a `(180,-120,-100,120,-220)` ou `(80,-80,-40,80,-100)` (mergulho abaixo dela). ThrowOrc: `ATTACK02` frame 110 `ComputeAngleToTarget` + `AddDamageWithAngle(DT_..._THROW, GetAngleToTarget())` = projetil. KnightOrc: ATTACK01/03/05 por distancia.
- 30 scripts (chefes novos, ex. Drall/Gadosen) usam outra lista `AIList{Name, States, PreDelaySec{min,max}, AIFunc, DelaySec{min,max}}` (checagem por **segundos aleatorios** em intervalo) alem do ActionList; sai como tabela no IR (`set`), ver 4.3.

### Semantica de Trigger [EST]
`AICheckFrame` = frames ate a 1a avaliacao a partir de entrar no estado; `DelayFrame` = intervalo entre avaliacoes seguintes. `ResetDelay()` zera todos os contadores dos triggers do monstro (a proxima avaliacao espera de novo `AICheckFrame`). Reentrar no MESMO estado (`SetState("WAIT")` ao fim da anim) NAO zera os contadores (senao `check=165` nunca dispararia com wait curto) [EST]. Triggers so rodam no estado em que foram declarados e so enquanto nao ha `SetNoChangeState`. `DelayFrame1/2/3/255` e `AICheckFrame1/2/3` (poucos chefes) = variantes por nº de jogadores/dificuldade [EST]; usar o valor base (`DelayFrame`) se faltar. Cooldown em segundos = `DelayFrame/55` (confere com o ritmo dos ataques; igual ao `cooldown=` do stats).

### Caixas e unidades
- `CheckTargetInRange(dx, x0, y1, x1, y0)` / `SetTarget(dx, x0, y1, x1, y0)`: retangulo relativo ao monstro; `dx` desloca para a FRENTE (espelha com `GetIsRight`), `x0..x1` e `y0..y1` (y para CIMA positivo; confere com HighJump acima e JumpDown abaixo). Alvo "dentro" = ponto do alvo (pes) na caixa [EST]. Unidade: px do GC (800x600 = 2.0x1.5 un.) -> **px engine = px GC * 0.8**; o IR mantem os numeros do lua, converta na fronteira da API (CheckTargetInRange, SetTarget, GetX/GetY/GetTargetX/Y, SetX/SetY = mundo em unidades, x320 px/un.).
- Velocidades (`SetSpeedX/Y`, `GetWalkSpeed`=`fWalkSpeed` do template, p.ex. Orc 0.0055): **unidades de mundo por frame logico** (x320 px/un. x55 fps = px/s) [EST, mesma convencao do stats_line]. Gravidade e fisica do salto vem do motor (nao ha no lua) [EST].
- Frames (`iFrame`, `DelayFrame`, `SetNoCheckContact(n)`, `SetDownDelay`): frames logicos a 55 fps; `GetLastFrame()` = n de frames do .frm - 1.
- Dano: `AddDamage(DT_x)` cria o "damage object" descrito em `Damage[DT_x]` (exportado em `converted/stages/_mon/ai/damage.txt`: START_LIFE=frames de vida da hitbox, START_SCALE_X/SCALE_Y_PER_X/START_LOCATE_X/Y = caixa (unid. mundo, relativo ao monstro, espelha), DAMAGETO_PLAYER = % do Atk (ver gameplay_dados.md), DAMAGE_XSPEED/YSPEED = knock, SPEED_X = projetil, DAMAGE_FLAG=DA_*, PARENT herda campos, ATTACK_TYPE_TO_PLAYER...). `AddDamageWithAngle/Speed/Locate/LocateAngle/Static` = mesmo DT com angulo/velocidade/posicao dados.

## 2. Arquivos gerados

```
converted/stages/_mon/ai/<AI>.ai          IR de cada script (791 arquivos, 1 por AI_*.lua)
converted/stages/_mon/ai/damage.txt       Damage[DT_x] usados pelas AIs (campos crus key=value)
converted/stages/_mon/ai/_stats.json      contagem de chamadas, erros de compilacao ({} = nenhum), DT sem tabela
converted/stages/_mon/ai/_coverage.txt    cobertura (ver 5)
converted/stages/_mon/<slug>_ai.txt       por monstro: qual AI, init, walkspeed, motion -> anim .bin
converted/stages/_mon/<slug>_m_<motion>_anim.bin   anims extras (GCA2, mesmo formato dos _anim.bin existentes)
```

### 2.1 `<slug>_ai.txt`
```
ai AI_Orc            # arquivo ai/AI_Orc.ai
init InitOrc         # chamar fn InitOrc(idx) ao criar o monstro
walkspeed 0.0055     # fWalkSpeed do template (GetWalkSpeed); GetRunSpeed [EST]=2*walk se nao houver no template
motion Orc_Attack01.frm orc6_atk_anim.bin     # '-' = animacao nao exportada (esqueleto incompativel/arquivo ausente)
```
Anims ja existentes (`_anim`=wait, `_walk_`, `_atk_`, `_hit_`, `_die_`) sao reaproveitadas; as demais sao `<slug>_m_<nome minusculo sem simbolos>_anim.bin`.

### 2.2 `<AI>.ai` - cabecalho estatico (linhas, 1o token = tipo)
```
state <ID> motion <arq.frm> func <Fn> [movecheck] [movefail <Fn>] [falldown] [chave=valor...]
trig <ID_do_estado> check=<AICheckFrame> delay=<DelayFrame> func=<AIFunc> [outras chaves]
cb Land|Die|Damage <Fn>
```
`movecheck` = `EnableMoveCheck`: se o monstro anda e bate em parede/borda (sem foothold a frente) chama `movefail` (`MoveFailFunc(idx)`). `falldown` = `IsFallDownMotion`.

### 2.3 `<AI>.ai` - codigo (IR)
Tudo depois do cabecalho e Lua compilado: uma declaracao por linha, blocos terminados em `end`, expressoes em prefixo entre parenteses.

Statements:
`fn Nome (p1 p2)` / `localfn Nome (..)` / `closure __anonN (..)` ... `end` | `local (a b) (e1 e2)` | `set (alvo1 alvo2) (e1 e2)` (alvo = `nome`, `(. obj campo)`, `([] obj expr)`) | `call <expr>` | `if e` / `elseif e` / `else` / `end` | `while e` ... `end` | `repeat` ... `until e` | `for i ini fim passo` ... `end` | `forin (k v) (expr)` ... `end` | `do` ... `end` | `return e...` | `break`.
Expressoes: numero, `"string"`, `true false nil`, `nome` (local > global), `(sym NOME)` (constante simbolica: `DT_*`, `MON_*`, `MID_*` e nomes todo-maiusculo nao resolvidos; **demais enums ja viram numero**, `TRUE`=1 `FALSE`=0), `(. obj campo)`, `([] obj chave)`, `(call f a...)`, `(: obj Metodo a...)`, `(tbl v1 (kv chave valor) ...)`, `(not e) (neg e) (len e)`, binarios `(+ a b) (- ) (* ) (/ ) (% ) (^ ) (.. ) (== ) (~= ) (< ) (> ) (<= ) (>= ) (and ) (or )`.
`and/or` com curto-circuito; `math.mod` = `(call (. math mod) a b)` (lua 5.0 = fmod), `math.abs/sin/cos/floor`, `type`, `print`, `pairs`. `==` entre bool e numero: tratar `true==1` [EST] (o lua usa `TRUE=1` e `GetIsContact()==true` misturados). O `pMonster` e sempre `MonsterManager:GetMonster(iMonsterIndex)` = o proprio monstro: implemente `(: MonsterManager GetMonster i)` retornando o objeto monstro; outros objetos (`g_MyD3D`, `g_kCamera`, `Player`...) aparecem so em chefes/eventos: stub que retorna nil/0 (ver 5).

Exemplo (trecho de `AI_Troll.ai`):
```
fn Troll_Attack01Func (iMonsterIndex iFrame)
  local (pMonster) ((: MonsterManager GetMonster iMonsterIndex))
  if (and (>= iFrame 104) (< iFrame 111))
    call (: pMonster SetSpeedX (* (: pMonster GetWalkSpeed) 1))
    if (== iFrame 110)
      call (: pMonster AddDamage (sym DT_MONSTER_TROLL01_01))
```

## 3. Loop do interpretador (a implementar no C++)
1. Spawn: carregar `<slug>_ai.txt` + `ai/<AI>.ai`; executar `init`; estado inicial = `WAIT` (1o `state`) [EST]; `iFrame=0`.
2. Todo frame logico (55/s): (a) avancar `iFrame` da animacao do estado (`motion` -> anim bin; `SetFrameLock(true)` congela no ultimo frame); (b) chamar `Func(idx,iFrame)`; (c) fisica (`SetSpeedX/Y`, gravidade, chao; `SetNoCheckContact(n)` ignora chao n frames; `SetIgnoreFHCheck`; `movecheck`->`movefail`); (d) contadores dos `trig` do estado: ao atingir, rodar `func`; (e) disparar callbacks `Land` (ao pousar), `Damage` (apos dano, depois da reacao), `Die` (HP<=0).
3. `SetState(id)`: troca estado, `iFrame=0`, `PreState=estado antigo` (`CheckPreState`). Dano recebido: consultar a tabela de `RegistReaction(tipo,dir)` (a menos de `SetSuperArmor(true)`/`SetInvincible`) para trocar de estado; `SetPushCheck` liga empurrao entre monstros.
4. `EndMonster()` remove o monstro (fim do DIE). Projetil/hitbox: `AddDamage*` -> ver Dano acima.

## 4. API do monstro usada (frequencia total nos 791 scripts)
**Nucleo (precisa implementar, ~150 metodos; cobre 100% dos 311 monstros dos estagios exportados):**
SetState 24.9k, GetLastFrame 12k, CheckState 10k, SetSpeedX 9.7k, SetSuperArmor 7.3k, ResetDelay 7.1k, SetSpeedY 5k, CheckTargetInRange 4.7k, RegistReaction 4.5k, TurnToTarget 4.4k, SetFrameLock 4k, FloatRand 3.6k, SetPushCheck 3.6k, GetIsRight 3.5k, SetNoCheckContact 3.4k, GetHP 2.8k, AddDamage 2.8k, GetWalkSpeed 2.3k, GetIsContact 2.1k, GetSpeedX 1.9k, IsTarget 1.9k, GetX/GetY/GetTargetX/Y, SetIsRight, SetInvincible, AddDamageWithLocate 1.6k, SetDownDelay/GetDownDelay, SetIgnoreFHCheck, Set/GetMapTempValue (variaveis do estagio), EndMonster, SetTarget, GetRunSpeed, Add/Set/GetCountValue, CheckPreState, SetX/SetY, IsSuperArmor, ReleaseTarget, AddDamageWithSpeed/Angle/Static/LocateAngle, SetFly, SummonMonster(+RegisterSummonMonsterType), timers (InitTimer/StartTimer/GetTimer), alvo (SetTargetNearPlayer/AllRange, ComputeAngleToTarget/GetAngleToTarget), etc. Lista completa por ordem de uso: `ai/_stats.json` (chave `pMonster:Metodo`); lista de nucleo em `tools/ai_export.py` (`CORE`).
**No-op seguro (so visual/audio/rede; ~30%):** AddParticle*/AddTraceParticle* (~24k), PlaySound 6.1k, ToggleRender, EarthQuake, CameraVib, StartText, SetMagicEffect/IsMagicEffect (buffs visuais), SkillReadyEffect, AfterImage... (`NOOP` no .py). `IsHost` deve retornar true; `GetSummonPlayerUID` etc. (rede) = 0.
Funcoes globais `?`/de evento (ex.: `EventCombatSummonMon`, `KSummonInfo`) e objetos `g_MyD3D/g_kCamera/KGC*Manager` so ocorrem em chefes de evento/raid; ignorar.

## 5. Cobertura (rodada em 311 monstros com modelo nos estagios exportados)
- 791/791 scripts compilados para IR sem erro (anonymous function -> `closure`, hoisted). 0 chamadas `pMonster:` fora das listas CORE/NOOP.
- **284/311 monstros completos** (todos os estados com anim + sem API desconhecida). Os 27 restantes: so faltam animacoes (esqueleto do `.frm` com >4 nos de diferenca da malha, ou `.frm` ausente no depot): lista em `ai/_coverage.txt` (ex.: kamiki21, blackdarkmage57, firehammerdriller247, talinpoolguardtank235...). Esses estados ficam com `motion X.frm -`: usar a anim `idle` como fallback.
- Pendente: `DT_SUPERMON_RENASIEN_ATK5_2_L` sem `Damage[]` (1 dano).
- Nao exportado: efeitos de particula (`particle_script`), sons por id (`PlaySound(n)`, ver audio.md), HP/atk (stats ja no stage.txt).

## 6. Prova de conceito: o que muda em relacao a IA generica
A engine passa a usar exatamente: alcance de ataque da caixa do `Check_Attack*` (Orc 70..150 px GC a frente, nao `reach`), frame do golpe do `Func` (Orc ATTACK01 frame 80, SPECIAL frame 110 a cada 4 golpes), intervalos `DelayFrame`, super armor so durante o ataque, pulo ate o jogador (HighJump/JumpDown), patrulha (IDLE) sem alvo, queda/levantar com `DownDelay` aleatorio 40..90 frames, 5% de revide ao ser atingido, projetil do ThrowOrc no frame 110 mirando o angulo ao alvo.
