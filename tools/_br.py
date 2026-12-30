"""Textos oficiais em pt-BR (extracted/strjson/.<tabela>@br.json) com queda para @us quando a chave falta ou esta vazia.
Regra: texto EXIBIDO = br(); filtros por palavra, slugs e deducao de slot = us() (o ingles e a chave estavel).
Pre-req: python tools/kom_extract.py game_data/Stage/string.kom --only "@br\\.json$" --out extracted/strjson (idem @us)."""
import os, re, json
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
_C = {}
# nomes oficiais dos personagens no servidor brasileiro (str@br 855.., 8345, 9539, 9863, 10179, 10561, 12389)
CHARS = ['Elesis', 'Lire', 'Arme', 'Lass', 'Ryan', 'Ronan', 'Amy', 'Jin', 'Sieghart', 'Mari', 'Dio', 'Zero', 'Rey', 'Lupus', 'Lin',
         'Azin', 'Holy', 'Edel', 'Veigas', 'Uno']

def _load(tab, lang):
    with open(os.path.join(ROOT, 'extracted', 'strjson', '%s@%s.json' % (tab, lang)), encoding='utf-8-sig') as f:
        return {k: (v.get('transResult') or '').replace('\ufeff', '').replace('\xa0', ' ') for k, v in json.load(f).items()}

def us(tab):
    if (tab, 'us') not in _C: _C[tab, 'us'] = _load(tab, 'us')
    return _C[tab, 'us']

def br(tab):
    """chave -> texto pt-BR; falta/vazio -> ingles"""
    if (tab, 'br') not in _C:
        b = _load(tab, 'br'); _C[tab, 'br'] = {**b, **{k: v for k, v in us(tab).items() if not b.get(k, '').strip()}}
    return _C[tab, 'br']

def items():
    """id real (int) -> nome pt-BR"""
    if 'items' not in _C: _C['items'] = {int(k): v.strip() for k, v in br('.str_ItemName').items() if k.isdigit() and v.strip()}
    return _C['items']

def token(s):
    """nome numa palavra so (formato dos .txt): espacos -> _, sem '=' (separador chave=valor)"""
    return re.sub(r'\s+', '_', s.replace('=', ' ').strip())

def pet(n):
    """'Carta do Gaicoz Jr.' / 'Mascote Arbitra' -> so o nome"""
    n = re.sub(r'^\s*Cart(?:a|ão|ao)\b\s*:?\s*(?:(?:d[aeo]s?)\s+)?', '', n, flags=re.I)
    n2 = re.sub(r'^Mascote\s+', '', n, flags=re.I)
    return token(n2 or n)

def shop_tag(en):
    """marcas das abas da loja que dependem da palavra em ingles do nome: ' tag=set,pet'"""
    t = [w for w in ('set', 'pet') if w in en.lower()]
    return ' tag=' + ','.join(t) if t else ''
