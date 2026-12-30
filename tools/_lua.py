#!/usr/bin/env python3
"""Mini-parser de tabelas Lua (dados do usuario em extracted/script, cp949). Uso por exportadores.
load(nome) -> texto; consts(texto) -> {ident: numero}; table(texto, nome, env) -> LT (dict + .arr)."""
import os, re
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SCRIPT = os.path.join(ROOT, 'extracted', 'script')

class LT(dict):
    def __init__(s): super().__init__(); s.arr = []

def load(name, enc='cp949'):
    return open(os.path.join(SCRIPT, name), 'rb').read().decode(enc, 'replace')

def strip_comments(t):
    t = re.sub(r'--\[\[.*?--\]\]', '', t, flags=re.S)
    t = re.sub(r'--\[\[.*?\]\]', '', t, flags=re.S)
    return re.sub(r'--[^\n]*', '', t)

def consts(t):
    E = {'TRUE': 1, 'FALSE': 0}
    for m in re.finditer(r'^\s*([A-Za-z_]\w*)\s*=\s*(-?\d+(?:\.\d+)?)\s*(?:--.*)?$', t, re.M):
        E[m.group(1)] = float(m.group(2)) if '.' in m.group(2) else int(m.group(2))
    return E

TOK = re.compile(r'\s*(?:(-?\d+\.?\d*(?:[eE][-+]?\d+)?)|([A-Za-z_]\w*)|("(?:[^"\\]|\\.)*")|([{}=,;\[\]]))')

def table(t, name, env=None):
    env = env or {}
    c = strip_comments(t)
    m = re.search(r'^\s*' + re.escape(name) + r'\s*=\s*\{', c, re.M)
    if not m: return None
    pos = m.end() - 1
    def tokens():
        p = pos
        while True:
            mm = TOK.match(c, p)
            if not mm: return
            p = mm.end()
            yield mm.groups()
    it = tokens()
    nxt = [None]
    def peek():
        if nxt[0] is None: nxt[0] = next(it, ('EOF',) * 4)
        return nxt[0]
    def pop():
        v = peek(); nxt[0] = None; return v
    def val():
        n, i, s, p = pop()
        if p == '{': return tbl()
        if n is not None: return float(n) if ('.' in n or 'e' in n.lower()) else int(n)
        if s is not None: return s[1:-1]
        if i is not None: return env.get(i, i)
        return None
    def tbl():
        r = LT()
        while True:
            n, i, s, p = peek()
            if p == '}': pop(); return r
            if p in (',', ';'): pop(); continue
            if p == 'EOF' or n == 'EOF': return r
            if i is not None:
                pop(); n2 = peek()
                if n2[3] == '=':
                    pop(); r[i] = val(); continue
                r.arr.append(env.get(i, i)); continue
            if p == '[':
                pop(); k = val(); pop(); pop(); r[k] = val(); continue
            r.arr.append(val())
    pop()  # '{'
    return tbl()

def dump(v, names=None):
    """Serializacao compacta e deterministica de LT/valores: {a,b,k=v}."""
    if isinstance(v, LT):
        parts = [dump(x, names) for x in v.arr] + ['%s=%s' % (k, dump(x, names)) for k, x in v.items()]
        return '{' + ','.join(parts) + '}'
    if isinstance(v, float): return ('%g' % v)
    return str(v).replace(' ', '_') if isinstance(v, str) else str(v)

def toplevel(t):
    return re.findall(r'^([A-Za-z_]\w*)\s*=\s*\n?\s*\{', strip_comments(t), re.M)

def write_rows(path, header, rows):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write(header.rstrip('\n') + '\n')
        for r in rows: f.write(r + '\n')
