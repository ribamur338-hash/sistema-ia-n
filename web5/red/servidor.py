# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Serves a folder of the Lenovo to RED.MOD over plain HTTP, read only.

  servidor.py CARPETA [--puerto 8080]

In the HP:  red bajar http://192.168.1.41:8080/ARCHIVO NOMBRE
Every answer carries Content-Length and X-SHA256, so the HP keeps the file only if every byte
arrived as it is here. Hashes are kept in huellas.json, next to this script, and recomputed when
a file's size or date changes. Nothing is written in the served folder.
"""
import argparse, hashlib, json, os, sys, threading, time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import unquote

CACHE = Path(__file__).resolve().parent / 'huellas.json'
LOCK = threading.Lock()


def load():
    try:
        return json.loads(CACHE.read_text())
    except (OSError, ValueError):
        return {}


def sha256(path):
    st = path.stat()
    key = str(path)
    with LOCK:
        cache = load()
        hit = cache.get(key)
        if hit and hit['bytes'] == st.st_size and hit['mtime'] == st.st_mtime:
            return hit['sha256']
    print(f'calculando la huella de {path.name} ({st.st_size >> 20} MiB)...', flush=True)
    h, t = hashlib.sha256(), time.time()
    with path.open('rb') as f:
        while b := f.read(8 << 20):
            h.update(b)
    digest = h.hexdigest()
    print(f'  {digest} en {time.time() - t:.0f} s', flush=True)
    with LOCK:
        cache = load()
        cache[key] = {'bytes': st.st_size, 'mtime': st.st_mtime, 'sha256': digest}
        CACHE.write_text(json.dumps(cache, indent=1))
    return digest


class Handler(BaseHTTPRequestHandler):
    root: Path
    protocol_version = 'HTTP/1.1'

    def target(self):
        rel = unquote(self.path.split('?', 1)[0]).lstrip('/')
        p = (self.root / rel).resolve()
        if p != self.root and self.root not in p.parents:
            return None
        return p if p.is_file() else None

    def answer(self, body):
        p = self.target()
        if not p:
            self.send_error(404, 'no existe')
            return
        size = p.stat().st_size
        digest = sha256(p)
        self.send_response(200)
        self.send_header('Content-Type', 'application/octet-stream')
        self.send_header('Content-Length', str(size))
        self.send_header('X-SHA256', digest)
        self.send_header('Connection', 'close')
        self.end_headers()
        if not body:
            return
        t, sent = time.time(), 0
        with p.open('rb') as f:
            while b := f.read(1 << 20):
                self.wfile.write(b)
                sent += len(b)
        dt = max(time.time() - t, 1e-6)
        print(f'{self.client_address[0]} {p.name}: {sent >> 20} MiB en {dt:.1f} s, {sent / dt / 1048576:.1f} MiB/s', flush=True)

    def do_GET(self):
        try:
            self.answer(True)
        except (ConnectionError, OSError) as e:
            print(f'{self.client_address[0]}: corte ({e})', flush=True)
        self.close_connection = True

    def do_HEAD(self):
        self.answer(False)
        self.close_connection = True


def main():
    a = argparse.ArgumentParser()
    a.add_argument('carpeta')
    a.add_argument('--puerto', type=int, default=8080)
    a.add_argument('--ip', default='0.0.0.0')
    o = a.parse_args()
    root = Path(o.carpeta).resolve()
    if not root.is_dir():
        sys.exit(f'no es una carpeta: {root}')
    Handler.root = root
    s = ThreadingHTTPServer((o.ip, o.puerto), Handler)
    print(f'Sirviendo {root} en el puerto {o.puerto} (solo lectura). Ctrl+C para parar.', flush=True)
    for f in sorted(root.iterdir()):
        if f.is_file():
            print(f'  {f.name}  {f.stat().st_size >> 20} MiB')
    s.serve_forever()


if __name__ == '__main__':
    main()
