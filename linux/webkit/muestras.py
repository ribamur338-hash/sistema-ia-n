# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Muestras del procesador mientras corre medir.py (monitor 55557): cada ~40 ms, RIP, CR3 y si está parado (HLT)."""
import socket, sys, time, re
s0, s1, sal = float(sys.argv[1]), float(sys.argv[2]), sys.argv[3]
t0 = time.time(); m = None
while m is None:
    try: m = socket.create_connection(('127.0.0.1', 55557), 1)
    except OSError: time.sleep(0.2)
m.settimeout(2); t1 = time.time(); time.sleep(max(0, s0 - (time.time() - t1)))
def lee():
    b = b''
    while not b.rstrip().endswith(b'(qemu)'): b += m.recv(65536)
    return b.decode('latin-1')
lee(); out = open(sal, 'w')
while time.time() - t1 < s1:
    m.sendall(b'info registers\n'); r = lee()
    g = lambda p: (re.search(p, r) or [0, '?'])[1]
    out.write(f'{time.time()-t1:.2f} {g("RIP=([0-9a-f]+)")} {g("CR3=([0-9a-f]+)")} {g("HLT=([0-9])")} {g("FS =0000 ([0-9a-f]+)")}\n'); time.sleep(0.02)
