# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# Builds wk (WPE WebKit launcher) against Alpine 3.21's libraries.
cd "$(dirname "$0")"
B=C:/Users/User/herramientas_systemai/clang/llvm-mingw-20261006-ucrt-x86_64/bin; SR=C:/Users/User/herramientas_systemai/musl/sysroot; RR=C:/Users/User/herramientas_systemai/webkit/raiz; R=$RR/usr/lib
$B/clang.exe --target=x86_64-linux-musl -nostdinc -isystem $SR/include -fPIE -O2 "$@" -c wk.c -o wk.o || exit 1
MSYS_NO_PATHCONV=1 $B/ld.lld.exe -m elf_x86_64 -pie --dynamic-linker /lib/ld-musl-x86_64.so.1 -o wk $SR/lib/Scrt1.o $SR/lib/crti.o wk.o $R/libWPEWebKit-2.0.so.1 $R/libwpe-1.0.so.1 $R/libWPEBackend-fdo-1.0.so.1 $R/libwayland-server.so.0 $R/libglib-2.0.so.0 $R/libgobject-2.0.so.0 $R/libcairo.so.2 $R/libWPEWebKit-2.0.so.1 $RR/lib/libc.musl-x86_64.so.1 $SR/lib/crtn.o
