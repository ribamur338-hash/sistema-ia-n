# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""mide.py IMAGEN NAVEGADOR URL SEG FOTO: mueve el raton mientras la pagina trabaja; saca las cuentas del puntero."""
import sys,subprocess,threading,time,socket,http.server,functools
S=sys.argv[0].rsplit('/',1)[0]; img,nav,url,seg,foto=sys.argv[1:6]
class H(http.server.SimpleHTTPRequestHandler):
    def log_message(s,*a): pass
srv=http.server.ThreadingHTTPServer(('127.0.0.1',8123),functools.partial(H,directory=S+'/pag')); threading.Thread(target=srv.serve_forever,daemon=True).start()
q=subprocess.Popen([sys.executable,'-u','-X','utf8','linux/webkit/medir.py',f'linux {nav} {url}','--imagen',img,'--s',seg,'--foto',foto],stdout=subprocess.PIPE,encoding='utf-8',errors='replace'); L=[]
def mueve():
    time.sleep(3); i=0
    while q.poll() is None:
        try:
            with socket.create_connection(('127.0.0.1',55557),timeout=2) as m:
                for _ in range(60): i+=1; m.sendall(f'mouse_move {6 if i//80%2==0 else -6} {3 if i//50%2==0 else -3}\n'.encode()); time.sleep(.02)
        except OSError: time.sleep(.3)
threading.Thread(target=mueve,daemon=True).start()
for l in q.stdout: L.append(l.rstrip())
print('==',nav); print('\n'.join(l[:170] for l in L if any(x in l for x in('puntero','LARGA','EXCEP','terminada','cuadro','fallo'))) or '\n'.join(L[-10:]))
