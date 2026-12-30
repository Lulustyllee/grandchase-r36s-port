#!/usr/bin/env python3
"""Indice dos KOM de game_data/ (Model, Motion, Texture): nome (minusculo, sem pasta) -> entrada.
Extrai sob demanda para extracted/_gen/ (cache). Entradas zeradas (depot incompleto) sao tratadas como ausentes.
Uso como modulo: import depot; depot.path("model_orc.p3m")."""
import os, struct, sys, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kom_extract as K

ROOT = K.PROJECT_ROOT
GAME = os.path.join(ROOT, "game_data")
GEN = os.path.join(ROOT, "extracted", "_gen")
SUBDIRS = ("Model", "Motion", "Texture", "ResSet")
_IDX = {}


def _scan():
    if _IDX: return
    for sub in SUBDIRS:
        for dp, _dn, fn in os.walk(os.path.join(GAME, sub)):
            for f in sorted(fn):
                if not f.lower().endswith(".kom"): continue
                p = os.path.join(dp, f)
                with open(p, "rb") as fh:
                    head = fh.read(0x48)
                    if head[:23] != K.MAGIC_PREFIX: continue
                    hsize = struct.unpack_from("<I", head, 0x44)[0]
                    d = head + fh.read(hsize)
                try:
                    _v, ents, off, _fl = K.read_index(d)
                except Exception:
                    continue
                pos = off
                for e in ents:
                    if e["alg"] == 0:
                        _IDX.setdefault(os.path.basename(e["name"].replace("\\", "/")).lower(), []).append((p, pos, e["csize"], e["size"]))
                    pos += e["csize"]


def exists(name):
    _scan(); return name.lower() in _IDX


def get(name):
    """bytes do arquivo (primeira copia nao zerada) ou None."""
    _scan()
    for p, pos, cs, sz in _IDX.get(name.lower(), []):
        with open(p, "rb") as fh:
            fh.seek(pos); raw = fh.read(cs)
        try: data = zlib.decompress(raw)
        except zlib.error: continue
        if len(data) != sz or not any(data[:64]): continue
        return data
    return None


def path(name):
    """caminho em extracted/_gen/ (extrai se preciso) ou None."""
    dst = os.path.join(GEN, name.lower())
    if os.path.exists(dst) and os.path.getsize(dst) > 0: return dst
    data = get(name)
    if data is None: return None
    os.makedirs(GEN, exist_ok=True)
    tmp = dst + ".%d.tmp" % os.getpid()
    with open(tmp, "wb") as fh: fh.write(data)
    if os.path.exists(dst) and os.path.getsize(dst) == 0: os.remove(dst)
    try: os.rename(tmp, dst)   # rename, nao replace: no Windows, trocar um arquivo que outro processo esta lendo da erro
    except OSError:
        os.remove(tmp)         # outro processo gravou antes: vale o dele
        if not os.path.exists(dst): raise
    return dst


if __name__ == "__main__":
    _scan(); print(len(_IDX), "arquivos indexados")
    for n in sys.argv[1:]: print(n, path(n))
