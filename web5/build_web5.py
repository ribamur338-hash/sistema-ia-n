# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Builds SystemAI_WEB5.img from WEB4: same kernel size, browser moved to a module pack on disk."""
import struct, subprocess, sys, os, hashlib, hmac, secrets
from pathlib import Path
R = Path(__file__).resolve().parent
P = R.parents[1]
B = Path(r'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin')
PS = r'C:\Windows\System32\WindowsPowerShell\v1.0\powershell.exe'
os.environ['LLVM_BIN'] = str(B)
BASE, OUT = P / 'SystemAI_WEB4.img', P / sys.argv[1] if len(sys.argv) > 1 else P / 'SystemAI_WEB5.img'
FLAGS = ['--target=x86_64-none-elf', '-ffreestanding', '-fpie', '-fvisibility=hidden', '-fno-stack-protector', '-mno-red-zone', '-mgeneral-regs-only', '-fno-jump-tables', '-fno-asynchronous-unwind-tables', '-fno-unwind-tables', '-Wall', '-Wextra', '-Werror']
KDISK, KVA = 0x103200, 0x200000
FRAME, FRAME_SIZE = 0x1613A0, 609596
HTTP, NET, NET_SIZE = 0x1FDC21, 0x1227E2, 29040
SLOT, SLOT_SIZE = 0x1FA6B7, 48 + 13537
BLOAD = 0x1FA66C
EXT, EXT_SIZE, EXT_HASH = 0x101200, 8192, 0x10038C
PACK_DISK, PACK_PA = 0x1200000, 0x10000000
PACK_ORG = 0x300
# 960 KiB read at every boot; the context and stack of SERVICIO.MOD use the rest of the first MiB.
PACK_SECTORS = 1920


def run(*a, **k):
    subprocess.run([str(x) for x in a], check=True, **k)


def text(*a):
    return subprocess.check_output([str(x) for x in a], text=True)


def fnv(data):
    h = 2166136261
    for b in data:
        h = ((h ^ b) * 16777619) & 0xffffffff
    return h


def binary(src, stem, ld, opt='-Oz', pie=True, extra=()):
    o, e, b = stem.with_suffix('.o'), stem.with_suffix('.elf'), stem.with_suffix('.bin')
    run(B / 'clang.exe', *FLAGS, opt, *extra, '-c', src, '-o', o)
    run(B / 'ld.lld.exe', *(['-pie', '--no-dynamic-linker'] if pie else ['-static']), '-T', ld, o, '-o', e)
    assert 'There are no relocations' in text(B / 'llvm-readelf.exe', '-r', e), 'relocations ' + str(stem)
    sec = text(B / 'llvm-readelf.exe', '-S', e)
    assert '.bss' not in sec and '.data' not in sec, sec
    run(B / 'llvm-objcopy.exe', '-O', 'binary', '--only-section=.text', e, b)
    return b.read_bytes()


d = bytearray(BASE.read_bytes())

# Kernel side: frame (same size), HTTP module slot, network slot with the module's hash.
# Off: the kernel of WEB9. SYSAI_INICIO_IA=1 builds today's Inicio and 2 MiB changes (WEB11).
INICIO_IA = bool(os.environ.get('SYSAI_INICIO_IA'))
PERFIL = ('-DSYSAI_INICIO_IA',) if INICIO_IA else ()
frame = binary(R / 'frame/src/frame68.c', R / 'frame/frame', R / 'frame/src/frame68.ld', '-O2', extra=PERFIL)
assert len(frame) <= FRAME_SIZE, f'frame NO CABE: {len(frame)} > {FRAME_SIZE}'
d[FRAME:FRAME + FRAME_SIZE] = frame.ljust(FRAME_SIZE, b'\xcc')
print('frame', len(frame), 'de', FRAME_SIZE)

