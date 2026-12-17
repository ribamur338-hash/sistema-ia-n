# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Salida, [string]$Base = '..\..\..\SystemAI_WEB12.img')
# Tests ARCHIVOS.MOD in QEMU on a throwaway disk: WEB12 with the new pack and a few data files.
# Leaves screenshots in $Salida. Nothing in the project changes.
$ErrorActionPreference = 'Stop'
$s = $PSScriptRoot; $mon = "$s\mon.ps1"; $w = Split-Path $s
$py = 'C:\Users\User\herramientas_systemai\python\python.exe'
New-Item -ItemType Directory -Force $Salida | Out-Null; Set-Location $Salida
$img = [IO.File]::ReadAllBytes((Join-Path $s $Base)); $pack = [IO.File]::ReadAllBytes("$w\modulos\paquete.bin")
[Array]::Clear($img, 0x1200000, 983040); [Array]::Copy($pack, 0, $img, 0x1200000, $pack.Length)
[IO.File]::WriteAllBytes("$Salida\sistema.img", $img)
[IO.File]::WriteAllBytes("$Salida\notas.txt", [Text.Encoding]::ASCII.GetBytes('hola'))
[IO.File]::WriteAllBytes("$Salida\foto.png", (New-Object byte[] 300000))
& $py -B "$s\disco_datos.py" sistema.img disco.raw 1 notas.txt foto.png "$w\modulos\modulos.espera=modulos.espera" | Out-Null
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep -Seconds 3
$a = @('-machine','q35','-cpu','Haswell-noTSX','-m','2G','-display','none','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1,dhcpstart=192.168.1.100','-device','e1000,netdev=n0','-debugcon','file:e9.log','-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot','-drive','file=disco.raw,format=raw,if=none,id=d0','-device','ide-hd,drive=d0,bus=ide.0','-device','qemu-xhci,id=x0','-device','usb-kbd,bus=x0.0','-device','usb-mouse,bus=x0.0')
$null = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -WorkingDirectory $Salida -PassThru -WindowStyle Hidden
function Foto($n) { & $mon -Commands @("screendump $n.png -f png") | Out-Null; Start-Sleep -Seconds 1 }
function K([string[]]$t, $e = 2) { & $mon -Commands ($t | ForEach-Object { "sendkey $_" }) -DelayMs 300 | Out-Null; Start-Sleep -Seconds $e }
Start-Sleep -Seconds 18
K @('f4') 3; K @('right','right') 1; K @('ret') 4
& "$s\keys.ps1" -Text 'disco ls'; Start-Sleep -Seconds 3; Foto '0_consola'
& "$s\keys.ps1" -Text 'archivos'; Start-Sleep -Seconds 4; Foto '1_raiz'
K @('ret'); Foto '2_datos'
K @('down'); Foto '3_seleccion'
K @('backspace'); K @('down'); K @('ret'); Foto '4_modulos'
K @('backspace'); K @('down','down'); K @('ret'); Foto '5_nucleo'
# Mouse: to the top-left corner, then onto the navigation pane's Sistema row and click.
$to = @(); foreach ($i in 1..12) { $to += 'mouse_move -200 -200' }; foreach ($i in 1..3) { $to += 'mouse_move 30 60' }
& $mon -Commands $to -DelayMs 100 | Out-Null; Start-Sleep -Seconds 1; Foto '6_puntero'
& $mon -Commands @('mouse_button 1','mouse_button 0') -DelayMs 200 | Out-Null; Start-Sleep -Seconds 2; Foto '7_clic'
K @('esc') 3; Foto '8_salida'
& "$s\keys.ps1" -Text 'disco'; Start-Sleep -Seconds 3; Foto '9_consola_sigue'
& $mon -Commands @('quit') -DelayMs 500 | Out-Null; Start-Sleep -Seconds 2
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Remove-Item disco.raw, sistema.img -ErrorAction SilentlyContinue
Get-ChildItem *.png | ForEach-Object Name
