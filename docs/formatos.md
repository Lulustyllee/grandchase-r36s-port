# Formatos (inferidos dos dados; tools/convert.py)

## .p3m "Perfact 3D Model (Ver 0.5)\0" (little endian) - CONFIRMADO
- **Layout exato (corrige as versoes anteriores, que liam 12 bytes deslocado):** 0x1B u8 npos, 0x1C u8 nang; a partir de 0x1D: npos x 24 B {float3 posicao, u8[10] filhos (nos de angulo, 255 = vazio), 2 pad}; depois nang x 28 B {float3, float escala, u8[10] filhos (nos de posicao), 2 pad}; depois u16 nverts, u16 nfaces, 260 B nome da textura, indices u16, vertices 40 B.
- Os modelos olham para **+X** (tela x = X*direcao, profundidade = Z). Olhar para a esquerda = espelho [EST].
- 0x29: 22 registros x 24 B: u8 id (0..22, sem o 7), 9 B filhos/pad 0xFF, 2 B pad, float3 (offset/attach, semantica incerta; NAO e pivo de osso).
- depois: 23 nos x 28 B: float 1.0, 10 B lista de filhos (0xFF pad), 14 B zeros. Auto-referencias aparecem (hierarquia ambigua).
- depois ~262 B de zeros, entao indices u16 (0,1,2,...; nidx=13935 = 4645 tris) e entao nverts x 40 B:
  float3 pos (espaco do modelo, pose de bind), float peso (sempre 1.0, skin rigido), u8[4] osso (id,id,255,255; id = no do frm + 22),
  float3 normal, float2 uv. Apos os vertices ha uma copia sem osso (32 B: pos, normal, uv), ignorada.
- Uno1_speical4.p3m = busto (cabeca, tronco, bracos, saia, sem pernas); 4350 verts.
## .frm "Frm Ver 1.1\0"
- u16 nframes, u16 nbones (23), depois por frame: 9 B (u8, float, float root_y que sobe de forma suave) + nbones x mat4 float (row-major, so rotacao 3x3, linha 3 = 0 0 0 1). Cauda de 28 B ignorada.
- Parser OK (tamanho bate exato). Translacao dos ossos NAO esta no frm; pivos reais desconhecidos, entao a animacao e NAO validada visualmente (anim.bin usa centroide dos vertices como pos).
## Saidas (converted/)
- model.bin: "GCM1", u32 nverts,nidx,nbones; vert 22 B: f32 pos[3], f32 uv[2], u8 bone, u8 pad; u16 idx[]; osso: i16 pai + f32 pos[3] (centroide, aproximado).
- anim.bin: "GCA1", u32 nframes,nbones; por frame/osso f32 pos[3] + quat xyzw[4] (local, de 4536.frm; nao se sabe se e idle).
- *.tex: "GCT1", u16 w,h, u32 fmt=1 (RGBA4444 LE: r<<12|g<<8|b<<4|a). char.tex 128x128, fundos 512x256 (redimensionados).
- scene.txt: camadas (so skies: Sky_Lake, sky94 de Texture/Dun_Silver_BG.kom).

## Revisao (esqueleto resolvido; validado em converted/pose_preview*.png)
- Vertices do p3m estao no espaco LOCAL do osso (nao do modelo). Byte de osso = indice do no + nrec (nrec = byte 0x1B). Indices u16 comecam em (fim da tabela de nos + 252 B) e os vertices (40 B) podem ficar em offset impar; peso sempre 1.0; normais nem sempre unitarias (nao confiar).
- Posicao do no (bind) = offset do registro (float3 em +12 do registro de 24 B) em espaco do PAI. Rotacoes identidade = pose de bind (validado no goblin).
- Hierarquia: goblin (nrec==nn=35): listas de filhos da tabela de nos; o no 1 e dummy (R1 = R0^T) => filhos do 0 viram filhos do 1. Esqueleto humano (15 nos, 14 registros, falta o id 7): arvore fixa 0(pelvis)->{1,2,3 perna D; 4,5,6 perna E; 7 torso}, 7->{8 cabeca, 9,10,11 braco D, 12,13,14 braco E}; offset do no i = registro id i-1; cabeca (no 8) sem registro (usa 0,0.11,0 - estimado).
- frm: 2 variantes. "Frm Ver 1.1\0"+u16 nf,u16 nb; ou sem magic: u8 nf, u8 nb (motion_*.kom). Por frame 9 B (u8, f32 a~0, f32 b = altura da raiz) + nb x mat4 so rotacao; cauda = nf floats (nao e fps; usar 55). Matrizes sao D3D (vetor-linha): usar a TRANSPOSTA como rotacao local.
- Pose: W[i] = W[pai] * T(off[i]) * R[i]^T ; raiz t=(0,b,0); vertice final = W[osso] * v_local. Modelos olham para -Z, Y para cima.
- GCA2: "GCA2", u32 nframes, u32 nbones, f32 fps; por frame/osso 12 floats = 3 linhas x 4 colunas row-major (r00 r01 r02 tx / r10.. ty / r20.. tz): pos' = M*[x y z 1]. Ossos exportados = so os usados por vertices (goblin 35 nos -> 31). model.bin GCM1 inalterado (u8 osso = indice compactado).
- Jogador = partes de avatar abta (Model/model_abta0.kom) no esqueleto de 15 nos: abta025 (corpo/vestido) + abta000 (cabelo vermelho, osso 8), atlas 128x256. Textura: Texture/tex_abta0.kom (sbta*.dds sao icones). Monstros: Model/model_monster.kom + Texture/tex_monster.kom + Motion/motion_monster*.kom (<nome>_wait/_walk).
- Animacoes humanas de motion_char0 sao numeradas: idle=009 e walk=053 por heuristica (amplitude de pernas, pes no chao), nao confirmadas.

