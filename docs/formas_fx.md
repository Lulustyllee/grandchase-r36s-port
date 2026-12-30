# Transformações (efeitos e sons) e dano dos especiais

Scripts: `tools/forms_fx_export.py` e `tools/special_dmg_export.py`. Os dois escrevem só em `converted/_new/`.
Formato conferido por script contra as linhas dos personagens normais. **Nada disto foi testado com o jogo rodando.**

## 1. O que mesclar em build/game

Na raiz do projeto, no Git Bash. Os `cat` são para rodar **uma vez só** (repetir duplica as linhas):

```sh
export PYTHONIOENCODING=utf-8
cat converted/_new/fx/fx_forms.txt          >> build/game/fx/fx.txt
cat converted/_new/fx/bindings_forms.txt    >> build/game/fx/bindings.txt
cp  converted/_new/fx/*.tex                    build/game/fx/
cat converted/_new/sound/charsfx_forms.txt  >> build/game/sound/charsfx.txt
cp  converted/_new/sound/cs/*.wav              build/game/sound/cs/
python tools/special_dmg_export.py --merge build/game/chars    # pode repetir
```

- `converted/_new/chars/<id>/special.txt` não é lido pela engine: é o `--merge` que o aplica em `<id>/char.txt`.
- O `--merge` cobre todos os 46 diretórios gerados, não só Arme/Ley/Mari. Para limitar, apague antes os outros de `_new/chars`.
- Se `chars`, `skillatk`, `fx` ou `charsfx` forem reexportados, a mescla correspondente se perde e precisa ser refeita por último.
- `fx_forms.txt` só tem as sequências que faltavam em `converted/fx/fx.txt`; se o fx.txt mudar, rode `forms_fx_export.py` de novo antes.

Refazer tudo: `python tools/forms_fx_export.py` e `python tools/special_dmg_export.py --all`.

## 2. Mudanças na engine (engine/gcgame.cpp)

### 2.1 Obrigatória: chave da forma
`loadPlayer` monta a chave só com `<cid>_<job>`, então a forma toca efeitos e sons da classe normal. As linhas novas usam `form_<nome>`:

```cpp
std::string ck = std::to_string(cid < 0 ? 0 : cid) + (job > 0 ? "_" + std::to_string(job) : "") + ":", c0 = std::to_string(cid < 0 ? 0 : cid) + ":";
if (!gForm.empty()) ck = c0 = "form_" + gForm + ":";      // forma: so os dados dela, sem cair na classe
```

### 2.2 Transformar e desfazer
Slots `start` (transformando), `end` (movimento "transformação completa" do template) e `off` (desfazer; só a Rin tem). Não são golpes, logo o laço de `ATK_NAME` não os toca. Como a engine não toca a animação da transformação, basta um relógio próprio:

```cpp
static std::vector<FxBind> fmFx; static std::vector<std::pair<int, std::string>> fmSnd; static float fmT = -1;
auto formSlot = [&](const char* s) { fmFx.clear(); fmSnd.clear(); fmT = 0;      // copia: loadPlayer limpa curFx/curSnd
    if (curFx.count(s)) fmFx = curFx[s]; if (curSnd.count(s)) fmSnd = curSnd[s]; };
// ao ativar:            gForm = pick; ... loadPlayer(cid); formSlot("start");     (no lugar do sfx("levelup"))
// ao desfazer/expirar:  formSlot("off"); gForm.clear(); ... loadPlayer(cid);      (antes do clear; sao 2 pontos)
// a cada quadro:
if (fmT >= 0) { int a = fmT == 0 ? -1 : int(fmT * 55), b = int((fmT + dt) * 55); fmT += dt;
    for (auto& e : fmSnd) if (a < e.first && b >= e.first) playSfx(("@cs/" + e.second).c_str());
    for (auto& e : fmFx) if (a < e.frame && b >= e.frame) spawnFx(e.fx, hero.x + hero.dir * e.x, hero.y + e.y, hero.dir);
    if (fmT > 4) fmT = -1; }
```

`idle`, `walk`, `run` e `jump` também têm linhas em algumas formas; só soam se a engine já tratar esses slots.

### 2.3 Opcional: acertos que continuam depois do golpe
Minas, torres e invocações acertam depois do fim da animação, mas a engine só testa caixas durante `S_ATK`. Por isso esses frames foram **comprimidos** para caber na animação; os reais estão em `real_f0=`/`real_f1=` na linha `hit` (campos ignorados hoje). Para usá-los: ao começar o golpe, copiar as caixas com `real_f0` para uma lista `{HitBox, x, y, dir, t}` e testá-la a cada quadro com a posição guardada, tirando essas caixas do laço normal.

### 2.4 Opcional: especiais de suporte
Cura, escudo e bônus não têm dano no original. A linha `hits=999 dmg=0` faz o golpe não acertar ninguém. O efeito real vem em `support <atk> <frame> heal|shield|buff|debuff <args>`, que a engine **ainda ignora**: sem esse leitor, esses especiais só tocam a animação. Em `heal`, o valor é o da tabela de dano (`DT:valor`; `HEAL_HP_SAME_HEALING` é fração da vida). Em `buff`, o segundo argumento é a duração em segundos. Os argumentos de `shield` são os da chamada do script, sem interpretação confirmada.

## 3. Origem dos valores

- **Real**: `DAMAGETO_MONSTER` da tabela, seguindo projétil, objeto, `AUTO_DAMAGE`, `MESH_CREATEDAMAGE` e `TRIGGER_TIME`.
- **[EST] elo**: o dano é o da tabela, mas quem cria o objeto é o executável; atraso, quantidade e posição são estimados.
- **[EST] sem dano**: nada nos scripts; mantém o valor padrão.
- Também estimados: caixa 960x400 dos projéteis teleguiados e a âncora (canto) de `START_LOCATE`.
- O total é o máximo teórico, com o monstro dentro de todas as caixas do começo ao fim.
- Mais de 24 acertos são agrupados mantendo o dano total (`grouped=N`).

Lista completa, por especial: `converted/_new/special_report.txt`.

## 4. Formas

| forma | efeitos (binds) | sons |
|---|---|---|
| wolf | 51 | 20 |
| nephillim | 35 | 16 |
| mdan | 15 | 25 |
| rin_evil | 57 | 12 |
| rin_goddess | 68 | 11 |

Total: 66 linhas `fx` novas, 7 texturas e 15 wavs. Faltas:
- `wolf_kick` é citado no script e não existe nos KTP.
- mdan atk1–4: o script não tem partículas (só o rastro da arma).
- Rin: sem voz própria (`-1` no template); atk1–3 do demônio têm os sons comentados no script.