(R / 'net/native/http58').mkdir(parents=True, exist_ok=True)
(R / 'net/modules').mkdir(exist_ok=True)
run(sys.executable, 'compile_http58.py', cwd=R / 'net', stdout=subprocess.DEVNULL)
mod = (R / 'net/modules/HTTPS58.MOD').read_bytes()
assert len(mod) == 16913
d[HTTP:HTTP + len(mod)] = mod
run(PS, '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', R / 'net/compile.ps1', '-Name', 'net5', stdout=subprocess.DEVNULL)
net = (R / 'net/net5.bin').read_bytes()
assert len(net) <= NET_SIZE
d[NET:NET + NET_SIZE] = net.ljust(NET_SIZE, b'\x90')

# Module hook in the old browser slot; browser_load calls it instead of copying a built-in package.
ld = R / 'ext/ext.ld'
stub = binary(R / 'ext/ext.c', R / 'ext/ext', ld, extra=PERFIL)
assert len(stub) <= SLOT_SIZE
d[SLOT:SLOT + SLOT_SIZE] = stub.ljust(SLOT_SIZE, b'\xcc')
print('enganche', len(stub), 'de', SLOT_SIZE)
assert d[BLOAD:BLOAD + 5] == bytes.fromhex('488b0748b9') and d[BLOAD + 22:BLOAD + 25] == bytes.fromhex('488d35')
copy = BLOAD + 22
assert d[copy + 7:copy + 8] == b'\xbf' and d[copy + 12:copy + 13] == b'\xb9' and d[copy + 17:copy + 19] == bytes.fromhex('f3a4')
call = copy
# xor edi,edi (op 0); call hook; the following size store is overwritten by the hook's own result.
d[call:call + 19] = bytes.fromhex('31ff') + b'\xe8' + struct.pack('<i', (KVA + SLOT - KDISK) - (KVA + call + 7 - KDISK)) + b'\x90' * 12
store = call + 19
assert d[store:store + 8] == bytes.fromhex('48c7042560800600')
d[store:store + 12] = b'\x90' * 12
# trust52_apply: movabs rax,target ; jmp rax -- now through the hook, which also loads ROOTS.BIN.
APPLY = 0x251A4D - KVA + KDISK
syms = {p[2]: int(p[0], 16) for p in (l.split() for l in text(B / 'llvm-nm.exe', R / 'ext/ext.elf').splitlines()) if len(p) == 3}
assert d[APPLY:APPLY + 2] == bytes.fromhex('48b8') and struct.unpack_from('<Q', d, APPLY + 2)[0] == 0x226e30 and d[APPLY + 10:APPLY + 12] == bytes.fromhex('ffe0')
struct.pack_into('<Q', d, APPLY + 2, KVA + SLOT - KDISK + syms['ext_roots'] - syms['ext_entry'])
# Console unknown-command branch: its counter (7 bytes) becomes a call to the module dispatcher.
UNKNOWN = 0x10F3F3
assert d[UNKNOWN:UNKNOWN + 10] == bytes.fromhex('ff042554100600488d35')
hook = KVA + SLOT - KDISK + syms['ext_unknown'] - syms['ext_entry']
d[UNKNOWN:UNKNOWN + 7] = b'\xe8' + struct.pack('<i', hook - (KVA + UNKNOWN + 5 - KDISK)) + b'\x90\x90'

