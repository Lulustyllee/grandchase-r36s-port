# Historia / dialogos das dungeons

Gerado por `python tools/story_export.py` (precisa de Pillow; nao usar `-I`). Saida: `converted/story/<mapa>.txt` (207 arquivos, um por script de fase de `extracted/fan_map`) e `converted/story/portraits/p<id>.tex` (110 retratos, GCT1 RGBA4444, via `convert.write_tex`).

## Fontes (todas dos arquivos do jogo)
- `script/QuestDialogue.stg` (tabela `dialogue = { {name=..., {LADO, FALANTE, STRID, "tag", ms}, ...} }`) e `script/etc.stg` (dialogos antigos): falas por nome. [EST]
- `fan_map/*.stg`: dentro de `quest.stageN.CategoryX.TriggerY.Action`, funcao `TGDialogue` (campos `Dialogue="nome"`, `OnOff`, `SHOW_CHAR`) dispara a cena. [EST]
- `strjson/.str@us.json`: texto ingles por StringID (`transResult`); o mesmo ID de FALANTE da o nome ("Elesis"). [EST]
- `script/DramaPhotoInfo.lua`: `DRAMA_SPEAKER`(StringID) -> `TEX_NAME`+retangulo (TU1,TV1,TU2,TV2) em coordenadas de textura 512x512; texturas em `ui_tex/ui_dramacardNN.dds` / `ui_gameN@us.dds`. [EST]

## Formato do .txt
```
scene <gatilho> <stage>  # dialogue=<nome> cond=<funcoes de condicao do trigger>
  say <nome>:<retrato> <L|R> <texto>   # retrato = p<StringID> (portraits/p<id>.tex) ou '-' ; nome 'player' = personagem do jogador (speaker -1)
  camera <tag>                         # tag da 4a coluna: CameraMonsterN / CameraInit / QuestDramaX_Y (acao/camera/efeito do script da fase) 
  wait <ms>                            # 5a coluna (tempo do trecho)
end
```
Texto: `\n` literal = quebra de linha. `L`/`R` = lado do retrato (LEFT=0 herois, RIGHT=1 npc/chefe).
Gatilhos: `stage_start N` (trigger sem condicao ou so TGTimer), `boss N` (condicao TGKillMaster de um monstro com Boss=1 do stage), `clear N` (acoes do mesmo trigger incluem TGWin/NextStage/TGClearOfStage), `trigger N` (qualquer outra condicao; ver `cond=`). A classificacao e heuristica [EST]: o trigger real e `cond=`/stage; a engine deve ao final executar a cena quando o trigger do stage disparar (TGDialogue como acao).

## Cobertura
- 207 scripts de fase com dialogo, 803 cenas (654 start, 28 boss, 25 clear, 96 trigger), 6438 falas, 0 dialogos sem texto. Todos os 110 retratos usados exportados.
- Nao coberto: significado exato das tags `QuestDramaX_Y` (acoes de cena definidas em Lua de fase/etc.stg [nao investigado]); `SHOW_CHAR` (so lido, nao usado); cenas duplicadas de Hell/variantes aparecem em arquivos proprios; idiomas alem de en (pt-BR nao existe em strjson, so us).
