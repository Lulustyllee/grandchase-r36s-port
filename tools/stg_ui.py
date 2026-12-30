"""Parser dos layouts de UI (ui.kom/*.stg decifrados, tabelas Lua) -> arvore de janelas.
Uso: from stg_ui import load; root = load(path). No: dict props + 'children' (lista) + 'sub' (tabelas nomeadas)."""
import re, sys
TOK = re.compile(r'\s*(?:(--[^\n]*)|("(?:[^"\\]|\\.)*")|([{}=,])|([^\s{}=,"]+))')

def tokenize(txt):
    out = []
    for m in TOK.finditer(txt):
        if m.group(1) is not None:
            continue
        if m.group(2) is not None:
            out.append(('s', m.group(2)[1:-1]))
        elif m.group(3):
            out.append((m.group(3), m.group(3)))
        elif m.group(4):
            out.append(('w', m.group(4)))
    return out

def conv(w):
    if re.fullmatch(r'[\d.+\-*/() ]+', w) and re.search(r'[+*/(]', w):
        try:
            return float(eval(w, {'__builtins__': {}}))
        except Exception:
            pass
    try:
        return int(w)
    except ValueError:
        try:
            return float(w)
        except ValueError:
            return w

def parse_table(t, i):
    """t[i] == '{'. Retorna (no, i_apos_fecha)."""
    node = {'children': [], 'sub': {}}
    i += 1
    while i < len(t) and t[i][0] != '}':
        k, v = t[i]
        if k == ',':
            i += 1
        elif k == '{':
            ch, i = parse_table(t, i)
            node['children'].append(ch)
        elif i + 1 < len(t) and t[i + 1][0] == '=':
            key = v
            i += 2
            if t[i][0] == '{':
                sub, i = parse_table(t, i)
                node['sub'][key] = sub
            else:
                node[key] = t[i][1] if t[i][0] == 's' else conv(t[i][1])
                i += 1
        else:
            i += 1
    return node, i + 1

def load(path):
    txt = open(path, 'rb').read().decode('cp949', 'replace')
    t = tokenize(txt)
    # primeiro "scene_part = {"
    for i, (k, v) in enumerate(t):
        if k == '{':
            node, _ = parse_table(t, i)
            return node
    raise ValueError(path)

def walk(n, depth=0):
    yield n, depth
    for c in n['children']:
        yield from walk(c, depth + 1)

if __name__ == '__main__':
    r = load(sys.argv[1])
    for n, d in walk(r):
        print('  ' * d + str(n.get('name')), n.get('type'), n.get('width'), n.get('height'), n.get('def_tex_idx'))