# Monitor window: its program comes from the pack (hook op 2, MONITOR.APP) instead of the copy
# built into the kernel; the size store that followed is now done by the hook.
MLOAD = 0x1F9E04
assert d[MLOAD:MLOAD + 16] == bytes.fromhex('488b0748b94d4f4e49544f522e4839c8')
mcopy = MLOAD + 0x23
assert d[mcopy:mcopy + 3] == bytes.fromhex('488d35') and d[mcopy + 7:mcopy + 12] == bytes.fromhex('bf00000700') and d[mcopy + 12] == 0xb9 and d[mcopy + 17:mcopy + 19] == bytes.fromhex('f3a4')
assert d[mcopy + 19:mcopy + 31] == bytes.fromhex('48c7042560800600f6060000')
d[mcopy:mcopy + 19] = bytes.fromhex('bf02000000') + b'\xe8' + struct.pack('<i', (KVA + SLOT - KDISK) - (KVA + mcopy + 10 - KDISK)) + b'\x90' * 9
d[mcopy + 19:mcopy + 31] = b'\x90' * 12
# Call 20 (monitor data): the user buffer it checks and fills grows from 528 to 2048 bytes. Two immediates.
for at, prefix in ((0x1F9D56, '48817b48'), (0x1F9D68, 'be')):
    p = bytes.fromhex(prefix)
    assert d[at:at + len(p)] == p and struct.unpack_from('<I', d, at + len(p))[0] == 528, hex(at)
    struct.pack_into('<I', d, at + len(p), 2048)

# Process code limit: 8 -> 12 pages (the descriptor already holds 16). Two immediates, no growth.
limit = bytes.fromhex('488db90180ffff4881ff0280ffff')
at = d.find(limit)
assert at > 0 and d.find(limit, at + 1) < 0
d[at:at + len(limit)] = bytes.fromhex('488db901 40ffff 4881ff 0240ffff'.replace(' ', ''))
# The compiler derived the copy loop's bound from the old limit: its mask must widen with it.
mask = bytes.fromhex('89f781e7fe7f000031d2')
at = d.find(mask)
assert at > 0 and d.find(mask, at + 1) < 0
d[at:at + len(mask)] = bytes.fromhex('89f781e7feff000031d2')
# The kernel maps 11 code pages for the app, header included (2026-11-12: a NAV.BIN whose strings fell on a
# 12th page did not open): 45056 - 48 bytes.
MAX_NAV = 11 * 4096 - 48

# Browser module and pack.
run(B / 'clang.exe', *FLAGS, '-Oz', '-fno-builtin', *os.environ.get('NAV_FLAGS', '').split(), '-c', R / 'nav/apps/browser.c', '-o', R / 'nav/NAV.o')
run(B / 'ld.lld.exe', '-pie', '--no-dynamic-linker', '-T', R / 'frame/src/client75.ld', R / 'nav/NAV.o', '-o', R / 'nav/NAV.elf')
assert 'There are no relocations' in text(B / 'llvm-readelf.exe', '-r', R / 'nav/NAV.elf')
run(B / 'llvm-objcopy.exe', '-O', 'binary', '--only-section=.text', R / 'nav/NAV.elf', R / 'nav/NAV.raw')
raw = (R / 'nav/NAV.raw').read_bytes()
if os.environ.get('NAV_PAD512'):
    raw += bytes((34481 - len(raw)) % 512)
