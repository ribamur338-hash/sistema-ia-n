# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Name)
# Compiles the protocol module with the flags from compile_net44.py.
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
$B = 'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin'
$flags = '--target=x86_64-none-elf','-Oz','-ffreestanding','-fpie','-fvisibility=hidden','-fno-stack-protector','-mno-red-zone','-mgeneral-regs-only','-fno-jump-tables','-fno-asynchronous-unwind-tables','-fno-unwind-tables','-Wall','-Wextra','-Werror'
$objs = @()
foreach ($u in 'net44','net44_link','arp44','ipv4_44','icmp44','udp45','dns45','tcp46','http58_loader','tls49_bridge') {
  $o = "$here\obj_$u.o"
  & "$B\clang.exe" @flags -c "$here\src\$u.c" -o $o
  if ($LASTEXITCODE) { throw "clang $u" }
  $objs += $o
}
$elf = "$here\$Name.elf"; $bin = "$here\$Name.bin"
& "$B\ld.lld.exe" -pie --no-dynamic-linker -T "$here\src\net44.ld" @objs -o $elf
if ($LASTEXITCODE) { throw 'lld' }
$rel = & "$B\llvm-readelf.exe" -r $elf | Out-String
if ($rel -notmatch 'There are no relocations') { throw 'relocations' }
$sec = & "$B\llvm-readelf.exe" -S $elf | Out-String
if ($sec -match '\.bss|\.data') { throw 'bss/data' }
& "$B\llvm-objcopy.exe" -O binary --only-section=.text $elf $bin
"$Name.bin: $((Get-Item $bin).Length) bytes"
