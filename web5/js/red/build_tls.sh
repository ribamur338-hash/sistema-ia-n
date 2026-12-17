#!/bin/sh
# Builds red/tls_wolf.a: wolfSSL 5.9.4 (red/wolfssl, unchanged upstream) with red/tls_port/user_settings.h,
# for JS.BIN (CPL3, fixed addresses). build_js.sh links it in when it is there.
set -e
cd "$(dirname "$0")"
B="/c/Users/User/herramientas_systemai/clang/llvm-mingw-20261006-ucrt-x86_64/bin"
O=obj_tls
mkdir -p $O
F="--target=x86_64-none-elf -ffreestanding -nostdlibinc -isystem ../libc/include -I tls_port -I wolfssl -DWOLFSSL_USER_SETTINGS -DNDEBUG -Os -fpie -msse4.1 -fno-stack-protector -ffunction-sections -fdata-sections -fno-asynchronous-unwind-tables -fno-unwind-tables -w"
for f in src/ssl src/tls src/tls13 src/internal src/keys src/wolfio \
  wolfcrypt/src/aes wolfcrypt/src/asn wolfcrypt/src/coding wolfcrypt/src/ecc wolfcrypt/src/hash wolfcrypt/src/hmac wolfcrypt/src/kdf \
  wolfcrypt/src/logging wolfcrypt/src/memory wolfcrypt/src/random wolfcrypt/src/sha wolfcrypt/src/sha256 wolfcrypt/src/sha512 wolfcrypt/src/rsa \
  wolfcrypt/src/sp_int wolfcrypt/src/sp_c64 wolfcrypt/src/wc_port wolfcrypt/src/wolfmath wolfcrypt/src/chacha wolfcrypt/src/poly1305 \
  wolfcrypt/src/chacha20_poly1305 wolfcrypt/src/curve25519 wolfcrypt/src/fe_operations wolfcrypt/src/signature wolfcrypt/src/error; do
  "$B/clang.exe" $F -c wolfssl/$f.c -o $O/$(echo $f | tr / _).o
done
rm -f tls_wolf.a
"$B/llvm-ar.exe" rcs tls_wolf.a $O/*.o
ls -la tls_wolf.a