print('NAV', len(raw), 'bytes (max', MAX_NAV, ')')
assert len(raw) <= MAX_NAV, 'NAV NO CABE'
# Data pages (asserted in browser.c), stack pages. They come from the few at 1-2 MiB: see LEEME, error 19.
nav = struct.pack('<8sHH9I', b'SYSAIAPP', 2, 48, len(raw), 0, fnv(raw), 2, 0, 4, 8, 0, 0) + raw
disco = binary(R / 'disco/disco.c', R / 'disco/disco', R / 'disco/disco.ld')
print('DISCO', len(disco), 'bytes')
servicio = binary(R / 'servicio/servicio.c', R / 'servicio/servicio', R / 'servicio/servicio.ld')
print('SERVICIO', len(servicio), 'bytes')
# WEB.MOD: the browser's own connections, resident on the NIC's poll and observer (web/web.h).
web = binary(R / 'web/web.c', R / 'web/web', R / 'web/web.ld')
print('WEB', len(web), 'bytes')
# IA.MOD: the entry without SIMD, the engine with AVX2/FMA/F16C, one binary.
AVX = [f for f in FLAGS if f != '-mgeneral-regs-only'] + ['-mavx2', '-mfma', '-mf16c', '-ffp-contract=off']
run(B / 'clang.exe', *FLAGS, '-Oz', '-c', R / 'ia/entrada.c', '-o', R / 'ia/entrada.o')
run(B / 'clang.exe', *AVX, '-O2', '-c', R / 'ia/ia.c', '-o', R / 'ia/motor_ia.o')
run(B / 'ld.lld.exe', '-pie', '--no-dynamic-linker', '-T', R / 'ia/ia.ld', R / 'ia/entrada.o', R / 'ia/motor_ia.o', '-o', R / 'ia/ia.elf')
assert 'There are no relocations' in text(B / 'llvm-readelf.exe', '-r', R / 'ia/ia.elf'), 'relocations IA'
sec = text(B / 'llvm-readelf.exe', '-S', R / 'ia/ia.elf')
assert '.bss' not in sec and '.data' not in sec, sec
run(B / 'llvm-objcopy.exe', '-O', 'binary', '--only-section=.text', R / 'ia/ia.elf', R / 'ia/IA.MOD')
ia = (R / 'ia/IA.MOD').read_bytes()
print('IA', len(ia), 'bytes')
# RED.MOD: its own TCP (window 4 MiB, SACK) and HTTP downloads to the data disk. -O2 so SHA-256
# keeps up with the wire; -fno-builtin so no loop turns into a memcpy call.
red = binary(R / 'red/red.c', R / 'red/red', R / 'red/red.ld', '-O2', extra=('-fno-builtin',))
print('RED', len(red), 'bytes')
# CPU and RAM monitor: MONDAT.BIN fills the data page (kernel hook op 3), MONITOR.APP draws the window.
# Neither ends in .MOD, so no console word can start them.
mondat = binary(R / 'monitor/mondat.c', R / 'monitor/mondat', R / 'monitor/mondat.ld', '-Oz', extra=('-fno-builtin',))
print('MONDAT', len(mondat), 'bytes')
run(B / 'clang.exe', *FLAGS, '-Oz', '-fno-builtin', '-c', R / 'monitor/monitor_app.c', '-o', R / 'monitor/monitor_app.o')
run(B / 'ld.lld.exe', '-pie', '--no-dynamic-linker', '-T', R / 'monitor/monitor_app.ld', R / 'monitor/monitor_app.o', '-o', R / 'monitor/monitor_app.elf')
assert 'There are no relocations' in text(B / 'llvm-readelf.exe', '-r', R / 'monitor/monitor_app.elf'), 'relocations MONITOR'
sec = text(B / 'llvm-readelf.exe', '-S', R / 'monitor/monitor_app.elf')
assert '.bss' not in sec and '.data' not in sec, sec
run(B / 'llvm-objcopy.exe', '-O', 'binary', '--only-section=.text', R / 'monitor/monitor_app.elf', R / 'monitor/monitor_app.raw')
mraw = (R / 'monitor/monitor_app.raw').read_bytes()
assert len(mraw) <= MAX_NAV, 'MONITOR NO CABE'
# ABI2: 2 data pages (event, data page copy, text frame), 2 stack pages.
monapp = struct.pack('<8sHH9I', b'SYSAIAPP', 2, 48, len(mraw), 0, fnv(mraw), 2, 0, 2, 2, 0, 0) + mraw
print('MONITOR', len(mraw), 'bytes')
# INICIO.BIN draws the AI conversation panel of the Inicio page (kernel hook op 7).
inicio = binary(R / 'ia/inicio.c', R / 'ia/inicio', R / 'ia/inicio.ld', '-Oz', extra=('-fno-builtin',))
print('INICIO', len(inicio), 'bytes')
# ARCHIVOS.MOD: the file explorer window (console word "archivos"). Read-only.
archivos = binary(R / 'archivos/archivos.c', R / 'archivos/archivos', R / 'archivos/archivos.ld', '-Oz', extra=('-fno-builtin',))
print('ARCHIVOS', len(archivos), 'bytes')
# AYUDA.MOD: the help window (console word "ayuda"; F7 on Inicio reaches it through MONDAT.BIN).
ayuda = binary(R / 'ayuda/ayuda.c', R / 'ayuda/ayuda', R / 'ayuda/ayuda.ld', '-Oz', extra=('-fno-builtin',))
print('AYUDA', len(ayuda), 'bytes')
# SALIR.MOD: restart and power off (console word "salir"; lama Salir through MONDAT.BIN).
salir = binary(R / 'salir/salir.c', R / 'salir/salir', R / 'salir/salir.ld', '-Oz', extra=('-fno-builtin',))
print('SALIR', len(salir), 'bytes')
# CALC.MOD: the calculator (console word "calc"; Aplicaciones > Utilidades through MONDAT.BIN).
calc = binary(R / 'calc/calc.c', R / 'calc/calc', R / 'calc/calc.ld', '-O2', extra=('-fno-builtin',))
print('CALC', len(calc), 'bytes')
# DAMAS.MOD: Spanish draughts (console word "damas"; Juegos > Damas through MONDAT.BIN).
damas = binary(R / 'damas/damas.c', R / 'damas/damas', R / 'damas/damas.ld', '-O2', extra=('-fno-builtin',))
print('DAMAS', len(damas), 'bytes')
# AJEDREZ.MOD: chess (console word "ajedrez"; Juegos > Ajedrez through MONDAT.BIN).
ajedrez = binary(R / 'ajedrez/ajedrez.c', R / 'ajedrez/ajedrez', R / 'ajedrez/ajedrez.ld', '-O2', extra=('-fno-builtin',))
print('AJEDREZ', len(ajedrez), 'bytes')
# EDITOR.MOD: the text editor (console word "editor"; Aplicaciones > Editor de texto).
editor = binary(R / 'editor/editor.c', R / 'editor/editor', R / 'editor/editor.ld', '-O2', extra=('-fno-builtin',))
print('EDITOR', len(editor), 'bytes')
# JSCARGA.BIN: puts the browser's JavaScript engine (js/JS.BIN, in the system area) in place at each opening (kernel hook, user_map).
jscarga = binary(R / 'js/carga/jscarga.c', R / 'js/carga/jscarga', R / 'js/carga/jscarga.ld', '-Oz', extra=('-fno-builtin',))
print('JSCARGA', len(jscarga), 'bytes')
# TARJETA.MOD: the network card from outside the kernel (console word "tarjeta"; user, 2026-11-12).
tarjeta = binary(R / 'tarjeta/tarjeta.c', R / 'tarjeta/tarjeta', R / 'tarjeta/tarjeta.ld', '-Oz', extra=('-fno-builtin',))
print('TARJETA', len(tarjeta), 'bytes')
# SERVTCP.MOD (2026-11-12): the same SERVICIO with its own TCP, under the word "servtcp", so the HP keeps
# the old SERVICIO.MOD as a way back until the new one is confirmed there.
entries = [(b'NAV.BIN', nav), (b'ROOTS.BIN', (R / 'ext/ROOTS.BIN').read_bytes()), (b'DISCO.MOD', disco), (b'SERVICIO.MOD', servicio), (b'IA.MOD', ia), (b'RED.MOD', red), (b'MONDAT.BIN', mondat), (b'MONITOR.APP', monapp), (b'INICIO.BIN', inicio), (b'ARCHIVOS.MOD', archivos), (b'AYUDA.MOD', ayuda), (b'SALIR.MOD', salir), (b'CALC.MOD', calc), (b'DAMAS.MOD', damas), (b'AJEDREZ.MOD', ajedrez), (b'EDITOR.MOD', editor), (b'JSCARGA.BIN', jscarga), (b'TARJETA.MOD', tarjeta), (b'SERVTCP.MOD', servicio), (b'WEB.MOD', web)]
# Every module starts 64-byte aligned: the pack sits at 0x60000000 and AVX code needs aligned constants.
at = (64 + 20 * len(entries) + 63) & ~63
table, blob = b'', b''
for name, data in entries:
    offset = at + len(blob)
    table += name.ljust(12, b'\0') + struct.pack('<II', offset, len(data))
    blob += data + bytes(-len(data) % 64)
