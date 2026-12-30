# Efeitos visuais / particulas (tools/particles_export.py -> converted/fx/)

`python tools/particles_export.py` (sem `-I`: precisa do Pillow do usuario). Le so dados do usuario; nada do exe/DLL.

## Origem (formato do depot)
- `game_data/Stage/particle_script.kom` (214 arquivos) = definicoes em TEXTO (cp949), `.KTP` ("particlesystem "KTDGParticleScript" 2.00") + `GCNewMapParticleScript.stg` (mesmo formato, cifrado como outros .stg; kom_extract --decrypt) + `particles.lua` (lista `ParticleFiles`). Extraido para `extracted/particle_script/`. 24342 nomes / 24430 emissores.
- Um `eventsequence "Nome" { ... }` = UM emissor. Varios emissores com o mesmo nome = tocam juntos (88 casos). Scripts de golpe chamam pelo nome.
- Campos: `sourceblendmode/destblendmode` (D3DBLEND_*), `numparticles` (maximo vivo), `emitrate` (particulas/s), `lifetime` (s), `killtime` (s ate o emissor parar; 0 = ate ser removido), `killnum` (total emitido antes de parar; 0 = ilimitado) [killtime/killnum: interpretacao], `gravity XYZ`, `emitradius XYZ` (offset aleatorio de nascimento), `layer` (ordem de desenho), `texture "x.dds"`.
- Linhas animadas: `at T prop = V` (valor em T) e `fade so from T0 to T1 prop = V` (interpola do valor atual ate V entre T0 e T1; T em segundos de vida da particula). Props: `size XY(w,h)`, `color rgba(r,g,b,a)` 0..1, `rotate XYZ(..,..,graus z)`, `velocity XYZ`. Valores podem ser `random(a,b)` (sorteado por particula).
- Texturas: `.dds` em `Texture/particle/particle*.kom`, `spark0.kom`, `special*.kom`, `Texture/*.kom`, `ResSet/*.kom`. Nao ha sprite-sheet/animacao de quadros nos KTP (frames=1x1 fps=0 sempre).
- Unidades [inferencia]: posicao/velocidade/gravidade em unidades de mundo (x320 = px da engine; y para CIMA; gravity y>0 sobe). `size` = multiplicador do tamanho do dds original (largura px = size.x * largura_dds * 320; altura = size.y * altura_dds * 320). Blend: dest `INVSRCALPHA`/`INVSRCCOLOR` = alpha; `DESTALPHA`/`ONE`/outros = aditivo (D3D sem alpha no backbuffer: DESTALPHA=1).

## fx.txt (uma linha por emissor, ordenado por nome; so os usados em bindings)
`fx <nome> tex=<arq.tex> blend=add|alpha life= count= rate= dur= burst= vx= vy= spread= spready= [vx1= vy1= spread1= spready1=] gx= gy= ex= ey= erx= ery= scale0= scale1= [asp=] alpha0= alpha1= rgb0=RRGGBB rgb1= rot= rotr= rot1= [skeys= akeys= ckeys=] layer= frames=1x1 fps=0`
- vx,vy = velocidade inicial (px/s, media de random); spread/spready = meia-faixa do random. `*1` = velocidade ao fim da vida (interpolar). g = gravidade px/s2. ex,ey = centro do nascimento; erx,ery = meia-faixa. scale = largura px (altura = scale*asp, asp padrao 1). alpha/rgb 0 -> 1 interpolados na vida. rot = graus inicial (+-rotr), rot1 = graus final. dur/burst: parar apos dur s (0 = sem limite) ou apos burst particulas (0 = sem limite). Emissao: rate/s, ate count vivas.
- `skeys/akeys/ckeys` = pontos `t_norm:valor` (t em 0..1 da vida; scale px, alpha, rgb) quando ha mais de 2 etapas; se existirem substituem scale0/1, alpha0/1, rgb0/1.
- `# [EST] sintetico`: `hit_spark` (impacto generico) nao existe nos KTP (faiscas de golpe sao do exe); montado com spark00.dds.
- `.tex` = GCT1 RGBA4444, lado max 256 (escala depende do dds ORIGINAL, ja embutida em scale).

