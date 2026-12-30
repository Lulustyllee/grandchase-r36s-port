# Como montar o jogo

São duas etapas: converter os arquivos da **sua** cópia do GrandChase Classic e compilar o motor.

> **Leia antes:** a conversão ainda não é um comando único. São vários scripts, feitos conforme o port crescia, e nem todos
> foram rodados do zero em outro computador. Quem conhece Python consegue seguir; quem só quer jogar ainda não.

## 1. Programas

- Python 3 com `pillow`, `numpy` e `lupa`: `pip install pillow numpy lupa`
- [Zig](https://ziglang.org/download/), usado como compilador C++ para Windows e R36S. Deixe `zig` no PATH ou indique o
  caminho na variável `ZIG`
- Git Bash, no Windows, para os arquivos `.sh`
- SDL2 2.30.9 para MinGW em `build/dl/SDL2-2.30.9` (versão de Windows)
- Para o R36S, `build/sysroot` com os cabeçalhos e as bibliotecas arm64 da SDL2 e da GLESv2

## 2. Arquivos do jogo

As ferramentas foram feitas para a versão de **19/07/2022**. Com o GrandChase Classic na sua conta, abra o console da Steam
(`steam://open/console`) e baixe essa versão:

```
download_depot 985810 985811 8222192023058938550
```

Depois crie, na raiz deste projeto, um link ou uma cópia chamada `game_data` apontando para
`steamapps/content/app_985810/depot_985811`.

**Não publique nada do que sair daí:** `game_data`, `extracted`, `converted` e `ports` já estão no `.gitignore`.

## 3. Converter

1. `tools/kom_extract.py` abre os pacotes `.kom` e grava em `extracted/`. O começo de `tools/convert.py` lista os primeiros.
2. `sh tools/regen.sh` refaz personagens, formas, golpes, movimentos, partículas e efeitos.
3. Cada parte restante tem o seu `tools/*_export.py`: fases (`stages_export`), telas (`ui_export`, `ui2_export`), itens,
   sons, missões, mascotes e outros. O uso está no começo de cada arquivo, e os formatos em
   [formatos.md](formatos.md).

O resultado fica em `converted/`, que é a pasta que o jogo lê. Alguns retratos de menus foram recortados à mão e não têm
script: sem eles, a tela abre com o espaço vazio.

## 4. Compilar

```sh
sh engine/build_win.sh           # Windows: gera GrandChase.exe
sh engine/build.sh aarch64       # R36S: gera build/gcgame
```

O jogo inteiro é um único arquivo de compilação, `engine/gcgame.cpp`, que inclui os outros. Leva alguns minutos.

## 5. Rodar

- **Windows:** `GrandChase.exe <pasta convertida>`
- **R36S:** coloque `packaging/GrandChase.sh` em `roms/ports` e, ao lado, uma pasta `gcgame` com o executável `gcgame` e o
  conteúdo de `converted/`

## Testes sem janela

`GCTEST_WINDOW=1` roda o jogo escondido, `GCTEST_AUTOPLAY=1` joga sozinho e `GCTEST_MENUKEYS` aperta botões nos menus e tira
fotos. As outras variáveis `GCTEST_*` estão no código.

## Sobre a documentação

Os textos desta pasta são anotações técnicas do desenvolvimento, em português sem acento em alguns trechos. Comentários no
código citam arquivos `docs/exe_*.md` que não foram publicados. Valores marcados com **[EST]** são estimativas, porque o
número original não está nos arquivos de dados do jogo.
