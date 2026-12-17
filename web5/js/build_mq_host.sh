#!/bin/sh
# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# Builds js/host/mq_host.exe: the layout engine (maqueta.c) on Windows, for scripts/maqueta_host.py.
set -e
cd "$(dirname "$0")"
B="/c/Users/User/herramientas_systemai/clang/llvm-mingw-20261006-ucrt-x86_64/bin"
O=host/obj_mq
mkdir -p $O
F="-DMQ_HOST --target=x86_64-w64-mingw32 -U_WIN32 -U_WIN64 -U__MINGW32__ -U__MINGW64__ -ffreestanding -nostdlibinc -isystem libc/include -DNDEBUG -O1 -msse4.1 -mno-stack-arg-probe -fno-stack-protector -ffunction-sections -fdata-sections"
"$B/clang.exe" $F -w -c libc/libc.c -o $O/libc.o
"$B/clang.exe" $F -w -c maqueta.c -o $O/maqueta.o
"$B/clang.exe" $F -w -c red/url.c -o $O/url.o
"$B/clang.exe" $F -w -O2 -c fuente.c -o $O/fuente.o
"$B/clang.exe" --target=x86_64-w64-mingw32 -c fuentes/fuentes.S -o $O/fuentes.o
"$B/clang.exe" --target=x86_64-w64-mingw32 -ffreestanding -O1 -mno-stack-arg-probe -w -c host/mq_host.c -o $O/mq_host.o
"$B/clang.exe" --target=x86_64-w64-mingw32 -nostdlib -Wl,-e,entry -Wl,--gc-sections -Wl,--subsystem,console -Wl,--stack,16777216 $O/*.o -lkernel32 -o host/mq_host.exe
ls -la host/mq_host.exe