EOF_PACK = table + bytes(at - 64 - len(table)) + blob
total = 64 + len(EOF_PACK)
head = struct.pack('<QIII', 0x314b504941535953, total, fnv(EOF_PACK), len(entries)).ljust(64, b'\0')
pack = head + EOF_PACK
# The last page of the pack area is the AI's status page (ia.h, IA_STATUS_VA): the pack stops before it.
assert len(pack) <= PACK_SECTORS * 512 - 4096, 'PAQUETE NO CABE'
# The end of the pack area keeps the programs' work while they are put away (disco/estado.h).
assert len(pack) <= 0xC0000, 'PAQUETE NO CABE: pisaria los huecos de los programas (disco/estado.h)'
sectors = PACK_SECTORS
assert all(b == 0 for b in d[PACK_DISK:PACK_DISK + (1 << 20)])
d[PACK_DISK:PACK_DISK + len(pack)] = pack

# The JavaScript engine (js/build_js.sh) in the system area, where JSCARGA.BIN reads it: LBA 0xA000, up to 3 MiB.
JS_DISK = 0xA000 * 512
JS_FILE = R / 'js/JS.BIN'
assert PACK_DISK + PACK_SECTORS * 512 <= JS_DISK
assert all(b == 0 for b in d[JS_DISK:JS_DISK + 0x300000])
if JS_FILE.exists():
    js = JS_FILE.read_bytes()
    assert len(js) <= 0x300000 and js[:8] == b'JSENGIN1'
    d[JS_DISK:JS_DISK + len(js)] = js
    print('JS.BIN', len(js), 'bytes en el disco, LBA', hex(JS_DISK // 512))
# The maintenance key: created once on this machine and never sent over the network.
KEY_FILE = R / 'servicio/clave.bin'
if not KEY_FILE.exists():
    KEY_FILE.write_bytes(secrets.token_bytes(32))
key = KEY_FILE.read_bytes()
assert len(key) == 32
KEY_DISK = 65535 * 512
assert not any(d[KEY_DISK:KEY_DISK + 512])
d[KEY_DISK:KEY_DISK + 40] = b'SYSAIKEY' + key
# The signed pack that travels to the HP's waiting room, and the plain one for the USB tool.
OUTM = R / 'modulos'
OUTM.mkdir(exist_ok=True)
(OUTM / 'paquete.bin').write_bytes(pack)
(OUTM / 'modulos.espera').write_bytes(pack + hmac.new(key, b'PCK' + pack, hashlib.sha256).digest())
print('Paquete', len(pack), 'de', PACK_SECTORS * 512, 'bytes; SHA-256', hashlib.sha256(pack).hexdigest())
# Only what changed against the last pack sent to the HP (lenovo.py records it in instalado.bin).
sys.path.insert(0, str(R / 'servicio'))
import parche
INSTALADO, PARCHE = OUTM / 'instalado.bin', OUTM / 'parche.espera'
PARCHE.unlink(missing_ok=True)
if INSTALADO.exists():
    base = INSTALADO.read_bytes()
    if base == pack:
        print('Parche: sin cambios respecto al HP')
    else:
        patch = parche.make_patch(base, pack, key)
        if patch:
            PARCHE.write_bytes(patch)
            print('Parche', len(patch), 'bytes:', ', '.join(n.decode() for n, _ in parche.diff(base, pack)))
        else:
            print('Parche: no posible, hace falta el paquete entero')
if os.environ.get('SOLO_MODULOS'):
    sys.exit(0)

# Stage2: read the pack before the lamas resources.
ext = bytearray(d[EXT:EXT + EXT_SIZE])
# The lamas loader and the graphics entry in this same extension already use both addresses.
drive = struct.unpack_from('<H', ext, ext.index(bytes.fromhex('8a16'), 0x800) + 2)[0]
gdtr = struct.unpack_from('<H', ext, ext.index(bytes.fromhex('0f0116'), 0x1000) + 3)[0]
print('unidad en', hex(drive), 'GDTR en', hex(gdtr))
tables = 0x1000
assert ext[tables + 0xE] == 0xE8
lamas = tables + 0x11 + struct.unpack_from('<h', ext, tables + 0xF)[0]
assert lamas == 0x800, hex(lamas)
assert not any(ext[PACK_ORG:0x800])
prefix = f'.equ PACK_ORG,{PACK_ORG}\n.equ PACK_PA,{PACK_PA}\n.equ PACK_RESERVE,0x8000000\n.equ PACK_SECTORS,{sectors}\n.equ PACK_LBA,{PACK_DISK//512}\n.equ LOADER_DRIVE,{drive}\n.equ GDTR,{gdtr}\n.equ LAMAS_LOAD,{lamas}\n'
(R / 'ext/pack_gen.S').write_text(prefix + (R / 'ext/pack.S').read_text())
run(B / 'clang.exe', '-target', 'i386-none-elf', '-c', R / 'ext/pack_gen.S', '-o', R / 'ext/pack.o')
assert 'R_386' not in text(B / 'llvm-readobj.exe', '--relocations', R / 'ext/pack.o')
run(B / 'llvm-objcopy.exe', '-O', 'binary', '--only-section=.text', R / 'ext/pack.o', R / 'ext/pack.bin')
code = (R / 'ext/pack.bin').read_bytes()
assert PACK_ORG + len(code) <= 0x800, len(code)
ext[PACK_ORG:PACK_ORG + len(code)] = code
struct.pack_into('<h', ext, tables + 0xF, PACK_ORG - (tables + 0x11))
d[EXT:EXT + EXT_SIZE] = ext
assert d[EXT_HASH:EXT_HASH + 4] == bytes.fromhex('a128d07a')
struct.pack_into('<I', d, EXT_HASH, fnv(bytes(ext)))

# The kernel grows from 1 to 2 MiB, by the user's decision (2026-11-08): it now spans 0x200000..0x400000.
# Page table 0xA000 already covers that range and frames 0x300..0x3FF are free; 0x400000 belongs to
# others, so 2 MiB is the ceiling. The new second MiB is reserved and empty (read-only, like the rest).
klen = struct.unpack_from('<I', d, 0x101110)[0]
assert klen == 0xff90f, 'tamano de partida inesperado'
if INICIO_IA:
    KERNEL_BYTES = 0x200000
    assert not any(d[KDISK + klen:KDISK + KERNEL_BYTES]), 'hay datos en el disco donde crece el nucleo'
    # stage2: largest accepted size.
    assert d[0x100294:0x10029A] == bytes.fromhex('663d00001000')
    struct.pack_into('<I', d, 0x100296, KERNEL_BYTES)
    # boot_reserve_kernel: exact end of the image, and largest accepted size.
    assert d[0x1075C7:0x1075D1] == bytes.fromhex('b80ff92f002d00002000')
    struct.pack_into('<I', d, 0x1075C8, KVA + KERNEL_BYTES)
    assert d[0x1075ED:0x1075F3] == bytes.fromhex('81fa00001000') and d[0x1075F9:0x1075FF] == bytes.fromhex('f7c2ff0f0000')
    struct.pack_into('<I', d, 0x1075EF, KERNEL_BYTES)
    # DMA allocator (xhci_dma.h, end>0x300000): refused every page, and with them the network card, once
    # the kernel passed 1 MiB. Compiled as (size-0x100001)>=0xFFF00000; now it accepts up to 2 MiB.
    assert d[0x11A953:0x11A958] == bytes.fromhex('b9ffffefff') and d[0x11A96B:0x11A971] == bytes.fromhex('81f90000f0ff')
    struct.pack_into('<I', d, 0x11A954, (0x100000000 - KERNEL_BYTES - 1) & 0xffffffff)
    struct.pack_into('<I', d, 0x11A96D, 0x100000000 - KERNEL_BYTES)
    # Stage2 header: exact bytes, bytes rounded to pages, sectors. The checksum goes in below.
    assert struct.unpack_from('<I', d, 0x101120)[0] == 0x100000 and struct.unpack_from('<I', d, 0x101128)[0] == 0x7fd
    struct.pack_into('<I', d, 0x101110, KERNEL_BYTES)
    struct.pack_into('<I', d, 0x101120, KERNEL_BYTES)
    struct.pack_into('<I', d, 0x101128, KERNEL_BYTES // 512)
    klen = KERNEL_BYTES
# The kernel's "help" (user, 2026-11-13: "que tambien esten listados en el comando help"): the same string,
# rewritten to name the module commands too. It must not grow: a shorter text is padded with zeros.
HELP_OLD_START = b'help     Lista de comandos\n'
HELP_NEW = (
    "help / ayuda  Esta lista / ventana de ayuda con todo explicado (F7 en Inicio)\n"
    "ia TEXTO      Pregunta a la IA; una tecla la detiene\n"
    "ia ...        cargar N | nuevo | ventana | hardware | saber | reposo\n"
    "ia ...        investiga T | investigacion | autonomo | propon T | notas P\n"
    "ia web URL    Descarga una direccion y muestra lo que contesta\n"
    "A la IA       'abre el navegador', 'abre el explorador', 'abre la calc'...\n"
    "Raton         marcar texto de la IA: se copia a Portapapeles.txt\n"
    "Programas     archivos | calc | editor [N] | damas | ajedrez\n"
    "disco         ls | leer N | escribir N T | borrar N | prueba | formatear SI\n"
    "disco         aplicar [SI]: modulos en espera | restaurar [SI]: la anterior\n"
    "servicio      Mantenimiento: llama al Lenovo; una tecla lo apaga\n"
    "tarjeta       Estado de la red; tarjeta reiniciar | web [prueba SITIO]\n"
    "red           bajar URL N [SHA] | medir URL | estado\n"
    "salir         reiniciar | apagar\n"
    "version time hw mem pci usb dma dcbaa clear: sistema\n"
    "net ip ping dns tcp tls http roots: red del nucleo (ip IP MASCARA GATEWAY)\n"
    "disk [list] dir type load save over del run app: disco y pruebas\n"
    "mouse video cursor client window: pantalla y raton\n"
).encode('latin-1')
h_at = d.find(HELP_OLD_START, KDISK, KDISK + klen)
assert h_at > 0 and d.find(HELP_OLD_START, h_at + 1, KDISK + klen) < 0, 'texto de help no encontrado'
h_end = d.index(b'\0', h_at)
assert len(HELP_NEW) < h_end - h_at, (len(HELP_NEW), h_end - h_at)
d[h_at:h_end] = HELP_NEW + bytes(h_end - h_at - len(HELP_NEW))
print('help', len(HELP_NEW), 'de', h_end - h_at, 'bytes')
print('Nucleo', klen, 'bytes')
struct.pack_into('<I', d, 0x101114, fnv(d[KDISK:KDISK + klen]))
OUT.write_bytes(d)
print('Imagen', OUT.name, 'SHA-256', hashlib.sha256(d).hexdigest())
