#!/bin/bash
# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# Compiles rtw89 (Linux's driver, beside) for WIFI2.MOD: comp.sh [file...]; objects in out/wifi2
cd "$(dirname "$0")"; O=../../out/wifi2; mkdir -p $O
CC=$(find /c/Users/User/herramientas_systemai/clang -maxdepth 4 -name clang.exe | head -1)
F="--target=x86_64-none-elf -ffreestanding -fno-builtin -nostdlib -fpie -fvisibility=hidden -mno-red-zone -fno-stack-protector -fno-asynchronous-unwind-tables -Os -mstackrealign -ffunction-sections -fdata-sections -fno-strict-aliasing -fwrapv -fno-delete-null-pointer-checks -w -Werror=implicit-function-declaration -Werror=int-conversion -Werror=incompatible-pointer-types -ferror-limit=0 -Icompat -Irtw89"
for f in ${@:-rtw89/*.c}; do b=$(basename $f .c); ( "$CC" $F -c $f -o $O/$b.o > $O/$b.err 2>&1 || rm -f $O/$b.o ) & done; wait
AR=$(dirname "$CC")/llvm-ar.exe; L=$(for f in rtw89/*.c; do echo $O/$(basename $f .c).o; done); rm -f $O/librtw89.a; "$AR" rcs $O/librtw89.a $L   # what libs.txt links
