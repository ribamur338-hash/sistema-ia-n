# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Salida, [string]$Base = '..\..\..\SystemAI_WEB12.img')
# Tests AJEDREZ.MOD in QEMU: from the console, e2-e4 by keyboard, the computer's answer, then
# Juegos > Ajedrez from the lamas and Esc back to them. Throwaway disk; screenshots in $Salida.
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
$a = @('-machine','q35','-cpu','Haswell-noTSX','-m','2G','-display','none','-netdev','user,id=n0','-device','e1000,netdev=n0','-debugcon','file:e9.log','-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot','-drive','file=disco.raw,format=raw,if=none,id=d0','-device','ide-hd,drive=d0,bus=ide.0','-device','qemu-xhci,id=x0','-device','usb-kbd,bus=x0.0','-device','usb-mouse,bus=x0.0')
$null = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -WorkingDirectory $Salida -PassThru -WindowStyle Hidden
function Foto($n) { & $mon -Commands @("screendump $n.png -f png") | Out-Null; Start-Sleep -Seconds 1 }
function K([string[]]$t, $e = 2) { & $mon -Commands ($t | ForEach-Object { "sendkey $_" }) -DelayMs 300 | Out-Null; Start-Sleep -Seconds $e }
function Ir($n, $dx, $dy) { $to = @(); foreach ($i in 1..14) { $to += 'mouse_move -200 -200' }; foreach ($i in 1..$n) { $to += "mouse_move $dx $dy" }; & $mon -Commands $to -DelayMs 90 | Out-Null; Start-Sleep -Seconds 1 }
function Clic { & $mon -Commands @('mouse_button 1','mouse_button 0') -DelayMs 150 | Out-Null; Start-Sleep -Seconds 2 }
Start-Sleep -Seconds 18
# Juegos is six lamas right of Internet, where F4 lands after a fresh start.
K @('f4') 3; K @('right','right','right','right','right','right') 5; K @('down') 1; Foto '5_lama_juegos'
K @('ret') 12; Foto '6_desde_lama'
K @('esc') 6; Foto '7_vuelta_lama'
K @('f1') 6
K @('f4') 3; K @('right','right') 1; K @('ret') 6; K @('ret') 2
& "$s\keys.ps1" -Text 'ajedrez'; Start-Sleep -Seconds 10; Foto '0_abierto'
# The cursor starts on e2: Enter shows it, Enter picks the pawn, up twice, Enter plays e2-e4.
K @('ret') 1; K @('ret') 2; Foto '1_elegido'
K @('up','up') 1; K @('ret') 2; Foto '2_jugada'
Start-Sleep -Seconds 12; Foto '3_respuesta'
K @('esc') 4; Foto '4_consola'
& $mon -Commands @('quit') -DelayMs 500 | Out-Null; Start-Sleep -Seconds 2
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Remove-Item disco.raw, sistema.img -ErrorAction SilentlyContinue
Get-ChildItem *.png | ForEach-Object Name
