# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Builds uefi/BOOTX64.EFI and SystemAI_UEFI.img: SystemAI_NUCLEO2.img as it is (it still starts by BIOS) plus a
small FAT16 partition (type EF, entry 3) in the gap between the kernel and the pack, so that a disk installed from it
(otros_pc/instalar) has its data partition where it always is, with \\EFI\\BOOT\\BOOTX64.EFI, the file every UEFI PC runs from
a USB. The service key is NOT put in this image: it is for other PCs. Usage: python hacer_uefi.py"""
import hashlib, struct, subprocess, sys
from pathlib import Path
H = Path(__file__).resolve().parent; R = H.parent; P = R.parent.parent; OUT = R / 'out'
B = Path(r'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin')
def run(*a):
    r = subprocess.run([str(x) for x in a], capture_output=True, text=True)
    if r.returncode: sys.exit(f'FALLO: {" ".join(map(str, a))}\n{r.stdout}{r.stderr}')
# 256 letters of 8x16, one a line (public domain, from SeaBIOS: licencia/TERCEROS.md)
font = bytes.fromhex((H / 'fuente8x16.txt').read_text()); assert len(font) == 4096
(OUT / 'uefi_fuente.c').write_text('const unsigned char font8x16[4096]={' + ','.join(map(str, font)) + '};\n')
objs = []
for c in (H / 'uefi.c', OUT / 'uefi_fuente.c'):
    o = OUT / (c.stem + '_efi.o'); objs.append(o)
    run(B / 'clang.exe', '--target=x86_64-unknown-windows', '-ffreestanding', '-fno-builtin', '-fshort-wchar', '-mno-red-zone',
        '-fno-stack-protector', '-mno-stack-arg-probe', '-mgeneral-regs-only', '-O2', '-Wall', '-Werror', '-c', c, '-o', o)
efi = OUT / 'BOOTX64.EFI'
run(B / 'ld.lld.exe', '-m', 'i386pep', '-Xlink=-subsystem:efi_application', '-e', 'efi_main', '--dynamicbase', '-o', efi, *objs)
app = efi.read_bytes()
# The linker's date, always the same (2026-12-22): it changed the loader's sectors, and with them the update by parts.
stamp = app[struct.unpack_from('<I', app, 60)[0] + 8:][:4]; assert app.count(stamp) == 2; app = app.replace(stamp, bytes.fromhex('6bb32a6b')); efi.write_bytes(app)

START, SECTORS, SPC, RSV, ROOT = 3072, 0x9000 - 3072, 4, 4, 512   # 16 MiB, clusters of 2 KiB
FATS = 64; DATA = RSV + 2 * FATS + ROOT // 16; clusters = (SECTORS - DATA) // SPC
assert 4085 <= clusters < 65525 and (clusters + 2) * 2 <= FATS * 512
vol = bytearray(SECTORS * 512)
bpb = b'\xEB\x3C\x90SISTIAN ' + struct.pack('<HBHBHHBHHHII', 512, SPC, RSV, 2, ROOT, 0, 0xF8, FATS, 63, 255, START, SECTORS)
vol[0:62] = bpb + struct.pack('<BBBI', 0x80, 0, 0x29, 0x53414E32) + b'SISTEMAIA  FAT16   '
vol[510:512] = b'\x55\xaa'
fat = [0xFFF8, 0xFFFF]; 
def put(data):
    n = max(1, -(-len(data) // (SPC * 512))); first = len(fat)
    fat.extend(list(range(first + 1, first + n)) + [0xFFFF])
    at = (DATA + (first - 2) * SPC) * 512; vol[at:at + len(data)] = data
    return first
DATE = (2026 - 1980) << 9 | 12 << 5 | 18
def ent(name, attr, cl, size=0): return name.ljust(11).encode() + struct.pack('<BBBHHHHHHHI', attr, 0, 0, 0, DATE, DATE, 0, 0, DATE, cl, size)
assert len(fat) == 2
c_efi = put(bytes(SPC * 512)); c_boot = put(bytes(SPC * 512)); c_app = put(app)
def at(cl): return (DATA + (cl - 2) * SPC) * 512
d = ent('.', 16, c_efi) + ent('..', 16, 0) + ent('BOOT', 16, c_boot); vol[at(c_efi):at(c_efi) + len(d)] = d
d = ent('.', 16, c_boot) + ent('..', 16, c_efi) + ent('BOOTX64 EFI', 32, c_app, len(app)); vol[at(c_boot):at(c_boot) + len(d)] = d
d = ent('EFI', 16, c_efi); vol[(RSV + 2 * FATS) * 512:(RSV + 2 * FATS) * 512 + len(d)] = d
table = struct.pack(f'<{len(fat)}H', *fat)
for k in range(2): vol[(RSV + k * FATS) * 512:(RSV + k * FATS) * 512 + len(table)] = table

img = bytearray((P / 'SystemAI_NUCLEO2.img').read_bytes()); assert len(img) == 65536 * 512
assert not any(img[START * 512:0x9000 * 512]), 'el hueco entre el nucleo y el paquete ha de estar libre'
img[65535 * 512:65536 * 512] = bytes(512)                       # no service key
assert not any(img[0x1CE:0x1FE]), 'las otras particiones han de estar libres'
# Entry 1 (active, for the BIOS) only over the pack: UEFI refuses a table whose partitions overlap.
img[0x1C6:0x1CE] = struct.pack('<II', 0x9000, 65536 - 0x9000)
img[0x1DE:0x1EE] = bytes([0, 0xFE, 0xFF, 0xFF, 0xEF, 0xFE, 0xFF, 0xFF]) + struct.pack('<II', START, SECTORS)
img[START * 512:0x9000 * 512] = vol
# What INSTALAR.MOD writes before the pack: the sectors that are not zeros, up to the end of the loader's file.
end = START + (at(c_app) + len(app) + 511) // 512
runs, s = [], 0
while s < end:
    if any(img[s * 512:s * 512 + 512]):
        e = s
        while e < end and any(img[e * 512:e * 512 + 512]): e += 1
        runs.append((s, e - s)); s = e
    else: s += 1
dat = struct.pack('<4sIII', b'INST', end, len(runs), 0) + b''.join(struct.pack('<II', a, n) + img[a * 512:(a + n) * 512] for a, n in runs)
sys.path.insert(0, str(R.parent / 'web5' / 'servicio')); import parche
mods = parche.parse(bytes(img[0x9000 * 512:65535 * 512])); boot = mods.pop(); assert boot[0] == b'ARRANQUE'
# The internal Wi-Fi (RTL8852BT) needs Realtek's firmware, which the source package does not carry (linux-firmware,
# rtw89/rtw8852bt_fw.bin): without the file the image is made without that Wi-Fi.
FW = R / 'otros_pc/wifi2/rtw8852bt_fw.bin'; WIFI2 = ('WIFI2',) if FW.exists() else ()
if not WIFI2: print('Sin Wi-Fi interno: falta otros_pc/wifi2/rtw8852bt_fw.bin (linux-firmware, rtw89/)')
mods += [((n + '.MOD').encode(), (OUT / 'otros' / (n + '.MOD')).read_bytes()) for n in ('INSTALAR', 'TARJETA2', 'PONHORA', *WIFI2, 'TACTIL', 'MICAMD', 'BATERIA')] + ([(b'RTW8852BT_FW', FW.read_bytes())] if WIFI2 else []) + [(b'INSTALAR.DAT', dat), (b'RED.DHCP', b'si\n'), boot]
pack = parche.build(mods); assert parche.parse(pack) == mods and len(pack) <= 28671 * 512, len(pack)
img[0x9000 * 512:65535 * 512] = pack.ljust(28671 * 512, b'\0')
out = P / 'SystemAI_UEFI.img'; out.write_bytes(img)
print(f'BOOTX64.EFI {len(app)} bytes; {out.name} {out.stat().st_size} bytes, SHA-256 {hashlib.sha256(img).hexdigest()}')
