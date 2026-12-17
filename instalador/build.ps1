# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# Assembles the installer and joins it with the system image and its data partition entry.
$ErrorActionPreference = 'Stop'
$h = $PSScriptRoot
$B = 'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin'
$p = 'C:\Users\User\Desktop\imagen systemai'
& "$B\clang.exe" --target=i386-none-elf -c "$h\inst.S" -o "$h\inst.o"
if ($LASTEXITCODE) { throw 'ensamblador' }
& "$B\ld.lld.exe" -m elf_i386 --image-base=0 -Ttext=0x7c00 -e _start --oformat=binary "$h\inst.o" -o "$h\inst.bin"
if ($LASTEXITCODE) { throw 'enlazador' }
$code = [IO.File]::ReadAllBytes("$h\inst.bin")
"Instalador: $($code.Length) bytes (maximo $(17*512))"
if ($code.Length -gt 17*512) { throw 'Programa demasiado grande' }
$system = [IO.File]::ReadAllBytes("$p\SystemAI_AHCI_PRUEBA.img")
if ($system.Length -ne 65536*512) { throw 'Tamano del sistema' }
# Partition 2 of the installed disk: everything after the system, type 0xDB.
$total = [uint32]488397168; $start = [uint32]65536
$e = [byte[]](0x00,0xFE,0xFF,0xFF,0xDB,0xFE,0xFF,0xFF) + [BitConverter]::GetBytes($start) + [BitConverter]::GetBytes([uint32]($total-$start))
for ($i = 0; $i -lt 16; $i++) { if ($system[0x1CE+$i] -ne 0) { throw 'Entrada 2 ocupada' }; $system[0x1CE+$i] = $e[$i] }
$out = "$p\SystemAI_INSTALADOR.img"
$fs = [IO.File]::Create($out)
$fs.Write($code, 0, $code.Length)
$fs.SetLength(2048*512)
$fs.Seek(2048*512, 'Begin') | Out-Null
$fs.Write($system, 0, $system.Length)
$fs.Close()
"Imagen: $((Get-Item $out).Length) bytes"
"SHA-256: $((Get-FileHash $out -Algorithm SHA256).Hash)"
