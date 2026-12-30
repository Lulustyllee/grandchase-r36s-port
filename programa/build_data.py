"""Preenche data/ para o PyInstaller. Uso: python build_data.py <raiz do projeto> <copia da Steam> <binario arm64> <pasta com o Python embutido> [pasta convertida de referencia]"""
import json, lzma, os, pathlib, re, shutil, sys, time, zipfile
root, depot, exe, py = map(pathlib.Path, sys.argv[1:5]); D = pathlib.Path(__file__).resolve().parent / "data"; D.mkdir(exist_ok=True)
sys.path.insert(0, str(root / "tools")); import converter
def pack(name, items):
    with zipfile.ZipFile(D / name, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for f, a in items: z.write(f, a)
    print(name, round((D / name).stat().st_size / 1e6, 1), "MB")
pack("py.zip", [(f, "py/" + f.relative_to(py).as_posix()) for f in sorted(py.rglob("*")) if f.is_file() and "__pycache__" not in f.parts and "tests" not in f.parts])
pack("projeto.zip", [(f, f.relative_to(root).as_posix()) for p in ("tools/*.py", "tools/py/*.py", "dados/**/*", "engine/harddmg.h", "LICENSE") for f in sorted(root.glob(p)) if f.is_file()])
want = {}
for sub in ("Stage", "Texture", "Model", "Motion", "ResSet", "Sound", "Music", "Fonts"):
    for f in sorted((depot / sub).rglob("*")):
        if f.is_file(): want[f.relative_to(depot).as_posix()] = f.stat().st_size
(D / "depot.json").write_text(json.dumps(want, separators=(",", ":")), "utf-8"); print("depot", len(want))
(D / "ordem.json").write_text(json.dumps([s.split()[0] for s in converter.STEPS]), "utf-8")
shutil.copyfile(exe, D / "gcgame")
if len(sys.argv) > 5:
    ref = pathlib.Path(sys.argv[5]); L = sorted(f.relative_to(ref).as_posix() for f in ref.rglob("*") if f.is_file() and f.suffix not in (".tmp", ".log", ".part")); L = [l for l in L if l not in ("gcgame", "LEIA-ME.txt", "save.txt")]
    with lzma.open(D / "esperado.xz", "wt", encoding="utf-8") as f: f.write("\n".join(L))
    print("esperado", len(L))
import hashlib
h = hashlib.sha256((D / "projeto.zip").read_bytes() + (D / "ordem.json").read_bytes()).hexdigest()[:12]; (D / "versao.txt").write_text(h, "utf-8"); print("versao", h)
