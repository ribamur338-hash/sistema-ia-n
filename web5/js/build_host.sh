#!/bin/sh
# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# Builds js/host/js_host.exe: the JavaScript engine with SYSTEM AI's mini libc, tested on Windows.
# No C library: Windows only gives the text output and the clock (host/host.c). The system's own
# build of the engine uses these same sources and flags, for another target.
set -e
cd "$(dirname "$0")"
B="/c/Users/User/herramientas_systemai/clang/llvm-mingw-20261006-ucrt-x86_64/bin"
Q=descargas/quickjs/quickjs-2026-06-04
O=host/obj
mkdir -p $O
V=$(cat $Q/VERSION)
F="--target=x86_64-w64-mingw32 -U_WIN32 -U_WIN64 -U__MINGW32__ -U__MINGW64__ -ffreestanding -nostdlibinc -isystem libc/include -I $Q -DNDEBUG -Os -msse4.1 -mno-stack-arg-probe -fno-stack-protector -ffunction-sections -fdata-sections"
"$B/clang.exe" $F -w -D__EMSCRIPTEN__ "-DCONFIG_VERSION=\"$V\"" -c $Q/quickjs.c -o $O/quickjs.o
for f in libregexp libunicode dtoa cutils; do "$B/clang.exe" $F -w -c $Q/$f.c -o $O/$f.o; done
"$B/clang.exe" $F -Wall -Wno-unused-function -c libc/libc.c -o $O/libc.o
"$B/clang.exe" $F -Wall -c motor.c -o $O/motor.o
"$B/clang.exe" --target=x86_64-w64-mingw32 -ffreestanding -Os -mno-stack-arg-probe -Wall -c host/host.c -o $O/host.o
"$B/clang.exe" --target=x86_64-w64-mingw32 -nostdlib -Wl,-e,entry -Wl,--gc-sections -Wl,--subsystem,console $O/*.o -lkernel32 -o host/js_host.exe
"$B/llvm-size.exe" $O/quickjs.o $O/libregexp.o $O/libunicode.o $O/dtoa.o $O/cutils.o $O/libc.o $O/motor.o
ls -la host/js_host.exe
# The page scripts, tested the same way: host/js_pagina.exe FILE.html
"$B/clang.exe" $F -Wall -c pagina.c -o $O/pagina.o
"$B/clang.exe" --target=x86_64-w64-mingw32 -ffreestanding -Os -mno-stack-arg-probe -Wall -c host/host_pagina.c -o host/host_pagina.o
"$B/clang.exe" --target=x86_64-w64-mingw32 -nostdlib -Wl,-e,entry -Wl,--gc-sections -Wl,--subsystem,console $O/quickjs.o $O/libregexp.o $O/libunicode.o $O/dtoa.o $O/cutils.o $O/libc.o $O/pagina.o host/host_pagina.o -lkernel32 -o host/js_pagina.exe
ls -la host/js_pagina.exe
