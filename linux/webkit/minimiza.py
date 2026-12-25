# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""El navegador abierto desde las lamas (Internet > alternativo), minimizado con el raton y traido de vuelta, en QEMU.
   Antes: hacer_wk.sh -DPRUEBA='"URL"' y despues hacer_wk.sh otra vez.   minimiza.py IMAGEN FOTOS(prefijo) SON.wav [SEGUNDOS]"""
import subprocess, sys, threading, time, socket
from pathlib import Path
AQ = Path(__file__).resolve().parent; seg = sys.argv[4] if len(sys.argv) > 4 else '75'
q = subprocess.Popen([sys.executable, '-u', '-X', 'utf8', str(AQ / 'medir.py'), 'ia|interfaz', '--imagen', sys.argv[1], '--disco', '--s', seg, '--son', sys.argv[3]], stdout=subprocess.PIPE, encoding='utf-8', errors='replace')
L = []; t0 = time.time()
def lee():
    for l in q.stdout: L.append(l.rstrip()); (print(l.rstrip()[:200], flush=True) if any(x in l for x in ('minimiz', 'vuelve', 'VIDEO', 'acceso', 'hecho', 'senal', 'lamas', 'fin]', 'EXCEP', 'cuadro ', 'terminado')) else 0)
threading.Thread(target=lee, daemon=True).start()
def espera(x, s, d=0):
    f = time.time() + s
    while time.time() < f:
        if any(x in l for l in L[d:]): return 1
        time.sleep(.1)
    print('NO LLEGA', x, flush=True); return 0
def o(*cs, p=.12):
    for c in cs:
        with socket.create_connection(('127.0.0.1', 55557)) as m: m.sendall((c + '\n').encode()); time.sleep(p)
def k(*t):
    for x in t: o('sendkey ' + x, p=.35)
def clic(): time.sleep(.3); o('mouse_button 1', p=.2); o('mouse_button 0', p=.4)
def foto(n): o(f'screendump {sys.argv[2]}{n}.png -f png', p=1)
f = time.time() + 40
while time.time() < f:
    try: socket.create_connection(('127.0.0.1', 55557)).close(); break
    except OSError: time.sleep(.3)
time.sleep(9); k('f4'); time.sleep(1.5); k('right', 'right', 'down', 'down', 'ret')
if espera('VIDEO', 45):
    time.sleep(6); o(*['mouse_move 100 -100'] * 14, 'mouse_move -49 17'); clic(); print('minimiza', round(time.time() - t0, 1), flush=True)
    if espera('minimizado', 5):
        time.sleep(3); k('left'); foto(1); k('esc'); time.sleep(1); k('f1'); time.sleep(5); k('f4'); time.sleep(2.5)
        o(*['mouse_move -100 100'] * 14, 'mouse_move 100 0', 'mouse_move 100 0', 'mouse_move 90 -15'); clic(); espera('wk: vuelve', 5); time.sleep(3); foto(2); k('f12'); time.sleep(2); foto(3)
q.wait()
