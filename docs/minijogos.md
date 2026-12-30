# Minijogos (build jul/2022)

Dados: `python tools/minigame_export.py` -> `converted/minigame/` (minigame.txt, .tex, .wav, .mp3). Codigo: `engine/minigame.h`. Teste: `build/ag_mini/minigame_test.cpp`.

## Funcionam sem servidor (implementados)
| Minijogo | Regra | Arte e som nos arquivos do usuario |
|---|---|---|
| Baloes (`Balloon.lua`) | estourar baloes antes de tocarem o chao; 1 golpe = 1 ponto; no chao tira 0.4 de HP; estrela limpa a tela ou deixa lento 10 s | Texture/minigameobj.kom, minigamemap.kom, Dun_Bermesiah_BG.kom (sky10); Music/Minigame_Balloon_*.mp3 |
| Barris (`TreeDrop.lua`) | quebrar barris que caem em 15 pontos; explodem 5 s apos pousar (-0.6 HP); o vermelho pede 2 golpes; estrela como acima, lento 15 s | Texture/minigameobj.kom, minigamemap.kom; Music/Minigame_TreeBomb_*.mp3 |
| Balao d'Agua (`InitSongkranOlympic.lua`) | mirar com esquerda/direita e lancar; 5 alvos moveis, 5 pontos cada, 2 ou mais juntos valem o dobro | ui_game44, ui_game44_text; Sound/sound_minigame.kom (songkran1..6) |
| Batalha Elemental / Pedra-Papel-Tesoura (`KGCGawibawiboGame`) | vencer os chefes em sequencia; empate repete; derrota usa nova tentativa ou recomeca | rock_paper_scissors01..03; ResSet/rockpaperscissors.kom |

Batalha Elemental: no jogo o servidor decidia o resultado; aqui e sorteio local [EST]. Pontuacao dos dois primeiros: 1 por objeto, teto 1000 (executavel).

## Tem script, mas sem arte
- StoneDrop / Butterfly (`StoneDrop.lua`): as texturas `stonedrop*.dds` nao estao no indice dos arquivos. Nao sera feito.

## Nao implementados
"Texturas" = quantas das texturas citadas no layout existem nos arquivos extraidos. Coluna servidor: conclusao por leitura rapida, nao busca exaustiva.

| Minijogo | Classe | Regra | Sem servidor? | Texturas |
|---|---|---|---|---|
| Bingo com quiz | KGCBingo, KGCQuiz | responder perguntas e fechar linhas | nao: perguntas/gabarito nao achados no cliente | 5/5 texturas |
| Esfinge OX | KGCSphinxDlg, KGCSphinxQuiz | certo ou errado, segue enquanto acertar | nao: perguntas/gabarito nao achados no cliente | 6/6 texturas |
| Tabuleiro de dados | halloween_board | rolar dado e andar casas com premio | nao: casas e premios nao achados no cliente | 6/6 texturas |
| Caixas-surpresa | KGCPuzzleBox | juntar pecas e abrir caixa | nao: pecas/premios sao itens de evento | 4/4 texturas |
| Loteria | KGCLottery | escolher e revelar premio | nao: lista de premios nao achada | 6/6 texturas |
| Tornado do Rickoon | KGCRickoonTornado | giro que para num premio | nao: lista de premios nao achada | 16/16 texturas |
| Plantar arvore | KGCPlantTree | regar e subir nivel por premio | nao: progresso/premios nao achados | 13/13 texturas |
| Songkran (nao olimpico) | KGCSongkranDlg | variante do balao d'agua | coberto pela versao olimpica, que traz os dados no script | 10/10 texturas |
| Roleta de cartas | KGCMonsterCardRoulette | mistura cartas de monstro e sorteia | nao implementado; pertence ao sistema de cartas | nao conferida |

Lista de eventos (`EventMinigameInfo.stg`): cita quiz, dados, esfinge, caixas, meias, arvore, tornado e outros; os blocos lidos estao comentados no script.

## Estimados [EST]
Linhas `K est ...` do minigame.txt (editar em tools/minigame_export.py): HP maximo, corrida/pulo/gravidade e alcance do golpe do heroi nos dois jogos de acao, 10 bombas, 5 chefes, 3 desafios, 3 novas tentativas, ritmo inicial do giro e todo premio em GP.
