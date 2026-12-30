"""Lista nomes e tamanhos do indice de um .kom (leitura apenas)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kom_extract as k
for p in sys.argv[1:]:
    d = open(p, "rb").read()
    v, es, off, fl = k.read_index(d)
    print("##", p, len(es))
    for e in es:
        print(e["name"], e["size"])
