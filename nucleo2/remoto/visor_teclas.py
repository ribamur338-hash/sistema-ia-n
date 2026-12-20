# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Viewer for REMOTO.MOD (2026-11-28, user: "una herramienta para que yo use el HP en remoto"): the HP's screen in a
window on the Lenovo, with this keyboard and mouse working on the HP. The HP calls here (port 5901): on the HP,
"remoto" in the console or Configuracion > Pantalla remota in the lamas. Only the HP (192.168.1.200) and this machine
are let in.
Size: whole, or half (the HP sends the mean of each 2x2: a quarter of the data); by default whole when it fits on this
screen. Colour: 24-bit, or 16-bit when speed matters more. Both in the window's menu (user: "despacio, con imagen
imperfecta, y demasiado grande"). The window is DPI-aware: Windows does not blow it up and blur it.
Keys go as PS/2 set-1 codes by their place on a Spanish keyboard, as the HP's own keyboard would send them.
Usage: python visor.py [--mitad | --completo] [--puerto 5901]
Test: python visor.py --prueba SEGUNDOS --teclas "ver{F1}" --guardar pantalla.ppm"""
import argparse, ctypes, queue, socket, struct, threading, time
import tkinter as tk
from array import array

try:
    ctypes.windll.shcore.SetProcessDpiAwareness(1)
except Exception:
    pass

ALLOWED = {'127.0.0.1', '192.168.1.200'}
LUT = [bytes((((v >> 11) & 31) * 255 // 31, ((v >> 5) & 63) * 255 // 63, (v & 31) * 255 // 31)) for v in range(65536)]

# Windows virtual key -> set-1 code on a Spanish keyboard
VK = {0x08: 0x0E, 0x09: 0x0F, 0x0D: 0x1C, 0x1B: 0x01, 0x20: 0x39, 0x14: 0x3A, 0x10: 0x2A, 0x11: 0x1D, 0x12: 0x38,
      0xBA: 0x1A, 0xBB: 0x1B, 0xBC: 0x33, 0xBD: 0x35, 0xBE: 0x34, 0xBF: 0x2B, 0xC0: 0x27, 0xDB: 0x0C, 0xDC: 0x29,
      0xDD: 0x0D, 0xDE: 0x28, 0xE2: 0x56, 0x30: 0x0B}
for i, c in enumerate('ABCDEFGHIJKLMNOPQRSTUVWXYZ'):
    VK[ord(c)] = [0x1E, 0x30, 0x2E, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32, 0x31, 0x18, 0x19, 0x10, 0x13, 0x1F, 0x14, 0x16, 0x2F, 0x11, 0x2D, 0x15, 0x2C][i]
for i in range(1, 10):
    VK[0x30 + i] = 0x01 + i
for i in range(10):
    VK[0x70 + i] = 0x3B + i
VK[0x7A], VK[0x7B] = 0x57, 0x58
EXT = {0x25: 0x4B, 0x26: 0x48, 0x27: 0x4D, 0x28: 0x50, 0x2D: 0x52, 0x2E: 0x53, 0x24: 0x47, 0x23: 0x4F, 0x21: 0x49, 0x22: 0x51, 0x2C: 0x37}
SYM = {'Shift_R': (0x36, 0), 'Control_R': (0x1D, 1), 'Alt_R': (0x38, 1), 'Win_L': (0x5B, 1), 'Win_R': (0x5C, 1)}


def pixels(enc, d, n):
    """One tile's pixels as RGB bytes."""
    if enc == 3:
        return d
    if enc == 4:
        return b''.join(d[i + 1:i + 4] * (d[i] + 1) for i in range(0, len(d) - 3, 4))
    if enc == 5:
        return d[:3] * n
    if enc == 1:
        return LUT[d[0] | d[1] << 8] * n
    if enc == 2:
        return b''.join(LUT[d[i + 1] | d[i + 2] << 8] * (d[i] + 1) for i in range(0, len(d) - 2, 3))
    return b''.join(LUT[v] for v in array('H', d))


