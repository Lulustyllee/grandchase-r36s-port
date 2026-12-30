# Audio

Pipeline: `python -I tools/sound_export.py` (le game_data/Sound/*.kom, Music/*.mp3, scripts extraidos) -> `converted/sound/{sfx,bgm}/` + `sound.txt`.
Engine: `engine/audio.h` (SDL2, 12 vozes, BGM em streaming com loop; so fontes em `engine/third_party/`: dr_mp3, dr_wav, stb_vorbis).
Em UM .cpp: `#include "audio.h"`; `audioInit(); audioLoad("converted/sound");` no boot; `audioShutdown();` no fim.
Teste: `engine/audio_test.cpp` (host e aarch64 compilam; host roda com SDL_AUDIODRIVER=dummy).

## Onde chamar
| Momento | Chamada |
|---|---|
| Titulo / menu / mundo / praca | `playBgm("title")`, `"menu"`, `"world"`, `"square"` |
| Entrar na fase | `playBgm("dungeon_<id>")` (nomes em sound.txt, minusculo) |
| Entrar na sala do chefe | `playBgm("dungeon_<id>_boss")` + `playSfx("boss_alarm")` |
| Vitoria / derrota | `playSfx("stage_clear")` + `playBgm("win")` / `playSfx("game_over")` + `playBgm("lose")` |
| Sair para tela sem musica | `playBgm("")` |
| Cursor move / confirma / volta | `ui_move` / `ui_ok` / `ui_back` |
| Ataque combo 1..5 (frame de inicio do golpe) | `elesis_atk1`..`elesis_atk5` |
| Pulo / dash / ataque em pulo/dash | `elesis_jump`, `elesis_dash`, `elesis_jumpatk`, `elesis_dashatk` |
| Skills | `elesis_special1..3` |
| Jogador leva dano / morre / vence | `elesis_hit`(`2`), `elesis_die`, `elesis_win` |
| Golpe acerta monstro | `hit_slash`/`hit_strike`/`hit_strong` (conforme dano) + `mon_<tipo>_hit` (fallback `mon_generic_hit`) |
| Monstro ataca / morre | `mon_<tipo>_atk` / `mon_<tipo>_die` (fallback `mon_die`) |
| Portao abre | `gate_open` |
| Item pego / usado, level up | `item_take`, `item_use`, `levelup` |

`playBgm` com a mesma faixa nao reinicia. Evento inexistente e ignorado (sem erro). Fonte dos IDs: `sound.stg` + `Char_Script/Elesis1Script.stg`.

## Lacunas
- `mon_orc_atk`: wav `mon_BloodyWindOrc_Fighter_Swing.wav` nao esta nos KOMs; mapear outro som por tipo conforme monstros forem portados.
- Sons so de monstros alem do orc: adicionar IDs em `SFX_IDS` de `tools/sound_export.py`.
- MP3 com taxa != 44100 toca com pitch alterado (nao verificado se existe).
