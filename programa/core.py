"""Transforma a copia da Steam do GrandChase Classic na pasta do port: extrai, converte e junta tudo em <destino>/ports."""
import ctypes, json, lzma, os, pathlib, re, shutil, subprocess, sys, time, zipfile

HERE = pathlib.Path(getattr(sys, "_MEIPASS", pathlib.Path(__file__).resolve().parent))
DATA = HERE / "data"
APP, DEPOT, MANIFEST = "985810", "985811", "8222192023058938550"
COMMAND = f"download_depot {APP} {DEPOT} {MANIFEST}"
SUB = pathlib.Path("steamapps", "content", f"app_{APP}", f"depot_{DEPOT}")
WORK = "_preparo_grandchase"
NEED = 14 << 30                 # pico medido durante a conversao, com folga
QUIET = 0x08000000 | 0x4000     # sem janela de console, prioridade abaixo do normal
PROC = [None]; STOP = [False]


class Problem(Exception):
    """Mensagem pronta para mostrar a pessoa."""


def version():
    return (DATA / "versao.txt").read_text("utf-8").strip()


def steam_folder():
    """Onde a Steam guarda o que o comando baixa, mesmo que ainda nao exista."""
    import winreg
    for root, key, name in ((winreg.HKEY_CURRENT_USER, r"Software\Valve\Steam", "SteamPath"), (winreg.HKEY_LOCAL_MACHINE, r"SOFTWARE\WOW6432Node\Valve\Steam", "InstallPath")):
        try:
            with winreg.OpenKey(root, key) as k: p = pathlib.Path(winreg.QueryValueEx(k, name)[0])
        except OSError: continue
        if p.is_dir(): return p / SUB
    return None


def locate(p):
    """Aceita a pasta certa ou qualquer uma acima dela."""
    p = pathlib.Path(p)
    for q in (p, p / f"depot_{DEPOT}", p / f"app_{APP}" / f"depot_{DEPOT}", p / "content" / f"app_{APP}" / f"depot_{DEPOT}", p / SUB):
        if (q / "Stage").is_dir() and (q / "Texture").is_dir(): return q
    return None


def identify(p):
    """Confere se e a versao certa e se o download terminou. Devolve a pasta."""
    d = locate(p)
    if d is None: raise Problem(f"Não achei o jogo nessa pasta. Escolha a pasta depot_{DEPOT}, criada pela Steam quando o download termina.")
    want = json.loads((DATA / "depot.json").read_text("utf-8")); miss = []; diff = []
    for rel, size in want.items():
        f = d / rel
        if not f.is_file(): miss.append(rel)
        elif f.stat().st_size != size: diff.append(rel)
    if len(diff) > 20: raise Problem("Esse é o GrandChase, mas em outra versão. O port usa a versão de 2022, que só vem pelo comando do passo 1.")
    if miss or diff:
        n = len(miss) + len(diff)
        raise Problem(f"O download parece incompleto: {n} de {len(want)} arquivos faltam ou estão pela metade. Espere a Steam avisar que terminou, ou repita o comando do passo 1.")
    return str(d)


def check_out(p):
    """O preparo grava dezenas de milhares de arquivos: so no disco do computador."""
    root = os.path.splitdrive(os.path.abspath(p))[0] + "\\"; fs = ctypes.create_unicode_buffer(64)
    ok = ctypes.windll.kernel32.GetVolumeInformationW(root, None, 0, None, None, None, fs, 64)
    if not ok or ctypes.windll.kernel32.GetDriveTypeW(root) != 3 or fs.value != "NTFS":
        raise Problem("Escolha uma pasta no disco do computador, e não no cartão. No fim você copia o resultado para o cartão.")
    if len(os.path.abspath(p)) > 90: raise Problem("O caminho dessa pasta é longo demais para o Windows. Escolha uma mais curta, como C:\\GrandChase.")
    if any(ord(c) > 126 for c in os.path.abspath(p)): raise Problem("O caminho dessa pasta tem acento ou símbolo. Escolha uma sem acentos, como C:\\GrandChase.")
    return os.path.normpath(p)


