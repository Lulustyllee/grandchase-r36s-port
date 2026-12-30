#!/usr/bin/env python3
"""Abre, da sua copia do GrandChase Classic, todos os pacotes que os conversores usam -> extracted/.

Uso, na raiz do projeto:
    python tools/extrair.py               extrai tudo; o que ja existe com o tamanho certo e pulado
    python tools/extrair.py --conferir    nao grava: compara extracted/ com os pacotes, byte a byte
    python tools/extrair.py --so sound    so as pastas de saida que comecam com esse nome

Precisa de game_data/ na raiz do projeto (ver docs/COMPILAR.md). As outras pastas extracted/_* sao
rascunho: cada conversor cria a sua quando roda.
"""
import argparse, os, re, struct, sys, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gc_decrypt
import kom_extract as K

GAME = os.path.join(K.PROJECT_ROOT, "game_data")
OUT = os.path.join(K.PROJECT_ROOT, "extracted")

# (pacote, pasta de saida, so estes nomes)
P = [(f"Stage/{a}.kom", b, None) for a, b in (
    ("script", "script"), ("Char_Script", "Char_Script"), ("AI/ai", "ai"), ("Fan_Map/fan_map", "fan_map"),
    ("SkillTree", "skilltree"), ("playertemplate", "playertemplate"), ("particle_script", "particle_script"),
    ("dungeon_drop_info", "dropinfo"), ("EmbarkAction", "embark"), ("MiniGame/minigame", "minigame"), ("UI/ui", "ui_stg"),
    ("aipet", "pets/aipet"), ("pettemplate", "pets/pettemplate"))]
P += [("Stage/string.kom", "string", r"\.json$"), ("Stage/string.kom", "strjson", r"@(br|us)\.json$"), ("Stage/string.kom", "str", r"^str_ItemName@us\.stg$")]
P += [(f"Motion/motion_char{i}.kom", f"motion_char{i}", None) for i in range(8)]
P += [(f"Motion/motion_monster{i}.kom", f"mm{i}", None) for i in range(5)]
P += [("Model/model_monster.kom", "model_monster", None), ("Model/model_abta0.kom", "model_abta0", r"abta0(00|25)")]
P += [(f"Texture/{n}.kom", n, None) for n in ("tex_monster", "tex_dungeon_monster", "tex_abta0", "skillicon", "skillimage", "fight3")]
P += [(f"Texture/{n}.kom", "ui_tex", r"@(br|us)|^[^@]*$") for n in ("ui1", "ui2", "ui3", "ui4", "ui5", "ui_seasson2")]
P += [(f"Texture/particle/particle{n}.kom", "dmgnum", r"^D_Text_") for n in (4, 6)]
P += [("Texture/anim/mapanim0.kom", "hudx", r"^PotalArrow\d")]
P += [("Texture/minigamemap.kom", "minigame_tex", None), ("Texture/minigameobj.kom", "minigame_tex", None),
      ("ResSet/rockpaperscissors.kom", "minigame_tex", None), ("Sound/sound_minigame.kom", "minigame_tex", None)]
P += [(f"ResSet/{n}.kom", n, None) for n in ("DunRefectoring", "Renew_Elesis")]
P += [("Model/model_pet.kom", "pets/model_pet", None), ("Texture/tex_pet.kom", "pets/tex_pet", None)]
P += [("Texture/tex_dungeon_loading.kom", "_loading", None), ("Texture/tex_dungeon_loading.kom", "ui_tex_dload", r"^loadingimage06\.dds$")]
P += [(f"Motion/{n}.kom", f"pets/{n}", None) for n in ("motion_pet0", "motion_pet1", "motion_pet2", "motion_pet_egg")]


def packs():
    yield from P
    for n in sorted(os.listdir(os.path.join(GAME, "Sound"))):
        if n.lower().endswith(".kom"): yield f"Sound/{n}", "sound/" + n[:-4], None
    for n in sorted(os.listdir(os.path.join(GAME, "ResSet"))):
        if re.match(r"pet\w+\.kom$", n, re.I): yield f"ResSet/{n}", "pets/res/" + n[:-4], None
    with open(os.path.join(K.PROJECT_ROOT, "build", "kom_index.txt"), encoding="utf-8") as f:
        sp = {m[1].replace("\\", "/") for m in re.finditer(r"^game_data\\(.+\.kom) \| special\d+\.dds$", f.read(), re.M | re.I)}
    for k in sorted(sp, key=lambda k: (not k.startswith("Texture/"), k)): yield k, "_special", r"^special\d+\.dds$"


