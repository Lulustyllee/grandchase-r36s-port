"""Decifra .lua/.stg do Grand Chase (logica do GrandChase_kom_lua_stg_dec.bms, zenhax t=16915).
key = sum(ord(c)*7 for c in nome_minusculo)  (nome = nome do arquivo dentro do KOM, ex. 'dungeondrama102_1.lua')
a cada dword LE: key = (key*0x41C64E6D + 0x3039) & 0x7FFF ; dword ^= key
Aplicado nos dados ja descomprimidos. Cauda <4 bytes: XOR parcial (bytes baixos)."""
import struct, sys, os

def decrypt(data, name):
    key = 0
    for c in os.path.basename(name).lower().encode('latin1'):
        key += c * 7
    key &= 0xFFFFFFFF
    n = len(data) // 4
    out = bytearray(data)
    ks = []
    for i in range(n):
        key = (key * 0x41C64E6D + 0x3039) & 0x7FFF
        ks.append(key)
    words = list(struct.unpack('<%dI' % n, data[:n*4]))
    struct.pack_into('<%dI' % n, out, 0, *[w ^ k for w, k in zip(words, ks)])
    r = len(data) - n*4
    if r:
        key = (key * 0x41C64E6D + 0x3039) & 0x7FFF
        kb = struct.pack('<I', key)
        for j in range(r):
            out[n*4+j] ^= kb[j]
    return bytes(out)

if __name__ == '__main__':
    src, dst = sys.argv[1], sys.argv[2]
    open(dst, 'wb').write(decrypt(open(src, 'rb').read(), sys.argv[3] if len(sys.argv) > 3 else src))
