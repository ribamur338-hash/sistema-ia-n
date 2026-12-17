# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Dir, [string]$Url = 'news.ycombinator.com')
# The second send of the browser with CSS, as the HP will live it: a system like the HP's with the new DISCO.MOD
# (paso1.img), envio2.espera in the waiting room; "disco aplicar" and "disco aplicar SI" at the console, then a
# second boot from the same disk opens the browser. Pictures in $Dir.
$ErrorActionPreference = 'Stop'
$s = $PSScriptRoot; $mon = "$s\mon.ps1"
$py = 'C:\Users\User\herramientas_systemai\python\python.exe'
Set-Location $Dir
& $py -B "$s\disco_datos.py" paso1.img disco.raw 1 "envio2.espera=modulos.espera" | Out-Null
$a = @('-machine','q35','-cpu','max','-smp','4','-m','4G','-display','none','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1,dhcpstart=192.168.1.100','-device','e1000,netdev=n0','-debugcon','file:e9.log','-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot','-drive','file=disco.raw,format=raw,if=none,id=d0','-device','ide-hd,drive=d0,bus=ide.0','-device','qemu-xhci,id=x0','-device','usb-kbd,bus=x0.0','-device','usb-mouse,bus=x0.0')
function Foto($n) { & $mon -Commands @("screendump $n.png -f png") | Out-Null; Start-Sleep -Seconds 1 }
function K([string[]]$t, $e = 2) { & $mon -Commands ($t | ForEach-Object { "sendkey $_" }) -DelayMs 250 | Out-Null; Start-Sleep -Seconds $e }
$map = @{ ' '='spc'; '.'='dot'; '-'='slash'; '/'='shift-7'; ':'='shift-dot'; '_'='shift-slash'; '?'='shift-minus'; '='='shift-0'; ','='comma' }
function Teclea([string]$l) { $k = foreach ($c in $l.ToCharArray()) { $x = [string]$c; if ($map.ContainsKey($x)) { "sendkey $($map[$x])" } elseif ($x -cmatch '[A-Z]') { "sendkey shift-$($x.ToLower())" } else { "sendkey $x" } }; & $mon -Commands (@($k) + 'sendkey ret') -DelayMs 120 | Out-Null }
function Arranca { Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep -Seconds 3; $null = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -WorkingDirectory $Dir -PassThru -WindowStyle Hidden; Start-Sleep -Seconds 25 }
try {
  Remove-Item e9.log -ErrorAction SilentlyContinue
  Arranca
  K @('f4') 3; K @('right','right') 6; K @('ret') 5
  Teclea 'disco aplicar'; Start-Sleep -Seconds 6; Foto '1_aplicar'
  Teclea 'disco aplicar SI'; Start-Sleep -Seconds 15; Foto '2_aplicado'
  & $mon -Commands @('quit') -DelayMs 500 | Out-Null; Start-Sleep -Seconds 3
  Copy-Item e9.log e9_paso1.log -Force
  Arranca
  K @('f4') 4; K @('down') 1; K @('ret') 10; Foto '3_navegador'
  K @('f6') 1; Teclea $Url; Start-Sleep -Seconds 45; Foto '4_pagina'
  & $mon -Commands @('quit') -DelayMs 500 | Out-Null; Start-Sleep -Seconds 2
} finally {
  Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
}
Get-ChildItem *.png | ForEach-Object Name
