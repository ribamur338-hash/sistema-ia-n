# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Maintenance side of SERVICIO.MOD. One process waits for the HP's call; the other commands talk
to it over a local port.

  lenovo.py escuchar [--puerto 8765] [--hp 192.168.1.200]
  lenovo.py orden hola | ls
  lenovo.py poner ARCHIVO NOMBRE
  lenovo.py leer NOMBRE SALIDA
  lenovo.py modulos          (sends the whole pack, modulos/modulos.espera, to the HP's waiting room)
  lenovo.py parche           (sends only what changed, modulos/parche.espera)
  lenovo.py salir

The laptop (2026-12-22) has its own key, clave_portatil.bin: escuchar --portatil, partes --portatil.
"""
import argparse, hashlib, hmac, json, os, select, socket, struct, sys, threading, time
from pathlib import Path

R = Path(__file__).resolve().parent
CONTROL = 8766
CHUNK = 256 * 1024
READ = 128 * 1024


def progress(name, done, total, start, state=''):
    """One line on how a file to the HP goes: printed and kept in progreso.txt (2026-12-21)."""
    took = max(time.time() - start, .001); speed = done / took; left = (total - done) / speed if speed else 0
    line = f'{name}: {done >> 20} de {total >> 20} MiB ({100 * done // max(total, 1)} %), {speed / 1024:.0f} KiB/s, quedan {int(left // 60)} min {int(left % 60)} s {state}'.strip()
    print(line, flush=True); (R / 'progreso.txt').write_text(line + '\n', encoding='utf-8'); progress.last = time.time()


def set_ack_every_segment(s):
    """The HP keeps one segment in flight: Windows' delayed ACK would cost 200 ms for each one."""
    if os.name != 'nt':
        return
    import ctypes
    value, got = ctypes.c_ulong(1), ctypes.c_ulong(0)
    ctypes.windll.ws2_32.WSAIoctl(s.fileno(), 0x98000017, ctypes.byref(value), 4, None, 0, ctypes.byref(got), None, None)


def exact(s, n):
    b = bytearray()
    while len(b) < n:
        p = s.recv(n - len(b))
        if not p:
            raise ConnectionError('el HP ha cerrado la conexion')
        b += p
    return bytes(b)


class Link:
    def __init__(self, key):
        self.key, self.sock, self.lock = key, None, threading.Lock()

    def tag(self, kind, seq, payload):
        return hmac.new(self.key, kind + self.nonce + struct.pack('<II', len(payload), seq) + payload, hashlib.sha256).digest()

    def attach(self, sock):
        hello = exact(sock, 20)
        if hello[:4] != b'SAI1':
            raise ConnectionError('saludo no valido')
        with self.lock:
            if self.sock:
                self.sock.close()
            self.sock, self.nonce, self.seq = sock, hello[4:], 0

    def hung_up(self):
        """The HP closes first when its session ends; until this side closes too, its kernel keeps the
        connection half closed and the AI cannot reach the Internet ("Sin conexion ahora", 2026-11-12)."""
        if not self.lock.acquire(blocking=False):
            return
        try:
            s = self.sock
            if s and select.select([s], [], [], 0)[0] and s.recv(1, socket.MSG_PEEK) == b'':
                s.close()
                self.sock = None
                print('El HP ha colgado: conexion cerrada tambien aqui', flush=True)
        except OSError:
            if self.sock:
                self.sock.close()
            self.sock = None
        finally:
            self.lock.release()

    def drop(self):
        with self.lock:
            if self.sock:
                self.sock.close()
            self.sock = None

    def order(self, payload):
        with self.lock:
            if not self.sock:
                raise ConnectionError('el HP no esta conectado; escribe "servicio" en su consola')
            self.seq += 1
            self.sock.sendall(struct.pack('<II', len(payload), self.seq) + payload + self.tag(b'ORD', self.seq, payload))
            n, seq = struct.unpack('<II', exact(self.sock, 8))
            if n > 0x80000 or seq != self.seq:
                raise ConnectionError('respuesta fuera de secuencia')
            body = exact(self.sock, n)
            if not hmac.compare_digest(exact(self.sock, 32), self.tag(b'RES', seq, body)):
                raise ConnectionError('respuesta sin firma valida')
            return body


def answer(link, req):
    op = req['op']
    if op == 'orden':
        text = link.order(req['orden'].encode()).decode('latin-1')
        if req['orden'] == 'salir':
            link.drop()
        return {'texto': text}
    if op == 'poner':
        data = Path(req['archivo'])
        total, start = data.stat().st_size, time.time()
        r = link.order(f'poner {req["nombre"]} {total}'.encode()).decode('latin-1')
        if not r.startswith('OK'):
            return {'texto': r}
        with data.open('rb') as f:
            while True:
                part = f.read(CHUNK)
                if not part:
                    break
                r = link.order(b'TROZO\0\0\0' + part).decode('latin-1')
                if not r.startswith('OK'):
                    progress(req['nombre'], f.tell(), total, start, 'CORTADO: ' + r.strip())
                    return {'texto': r}
                # 2026-12-21 (user: no one sees how a load goes): how far it is, in the log and in progreso.txt.
                if time.time() - getattr(progress, 'last', 0) > 10:
                    progress(req['nombre'], f.tell(), total, start)
        progress(req['nombre'], total, total, start, 'TERMINADO')
        r = link.order(b'fin').decode('latin-1')
        took = time.time() - start
        return {'texto': f'{r}{total} bytes en {took:.1f} s ({total / max(took, .001) / 1024:.0f} KiB/s)\n'}
    if op == 'leer':
        out, off, start = bytearray(), 0, time.time()
        while True:
            r = link.order(f'leer {req["nombre"]} {off} {READ}'.encode())
            if r.startswith(b'ERROR'):
                if off and b'rango' in r:
                    break
                return {'texto': r.decode('latin-1')}
            out += r
            off += len(r)
            if len(r) < READ:
                break
        Path(req['salida']).write_bytes(out)
        took = time.time() - start
        return {'texto': f'{len(out)} bytes en {took:.1f} s ({len(out) / max(took, .001) / 1024:.0f} KiB/s), SHA-256 {hashlib.sha256(out).hexdigest()}\n'}
    return {'texto': 'operacion desconocida\n'}


def listen(args):
    link = Link((R / ('clave_portatil.bin' if args.portatil else 'clave.bin')).read_bytes())
    control = socket.socket()
    control.setsockopt(socket.SOL_SOCKET, socket.SO_EXCLUSIVEADDRUSE if os.name == 'nt' else socket.SO_REUSEADDR, 1)
    control.bind(('127.0.0.1', CONTROL))
    control.listen()

    def serve_control():
        while True:
            c, _ = control.accept()
            try:   # 2026-12-18: an order cut short on this side killed this thread and no other order was heard
                with c, c.makefile('rwb') as f:
                    try:
                        res = answer(link, json.loads(f.readline()))
                    except Exception as e:
                        res = {'error': str(e)}
                    f.write(json.dumps(res).encode() + b'\n')
                    f.flush()
            except OSError:
                pass

    threading.Thread(target=serve_control, daemon=True).start()

    def watch():
        while True:
            time.sleep(0.3)
            link.hung_up()

    threading.Thread(target=watch, daemon=True).start()
    srv = socket.socket()
    srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    srv.bind(('0.0.0.0', args.puerto))
    srv.listen()
    print('Esperando la llamada del HP en el puerto', args.puerto, flush=True)
    while True:
        s, addr = srv.accept()
        if args.hp and addr[0] != args.hp:
            print('Rechazado', addr[0], flush=True)
            s.close()
            continue
        s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        set_ack_every_segment(s)
        s.settimeout(120)
        try:
            link.attach(s)
            print('HP conectado desde', addr[0], flush=True)
        except Exception as e:
            print('Conexion rechazada:', e, flush=True)
            s.close()


def request(**req):
    with socket.create_connection(('127.0.0.1', CONTROL)) as c, c.makefile('rwb') as f:
        f.write(json.dumps(req).encode() + b'\n')
        f.flush()
        res = json.loads(f.readline())
    if 'error' in res:
        sys.exit('ERROR: ' + res['error'])
    sys.stdout.write(res['texto'])


def sent_record():
    """The next patch is made against what was just sent."""
    (R.parent / 'modulos/instalado.bin').write_bytes((R.parent / 'modulos/paquete.bin').read_bytes())


def main():
    p = argparse.ArgumentParser()
    sub = p.add_subparsers(dest='cmd', required=True)
    e = sub.add_parser('escuchar')
    e.add_argument('--puerto', type=int, default=8765)
    e.add_argument('--hp')
    e.add_argument('--portatil', action='store_true')
    sub.add_parser('orden').add_argument('texto', nargs='+')
    q = sub.add_parser('poner')
    q.add_argument('archivo')
    q.add_argument('nombre')
    q = sub.add_parser('leer')
    q.add_argument('nombre')
    q.add_argument('salida')
    sub.add_parser('modulos')
    sub.add_parser('parche')
    sub.add_parser('salir')
    sub.add_parser('partes').add_argument('--portatil', action='store_true')
    a = p.parse_args()
    if a.cmd == 'partes':
        # 2026-11-20: the update by parts (nucleo2/parte.py) by the service: signed here, the key stays here.
        img = (R.parents[2] / ('SystemAI_PARTES_PORTATIL.img' if a.portatil else 'SystemAI_PARTES.img')).read_bytes()[2048 * 512:]
        count = struct.unpack_from('<I', img, 8)[0]
        assert img[:8] == b'SAIPARTE'
        blocks = [struct.unpack_from('<I', img, 512 + 12 * i)[0] for i in range(count)]
        assert all((b + 1) * 32 <= 65535 for b in blocks), 'el bloque de la clave no viaja por la red'
        body = img[:64 * 512 + count * 32 * 512]
        out = R / 'partes.espera'
        out.write_bytes(body + hmac.new((R / ('clave_portatil.bin' if a.portatil else 'clave.bin')).read_bytes(), b'PTE' + body, hashlib.sha256).digest())
        request(op='poner', archivo=str(out), nombre='modulos.espera')
        request(op='orden', orden='aplicar')
        return
    if a.cmd == 'escuchar':
        listen(a)
    elif a.cmd == 'orden':
        request(op='orden', orden=' '.join(a.texto))
    elif a.cmd == 'poner':
        request(op='poner', archivo=str(Path(a.archivo).resolve()), nombre=a.nombre)
    elif a.cmd == 'leer':
        request(op='leer', nombre=a.nombre, salida=str(Path(a.salida).resolve()))
    elif a.cmd == 'modulos':
        request(op='poner', archivo=str(R.parent / 'modulos/modulos.espera'), nombre='modulos.espera')
        sent_record()
    elif a.cmd == 'parche':
        patch = R.parent / 'modulos/parche.espera'
        if not patch.exists():
            sys.exit('No hay parche: nada ha cambiado, o hace falta lenovo.py modulos')
        request(op='poner', archivo=str(patch), nombre='modulos.espera')
        sent_record()
        patch.unlink()
    else:
        request(op='orden', orden='salir')


main()
