#!/bin/sh
# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# Builds js/JS.BIN, the browser's JavaScript engine for SYSTEM AI: QuickJS + mini libc + page scripts,
# linked at its fixed addresses (js/jsmapa.h). JS.BIN = one 512-byte sector with the header (struct JsHead)
# and then the image: code and constants, then the starting variables. It goes to the system area of the
# disk (LBA 0xA000) by "disco aplicar SI"; JSCARGA.BIN reads it from there.
set -e
cd "$(dirname "$0")"
B="/c/Users/User/herramientas_systemai/clang/llvm-mingw-20261006-ucrt-x86_64/bin"
P="/c/Users/User/herramientas_systemai/python/python.exe"
Q=descargas/quickjs/quickjs-2026-06-04
O=sistema/obj
mkdir -p $O
V=$(cat $Q/VERSION)
F="--target=x86_64-none-elf -ffreestanding -nostdlibinc -isystem libc/include -I $Q -DNDEBUG -Os -fpie -msse4.1 -fno-stack-protector -ffunction-sections -fdata-sections -fno-asynchronous-unwind-tables -fno-unwind-tables"
"$B/clang.exe" $F -w -D__EMSCRIPTEN__ "-DCONFIG_VERSION=\"$V\"" -c $Q/quickjs.c -o $O/quickjs.o
for f in libregexp libunicode dtoa cutils; do "$B/clang.exe" $F -w -c $Q/$f.c -o $O/$f.o; done
"$B/clang.exe" $F -Wall -Wno-unused-function -c libc/libc.c -o $O/libc.o
"$B/clang.exe" $F -Wall -c pagina.c -o $O/pagina.o
"$B/clang.exe" $F -Wall -Wno-unused-function -c maqueta.c -o $O/maqueta.o
"$B/clang.exe" $F -Wall -Wno-unused-function -O2 -c imagen.c -o $O/imagen.o
# TrueType letters (2026-11-13): stb_truetype and the DejaVu fonts cut by fuentes/recortar.py.
"$B/clang.exe" $F -w -O2 -c fuente.c -o $O/fuente.o
"$B/clang.exe" --target=x86_64-none-elf -c fuentes/fuentes.S -o $O/fuentes.o
for f in red url cookies; do "$B/clang.exe" $F -Wall -Wno-unused-function -c red/$f.c -o $O/red_$f.o; done
# TLS: wolfSSL (red/tls.c) when its library is built (red/build_tls.sh); otherwise https stays with the kernel.
if [ -f red/tls_wolf.a ]; then "$B/clang.exe" $F -Wall -I red/tls_port -I red/wolfssl -DWOLFSSL_USER_SETTINGS -c red/tls.c -o $O/red_tls.o; else "$B/clang.exe" $F -Wall -c red/tls_nada.c -o $O/red_tls.o; fi
"$B/clang.exe" $F -Wall -c sistema/entrada.c -o $O/entrada.o
"$B/ld.lld.exe" -static --gc-sections -T sistema/js.ld $O/*.o $(ls red/tls_wolf.a 2>/dev/null) -o sistema/js.elf
"$P" -I -B - <<'PY'
import struct, subprocess
from pathlib import Path
B = Path(r'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin')
e = Path('sistema/js.elf')
syms = {p[2]: int(p[0], 16) for p in (l.split() for l in subprocess.check_output([str(B / 'llvm-nm.exe'), str(e)], text=True).splitlines()) if len(p) == 3}
rel = subprocess.check_output([str(B / 'llvm-readelf.exe'), '-r', str(e)], text=True)
assert 'There are no relocations' in rel, rel[:2000]
subprocess.run([str(B / 'llvm-objcopy.exe'), '-O', 'binary', '--only-section=.text', '--only-section=.rodata', str(e), 'sistema/code.bin'], check=True)
subprocess.run([str(B / 'llvm-objcopy.exe'), '-O', 'binary', '--only-section=.data', str(e), 'sistema/data.bin'], check=True)
code, data = Path('sistema/code.bin').read_bytes(), Path('sistema/data.bin').read_bytes()
code_bytes = syms['_code_end'] - 0x97600000
data_bytes = syms['_data_end'] - 0x97400000
bss_bytes = syms['_bss_end'] - syms['_data_end']
assert len(code) == code_bytes, (len(code), code_bytes)
assert len(data) == data_bytes, (len(data), data_bytes)
assert syms['js_entries'] == 0x97600000
assert code_bytes + data_bytes <= 0x200000, 'NO CABE EN SU PAGINA'
assert data_bytes + bss_bytes <= 0x100000, 'VARIABLES DEMASIADO GRANDES'
image = code + data
h = 2166136261
for b in image:
    h = ((h ^ b) * 16777619) & 0xffffffff
head = struct.pack('<QIIII', 0x314e49474e45534a, code_bytes, data_bytes, bss_bytes, h).ljust(64, b'\0').ljust(512, b'\0')
Path('JS.BIN').write_bytes(head + image)
print('JS.BIN', len(head + image), 'bytes: codigo', code_bytes, 'variables', data_bytes, '+', bss_bytes, 'FNV', hex(h))
PY
