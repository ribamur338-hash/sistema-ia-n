# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Salida, [string]$Base = '..\..\..\SystemAI_WEB12.img')
# Tests CALC.MOD in QEMU: from the console and from Aplicaciones > Utilidades, by keyboard and mouse,
# its errors, and that a function key goes on to the system. Throwaway disk in $Salida.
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
function K([string[]]$t, $e = 2) { & $mon -Commands ($t | ForEach-Object { "sendkey $_" }) -DelayMs 250 | Out-Null; Start-Sleep -Seconds $e }
function Ir($n, $dx, $dy) { $to = @(); foreach ($i in 1..14) { $to += 'mouse_move -200 -200' }; foreach ($i in 1..$n) { $to += "mouse_move $dx $dy" }; & $mon -Commands $to -DelayMs 90 | Out-Null; Start-Sleep -Seconds 1 }
function Clic { & $mon -Commands @('mouse_button 1','mouse_button 0') -DelayMs 150 | Out-Null; Start-Sleep -Seconds 2 }
Start-Sleep -Seconds 18
# F4 lands on Internet; Aplicaciones is the next lama and Utilidades its third option.
K @('f4') 3; K @('right') 4; Foto '0_lama_aplicaciones'
K @('down','down') 1; K @('ret') 5; Foto '1_desde_lama'
K @('1','2','3','4','5','6','comma','7','5') 1; Foto '2_escrito'
K @('shift-7') 1; K @('8') 1; K @('ret') 2; Foto '3_division'
K @('c') 1; K @('0','dot','1','bracket_right','0','dot','2','ret') 2; Foto '4_decimal'
K @('c') 1; K @('1','shift-7','3','ret') 1; K @('x','3','ret') 2; Foto '5_tercio_por_tres'
K @('c') 1; K @('5','shift-7','0','ret') 2; Foto '6_error_cero'
K @('c') 1; K @('9','r') 2; Foto '7_raiz'
K @('c') 1
# 7 + 8 = with the mouse (positions for a 1280x800 screen), then the X.
Ir 13 40 34; Foto '8_hover'; Clic; Ir 13 58 43; Clic; Ir 13 46 34; Clic; Ir 13 58 47; Clic; Foto '9_clic'
Ir 13 60 13; Foto '9b_hover_x'; Clic; Start-Sleep -Seconds 3; Foto '10_vuelta_lamas'
K @('f1') 6
# From the console word.
K @('f4') 3; K @('right','right') 2; K @('ret') 5
& "$s\keys.ps1" -Text 'calc'; Start-Sleep -Seconds 4; Foto '10b_desde_consola'
K @('esc') 4; Foto '10c_consola_otra_vez'
K @('f1') 6
K @('f4') 3; K @('right') 4; K @('down','down') 1; K @('ret') 5; K @('f1') 6; Foto '11_f1_sale_a_inicio'
& $mon -Commands @('quit') -DelayMs 500 | Out-Null; Start-Sleep -Seconds 2
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Remove-Item disco.raw, sistema.img -ErrorAction SilentlyContinue
Get-ChildItem *.png | ForEach-Object Name
