# Grand Chase no R36S

Motor próprio, escrito do zero, que roda as fases do GrandChase Classic **offline e para um jogador** no R36S e no Windows,
usando os arquivos da sua cópia do jogo na Steam.

> **Projeto experimental, desenvolvido com auxílio de IA** ([Claude](https://claude.com/claude-code), da Anthropic). **O jogo
> não vem junto:** arte, fases, sons e textos são tirados da sua cópia da Steam, por um programa que prepara tudo no seu PC.

*English: a from-scratch, offline, single-player engine that runs GrandChase Classic dungeons on the R36S handheld and on
Windows, made with the help of AI. It reads the art, stages, sounds and scripts from your own Steam copy; no game data is
included: a Windows app converts your own files. The docs are in Portuguese.*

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
- **Menu do port no Fn:** medidores de FPS e temperatura, imagem, resolução, volume, botões e fechar o jogo.
- **Telas de outros tamanhos:** a imagem se ajusta sozinha, da 480x320 às maiores que 640x480.
- **Botões e teclas configuráveis**, inclusive com dois botões juntos.
- **Textos em português**, os da própria versão brasileira do jogo. Algumas imagens continuam em coreano, como o logotipo e o
  nome da fase no resultado.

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

**Falta:** o continente Harrier e alguns modos e efeitos. **Fora do escopo:** partidas online, tutorial e replay. Alguns valores de dano, chance e movimento são **estimativas**, porque o número original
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

O atalho só muda uma coisa: devolve o chip gráfico do RK3326 ao limite máximo (520 MHz). O menu do ArkOS4Clone pode deixá-lo
preso em 200 MHz ao abrir um port, e tudo fica lento.

## Como instalar

O **Preparador** faz tudo no Windows: confere a sua cópia do jogo, converte os arquivos e entrega o `GrandChase.sh` e a pasta
`gcgame` prontos para o cartão. Não precisa instalar mais nada nem usar linha de comando.

**Você precisa de:** Windows 10 ou 11 de 64 bits, uma conta na Steam, 6 GB para o download, mais 14 GB livres durante o
preparo e um cartão com 7 GB livres.

### 1. Baixe a versão certa pela Steam

O port usa a versão de **19/07/2022**. O botão Instalar da Steam baixa a atual, que não serve.

1. Adicione o [GrandChase](https://store.steampowered.com/app/985810/) à sua biblioteca. É gratuito, e não precisa instalar.
2. Aperte **Windows + R**, digite `steam://open/console` e confirme. A Steam abre a aba **Console**.
3. Cole este comando e aperte Enter:

   ```
   download_depot 985810 985811 8222192023058938550
   ```

4. Espere a mensagem **Depot download complete**. A Steam não mostra o progresso.

Os arquivos costumam ficar em `C:\Program Files (x86)\Steam\steamapps\content\app_985810\depot_985811`.

### 2. Rode o Preparador

1. Baixe o **Preparador-Grand-Chase-R36S.exe** em [Releases](https://github.com/Lulustyllee/grandchase-r36s-port/releases/latest)
   e abra. Se o Windows mostrar um aviso azul, clique em **Mais informações > Executar assim mesmo**: o programa não tem
   assinatura digital.
2. Escolha a pasta `depot_985811`. Ele confere se é a versão certa e se o download terminou.
3. Escolha uma pasta de destino no PC e clique em **Preparar o jogo**. No PC de teste levou 1 hora com 2 núcleos; o
   normal é ele usar metade dos núcleos do seu. Dá para parar no meio: com a mesma pasta de destino, ele continua.

![Tela do Preparador](docs/img/preparador.png)

### 3. Copie para o cartão

1. Copie `GrandChase.sh` e a pasta `gcgame` para `roms/ports`. No muOS, o `.sh` vai em `ROMS/Ports` e a pasta em `ports`.
   São quase 40 mil arquivos pequenos, então a cópia demora.
2. Ejete o cartão pelo Windows antes de tirar.
3. No console, atualize a lista de jogos ou reinicie, e abra em **Ports**. O aparelho precisa ter o PortMaster.

### Atualizar

Já tem o jogo no cartão? Não precisa preparar tudo de novo. Baixe o **GrandChase-atualizacao.zip** em
[Releases](https://github.com/Lulustyllee/grandchase-r36s-port/releases/latest), extraia na pasta `ports` e aceite substituir os
arquivos. Não apague a pasta `gcgame`: o seu progresso fica em `gcgame/save.txt`.

> **Não compartilhe o resultado.** A pasta `gcgame` tem arquivos do jogo, que são da KOG.

### O que muda em relação às fotos

Algumas imagens de menu foram recortadas de uma gravação do jogo atual e não existem na versão de 2022. No lugar delas, o
Preparador usa botões com texto e retratos simples:

![Menu, loja, talentos e fase no jogo gerado pelo Preparador](docs/img/menus_preparador.jpg)

As fases e os combates não mudam.

Prefere fazer à mão, ou quer jogar no Windows? Veja **[docs/COMPILAR.md](docs/COMPILAR.md)**.

### Se não abrir no console

Copie `log.txt` e `log_anterior.txt`, da pasta `gcgame`, e abra uma
[issue](https://github.com/Lulustyllee/grandchase-r36s-port/issues) dizendo qual é o aparelho e o sistema.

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
| **Fn** (F1 no teclado) | Menu do port. Sem Fn, aperte **L3 + R3** juntos |
| **SELECT + START** | Fecha o jogo na hora |

Tudo, menos a combinação de fechar, pode ser trocado em **Fn > Configurar botões**.

## Desempenho

O que foi feito pensando no R36S:

- **Animação no chip gráfico:** os ossos dos personagens são calculados pela GPU, e não pelo processador.
- **Texturas sob demanda:** cada uma só é carregada quando aparece. Acima de 96 MB, as que não são usadas há mais tempo saem
  da memória.
- **OpenGL ES 2.0**, que qualquer portátil desse tipo aceita.
- **Letras prontas no tamanho exato** da tela, sem redução a cada quadro.
- **Tela maior sem custo no 3D:** o jogo é desenhado em 640x480 e ampliado no fim do quadro.
- **Formatos simples:** os arquivos do jogo são convertidos antes, no PC, e o portátil só os lê.

Se precisar de mais folga, desligue **Contorno dos personagens** no menu do Fn: ele desenha cada personagem duas vezes.

### Telas maiores que 640x480

Em aparelhos como os de 1024x768 ou 720x720, o menu do Fn ganha estas opções. Sem botão Fn, abra com **L3 + R3**.

| Opção | O que faz |
|---|---|
| **Resolução: rápida** (padrão) | Desenha em 640x480 e amplia. O 3D custa o mesmo que no R36S |
| **Resolução: nítida** | Desenha com todos os pontos da tela. Fica mais limpo, mas pode ficar lento |
| **Preencher a tela** | Só em tela que não é 4:3: estica a imagem até as bordas, em vez de deixar faixas pretas |

| Rápida, em 1024x768 | Nítida, em 1024x768 |
|---|---|
| ![Resolução rápida](docs/img/tela_rapida.jpg) | ![Resolução nítida](docs/img/tela_nitida.jpg) |

Testado no PC em 1024x768, 1280x720, 720x720 e 480x320, e em 1024x768 também num emulador do processador do console. Falta
testar em um aparelho com tela maior.

## Como o repositório está organizado

| Pasta | Conteúdo |
|---|---|
| [`engine/`](engine) | O motor, em C++ com SDL2 e OpenGL ES 2.0 |
| [`tools/`](tools) | Scripts em Python que convertem os arquivos da sua cópia |
| [`programa/`](programa) | O Preparador, a janela que roda esses scripts |
| [`dados/`](dados) | Preços e bônus anotados à mão, porque não estão nos arquivos do jogo |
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
| [Python](https://www.python.org) | Python Software Foundation | Vai dentro do Preparador | PSF |
| [NumPy](https://numpy.org) | Equipe do NumPy | Contas da conversão | BSD-3 |
| [Pillow](https://python-pillow.github.io) | Jeffrey A. Clark e colaboradores | Imagens | MIT-CMU |
| [Lupa](https://github.com/scoder/lupa) | Stefan Behnel e colaboradores | Lê os scripts Lua do jogo | MIT |
| [PyInstaller](https://pyinstaller.org) | Equipe do PyInstaller | Junta o Preparador em um arquivo | GPL-2.0 com exceção |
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
