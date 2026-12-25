# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""El navegador (wk3) en QEMU con WHPX: cada línea de la consola con su segundo. El disco se hace una vez.
  medir.py "linux WKRED=1 wk3 URL" [--s SEGUNDOS] [--acel tcg|whpx] [--foto F.png] [--disco] [--mon "orden;orden"]"""
import struct, subprocess, sys, time, socket
from pathlib import Path
L = Path(__file__).resolve().parents[1]; P = L.parent.parent
sys.path.insert(0, str(L.parent / 'web5/servicio')); import parche
a = sys.argv[1:]
def op(n, d=None):
    if n not in a: return d
    i = a.index(n); v = a[i + 1]; del a[i:i + 2]; return v
nuevo = '--disco' in a; a = [x for x in a if x != '--disco']
s, acel, foto, mon, mem, imagen = float(op('--s', 60)), op('--acel', 'whpx'), op('--foto'), op('--mon'), op('--m', '3G'), op('--imagen', str(P / 'SystemAI_NUCLEO2.img'))
son = op('--son')   # a WAV with what the speakers play
W = L / 'prueba'; D = W / 'wk_disco.raw'; log = W / 'wk_e9.log'
img = bytearray(Path(imagen).read_bytes()); PACK = 0x9000 * 512
n = struct.unpack_from('<I', img, PACK + 8)[0]
pack = parche.build([(x, (a[0].replace('|', '\n') + '\n').encode() if x == b'ARRANQUE' else d) for x, d in parche.parse(bytes(img[PACK:PACK + n]))])
img[PACK:PACK + len(pack)] = pack
if nuevo or not D.exists():
    (W / 'wk_sis.img').write_bytes(img)
    f = [x for x in (L / 'webkit/lista.txt').read_text().split('\n') if x.strip()]
    subprocess.run([sys.executable, str(L.parent / 'web5/scripts/disco_datos.py'), str(W / 'wk_sis.img'), str(D), '4', '@' + str(L / 'webkit/lista.txt')], check=True, capture_output=True)
    (W / 'wk_sis.img').unlink()
else:
    with D.open('r+b') as f: part = f.read(512)[0x1CE:0x1DE]; img[0x1CE:0x1DE] = part; f.seek(0); f.write(img)
log.unlink(missing_ok=True)
cpu = ['-accel', 'whpx,kernel-irqchip=off', '-cpu', 'host'] if acel == 'whpx' else ['-cpu', 'Haswell-noTSX']
q = subprocess.Popen([r'C:\Program Files\qemu\qemu-system-x86_64.exe', '-machine', 'q35', *cpu, '-m', mem, '-display', 'none', '-debugcon', f'file:{log}', '-no-reboot', '-snapshot', '-object', f'filter-dump,id=fd,netdev=n0,file={W / "red.pcap"}', '-chardev', f'file,id=pf,path={W / "perfil.bin"}', '-device', 'isa-debugcon,iobase=0xea,chardev=pf',
    '-drive', f'file={D},format=raw,if=none,id=d0', '-device', 'ide-hd,drive=d0,bus=ide.0', '-netdev', 'user,id=n0,net=192.168.1.0/24,host=192.168.1.1,dhcpstart=192.168.1.100',
    '-device', 'e1000,netdev=n0', *(['-audiodev', f'wav,id=a0,path={son}', '-device', 'intel-hda', '-device', 'hda-duplex,audiodev=a0'] if son else []), '-device', 'qemu-xhci,id=x0', '-device', 'usb-kbd,bus=x0.0', '-device', 'usb-mouse,bus=x0.0', '-monitor', 'tcp:127.0.0.1:55557,server,nowait'], stderr=subprocess.PIPE)
def orden(c):
    with socket.create_connection(('127.0.0.1', 55557)) as m: m.sendall((c + '\n').encode()); time.sleep(0.5)
t0 = time.time(); at = 0; rest = ''
sys.stdout.reconfigure(encoding='utf-8', errors='replace')
while time.time() - t0 < s and q.poll() is None:
    time.sleep(0.05)
    if not log.exists(): continue
    with log.open('rb') as f: f.seek(at); b = f.read()
    at += len(b); rest += b.decode('latin-1')
    *ls, rest = rest.split('\n')
    for l in ls: print(f'{time.time() - t0:6.1f} {l.rstrip()}')
    if mon and 'cuadro' in ''.join(ls): [orden(c) if c[0] != '~' else time.sleep(float(c[1:])) for c in mon.split(';')]
if rest: print('       ' + rest)
if q.poll() is not None: print('QEMU acaba', q.returncode, q.stderr.read()[-600:].decode('latin-1'))
else:
    if foto: orden(f'screendump {foto} -f png'); time.sleep(1.5)
    q.kill()