def used(p):
    n = 0
    for dp, dn, fn in os.walk(p):
        dn[:] = [d for d in dn if not os.path.isjunction(os.path.join(dp, d))]
        for f in fn:
            try: n += os.path.getsize(os.path.join(dp, f))
            except OSError: pass
    return n


def unlink_game(work):
    """Remove so o atalho para a pasta da Steam, nunca o que ha dentro dela."""
    g = work / "game_data"
    if os.path.isjunction(g): os.rmdir(g)
    if os.path.lexists(g): raise Problem("Não consegui soltar a pasta da Steam. Reinicie o computador e tente de novo.")


def clean(work):
    if work.is_dir():
        unlink_game(work)
        shutil.rmtree(work, ignore_errors=True)


def run(work, args, line):
    """Roda um passo com o Python que vem junto e entrega cada linha escrita por ele."""
    p = PROC[0] = subprocess.Popen([str(work / "py" / "python.exe"), "-B", "-X", "utf8", *args], cwd=work, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                   text=True, encoding="utf-8", errors="replace", creationflags=QUIET)
    last = []
    for l in p.stdout:
        last = (last + [l.rstrip()])[-30:]; line(l.rstrip())
    rc = p.wait(); PROC[0] = None
    if STOP[0]: raise Problem("Você parou o preparo. Para continuar de onde parou, comece de novo com a mesma pasta de destino.")
    return rc, last


def stop():
    STOP[0] = True; p = PROC[0]
    if p: subprocess.run(["taskkill", "/T", "/F", "/PID", str(p.pid)], creationflags=QUIET, capture_output=True)


