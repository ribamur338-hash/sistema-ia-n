# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""QEMU test of LINUX.MOD: a copy of SystemAI_NUCLEO2.img whose boot list is the given console lines, a data disk
with the given files, and the debug console's text back (no screenshots).
  prueba_qemu.py "linux hola a b" [ARCHIVO[=NOMBRE] ...] [--s SEGUNDOS]"""
import struct, subprocess, sys, time
from pathlib import Path
H = Path(__file__).resolve().parent
P = H.parent.parent
sys.path.insert(0, str(H.parent / 'web5' / 'servicio')); import parche
W = H / 'prueba'; W.mkdir(exist_ok=True)
args = sys.argv[1:]; tras = 20
if '--tras' in args: i = args.index('--tras'); tras = int(args[i + 1]); del args[i:i + 2]
secs = 25; foto = None; mon = []; audio = []
if '--audio' in args: i = args.index('--audio'); audio = ['-audiodev', 'dsound,id=a0' if args[i + 1] == 'dsound' else f'wav,id=a0,path={args[i + 1]}', '-device', 'intel-hda', '-device', 'hda-duplex,audiodev=a0']; del args[i:i + 2]
if '--mon' in args: i = args.index('--mon'); mon = args[i + 1].split(';'); del args[i:i + 2]
if '--foto' in args: i = args.index('--foto'); foto = args[i + 1]; del args[i:i + 2]
if '--s' in args: i = args.index('--s'); secs = int(args[i + 1]); del args[i:i + 2]
lines, files = args[0], args[1:]
img = bytearray((P / 'SystemAI_NUCLEO2.img').read_bytes())
PACK = 0x9000 * 512
n = struct.unpack_from('<I', img, PACK + 8)[0]
entries = parche.parse(bytes(img[PACK:PACK + n]))
entries = [(a, (lines.replace('|', '\n') + '\n').encode() if a == b'ARRANQUE' else d) for a, d in entries]
def slotted(entries, slot=65536, room=0):
    at = (64 + 20 * len(entries) + slot - 1) // slot * slot
    table, blob = b'', b''
    for name, data in entries:
        table += name.ljust(12, b'\0') + struct.pack('<II', at + len(blob), len(data))
        blob += data + bytes((len(data) + max(room, min(len(data) // 4, 0x40000)) + slot - 1) // slot * slot - len(data))
    body = table + bytes(at - 64 - len(table)) + blob
    return struct.pack('<QIII', parche.PACK_MAGIC, 64 + len(body), parche.fnv(body), len(entries)).ljust(64, b'\0') + body
pack = parche.build(entries)   # 2026-12-19: with slots the pack no longer fits ("Paquete: 0 modulos")
img[PACK:PACK + len(pack)] = pack
(W / 'sistema.img').write_bytes(img)
subprocess.run([sys.executable, str(H.parent / 'web5/scripts/disco_datos.py'), str(W / 'sistema.img'), str(W / 'disco.raw'), '2', *files], check=True, capture_output=True)
log = W / 'e9.log'
if log.exists(): log.unlink()
q = subprocess.Popen([r'C:\Program Files\qemu\qemu-system-x86_64.exe', '-machine', 'q35', '-cpu', 'Haswell-noTSX', '-m', '4G', '-display', 'none',
                      '-debugcon', f'file:{log}', '-no-reboot', '-drive', f'file={W / "disco.raw"},format=raw,if=none,id=d0', '-device', 'ide-hd,drive=d0,bus=ide.0', '-netdev', 'user,id=n0,net=192.168.1.0/24,host=192.168.1.1,dhcpstart=192.168.1.100', '-device', 'e1000,netdev=n0', '-device', 'qemu-xhci,id=x0', '-device', 'usb-kbd,bus=x0.0', '-device', 'usb-mouse,bus=x0.0', '-monitor', 'tcp:127.0.0.1:55556,server,nowait', *audio])
time.sleep(secs)
if mon:
    import socket
    with socket.create_connection(('127.0.0.1', 55556)) as s:
        for c in mon:
            if c.startswith("sleep "): time.sleep(float(c[6:])); continue
            s.sendall((c + "\n").encode()); time.sleep(0.4)
    time.sleep(tras)
if foto:
    import socket
    with socket.create_connection(('127.0.0.1', 55556)) as s: s.sendall(f'screendump {foto} -f png\n'.encode()); time.sleep(2)
q.kill(); q.wait()
t = log.read_bytes().decode('latin-1')
i = t.find('lista de arranque')
print(t[i:] if i >= 0 else t[-3000:])
