# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""t2.py ESPERA 'paso|paso' : arranca la imagen en el HP virtual; pasos: numero = segundos, {tecla}, foto:NOMBRE, >texto (mas Intro), otro texto sin Intro."""
import subprocess,sys,time,socket,struct,os
from pathlib import Path
Q='C:/Program Files/qemu/';S=Path(__file__).parent;IMG=Path(os.environ.get('IMG','../../SystemAI_NUCLEO2.img'))
hp=S/'hp.q'
if 'nuevo' in sys.argv or not hp.exists():
    n=2*1024**3//512; raw=S/'hp.raw'
    b=bytearray(IMG.read_bytes()[:65536*512]); b[0x1CE:0x1DE]=bytes([0,0,0,0,0xDB,0,0,0])+struct.pack('<II',65536,n-65536); b[0x1FE:0x200]=b'\x55\xaa'
    raw.write_bytes(bytes(b)+struct.pack('<QQQ',0x31304446494153,n,1).ljust(512,b'\0')+bytes(2048*512)); hp.unlink(missing_ok=True)
    subprocess.run([Q+'qemu-img.exe','convert','-f','raw','-O','qcow2',raw,hp],check=True); subprocess.run([Q+'qemu-img.exe','resize','-q',hp,'2G'],check=True); raw.unlink()
else:   # el sistema nuevo, los datos de antes
    b=bytearray(IMG.read_bytes()[:65536*512])
log=S/'e9t.log';log.write_bytes(b'')
h=S.as_posix()
a=[Q+'qemu-system-x86_64.exe','-machine','q35','-cpu','max','-smp','2','-m','4096','-display','none','-no-reboot','-debugcon',f'file:{log}','-monitor','tcp:127.0.0.1:55559,server,nowait','-device','qemu-xhci','-device','usb-kbd','-device','usb-mouse','-drive',f'file={h}/hp.q,format=qcow2,if=none,id=h','-device','ide-hd,drive=h,bus=ide.0','-netdev','user,id=n,net=192.168.1.0/24,host=192.168.1.1,dns=192.168.1.3','-device','e1000,netdev=n']
q=subprocess.Popen(a); time.sleep(float(sys.argv[1])); s=socket.create_connection(('127.0.0.1',55559)); s.settimeout(.05)
K={' ':'spc','.':'dot',',':'comma','-':'slash','/':'shift-7',':':'shift-dot','_':'shift-slash','?':'shift-minus','>':'shift-less','=':'shift-0','"':'shift-2','(':'shift-8',')':'shift-9'}
def cmd(c):
    s.send((c+'\n').encode()); time.sleep(.09)
    try: s.recv(99999)
    except OSError: pass
def txt(l):
    for c in l: cmd('sendkey '+(K.get(c) or ('shift-'+c.lower() if c.isupper() else c))+' 30')
def mark(): return len(log.read_bytes())
for l in sys.argv[2].split('|'):
    if l.replace('.','').isdigit(): time.sleep(float(l))
    elif l[0]=='{': cmd(f'sendkey {l[1:-1]} 60'); time.sleep(.4)
    elif l.startswith('foto:'): cmd(f'screendump {h}/{l[5:]}.png -f png' if l[5]!='=' else f'screendump {h}/{l[6:]}.ppm'); time.sleep(1.5)
    elif l.startswith('raton:'): cmd('mouse_move '+l[6:]); time.sleep(.2)
    elif l.startswith('>'): txt(l[1:]); cmd('sendkey ret 30'); time.sleep(1.2)
    else: txt(l)
time.sleep(1); q.kill(); q.wait(); t=log.read_bytes().decode('cp437','replace'); print(t[-int(os.environ.get('N','3500')):])
