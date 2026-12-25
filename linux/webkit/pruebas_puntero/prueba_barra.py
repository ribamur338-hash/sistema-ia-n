# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""prueba_barra.py wk5|wk6 FOTO [--disco]: abre b,c,d,e,a.html en QEMU y prueba rueda, arrastre y clic de nuestra barra."""
import sys,subprocess,threading,time,socket,http.server,functools
S=sys.argv[4] if len(sys.argv)>4 else sys.argv[3]; nav,foto=sys.argv[1:3]; R=[]
class H(http.server.SimpleHTTPRequestHandler):
    def log_message(s,*a): pass
    def do_GET(s):
        if s.path.startswith('/r?'): R.append(s.path[3:].rsplit('&t=',1)[0]); s.send_response(204); s.end_headers()
        else: super().do_GET()
srv=http.server.ThreadingHTTPServer(('127.0.0.1',8123),functools.partial(H,directory=S+'/pag')); threading.Thread(target=srv.serve_forever,daemon=True).start()
q=subprocess.Popen([sys.executable,'-u','-X','utf8','medir.py',f'linux WKRED=1 {nav} http://192.168.1.1:8123/b.html','--s','42','--imagen',S+'/t_nuevo.img']+(['--disco'] if '--disco' in sys.argv else []),stdout=subprocess.PIPE,encoding='utf-8',errors='replace')
L=[]
threading.Thread(target=lambda:[L.append(l.rstrip()) for l in q.stdout],daemon=True).start()
def o(*cs,p=.12):
    for c in cs:
        with socket.create_connection(('127.0.0.1',55557)) as m: m.sendall((c+'\n').encode()); time.sleep(p)
def y(): return [x for x in R if x.startswith('a&')][-1].split('&y=')[1] if any(x.startswith('a&') for x in R) else '?'
t=time.time()
while time.time()-t<100 and not any(x.startswith('a&') for x in R): time.sleep(.2)
for n in 'bcdea': print(next((x for x in R if x.startswith(n+'&')),n+' NO LLEGA'))
if any(x.startswith('a&') for x in R):
    o(f'screendump {foto} -f png',p=1)
    print('inicio y',y())
    o('mouse_move 0 0 -1','mouse_move 0 0 -1',p=.5); time.sleep(1.8); print('rueda y',y())
    o(*['mouse_move 100 -100']*16,p=.05); o('mouse_move -6 90','mouse_move 0 10'); time.sleep(.3)
    o('mouse_button 1',p=.3); o(*['mouse_move 0 40']*5); o('mouse_button 0'); time.sleep(1.8); print('arrastre y',y())
    o(*['mouse_move 0 100']*9,p=.05); time.sleep(.3); o('mouse_move 0 -30'); o('mouse_button 1',p=.2); o('mouse_button 0'); time.sleep(1.8); print('clic debajo y',y())
else: print('\n'.join(L[-25:]))
q.wait(); print('EXCEPCION' if any('EXCEP' in l for l in L) else 'sin excepciones')
