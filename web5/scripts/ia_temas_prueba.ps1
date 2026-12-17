# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Salida, [string]$Base = '..\..\..\SystemAI_WEB12.img')
# Topics typed on the Investigacion screen (ia/autonomo.h): a short topic after a long one must not keep
# the end of the long one ("mantenimiento" then "espana" gave "espanaimiento"). Module pack: modulos\paquete.bin.
$ErrorActionPreference = 'Stop'
$s = $PSScriptRoot; $mon = "$s\mon.ps1"; $w = Split-Path $s
$py = 'C:\Users\User\herramientas_systemai\python\python.exe'
New-Item -ItemType Directory -Force $Salida | Out-Null; Set-Location $Salida
$img = [IO.File]::ReadAllBytes((Join-Path $s $Base)); $pack = [IO.File]::ReadAllBytes("$w\modulos\paquete.bin")
[Array]::Clear($img, 0x1200000, 983040); [Array]::Copy($pack, 0, $img, 0x1200000, $pack.Length)
[IO.File]::WriteAllBytes("$Salida\sistema.img", $img)
Set-Content -Encoding ascii notas.txt 'hola'
& $py -B "$s\disco_datos.py" sistema.img disco.raw 1 notas.txt | Out-Null
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep -Seconds 3
$a = @('-machine','q35','-cpu','max','-smp','2','-m','4G','-display','none','-netdev','user,id=n0','-device','e1000,netdev=n0','-debugcon','file:e9.log','-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot','-drive','file=disco.raw,format=raw,if=none,id=d0','-device','ide-hd,drive=d0,bus=ide.0','-device','qemu-xhci,id=x0','-device','usb-kbd,bus=x0.0','-device','usb-mouse,bus=x0.0')
$null = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -WorkingDirectory $Salida -PassThru -WindowStyle Hidden
function Foto($n) { & $mon -Commands @("screendump $n.png -f png") | Out-Null; Start-Sleep -Seconds 1 }
function K([string[]]$t, $e = 1) { & $mon -Commands ($t | ForEach-Object { "sendkey $_" }) -DelayMs 200 | Out-Null; Start-Sleep -Seconds $e }
try {
  Start-Sleep -Seconds 20
  K @('f4') 3; K @('right','right') 4; K @('ret') 4
  & "$s\keys.ps1" -Text 'disco'; Start-Sleep -Seconds 3
  & "$s\keys.ps1" -Text 'ia investigacion'; Start-Sleep -Seconds 6; Foto '1_pantalla'
  K @('m','a','n','t','e','n','i','m','i','e','n','t','o','ret') 3; Foto '2_mantenimiento'
  # The Spanish keyboard's n with tilde is the key to the right of L.
  K @('e','s','p','a','semicolon','a','ret') 3; Foto '3_espana'
  K @('i','a','ret') 3; Foto '4_ia'
  K @('esc') 3
  & $mon -Commands @('quit') -DelayMs 500 | Out-Null; Start-Sleep -Seconds 2
} finally {
  Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
  Remove-Item disco.raw, sistema.img -ErrorAction SilentlyContinue
}
Get-ChildItem *.png | ForEach-Object Name