## bindings.txt
- `bind char <id> <atk> <frame> <fx> x= y= [nodir=1]`: id = GC_CHAR_*, atk = nome de chars.txt (atk1..5, dashatk, airatk, flyatk, sp1..3), frame = `iFrame` do `Player_Action[MID_x]` do script da 1a classe (`<Nome>1Script.stg`, `<Nome>Script.stg|lua`). x,y em px da engine (y cima) para o personagem virado a direita. Sem `nodir`: `AddParticle*` (direcional, engine espelha x e o sprite quando vira a esquerda); `nodir=1` (`AddParticleNoDirection*`): so o ramo "direita" do script foi exportado; ao virar a esquerda negar x e usar a sequencia `<nome>_R` se existir (e o que os scripts fazem no ramo else).
- Assinaturas dos scripts (ActionScript.stg): `AddParticle(nome,qtd,x)`, `AddParticlePos(nome,qtd,x,y)`, `AddParticleNoDirectionPos(nome,qtd,x,y[,z])`, `...PosWithTrace(nome,qtd,fXDir,x,y,tempo)` (Pos direcional) / `NoDirectionPosWithTrace(nome,qtd,x,y,tempo)`; `qtd` != 0 = quantidade imediata (ignorada aqui). Monstro: `AddParticle(nome,x,y)`.
- Ignorados: blocos condicionados a buff/skill/modo/equipamento (`IsMagicEffect`, `Skill`, `Mode`, `CheckSetEquipItem`...), e o ramo esquerdo de `GetIsRight`. Golpes basicos (atk1..5) quase nunca tem particula: o brilho do corte e `m_bDrawSlashRight` (trilha desenhada pela engine).
- `bind hit hit_spark` (sintetico), `bind gate Bossgate_01..04` (`bossgate*.dds`), `bind levelup Lv_Up_01..10` (varios emissores, tocar todos juntos).
- `bind mon <MON_NOME> <atk_id> <fx> frame= x= y= [nodir=1] id=<ID template> ai=<AI>`: so monstros com barra de chefe (`script/BossHPImageInfo.lua`), de `ai/AI_<ai>.lua`, funcoes `<ai>_<atk_id>Func(iMonsterIndex,iFrame)`; frame = `iFrame` do ramo.

## Lacunas
- Escala de `size`, killtime/killnum e blend aditivo sao inferidos (nao validados visualmente em jogo). Texturas ausentes no build: astarot_commbo_01, astarot_silhouette01, nephilim_jump_down_atk6, wb_string_01 (6 emissores omitidos).
- Particulas "WithTrace" (seguem o personagem) e `AddTraceParticle` de monstros nao ligadas (so posicao inicial). Efeitos de buff/skill-tree e de itens (ParticleEff.stg/EnchantEffect.stg) nao exportados.

## Atualização 24/12/2026: chaves e efeitos presos a monstros
- `vkeys=t:vx:vy:hx:hy` e `rkeys=t:rx:ry:rz:hx:hy:hz` (h* = metade da faixa aleatória). Comando `at` no original é degrau, não rampa.
- `rot` é ângulo, não velocidade de giro; com o dono virado, a imagem inteira é espelhada.
- `fx/monfx.txt` (tools/monfx_export.py fx) e `stages/_mon/bones.txt` (… bones): efeitos e ossos dos scripts de monstro; engine/monfx.h os prende ao dono.
- `tools/fx_redo.py` regenera as linhas existentes. Teste: `GCTEST_STATES=<s>` força todos os golpes da sala; `build/mfs.sh` varre as 206 salas.
- Emissão (conferida no original): nascem `emitrate` partículas por segundo, com no máximo `numparticles` vivas; `killnum` limita o total e `killtime` a duração. Efeito preso a dono segue essa regra (antes soltava todas de uma vez: disco vermelho no meteoro).
