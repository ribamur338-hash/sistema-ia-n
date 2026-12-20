# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""qemu.py IMAGEN DISCO nuevo|sigue : arranca IMAGEN con un disco de datos de 4090 archivos (formato antiguo) y habla con
ella por el servicio (puerto 8799, para que no llame el HP) y la consola (registro). Borrar el disco despues: lleva la clave."""
import subprocess, sys, time, socket, struct, hashlib, os, re
from pathlib import Path
Q = 'C:/Program Files/qemu/'; R = Path(__file__).resolve().parent; W = R.parents[3]; N = R.parents[2]
img, disk, how = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3]; T = disk.parent; PORT = 8799
LEN = [sys.executable, str(W / 'web5/servicio/lenovo.py')]
def dummy(i): return (f'archivo de prueba {i}\n' * (1 + i % 60)).encode()
def dname(i): return f'Prueba/grupo{i % 9}/f{i}.txt'
SEC = 4 * 1024**3 // 512
if how == 'nuevo':
    files = [(dname(i), dummy(i)) for i in range(int(os.environ.get('CUANTOS', '3850')))]
    for l in (W / 'linux/tcc_disco.txt').read_text('utf-8').splitlines():
        if l.strip():
            n = l.strip(); p = W / 'linux/tcc_disco' / n; files.append((n, p.read_bytes() or b' '))
    files = files[:4090]; i = 3850
    for l in os.environ.get('EXTRA', '').split('|'):
        if l: o, _, n = l.rpartition('='); files.append((n, Path(o).read_bytes()))
    while 'CUANTOS' not in os.environ and len(files) < 4090: files.append((dname(i), dummy(i))); i += 1
    lba = 65536 + 2048; ent = b''
    with disk.open('wb') as f:
        for n, d in files:
            f.seek(lba * 512); f.write(d); ent += n.encode().ljust(96, b'\0') + struct.pack('<QQI', lba, len(d), 1).ljust(32, b'\0'); lba += (len(d) + 511) // 512
        f.seek((65536 + 8) * 512); f.write(ent); f.seek(65536 * 512); f.write(struct.pack('<QQQ', 0x31304446494153, SEC, 1).ljust(512, b'\0')); f.seek(SEC * 512 - 1); f.write(b'\0')
sys.path.insert(0, str(W / 'web5/servicio')); import parche
b = bytearray(img.read_bytes()[:65536 * 512]); PACK = 0x9000 * 512
if os.environ.get('LISTA'):      # las ordenes que se ejecutan solas al arrancar, separadas por |
    ents = [(n, (os.environ['LISTA'].replace('|', '\n') + '\n').encode() if n == b'ARRANQUE' else d) for n, d in parche.parse(bytes(b[PACK:PACK + struct.unpack_from('<I', b, PACK + 8)[0]]))]
    pk = parche.build(ents); b[PACK:PACK + len(pk)] = pk
b[0x1CE:0x1DE] = bytes([0, 0, 0, 0, 0xDB, 0, 0, 0]) + struct.pack('<II', 65536, SEC - 65536); b[0x1FE:0x200] = b'\x55\xaa'
with disk.open('r+b') as f: f.write(b)
log = T / 'qemu.log'; log.write_bytes(b''); t0 = time.time()
lis = subprocess.Popen(LEN + ['escuchar', '--puerto', str(PORT)], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
q = subprocess.Popen([Q + 'qemu-system-x86_64.exe', '-machine', 'q35', '-cpu', 'max', '-smp', '2', '-m', '4096', '-display', 'none', '-no-reboot', '-debugcon', f'file:{log}', '-monitor', 'tcp:127.0.0.1:55559,server,nowait', '-device', 'qemu-xhci', '-device', 'usb-kbd', '-device', 'usb-mouse', '-drive', f'file={disk.as_posix()},format=raw,if=none,id=h', '-device', 'ide-hd,drive=h,bus=ide.0', '-netdev', 'user,id=n,net=192.168.1.0/24,host=192.168.1.1,dns=192.168.1.3', '-device', 'e1000,netdev=n', *os.environ.get('MAS', '').split()])
K = {' ': 'spc', '.': 'dot', ',': 'comma', '-': 'slash', '/': 'shift-7', ':': 'shift-dot', '_': 'shift-slash', '>': 'shift-less', '!': 'shift-1', '=': 'shift-0'}
def key(c): mon.send(f'sendkey {c} 30\n'.encode()); time.sleep(.09)
def con(l, wait=3):
    n = len(log.read_bytes())
    for c in l: key(K.get(c) or ('shift-' + c.lower() if c.isupper() else c))
    key('ret'); time.sleep(wait); t = log.read_bytes()[n:].decode('cp437', 'replace'); print(f'> {l}\n{t.strip()[-900:]}', flush=True); return t
def sv(*a):
    p = subprocess.run(LEN + list(a), capture_output=True, text=True, errors='replace', timeout=120); return (p.stdout + p.stderr).strip()
def get(n):
    o = T / 'leido.bin'; o.unlink(missing_ok=True); sv('leer', n, str(o)); return o.read_bytes() if o.exists() else None
def put(n, d): o = T / 'poner.bin'; o.write_bytes(d); return sv('poner', str(o), n)
try:
    mon = socket.create_connection(('127.0.0.1', 55559))
    def espera(n=90):
        for _ in range(n):
            h = sv('orden', 'hola')
            if 'Disco' in h: return h
            time.sleep(1)
        print('SIN SERVICIO', h, log.read_bytes().decode('cp437', 'replace')[-1500:]); sys.exit(1)
    print(espera().split('Modulos')[0]); exec(Path(sys.argv[4]).read_text('utf-8'))
finally:
    print('--- fin', round(time.time() - t0), 's'); q.kill(); lis.kill(); q.wait()
