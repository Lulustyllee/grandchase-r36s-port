"""Gera dist/Preparador Grand Chase R36S.exe (Windows, precisa do PyInstaller). Antes: build_data.py preenche data/."""
import os, subprocess, sys
sys.exit(subprocess.call([sys.executable, "-m", "PyInstaller", "--noconfirm", "--clean", "--onefile", "--windowed", "--name", "Preparador Grand Chase R36S",
                          "--icon", "icon.ico", "--add-data", "data;data", "--add-data", "web;web", "app.py"], cwd=os.path.dirname(os.path.abspath(__file__))))
