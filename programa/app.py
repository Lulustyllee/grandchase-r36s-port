"""Janela do preparador: um servidor local que so este computador acessa, aberto como aplicativo."""
import ctypes, http.server, json, os, pathlib, secrets, subprocess, sys, tempfile, threading, time, webbrowser
import core

TOKEN = secrets.token_urlsafe(18)
STATE = {"game": None, "steam": None, "command": core.COMMAND, "out": None, "pct": 0, "text": "", "left": "", "busy": False, "error": None, "result": None}
GONE = 300      # segundos sem sinal da janela: ela foi fechada (em segundo plano o navegador so da sinal uma vez por minuto)
BEAT = [time.time() + 40]
LOCK = threading.Lock()
WEB = core.HERE / "web"


def dialog(kind):
    if os.environ.get("PREP_TEST"):      # testes: "jogo|pasta|arquivo que recebe o endereco|nucleos"
        return os.environ["PREP_TEST"].split("|")[kind != "game"]
    import tkinter
    from tkinter import filedialog
    r = tkinter.Tk(); r.withdraw(); r.attributes("-topmost", True)
    try:
        first = STATE["steam"] or ""
        while first and not os.path.isdir(first): first = os.path.dirname(first) if os.path.dirname(first) != first else ""
        return filedialog.askdirectory(parent=r, title="Escolha a pasta depot_" + core.DEPOT if kind == "game" else "Escolha onde preparar o jogo", mustexist=kind == "game",
                                       initialdir=first if kind == "game" else None)
    finally:
        r.destroy()


def run(o):
    t0, p0 = time.time(), [None]
    ctypes.windll.kernel32.SetThreadExecutionState(0x80000001)      # nao deixa o computador dormir no meio
    def step(p, t):
        left = ""
        if p > 6:
            if p0[0] is None: p0[0] = (time.time(), p)
            dt, dp = time.time() - p0[0][0], p - p0[0][1]
            if dt > 60 and dp > 1: m = dt / dp * (100 - p) / 60; left = "falta menos de 1 minuto" if m < 1 else f"faltam cerca de {round(m)} minutos" if m >= 1.5 else "falta cerca de 1 minuto"
        STATE.update(pct=p, text=t, left=left)
    n = os.cpu_count() or 2
    t = os.environ.get("PREP_TEST", "").split("|")
    if len(t) > 3: n = 2 * int(t[3])      # testes: numero de nucleos
    try:
        STATE["result"] = core.generate(STATE["game"], STATE["out"], 1 if o.get("cores") == "low" else max(1, n // 2), step)
    except core.Problem as e:
        STATE["error"] = str(e)
    except (Exception, SystemExit) as e:
        STATE["error"] = f"Algo deu errado: {type(e).__name__}: {e}"
    finally:
        STATE["busy"] = False


class H(http.server.BaseHTTPRequestHandler):
    def log_message(self, *a): pass

    def send(self, body, kind="application/json", code=200):
        body = body if isinstance(body, bytes) else json.dumps(body, ensure_ascii=False).encode()
        self.send_response(code)
        for k, v in (("Content-Type", kind + "; charset=utf-8"), ("Content-Length", str(len(body))), ("Cache-Control", "no-store"),
                     ("Content-Security-Policy", "default-src 'self' 'unsafe-inline'; img-src 'self' data:; frame-ancestors 'none'")):
            self.send_header(k, v)
        self.end_headers(); self.wfile.write(body)

    def do_GET(self):
        if self.path == "/?t=" + TOKEN:
            return self.send((WEB / "index.html").read_bytes().replace(b"@TOKEN@", TOKEN.encode()), "text/html")
        self.send(b"", "text/plain", 404)

    def do_POST(self):
        if self.headers.get("X-Token") != TOKEN:
            return self.send({}, code=403)
        o = json.loads(self.rfile.read(int(self.headers.get("Content-Length") or 0)) or b"{}")
        BEAT[0] = time.time()
        try:
            self.send(self.act(self.path, o))
        except core.Problem as e:
            self.send({"error": str(e)})

    def act(self, path, o):
        if path == "/state":
            return STATE
        if path == "/found":        # o download ja esta no lugar padrao da Steam?
            if not STATE["game"] and STATE["steam"] and os.path.isdir(STATE["steam"]):
                STATE["game"] = core.identify(STATE["steam"])
        elif path == "/steam":
            os.startfile({"store": "steam://store/" + core.APP, "console": "steam://open/console"}[o.get("go")])
        elif path == "/stop" and STATE["busy"]:
            core.stop()
        elif path == "/game":
            p = dialog("game")
            if p:
                STATE["game"] = None
                STATE["game"] = core.identify(p)
        elif path == "/out":
            p = dialog("out")
            if p:
                STATE["out"] = core.check_out(p)
        elif path == "/make":
            with LOCK:
                if STATE["busy"]:
                    return STATE
                if not STATE["game"] or not STATE["out"]:
                    raise core.Problem("Escolha a pasta do jogo e a de destino.")
                STATE.update(busy=True, error=None, result=None, pct=0, left="", text="Começando")
            threading.Thread(target=run, args=(o,), daemon=True).start()
        elif path == "/reset" and not STATE["busy"]:
            STATE.update(result=None, error=None, pct=0, text="")
        elif path == "/open" and STATE["result"]:
            os.startfile(STATE["result"]["ports"])
        elif path == "/bye":
            BEAT[0] = time.time() - GONE + 5      # recarregar a pagina volta a dar sinal
        return STATE


def window(url):
    if os.environ.get("PREP_TEST"):
        pathlib.Path(os.environ["PREP_TEST"].split("|")[2]).write_text(url); return
    import winreg
    for exe in ("msedge.exe", "chrome.exe", "brave.exe"):
        for root in (winreg.HKEY_LOCAL_MACHINE, winreg.HKEY_CURRENT_USER):
            try:
                p = winreg.QueryValue(root, rf"SOFTWARE\Microsoft\Windows\CurrentVersion\App Paths\{exe}").strip('"')
            except OSError:
                continue
            if os.path.isfile(p):
                prof = os.path.join(tempfile.gettempdir(), "preparador_gc_perfil")
                subprocess.Popen([p, "--app=" + url, "--window-size=1080,860", "--user-data-dir=" + prof, "--no-first-run", "--no-default-browser-check"])
                return
    webbrowser.open(url)


def main():
    s = http.server.ThreadingHTTPServer(("127.0.0.1", 0), H)
    p = core.steam_folder(); STATE["steam"] = str(p) if p else None
    threading.Thread(target=s.serve_forever, daemon=True).start()
    window(f"http://127.0.0.1:{s.server_port}/?t={TOKEN}")
    while time.time() - BEAT[0] < GONE:      # fecha sozinho depois que a janela some
        time.sleep(1)
    if STATE["busy"]:
        core.stop()
        while STATE["busy"]: time.sleep(0.2)


if __name__ == "__main__":
    main()
