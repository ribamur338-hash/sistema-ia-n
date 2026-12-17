# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""The programming lab for Sistema IA Ñ's coder (user, 2026-11-28: "haz que la ia de system ai coder se pueda conectar
al lenovo y practicar con qemu"). The HP's AI sends the C source of a Sistema IA Ñ module (POST /modulo); here it is
compiled like build.py compiles modules, put into a copy of the latest image as PRUEBA.MOD with a boot list that runs
only "prueba", and that image boots in QEMU with no network, no disk of data and no service key (its sector is
cleared, so the code under test cannot read it). What the module wrote on the console comes back as plain text.

Safety: only the HP (192.168.1.200) and this machine are answered; one test at a time; the source may not use any
preprocessor directive that reads files (#include, #import, #embed, __has_include) nor line splices or trigraphs
(the module's header is put in front of it here); compile 60 s and QEMU 25 s at most.

Usage: python laboratorio.py [--puerto 8770]"""
import argparse, http.server, os, re, shutil, struct, subprocess, sys, tempfile, threading, time
from pathlib import Path

R = Path(__file__).resolve().parent.parent          # nucleo2
P = R.parent.parent                                  # imagen systemai
B = Path(r'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin')
QEMU = r'C:\Program Files\qemu\qemu-system-x86_64.exe'
sys.path.insert(0, str(R.parent / 'web5' / 'servicio'))
import parche  # noqa: E402

ALLOWED = {'127.0.0.1', '192.168.1.200'}   # the HP, and this machine (QEMU's network reaches it as 127.0.0.1)
PACK_LBA, KEY_LBA = 0x9000, 65535
LOCK = threading.Lock()
PRELUDE = (R / 'include' / 'kapi.h').read_text(encoding='utf-8') + r'''
typedef signed char s8; typedef short s16; typedef int s32; typedef long long s64;
__attribute__((weak)) void *memset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
__attribute__((weak)) void *memcpy(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }
#line 1 "prueba.c"
'''


def refuse(src):
    if len(src) > 65536:
        return 'el codigo pasa de 64 KiB'
    if '\\\n' in src or '\\\r\n' in src or '??' in src:
        return 'no se admiten lineas partidas con \\ ni trigrafos (??)'
    if re.search(r'#\s*(include|import|embed|include_next|line|pragma)\b|__has_include|_Pragma|__FILE__', src):
        return 'no se admiten #include, #import, #embed, #pragma ni #line: kapi.h ya va delante'
    return None


def run(args, timeout):
    r = subprocess.run([str(a) for a in args], capture_output=True, text=True, timeout=timeout)
    return r.returncode, (r.stdout + r.stderr)


def compile_module(src, work):
    """Like build.py module(): one C file -> SAIMOD2 module bytes, or (None, errors)."""
    c = work / 'prueba.c'
    c.write_text(PRELUDE + src, encoding='utf-8')
    o, elf, raw = work / 'prueba.o', work / 'prueba.elf', work / 'prueba.raw'
    code, out = run([B / 'clang.exe', '--target=x86_64-none-elf', '-ffreestanding', '-fno-builtin', '-nostdlib', '-nostdinc', '-fpie',
                     '-fvisibility=hidden', '-mno-red-zone', '-fno-stack-protector', '-fno-asynchronous-unwind-tables',
                     '-O2', '-mstackrealign', '-Wall', '-c', c, '-o', o], 60)
    if code:
        return None, out.replace(str(work) + os.sep, '').replace(str(work), '')
    code, out = run([B / 'ld.lld.exe', '-m', 'elf_x86_64', '-pie', '--no-dynamic-linker', '--apply-dynamic-relocs', '-z', 'norelro',
                     '--hash-style=sysv', '-e', 'mod_main', '-T', R / 'modulos/mod.ld', '-o', elf, o], 60)
    if code:
        return None, 'enlazado: ' + out.replace(str(work) + os.sep, '')
    _, nm = run([B / 'llvm-nm.exe', elf], 30)
    s = {m[2]: int(m[0], 16) for m in (l.split() for l in nm.splitlines()) if len(m) == 3}
    if 'mod_main' not in s:
        return None, 'falta la funcion u64 mod_main(const struct Kapi *k, const char *args)'
    run([B / 'llvm-objcopy.exe', '-O', 'binary', '--only-section=.text', '--only-section=.rodata', '--only-section=.data.rel.ro',
         '--only-section=.data', elf, raw], 30)
    image = raw.read_bytes()
    relocs = []
    _, rel = run([B / 'llvm-readelf.exe', '-r', '--wide', elf], 30)
    for line in rel.splitlines():
        f = line.split()
        if len(f) >= 3 and re.fullmatch(r'[0-9a-f]{16}', f[0]):
            if f[2] != 'R_X86_64_RELATIVE':
                return None, f'reubicacion no admitida {f[2]} (sin variables globales de otros modulos)'
            relocs.append(int(f[0], 16))
    body = (bytes(0x40) + image).ljust(s['_image_end'], b'\0')
    table = b''.join(struct.pack('<I', r) for r in relocs)
    head = b'SAIMOD2\0' + struct.pack('<6I', s['mod_main'], len(body), max(s['_end'], len(body)), len(body), len(relocs), 0)
    return head.ljust(0x40, b'\0') + body[0x40:] + table, None


def test_image(mod, work):
    """The latest image, without the service key, with PRUEBA.MOD and a boot list that only runs it."""
    img = bytearray((P / 'SystemAI_NUCLEO2.img').read_bytes())
    img[KEY_LBA * 512:(KEY_LBA + 1) * 512] = bytes(512)
    old = bytes(img[PACK_LBA * 512:KEY_LBA * 512])
    entries = [(n, d) for n, d in parche.parse(old) if n not in (b'ARRANQUE', b'PRUEBA.MOD')]
    pack = parche.build(entries + [(b'PRUEBA.MOD', mod), (b'ARRANQUE', b'prueba\n')])
    assert len(pack) <= (KEY_LBA - PACK_LBA) * 512, 'paquete de prueba demasiado grande'
    img[PACK_LBA * 512:KEY_LBA * 512] = pack.ljust((KEY_LBA - PACK_LBA) * 512, b'\0')
    out = work / 'prueba.img'
    out.write_bytes(img)
    return out


def boot(image, work, seconds=25):
    log = work / 'e9.log'
    q = subprocess.Popen([QEMU, '-cpu', 'max', '-m', '1024', '-display', 'none', '-nic', 'none', '-no-reboot',
                          '-drive', f'file={image},format=raw,snapshot=on', '-debugcon', f'file:{log}'],
                         stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    start, text = time.time(), ''
    try:
        while time.time() - start < seconds:
            time.sleep(0.5)
            text = log.read_bytes().decode('cp437', 'replace') if log.exists() else ''
            after = text.split('F1 vuelve a la pantalla de Sistema IA Ñ.', 1)
            if len(after) == 2 and ('Sistema IA Ñ> ' in after[1] or 'EXCEPCION' in after[1]):
                break
    finally:
        q.kill()
        q.wait(10)
    after = text.split('F1 vuelve a la pantalla de Sistema IA Ñ.', 1)
    if len(after) < 2:
        return 'ERROR: el sistema de prueba no ha llegado a arrancar'
    out = after[1].lstrip('\n').split('Sistema IA Ñ> ', 1)
    res = out[0].rstrip()
    if 'EXCEPCION' in res:
        return 'ERROR: el modulo ha provocado una excepcion del procesador:\n' + res
    if len(out) < 2:
        return 'ERROR: el modulo no ha terminado en ' + str(seconds) + ' s. Lo que escribio:\n' + res
    return res


def lab(src):
    why = refuse(src)
    if why:
        return 'ERROR: ' + why
    with LOCK, tempfile.TemporaryDirectory(prefix='lab_') as t:
        work = Path(t)
        mod, err = compile_module(src, work)
        if err:
            return 'ERROR al compilar:\n' + err[:3000]
        out = boot(test_image(mod, work), work)
        return out if out.startswith('ERROR') else 'SALIDA:\n' + out


class Handler(http.server.BaseHTTPRequestHandler):
    def do_POST(self):
        if self.client_address[0] not in ALLOWED or self.path != '/modulo':
            self.send_error(403)
            return
        n = int(self.headers.get('Content-Length', '0') or 0)
        src = self.rfile.read(min(n, 70000)).decode('utf-8', 'replace')
        t0 = time.time()
        try:
            ans = lab(src)
        except Exception as e:  # the lab keeps serving
            ans = 'ERROR del laboratorio: ' + repr(e)
        print(time.strftime('%H:%M:%S'), self.client_address[0], len(src), 'bytes,', f'{time.time() - t0:.1f} s:', ans.splitlines()[0][:80], flush=True)
        data = ans[:4000].encode('cp437', 'replace')
        self.send_response(200)
        self.send_header('Content-Type', 'text/plain; charset=cp437')
        self.send_header('Content-Length', str(len(data)))
        self.send_header('Connection', 'close')
        self.end_headers()
        self.wfile.write(data)

    def log_message(self, *a):
        pass


if __name__ == '__main__':
    a = argparse.ArgumentParser()
    a.add_argument('--puerto', type=int, default=8770)
    p = a.parse_args().puerto
    print('Laboratorio de Sistema IA Ñ escuchando en el puerto', p, flush=True)
    http.server.HTTPServer(('0.0.0.0', p), Handler).serve_forever()
