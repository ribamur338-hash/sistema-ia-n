# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Velocidad de JavaScript en el navegador: js_vel.py IMAGEN "VARIABLES" """
import http.server, threading, subprocess, sys
from pathlib import Path
AQ = Path(__file__).resolve().parent
PAG = b"""<!doctype html><body><script>
function fib(n){return n<2?n:fib(n-1)+fib(n-2)}
function m(n,f){let t=performance.now();f();return n+'='+Math.round(performance.now()-t)}
onload=()=>setTimeout(()=>{let r=[m('fib32',()=>fib(32)),m('bucle',()=>{let s=0;for(let i=0;i<5e7;i++)s=(s+i*3)|0;return s}),m('objetos',()=>{let a=[];for(let i=0;i<5e5;i++)a.push({x:i,y:''+i});a.sort((p,q)=>q.x-p.x);return a.length}),m('dom',()=>{for(let i=0;i<20000;i++){let d=document.createElement('p');d.textContent=i;document.body.appendChild(d)}document.body.offsetHeight})];new Image().src='/r?'+r.join('&')},500)</script>"""
fin = threading.Event()
class H(http.server.BaseHTTPRequestHandler):
    def do_GET(s):
        if s.path.startswith('/r?'): print(sys.argv[2] or 'normal', s.path[3:], 'ms', flush=True); fin.set()
        s.send_response(200); s.send_header('Content-Type', 'text/html'); s.send_header('Content-Length', str(len(PAG))); s.end_headers(); s.wfile.write(PAG)
    def log_message(s, *a): pass
srv = http.server.ThreadingHTTPServer(('127.0.0.1', 8099), H); threading.Thread(target=srv.serve_forever, daemon=True).start()
subprocess.run([sys.executable, str(AQ / 'medir.py'), f'linux {sys.argv[2]} wk3 http://192.168.1.1:8099/', '--imagen', sys.argv[1], '--s', '28'], stdout=open(AQ.parent / 'prueba/js.txt', 'w'), stderr=subprocess.STDOUT)
if not fin.is_set(): print(sys.argv[2], 'sin respuesta')
