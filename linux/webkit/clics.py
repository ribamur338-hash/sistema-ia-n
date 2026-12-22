# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Clics y barra de direcciones en QEMU: pagina propia en el Lenovo (192.168.1.1 desde QEMU) que avisa de cada clic.
   clics.py IMAGEN      Escribe cuando se manda cada cosa y cuando llega a la pagina."""
import http.server, threading, time, socket, subprocess, sys
from pathlib import Path
AQ = Path(__file__).resolve().parent; t0 = time.time(); V = []; reloj = lambda: time.time() - t0
PAG = b"""<!doctype html><title>clics</title><body style='margin:0;height:3000px;background:#cde'><input id=q style='position:fixed;left:40px;top:40px;width:400px;font-size:30px'>
<script>let n=0;function av(x){new Image().src='/av?'+x+'&'+(n++)}
addEventListener('mousedown',e=>av('baja_'+e.clientX+'_'+e.clientY));addEventListener('click',e=>av('clic_'+e.target.tagName));q.oninput=e=>av('texto_'+q.value);onload=()=>av('lista')
if(location.search=='?carga')setInterval(()=>{let t=Date.now();while(Date.now()-t<150);},160)</script>"""
class H(http.server.BaseHTTPRequestHandler):
    def do_GET(s):
        V.append((reloj(), s.path)); print(f'{reloj():6.2f} llega {s.path}', flush=True)
        s.send_response(200); s.send_header('Content-Type', 'text/html'); s.send_header('Content-Length', str(len(PAG))); s.end_headers(); s.wfile.write(PAG)
    def log_message(s, *a): pass
srv = http.server.ThreadingHTTPServer(('127.0.0.1', 8099), H); threading.Thread(target=srv.serve_forever, daemon=True).start()
q = subprocess.Popen([sys.executable, str(AQ / 'medir.py'), f'linux wk3 http://192.168.1.1:8099/{sys.argv[2] if len(sys.argv) > 2 else ""}', '--imagen', sys.argv[1], '--s', '45'], stdout=open(AQ.parent / 'prueba/clics.txt', 'w'), stderr=subprocess.STDOUT)
def espera(x, s):
    f = reloj() + s
    while reloj() < f:
        if any(x in v[1] for v in V): return 1
        time.sleep(.05)
    print('NO LLEGA', x); return 0
m = None
def o(c): print(f'{reloj():6.2f} manda {c}', flush=True); m.sendall((c + '\n').encode()); time.sleep(.12)
def clic(): o('mouse_button 1'); o('mouse_button 0')
if espera('lista', 40):
    m = socket.create_connection(('127.0.0.1', 55557)); time.sleep(1)
    for _ in range(8): o('mouse_move -100 -100')
    for _ in range(2): o('mouse_move 45 45')
    time.sleep(.5); clic(); time.sleep(2); clic(); time.sleep(2)
    for k in 'hola': o('sendkey ' + k)
    time.sleep(3)
q.wait(); print('avisos:', sum('clic_' in v[1] for v in V), 'clics,', sum('texto_' in v[1] for v in V), 'letras')
