# Grand Chase no R36S

Motor próprio, escrito do zero, que roda as fases do GrandChase Classic **offline e para um jogador** no R36S e no Windows,
usando os arquivos da sua cópia do jogo na Steam.

> **Projeto experimental, desenvolvido com auxílio de IA** ([Claude](https://claude.com/claude-code), da Anthropic). **O jogo
> não vem junto:** arte, fases, sons e textos são lidos da sua cópia e não são distribuídos aqui. Não há versão pronta para
> baixar.

*English: a from-scratch, offline, single-player engine that runs GrandChase Classic dungeons on the R36S handheld and on
Windows, made with the help of AI. It reads the art, stages, sounds and scripts from your own Steam copy; no game data is
included. The docs are in Portuguese.*

![Combate com a Elesis](docs/img/combate_elesis.jpg)

| Combo | Especial da Mari |
|---|---|
| ![Combo](docs/img/combo.jpg) | ![Especial da Mari](docs/img/especial_mari.jpg) |
| **Roda de itens** | **Transformações** |
| ![Roda de itens](docs/img/roda_de_itens.jpg) | ![Transformações](docs/img/transformacoes.jpg) |

Todas as imagens foram tiradas do port rodando no PC, na resolução do R36S (640x480).

## O que ele tem

- **20 personagens**, com classes, golpes, especiais e transformações.
- **74 fases** jogáveis até o resultado, com chefes, portais e recompensas.
- **Sistemas do jogo:** árvore de talentos, inventário, loja, forja, missões, mascotes, montarias, cartas, runas e coleção.
- **Menu do port no Fn:** medidores de FPS e temperatura, imagem, volume, botões e fechar o jogo.
- **Botões e teclas configuráveis**, inclusive com dois botões juntos.
- **Textos em português**, os da própria versão brasileira do jogo.

| Menu do Fn | Contador de FPS |
|---|---|
| ![Menu do Fn sobre a fase](docs/img/menu_fn.jpg) | ![Contador de FPS no canto](docs/img/contador_fps.jpg) |

## Situação

| | |
|---|---|
| Fases, no PC | 74 de 74 terminadas por um jogador automático |
| Personagens e classes, no PC | 147 combinações testadas |
| Memória | Cerca de 175 MB no PC |
| R36S | Abre e é jogável. **O FPS do jogo completo ainda não foi medido** |

No R36S, só o desempenho do motor foi medido, em uma cena de teste: 77 fps com até 30 inimigos e média de 71,5 com 40.
Fases de verdade têm cenário, efeitos e interface, então espere menos que isso.

**Falta:** o continente Harrier, alguns modos e efeitos, e uma conversão que rode com um comando só. **Fora do escopo:**
partidas online, tutorial e replay. Alguns valores de dano, chance e movimento são **estimativas**, porque o número original
não está nos arquivos do jogo; estão marcados com `[EST]` no código e nas anotações.

### Onde foi desenvolvido e testado

O desenvolvimento e quase todos os testes foram no Windows. O teste em portátil foi em **um único aparelho**:

| | |
|---|---|
| Aparelho | R36XX, variação ("clone") do R36S. Placa `GameConsole R36XX`, `rockchip,rk3326-r36xx-linux` |
| Chip | Rockchip RK3326: 4 núcleos Cortex-A35, até 1296 MHz; Mali-G31, até 520 MHz |
| Memória | 1 GB, 786 MHz |
| Tela | 640x480 |
| Sistema | [ArkOS4Clone](https://github.com/lcdyk0517/arkos4clone) `20261126`, base Ubuntu 19.10 |
| Kernel | `5.10.252-arkos4clone` |
| Driver de vídeo | Mali-G31 `g29p1`, OpenGL ES 3.2 |

O atalho deste port **não muda as velocidades** do aparelho: valem as do sistema.

> **Se estiver lento:** o menu do ArkOS4Clone pode prender o chip gráfico em 200 MHz ao abrir um port. Confira
> `/sys/class/devfreq/ff400000.gpu/max_freq`; o normal no RK3326 é 520000000.

## Como instalar

Ainda **não é um projeto para só baixar e jogar**. É preciso ter o GrandChase Classic na Steam, converter os arquivos e
compilar o motor: veja **[docs/COMPILAR.md](docs/COMPILAR.md)**.

## Controles

| Botão | Função |
|---|---|
| **Direcional / analógico esquerdo** | Andar |
| **A / B** | Atacar / pular |
| **L1, R1, L2 e Y** | Habilidades especiais 1 a 4 |
| **R2** | Transformação |
| **X** | Usa o item escolhido |
| **R3** | Golpe do mascote, ou montar |
| **L3** | Passa das salas que são só de pulos |
| **Analógico direito** | Roda de itens na fase; cursor nos menus |
| **START** | Pausa |
| **SELECT** | Menu do jogo; na fase, emotes |
| **Fn** (F1 no teclado) | Menu do port |
| **SELECT + START** | Fecha o jogo na hora |

Tudo, menos a combinação de fechar, pode ser trocado em **Fn > Configurar botões**.

## Desempenho

O que foi feito pensando no R36S:

- **Animação no chip gráfico:** os ossos dos personagens são calculados pela GPU, e não pelo processador.
- **Texturas sob demanda:** cada uma só é carregada quando aparece. Acima de 96 MB, as que não são usadas há mais tempo saem
  da memória.
- **OpenGL ES 2.0**, que qualquer portátil desse tipo aceita.
- **Letras prontas no tamanho exato**, nítidas em 640x480 e sem redução a cada quadro.
- **Formatos simples:** os arquivos do jogo são convertidos antes, no PC, e o portátil só os lê.

Se precisar de mais folga, desligue **Contorno dos personagens** no menu do Fn: ele desenha cada personagem duas vezes.

## Como o repositório está organizado

| Pasta | Conteúdo |
|---|---|
| [`engine/`](engine) | O motor, em C++ com SDL2 e OpenGL ES 2.0 |
| [`tools/`](tools) | Scripts em Python que convertem os arquivos da sua cópia |
| [`docs/`](docs) | Anotações técnicas: formatos, combate, telas, sons, itens |
| [`packaging/`](packaging) | Atalho para o menu Ports |

## Uso de IA

O port foi desenvolvido com auxílio de IA: o motor, os conversores, os textos e boa parte dos testes foram feitos com o
Claude, no [Claude Code](https://claude.com/claude-code), dirigido por uma pessoa, que definiu os objetivos e testou o jogo.
Espere falhas e confira antes de reaproveitar.

## Créditos

| Projeto | Autoria | Papel aqui | Licença |
|---|---|---|---|
| GrandChase Classic | KOG | O jogo: arte, fases, sons, textos e regras. **Nada disso está aqui** | Proprietária |
| Script para `.lua` e `.stg` | Comunidade ZenHAX (tópico 16915) | Como ler os scripts e as fases | Não informada |
| [stb](https://github.com/nothings/stb) | Sean Barrett | Fontes e áudio Vorbis | MIT ou domínio público |
| [dr_libs](https://github.com/mackron/dr_libs) | David Reid | Áudio WAV e MP3 | MIT-0 ou domínio público |
| [SDL2](https://github.com/libsdl-org/SDL) | Sam Lantinga e colaboradores | Janela, som e controles | Zlib |
| [Zig](https://ziglang.org) | Zig Software Foundation | Compilador usado para Windows e R36S | MIT |

A ideia de um motor aberto que lê os arquivos de quem tem o jogo vem de projetos como [OpenMW](https://openmw.org) e
[ScummVM](https://www.scummvm.org). Obrigado também a quem mantém o
[ArkOS e o dArkOS](https://github.com/christianhaitian/dArkOS) e o
[ArkOS4Clone](https://github.com/lcdyk0517/arkos4clone), e à comunidade do R36S.

Faltou alguém? Abra uma issue que eu corrijo.

## Licença e aviso legal

O código deste repositório é [GPL-3.0](LICENSE). As bibliotecas em `engine/third_party` seguem as próprias licenças.

Projeto de fã, gratuito e sem ligação com a KOG ou a Valve. Grand Chase, seus personagens e suas imagens pertencem à KOG e
aparecem só para mostrar o port funcionando. Nenhum arquivo do jogo é distribuído aqui, e o port não se conecta aos
servidores do jogo.