def generate(game, out, cores, step=lambda pct, text: None):
    STOP[0] = False; step(0, "Conferindo a sua cópia"); game = identify(game); out = pathlib.Path(check_out(out)); work = out / WORK
    ports = out if out.name.lower() == "ports" else out / "ports"; dest = ports / "gcgame"
    if not out.is_dir(): raise Problem("A pasta de destino não existe. Escolha outra.")
    mark = work / "versao.txt"
    if work.exists() and (not mark.is_file() or mark.read_text("utf-8") != version()): clean(work)
    free = shutil.disk_usage(out).free + (used(work) if work.exists() else 0)
    if free < NEED: raise Problem(f"Falta espaço: o preparo usa até {NEED >> 30} GB e há {free / (1 << 30):.1f} GB livres. No fim o jogo ocupa 3,5 GB, e o resto é apagado.")
    try:
        work.mkdir(parents=True, exist_ok=True)
        if not mark.is_file():
            step(1, "Preparando as ferramentas")
            for z in ("py.zip", "projeto.zip"):
                with zipfile.ZipFile(DATA / z) as f: f.extractall(work)
            mark.write_text(version(), "utf-8")
        unlink_game(work)
        import _winapi
        _winapi.CreateJunction(game, str(work / "game_data"))
        cost = json.loads((DATA / "tempos.json").read_text("utf-8")); total = sum(cost.values()) or 1; ran = [0.0]
        def pct(): return min(96, 2 + 94 * ran[0] / total)
        # 1) abrir os pacotes
        n = [0]
        def ex(l):
            m = re.match(r"(\S+)\s+\d+ arquivos  <- ", l)
            if m: n[0] += 1; ran[0] = cost["extrair"] * min(1, n[0] / 190); step(pct(), "Abrindo os pacotes do jogo")
        step(2, "Abrindo os pacotes do jogo"); rc, last = run(work, ["tools/extrair.py"], ex); bad = [l.strip() for l in last if re.match(r"  \S.*: ", l)]
        if rc and len([b for b in bad if "wmap9@us.dds" not in b]): raise Problem("Um pacote da sua cópia está com defeito: " + bad[0] + ". Repita o comando do passo 1 para baixar de novo.")
        ran[0] = cost["extrair"]
        # 2) converter
        names = {"stages_export": "Convertendo as fases e os monstros", "chars_export": "Convertendo os personagens", "moves_export": "Convertendo os golpes", "boxes_export": "Convertendo as roupas"}
        now = {"n": "", "t": 0.0, "i": 0}; fail = []
        order = json.loads((DATA / "ordem.json").read_text("utf-8")); now["n"] = order[0]
        def show(extra=""):
            k = "Convertendo as fases e os monstros" if now["i"] == 0 else names.get(now["n"], "Convertendo o resto do jogo"); step(pct(), f"{k} (passo {now['i'] + 1} de {len(order)}{extra})")
        def cv(l):
            m = re.match(r"\[(\d+)/\d+\] (\S+)(.*)", l)
            if not m: return
            i = int(m[1]); ran[0] = cost["extrair"] + sum(cost.get(order[k], 1) for k in range(min(i, len(order))))
            if "FALHOU" in m[3]: fail.append(m[2].rstrip(":"))
            now["i"] = min(i, len(order) - 1); now["n"] = order[now["i"]]; show()
        import threading; alive = [True]
        def peek():     # o primeiro passo demora: mostra em que fase esta
            log = work / "build" / "logs" / "stages_export.log"; base = ran[0]
            while alive[0] and now["i"] == 0:
                time.sleep(2)
                try: t = log.read_text("utf-8", "replace")
                except OSError: continue
                a = re.findall(r"(monstros|estagios) (\d+)/(\d+)", t)
                if a and now["i"] == 0:
                    k, x, y = a[-1]; f = 0.15 + 0.85 * int(x) / int(y) if k == "estagios" else 0.15 * int(x) / int(y)
                    ran[0] = base + f * cost.get("stages_export", 1); step(pct(), f"Convertendo {'as fases' if k == 'estagios' else 'os monstros'} ({x} de {y})")
        show(); threading.Thread(target=peek, daemon=True).start()
        try: rc, last = run(work, ["tools/converter.py", "--continuar", "--sem-copia", "--nucleos", str(cores)], cv)
        finally: alive[0] = False
        if not any(re.search(r"Tudo certo|Falharam \d+", l) for l in last): raise Problem("A conversão parou no meio: " + (last[-1] if last else "sem mensagem") + f". Detalhes em {work / 'build' / 'logs'}.")
        if fail:
            keep = out / "erros_do_preparo"; shutil.copytree(work / "build" / "logs", keep, dirs_exist_ok=True)
            raise Problem(f"{len(fail)} passo(s) da conversão falharam: {', '.join(fail[:6])}. O motivo está na pasta {keep}. Tentar de novo refaz só esses passos.")
        # 3) juntar
        step(96, "Montando a pasta do jogo"); src = work / "build" / "game"; k = 0
        for dp, dn, fn in os.walk(src):
            to = dest / os.path.relpath(dp, src); to.mkdir(parents=True, exist_ok=True)
            for f in fn:
                if f.endswith((".tmp", ".log", ".part")): continue
                os.replace(os.path.join(dp, f), to / f); k += 1      # save.txt e os botoes escolhidos nao existem em src: ficam como estao
                if k % 500 == 0: step(96 + min(2, k / 20000), "Montando a pasta do jogo")
        with lzma.open(DATA / "esperado.xz", "rt", encoding="utf-8") as f: miss = [l for l in f.read().split("\n") if l and not (dest / l).is_file()]
        if miss: raise Problem(f"Faltaram {len(miss)} arquivos no resultado, por exemplo {miss[0]}. Tente de novo; se repetir, avise na página do projeto.")
        for f in ("gcgame", "LEIA-ME.txt"): shutil.copyfile(DATA / f, dest / f)
        shutil.copyfile(DATA / "GrandChase.sh", ports / "GrandChase.sh")
        step(99, "Apagando os arquivos temporários"); clean(work); shutil.rmtree(out / "erros_do_preparo", ignore_errors=True)
    except OSError as e:
        raise Problem(f"Não consegui gravar na pasta de destino ({e.strerror or e}). Veja se há espaço e se o antivírus não bloqueou.")
    finally:
        if work.is_dir():
            try: unlink_game(work)
            except (Problem, OSError): pass
    step(100, "Pronto")
    return {"ports": str(ports), "kept_save": (dest / "save.txt").exists(), "files": k}