def entries(path):
    """(nome, dados compactados) de cada arquivo do pacote, lendo um por vez."""
    with open(path, "rb") as f:
        head = f.read(K.XML_HDR_OFF)
        if head[:len(K.MAGIC_PREFIX)] != K.MAGIC_PREFIX: raise ValueError("nao parece um pacote do jogo")
        head += f.read(struct.unpack_from("<I", head, 0x44)[0])
        for e in K.read_index(head)[1]:
            pos = f.tell()
            yield e, lambda: (f.seek(pos), f.read(e["csize"]))[1]
            f.seek(pos + e["csize"])


def index():
    """build/kom_index.txt: em que pacote esta cada arquivo. Varios conversores consultam."""
    dest = os.path.join(K.PROJECT_ROOT, "build", "kom_index.txt"); L = []
    for dp, dn, fn in os.walk(GAME):
        dn.sort()
        for f in sorted(fn):
            if not f.lower().endswith(".kom"): continue
            path = os.path.join(dp, f); rel = "game_data\\" + os.path.relpath(path, GAME).replace("/", "\\")
            try: L += [f"{rel} | {e['name']}" for e, _raw in entries(path)]
            except (ValueError, struct.error): continue
    os.makedirs(os.path.dirname(dest), exist_ok=True)
    with open(dest, "w", encoding="utf-8", newline="\n") as f: f.write("\n".join(L) + "\n")
    print(f"build/kom_index.txt: {len(L)} nomes")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--conferir", action="store_true"); ap.add_argument("--so", default="")
    a = ap.parse_args()
    if not os.path.isdir(os.path.join(GAME, "Stage")):
        sys.exit("Nao achei game_data/Stage. Crie game_data na raiz do projeto: veja docs/COMPILAR.md, passo 2.")
    if not (a.conferir or a.so) or not os.path.exists(os.path.join(K.PROJECT_ROOT, "build", "kom_index.txt")): index()
    new = same = 0; bad = []
    for kom, out, only in packs():
        if not out.startswith(a.so): continue
        path = os.path.join(GAME, *kom.split("/"))
        if not os.path.isfile(path): bad.append(f"{kom}: pacote ausente"); continue
        n = 0
        try:
            for e, raw in entries(path):
                if only and not re.search(only, e["name"], re.I): continue
                if e["size"] == 0 and e["name"].lower().endswith(".dds"): continue   # imagem vazia no proprio pacote: sem ela, os conversores usam a de outro idioma
                dest = os.path.join(OUT, *out.split("/"), *K.safe_name(e["name"]).split("/")); n += 1
                if not a.conferir and os.path.isfile(dest) and os.path.getsize(dest) == e["size"]: same += 1; continue
                if e["alg"] != 0: bad.append(f"{out}/{e['name']}: cifrado de um jeito desconhecido"); continue
                try: data = zlib.decompress(raw())
                except zlib.error: bad.append(f"{out}/{e['name']}: dado ilegivel no pacote"); continue
                if len(data) != e["size"]: bad.append(f"{out}/{e['name']}: tamanho errado no pacote"); continue
                if e["name"].lower().endswith((".lua", ".stg")): data = gc_decrypt.decrypt(data, e["name"])
                if a.conferir:
                    if not os.path.isfile(dest): bad.append(f"{out}/{e['name']}: falta em extracted/"); continue
                    with open(dest, "rb") as f: ok = f.read() == data
                    if ok: same += 1
                    else: bad.append(f"{out}/{e['name']}: diferente do pacote")
                    continue
                os.makedirs(os.path.dirname(dest), exist_ok=True)
                with open(dest + ".part", "wb") as f: f.write(data)
                os.replace(dest + ".part", dest); new += 1
        except ValueError as ex: bad.append(f"{kom}: {ex}"); continue
        print(f"{out:28} {n:5} arquivos  <- {kom}", flush=True)
    print(f"\n{'iguais' if a.conferir else 'ja existiam'}: {same}" + ("" if a.conferir else f" | extraidos: {new}") + f" | problemas: {len(bad)}")
    for b in bad[:60]: print("  " + b)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
