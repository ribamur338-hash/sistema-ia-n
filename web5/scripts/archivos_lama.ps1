# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Salida, [string]$Base = '..\..\..\SystemAI_WEB12.img')
# Tests opening ARCHIVOS.MOD from the lama Archivos > Explorar in QEMU, by keyboard and by mouse,
# the way back to the lamas, and the monitor. Throwaway disk in $Salida; nothing in the project changes.
$ErrorActionPreference = 'Stop'
$s = $PSScriptRoot; $mon = "$s\mon.ps1"; $w = Split-Path $s
$py = 'C:\Users\User\herramientas_systemai\python\python.exe'
New-Item -ItemType Directory -Force $Salida | Out-Null; Set-Location $Salida
$img = [IO.File]::ReadAllBytes((Join-Path $s $Base)); $pack = [IO.File]::ReadAllBytes("$w\modulos\paquete.bin")
[Array]::Clear($img, 0x1200000, 983040); [Array]::Copy($pack, 0, $img, 0x1200000, $pack.Length)
[IO.File]::WriteAllBytes("$Salida\sistema.img", $img)
[IO.File]::WriteAllBytes("$Salida\notas.txt", [Text.Encoding]::ASCII.GetBytes('hola'))
& $py -B "$s\disco_datos.py" sistema.img disco.raw 1 notas.txt | Out-Null
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep -Seconds 3
$a = @('-machine','q35','-cpu','Haswell-noTSX','-m','2G','-display','none','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1,dhcpstart=192.168.1.100','-device','e1000,netdev=n0','-debugcon','file:e9.log','-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot','-drive','file=disco.raw,format=raw,if=none,id=d0','-device','ide-hd,drive=d0,bus=ide.0','-device','qemu-xhci,id=x0','-device','usb-kbd,bus=x0.0','-device','usb-mouse,bus=x0.0')
$null = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -WorkingDirectory $Salida -PassThru -WindowStyle Hidden
function Foto($n) { & $mon -Commands @("screendump $n.png -f png") | Out-Null; Start-Sleep -Seconds 1 }
function K([string[]]$t, $e = 2) { & $mon -Commands ($t | ForEach-Object { "sendkey $_" }) -DelayMs 300 | Out-Null; Start-Sleep -Seconds $e }
function Ir($n, $dx, $dy) { $to = @(); foreach ($i in 1..14) { $to += 'mouse_move -200 -200' }; foreach ($i in 1..$n) { $to += "mouse_move $dx $dy" }; & $mon -Commands $to -DelayMs 90 | Out-Null; Start-Sleep -Seconds 1 }
function Clic { & $mon -Commands @('mouse_button 1','mouse_button 0') -DelayMs 150 | Out-Null }
Start-Sleep -Seconds 18
K @('f4') 3; Foto '0_lamas'
K @('left') 4; Foto '1_lama_archivos'
K @('ret') 5; Foto '2_explorador_teclado'
K @('ret'); Foto '3_datos'
K @('esc') 4; Foto '4_vuelta_lamas'
Ir 8 25 20; Clic; Start-Sleep -Seconds 5; Foto '5_explorador_raton'
Ir 13 97 1; Clic; Start-Sleep -Seconds 4; Foto '6_vuelta_con_x'
K @('right','right','right') 8; Foto '7_herramientas'
K @('down') 1; K @('ret') 4; Foto '8_monitor'
& $mon -Commands @('quit') -DelayMs 500 | Out-Null; Start-Sleep -Seconds 2
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Remove-Item disco.raw, sistema.img -ErrorAction SilentlyContinue
Get-ChildItem *.png | ForEach-Object Name
