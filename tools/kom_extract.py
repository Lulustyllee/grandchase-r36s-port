#!/usr/bin/env python3
"""Extrator de KOM 'KOG GC TEAM MASSFILE V.x.y.' (GrandChase Classic).

Uso (sempre com -I):
    python -I tools/kom_extract.py <arquivo.kom> [--out DIR] [--list]

Layout suportado (validado nos 476 KOM de game_data/, todos V.0.3):
    0x00  magic de 27 bytes ("KOG GC TEAM MASSFILE V.0.3.") + zeros ate 0x34 (52 bytes)
    0x34  uint32 contagem de entradas
    0x38  uint32 flag de compressao (1 nos KOM observados)
    0x3C  uint32 file_time
    0x40  uint32 adler do indice
    0x44  uint32 header_size (tamanho do XML de indice)
    0x48  XML em claro: <Files><File Name Size CompressedSize Checksum FileTime Algorithm/>...</Files>
    depois do XML: dados concatenados, cada entrada e um stream zlib de CompressedSize bytes,
    na ordem do XML.

Ramo V.0.2 (tabela fixa de entradas de 72 bytes: nome 60, size, csize, offset relativo ao fim
da tabela, tabela iniciando em 0x3C): implementado mas NAO testado, nao ha amostra V.0.2 aqui.

Algorithm 0 = zlib puro. Algorithm 2/3 (cifrado no formato V.0.4+) nao e suportado: esses
arquivos sao listados e pulados, nunca extraidos com dados errados.
Nao descompila nenhum .exe/.dll.
"""
import argparse
sys_path_fix = __import__('os').path.dirname(__import__('os').path.abspath(__file__))
import sys as _s; _s.path.insert(0, sys_path_fix)
import gc_decrypt
import collections
import os
import re
import struct
import sys
import zlib

MAGIC_PREFIX = b"KOG GC TEAM MASSFILE V."
MAGIC_LEN = 27
HDR_COUNT_OFF = 0x34
XML_HDR_OFF = 0x48
ENTRY_RE = re.compile(rb'<File\s+([^>]*?)\s*/?>')
ATTR_RE = re.compile(rb'(\w+)="([^"]*)"')
PROJECT_ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))


def read_index(d):
    """Retorna (versao, lista de entradas, offset dos dados). Cada entrada: dict."""
    if d[:len(MAGIC_PREFIX)] != MAGIC_PREFIX:
        raise ValueError("magic desconhecido")
    version = d[len(MAGIC_PREFIX):MAGIC_LEN].rstrip(b".").decode("ascii", "replace")
    count, flag = struct.unpack_from("<II", d, HDR_COUNT_OFF)
    if d[XML_HDR_OFF:XML_HDR_OFF + 5] == b"<?xml":
        _ft, _adler, hsize = struct.unpack_from("<III", d, 0x3C)
        xml = d[XML_HDR_OFF:XML_HDR_OFF + hsize]
        entries = []
        for m in ENTRY_RE.finditer(xml):
            a = {k.decode(): v.decode("utf-8", "replace") for k, v in ATTR_RE.findall(m.group(1))}
            entries.append({
                "name": a["Name"],
                "size": int(a["Size"]),
                "csize": int(a["CompressedSize"]),
                "checksum": int(a.get("Checksum", "0"), 16),
                "alg": int(a.get("Algorithm", "0")),
            })
        if len(entries) != count:
            print("AVISO: contagem no header (%d) difere do XML (%d)" % (count, len(entries)), file=sys.stderr)
        return version, entries, XML_HDR_OFF + hsize, flag
    # Ramo V.0.2: tabela fixa de 72 bytes, offset relativo ao fim da tabela.
    tbl = 0x3C
    tbl_end = tbl + 72 * count
    entries = []
    for i in range(count):
        base = tbl + 72 * i
        name = d[base:base + 60].split(b"\x00", 1)[0].decode("utf-8", "replace")
        size, csize, off = struct.unpack_from("<III", d, base + 60)
        entries.append({"name": name, "size": size, "csize": csize, "checksum": None,
                        "alg": 0, "rel_off": off})
    return version, entries, tbl_end, flag


def safe_name(name):
    name = name.replace("\\", "/")
    parts = [p for p in name.split("/") if p not in ("", ".", "..")]
    return "/".join(parts) if parts else "unnamed"


def extract(path, out_dir, list_only=False, only=None, decrypt=False):
    d = open(path, "rb").read()
    version, entries, data_off, flag = read_index(d)
    print("arquivo: %s | versao V.%s | entradas: %d | flag: %d" % (path, version, len(entries), flag))
    stats = collections.Counter()
    exts = collections.Counter()
    cks_ok = collections.Counter()
    pos = data_off
    for e in entries:
        if "rel_off" in e:
            raw_off = data_off + e["rel_off"]
        else:
            raw_off = pos
        raw = d[raw_off:raw_off + e["csize"]]
        pos = raw_off + e["csize"]
        if only and not re.search(only, e["name"], re.I):
            continue
        if e["alg"] not in (0,):
            stats["pulado_cifrado_alg%d" % e["alg"]] += 1
            continue
        if list_only:
            stats["listado"] += 1; print(e["name"])
            continue
        try:
            data = zlib.decompress(raw)
        except zlib.error as ex:
            stats["erro_zlib"] += 1
            print("ERRO zlib: %s (%s)" % (e["name"], ex), file=sys.stderr)
            continue
        if len(data) != e["size"]:
            stats["erro_tamanho"] += 1
            print("ERRO tamanho: %s (%d != %d)" % (e["name"], len(data), e["size"]), file=sys.stderr)
            continue
        if e["checksum"] is not None:
            # Checksum do XML = adler32 do stream zlib compactado (medido nos KOM V.0.3).
            if zlib.adler32(raw) & 0xFFFFFFFF == e["checksum"]:
                cks_ok["ok"] += 1
            else:
                cks_ok["nao_bate"] += 1
        if decrypt and e["name"].lower().endswith((".lua", ".stg")):
            data = gc_decrypt.decrypt(data, e["name"])
            stats["decifrado"] += 1
        dest = os.path.join(out_dir, safe_name(e["name"]))
        os.makedirs(os.path.dirname(dest), exist_ok=True)
        with open(dest, "wb") as fh:
            fh.write(data)
        stats["extraido"] += 1
        ext = os.path.splitext(e["name"])[1].lower() or "(sem)"
        exts[ext] += 1
    print("resultado: %s" % dict(stats))
    if cks_ok:
        print("checksum: %s" % dict(cks_ok))
    if exts:
        print("extensoes: %s" % dict(exts.most_common()))
    return stats


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("kom")
    ap.add_argument("--out", default=None, help="pasta de saida (padrao extracted/<nome>)")
    ap.add_argument("--only", default=None, help="regex: extrai so nomes que casam")
    ap.add_argument("--list", action="store_true", help="so listar o indice, sem extrair")
    ap.add_argument("--decrypt", action="store_true", help="decifra .lua/.stg (gc_decrypt.py)")
    a = ap.parse_args()
    stem = os.path.splitext(os.path.basename(a.kom))[0]
    out = a.out or os.path.join(PROJECT_ROOT, "extracted", stem)
    try:
        extract(a.kom, out, list_only=a.list, only=a.only, decrypt=a.decrypt)
    except ValueError as ex:
        print("ERRO:", ex)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
