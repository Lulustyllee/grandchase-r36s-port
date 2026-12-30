# Como montar o jogo

O caminho mais simples é o Preparador, na [página principal](../README.md#como-instalar). Este guia é para quem quer fazer à
mão, mudar o código ou jogar no Windows.

## 1. Programas

- [Python 3](https://www.python.org/downloads/) com três bibliotecas: `pip install pillow numpy lupa`
- [Zig](https://ziglang.org/download/), usado como compilador C++ para Windows e R36S. Deixe `zig` no PATH ou indique o
  caminho na variável `ZIG`
- Git Bash, no Windows, para os arquivos `.sh`
- Para o R36S, `build/sysroot` com os cabeçalhos e as bibliotecas arm64 da SDL2 e da GLESv2

## 2. Arquivos do jogo

Baixe a versão de **19/07/2022** pelo console da Steam, como na página principal. Depois ligue a pasta ao projeto, no Prompt de
Comando aberto na raiz dele:

```
mklink /J game_data "C:\Program Files (x86)\Steam\steamapps\content\app_985810\depot_985811"
```

Isso cria só um atalho. Os conversores leem esses arquivos e não os alteram.

## 3. Converter

```
python tools/extrair.py
python tools/converter.py
```

O primeiro abre os pacotes `.kom` em `extracted/`. O segundo roda todos os conversores na ordem certa e monta `jogo/`, a pasta
que o motor lê. Reserve 16 GB.

- **Parou no meio?** `python tools/converter.py --continuar` pula o que já terminou.
- **Um passo falhou?** O resumo do fim diz qual, e a mensagem completa está em `build/logs/`. Para refazer só ele:
  `python tools/converter.py --so NOME`.
- **Mudou um conversor?** `--de NOME` refaz dali em diante, e `--lista` mostra a ordem.

Os formatos estão em [formatos.md](formatos.md).

**Não publique nada do que sair daí:** `game_data`, `extracted`, `converted`, `build` e `jogo` já estão no `.gitignore`.

## 4. Compilar

```sh
sh engine/build_win.sh           # Windows: gera GrandChase.exe e baixa a SDL2 na primeira vez
sh engine/build.sh aarch64       # R36S: gera build/gcgame
```

O jogo inteiro é um único arquivo de compilação, `engine/gcgame.cpp`, que inclui os outros. Leva alguns minutos.

## 5. Rodar

- **Windows:** `GrandChase.exe jogo`
- **R36S:** coloque `packaging/GrandChase.sh` em `roms/ports` e, ao lado, uma pasta `gcgame` com o executável `gcgame` e o
  conteúdo de `jogo/`

## 6. Gerar o Preparador

A pasta [`programa/`](../programa) tem a janela e o empacotamento. O começo de `build_data.py` mostra o que ele pede: a cópia da
Steam, o executável do R36S, o
[Python embutido](https://www.python.org/downloads/windows/) com as três bibliotecas em `Lib/site-packages` e uma conversão
completa, usada como lista de conferência. Depois, `python build.py` gera o `.exe` com o PyInstaller.

## Testes sem janela

`GCTEST_WINDOW=1` roda o jogo escondido, `GCTEST_AUTOPLAY=1` joga sozinho e `GCTEST_MENUKEYS` aperta botões nos menus e tira
fotos. As outras variáveis `GCTEST_*` estão no código.

## Sobre a documentação

Os textos desta pasta são anotações técnicas do desenvolvimento, em português sem acento em alguns trechos. Comentários no
código citam arquivos `docs/exe_*.md` que não foram publicados. Valores marcados com **[EST]** são estimativas, porque o
número original não está nos arquivos de dados do jogo.