class Viewer:
    def __init__(self, a):
        self.a, self.q, self.sock = a, queue.Queue(), None
        self.w = self.h = self.ow = self.oh = 0
        self.root = tk.Tk()
        self.sw, self.sh = self.root.winfo_screenwidth(), self.root.winfo_screenheight()
        self.size = tk.StringVar(value='mitad' if a.mitad else 'completo' if a.completo else 'auto')
        self.deep = tk.IntVar(value=1)
        bar = tk.Menu(self.root)
        m = tk.Menu(bar, tearoff=0)
        m.add_radiobutton(label='Automático (completo si cabe)', variable=self.size, value='auto', command=self.mode)
        m.add_radiobutton(label='Completo', variable=self.size, value='completo', command=self.mode)
        m.add_radiobutton(label='Mitad (más rápido)', variable=self.size, value='mitad', command=self.mode)
        m.add_separator()
        m.add_radiobutton(label='Color de 24 bits (mejor imagen)', variable=self.deep, value=1, command=self.mode)
        m.add_radiobutton(label='Color de 16 bits (más rápido)', variable=self.deep, value=0, command=self.mode)
        bar.add_cascade(label='Tamaño y color', menu=m)
        self.root.config(menu=bar)
        self.root.title('SYSTEM AI (HP) - esperando a que el HP llame...')
        self.canvas = tk.Canvas(self.root, width=960, height=540, bg='#081422', highlightthickness=0)
        self.canvas.pack(fill='both', expand=True)
        self.photo = None
        self.last_move = 0
        self.buttons = 0
        self.root.bind('<KeyPress>', lambda e: self.keyev(e, True))
        self.root.bind('<KeyRelease>', lambda e: self.keyev(e, False))
        for ev in ('<Motion>', '<ButtonPress>', '<ButtonRelease>', '<MouseWheel>'):
            self.canvas.bind(ev, self.mouseev)
        threading.Thread(target=self.net, daemon=True).start()
        self.root.after(20, self.pump)

    def div(self):
        s = self.size.get()
        if s == 'auto':
            return 1 if self.w <= self.sw - 40 and self.h <= self.sh - 140 else 2
        return 2 if s == 'mitad' else 1

    def mode(self):
        if self.w:
            self.send(b'S' + bytes((self.div(), self.deep.get())))

    # ---- network (its own thread) ----
    def net(self):
        srv = socket.socket(); srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        srv.bind(('0.0.0.0', self.a.puerto)); srv.listen(1)
        while True:
            c, addr = srv.accept()
            if addr[0] not in ALLOWED:
                c.close(); continue
            c.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
            self.sock = c
            try:
                self.session(c)
            except (OSError, ValueError):
                pass
            self.sock = None
            self.q.put(('fin',))
            c.close()

    def session(self, c):
        f = c.makefile('rb')
        def need(n):
            b = f.read(n)
            if len(b) < n:
                raise ValueError('cerrado')
            return b
        if need(4) != b'SAIR':
            raise ValueError('no es el HP')
        self.w, self.h = struct.unpack('<HH', need(4))
        self.ow, self.oh = self.w, self.h
        self.q.put(('tam', self.w, self.h))
        self.mode()
        tiles = []
        while True:
            t = need(1)
            if t == b'T':
                x, y, tw, th, enc, ln = struct.unpack('<HHBBBH', need(9))
                px = pixels(enc, need(ln), tw * th)
                n = tw * th * 3   # never let a short tile shift the picture
                px = px[:n] if len(px) >= n else px + bytes(n - len(px))
                if x + tw <= self.ow and y + th <= self.oh:
                    tiles.append((x, y, tw, th, px))
            elif t == b'Z':   # the HP changed size: what came before is dropped
                self.ow, self.oh = struct.unpack('<HH', need(4))
                tiles = []
                self.q.put(('tam', self.ow, self.oh))
            elif t == b'F':
                self.q.put(('cuadro', tiles, self.ow)); tiles = []

    def send(self, b):
        s = self.sock
        if s:
            try:
                s.sendall(b)
            except OSError:
                pass

    # ---- screen (Tk thread) ----
    def pump(self):
        try:
            while True:
                m = self.q.get_nowait()
                if m[0] == 'tam':
                    w, h = m[1], m[2]
                    self.fbw = w
                    self.fb = bytearray(w * h * 3)
                    self.photo = tk.PhotoImage(width=w, height=h)
                    self.canvas.delete('all')
                    self.canvas.create_image(0, 0, anchor='nw', image=self.photo)
                    self.canvas.config(width=w, height=h)
                    self.root.title(f'SYSTEM AI (HP) {self.w}x{self.h}' + (' a mitad' if w < self.w else '') + ' - conectado')
                    self.canvas.focus_set()
                elif m[0] == 'cuadro':
                    if m[2] == self.fbw:
                        self.paint(m[1])
                elif m[0] == 'fin':
                    self.root.title('SYSTEM AI (HP) - desconectado; esperando a que el HP llame...')
        except queue.Empty:
            pass
        self.root.after(20, self.pump)

    def paint(self, tiles):
        if not tiles or not self.photo:
            return
        W = self.fbw
        x0 = min(t[0] for t in tiles); y0 = min(t[1] for t in tiles)
        x1 = max(t[0] + t[2] for t in tiles); y1 = max(t[1] + t[3] for t in tiles)
        for x, y, tw, th, px in tiles:
            for r in range(th):
                o = ((y + r) * W + x) * 3
                self.fb[o:o + tw * 3] = px[r * tw * 3:(r + 1) * tw * 3]
        rows = b''.join(bytes(self.fb[((y0 + r) * W + x0) * 3:((y0 + r) * W + x1) * 3]) for r in range(y1 - y0))
        part = tk.PhotoImage(data=b'P6 %d %d 255\n' % (x1 - x0, y1 - y0) + rows, format='PPM')
        self.photo.tk.call(self.photo, 'copy', part, '-to', x0, y0)

    def save(self, path):
        with open(path, 'wb') as f:
            f.write(b'P6 %d %d 255\n' % (self.fbw, len(self.fb) // 3 // self.fbw) + bytes(self.fb))

    # ---- keyboard and mouse ----
    def code(self, e):
        if e.keysym in SYM:
            return SYM[e.keysym]
        if e.keycode in EXT:
            return EXT[e.keycode], 1
        if e.keycode in VK:
            return VK[e.keycode], 0
        return None

    def key(self, code, ext, down):
        self.send((b'K\xe0' if ext else b'') + bytes((ord('K'), code | (0 if down else 0x80))))

    def keyev(self, e, down):
        c = self.code(e)
        if c:
            self.key(c[0], c[1], down)
        return 'break'

    def mouseev(self, e):
        s = self.w / self.ow if self.ow else 1
        x, y = self.canvas.canvasx(e.x) * s, self.canvas.canvasy(e.y) * s
        wheel = 0
        if e.type == tk.EventType.ButtonPress and e.num in (1, 2, 3):
            self.buttons |= {1: 1, 3: 2, 2: 4}[e.num]
        elif e.type == tk.EventType.ButtonRelease and e.num in (1, 2, 3):
            self.buttons &= ~{1: 1, 3: 2, 2: 4}[e.num]
        elif e.type == tk.EventType.MouseWheel:
            wheel = 1 if e.delta > 0 else -1
        elif time.time() - self.last_move < 0.02:
            return
        self.last_move = time.time()
        self.canvas.focus_set()
        self.send(b'M' + struct.pack('<HHBb', int(max(0, x)), int(max(0, y)), self.buttons, wheel))


def main():
    a = argparse.ArgumentParser()
    a.add_argument('--puerto', type=int, default=5901)
    a.add_argument('--mitad', action='store_true')
    a.add_argument('--completo', action='store_true')
    a.add_argument('--prueba', type=int, default=0, help='segundos y sale (pruebas)')
    a.add_argument('--teclas', default='', help='texto que se escribe en el HP al conectar (pruebas); {F1} {F4}')
    a.add_argument('--pausa', type=float, default=60)
    a.add_argument('--guardar', default='', help='guarda la pantalla al salir (pruebas)')
    a = a.parse_args()
    v = Viewer(a)
    if a.prueba:
        def typing():
            if not v.photo:
                v.root.after(500, typing); return
            # Spanish keyboard: capitals and '/' with shift; '-' and '.' by their own keys; '|' separates commands
            # (Enter, then a pause while the HP runs it).
            import time
            for ch in a.teclas.replace('{F1}', '\x01').replace('{F4}', '\x04').replace('{ENTER}', '\n'):
                sh = ch.isupper() or ch in '/>!'
                code = {'~': 0x01, '\x01': 0x3B, '\x04': 0x3E, '\n': 0x1C, ' ': 0x39, '-': 0x35, '.': 0x34, '/': 0x08, '>': 0x56, '!': 0x02}.get(ch) or VK.get(ord(ch.upper()))
                if ch == '|':
                    v.key(0x1C, 0, True); v.key(0x1C, 0, False); v.root.update(); time.sleep(a.pausa); continue
                if not code: continue
                if sh: v.key(0x2A, 0, True)
                v.key(code, 0, True); v.key(code, 0, False)
                if sh: v.key(0x2A, 0, False)
                v.root.update(); time.sleep(0.03)
        v.root.after(3000, typing)
        def end():
            if a.guardar and v.photo:
                v.save(a.guardar)
            v.root.destroy()
        v.root.after(a.prueba * 1000, end)
    v.root.mainloop()


if __name__ == '__main__':
    main()
