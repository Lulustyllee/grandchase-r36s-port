#!/usr/bin/env python3
"""Tipo (5 capa, 6 arma, 261 adorno) das pecas do corpo base chars/<c>/part_NN.prt, pelo osso onde a peca esta presa. Rodar depois do chars_export.py.
uso: fix_base_parts.py <raiz de dados> [...]"""
import struct,os,sys,glob,collections
# ossos em que as armas equipaveis de cada personagem ficam presas (medido em equip/*.prt)
ARMA={0:{14,11},1:{11,14},2:{14},3:{10,11,14},4:{11,14},5:{14,11},6:{28},7:{13,14,27,28},8:{27,28,0},9:{15},10:{15},11:{15},12:{10,11},13:{15,16},14:{16},15:{10,9},16:{15},17:{16},18:{7},19:{15}}
for R in sys.argv[1:]:
    n=0
    for p in sorted(glob.glob(os.path.join(R,'chars','*','part_*.prt'))):
        d=os.path.basename(os.path.dirname(p)); c=d.split('_')[0]
        if not c.isdigit(): continue
        b=bytearray(open(p,'rb').read()); nv,ni,sl=struct.unpack_from('<3I',b,4)
        if sl not in(5,6): continue
        o=collections.Counter(b[16+i*22+20] for i in range(nv)).most_common(1)[0][0]
        if d=='9_3' and p.endswith('08.prt'): t=6                 # arma da Mari 4 (presa nas costas)
        elif o in ARMA[int(c)]: t=6
        elif o==8: t=261                                          # preso na cabeca (oculos, enfeite): nunca some
        else: t=5
        if t!=sl: struct.pack_into('<I',b,12,t); open(p,'wb').write(b); n+=1; print(d,os.path.basename(p),'osso',o,sl,'->',t)
    print(R,n,'pecas corrigidas')