## Cifra de .lua/.stg (tools/gc_decrypt.py, kom_extract.py --decrypt)
- Fonte: GrandChase_kom_lua_stg_dec.bms (zenhax t=16915, v.1.17.07; baixado via archive.org em extracted/_tools/bms/att.bms, so lido, nao executado). Reimplementado em Python e validado (texto Lua legivel, cp949).
- Aplica-se a TODO .lua/.stg dentro de KOM (V.0.3 do build jul/2022), DEPOIS do zlib. Nome = nome do arquivo no KOM, em minusculas. key0 = sum(byte*7) (int32). Por dword LE: key = (key*0x41C64E6D + 0x3039) & 0x7FFF; dword ^= key (so os 15 bits baixos mudam => "1 a cada 2 bytes"). Cauda <4 B: XOR parcial com a proxima chave.
- Resultado neste build: texto Lua puro (NAO e bytecode luac), cp949 (comentarios coreanos). Excecoes: Stage/script.kom/ItemTable.bin (binario) e Sort*.stg nao testados. Stage/map.kom/*.stg decifrados = grade binaria 3 B de cabecalho + celulas 0-3 (minimapa/mapa de quests, nao a geometria da fase).

## Fases (tools/stage_export.py -> converted/stage/)
- Onde esta: Stage/Fan_Map/fan_map.kom. dungeon_<nome>.stg = grafo de estagios (questtilemap) + por estagio "StageMap" (.lua) e triggers (TGMonsterGenerater: Type=ID de monstro, EntranceX/Y, Right; TGPlayerPosition: PlayerIndex; TGGateObjectGennerater: porta de saida; TGKillMaster: condicoes). A parte "FuctionDesc" tem coordenadas velhas: usar EntranceX/Y.
- <nome>_stage_NN.lua: BASE_DATA (WORLD_WIDTH/HEIGHT em tiles, 60x60), LAYER_DATA (LAYERn = lista de partes PARTNAME,LAYER_X/Y,SCROLL_X/Y,Z_ORDER; GAMEPLAYLAYER=5, indices altos = mais ao fundo), AddLayerParts (PARTNAME -> TEX_NAME .dds, PARTS_WIDTH/HEIGHT em unidades de mundo; 1.5 un = textura 512), FOOTHOLD_DATA = {coluna, linha, flags}: um tile (0.075 un = 16 px de editor) com superficie; flags FHP_NO_JUMP_DOWN=1 (chao, nao atravessa), 2, 4, 8, 16 (mata). Monstros: ID -> Stage/script.kom/MonsterTemplate.stg (Mesh = p3m + dds, fScale, fWidth/fHeight, AI), nomes de enum em Enum.stg. InitTriggerInfo.lua = tabela server-side de spawns (slot, tipo, nivel...) por dungeon ID.
- Fase exportada: Floresta dos Elfos (dungeon_elvenforest_1, stage0 = sala inicial; elvenforest_stage_00.lua).
- stage.txt (px de editor; y para CIMA, origem embaixo-esquerda; 960x960 = 60x60 tiles de 16 px; 1 un GC = 213.33 px): `size W H`; `monster nome bin tex anim_idle anim_walk fScale larg alt`; `layer arq.tex x y w h scroll_x scroll_y` (do fundo para a frente; x,y = canto inferior esquerdo; ceu esticado no mundo); `platform x1 y x2 y solido|atravessavel` (segmentos horizontais, y = topo do tile; solido = NO_JUMP_DOWN); `spawn nome x y left|right` (y e altura de queda: monstros sao soltos e pousam); `player_start x y`; `gate x y` (saida). Conversao para tela: px_tela = px_editor * (512/320) = 1.6 se a textura 512 for desenhada 1:1.
- Orc (ID 858, DunRefectoring.kom: model_orc + model_orc_parts, atlas 256x512 corpo em cima): orc.bin GCM1, orc_anim.bin (Orc_Wait) / orc_walk_anim.bin (Orc_Walk) GCA2, 19 ossos usados.
- Limitacoes: alinhamento fino entre fundo e footholds NAO validado (a busca de calibracao nao achou escala unica; preview.png mostra plataformas aproximadamente na faixa certa mas nao coladas as plataformas pintadas); wolf (ID 124) e aliado e foi ignorado; parallax/scroll dos layers e sempre 0 nesta fase; triggers (ondas, porta so abre ao matar todos) nao exportados alem da lista de spawns.

## Monstros: hierarquia e pecas (auditoria visual, build/mon_prev.py)
- A regra "filhos do no 0 viram filhos do no 1" (dummy do goblin, R1 = R0^T) so vale quando o clip WAIT mostra R1 == R0^T e R0 != I; senao (slime, beholder, kazeaze, plantmini, larva...) vale a lista de filhos do p3m. `stages_export._skeleton_mon` (monkeypatch de convert.skeleton) decide por monstro.
- Malhas de esqueletos diferentes: base = malha com mais vertices; malhas menores entram se seus ossos cabem no esqueleto-base. Pecas `BONEID`/`MOTION` do MonsterTemplate (arma/escudo) viram nos extras presos ao osso hospedeiro (pose rigida). Clips com ate 10 nos de diferenca (humano de 15 nos: ate 30) sao aceitos, nos extras em bind. `converted/stages/_mon/shading.txt`: tipo CARTOON_* + rampas (tools/mon_shading.py).
