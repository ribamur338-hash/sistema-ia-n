# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Salida, [string]$Imagen = '..\..\..\SystemAI_WEB13.img', [int]$Opcion = 1)
# Lama Salir > Reiniciar (1) or Apagar (2) in QEMU, with modulos\paquete.bin: burst screenshots right after Enter,
# to see that only "Reiniciando..." / "Apagando..." shows and no console lines (the user's video, 2026-11-11).
# The network is started first, so SALIR.MOD has a card to stop. Throwaway disk; nothing in the project changes.
$ErrorActionPreference = 'Stop'
$s = $PSScriptRoot; $mon = "$s\mon.ps1"; $w = Split-Path $s
$py = 'C:\Users\User\herramientas_systemai\python\python.exe'
New-Item -ItemType Directory -Force $Salida | Out-Null; Set-Location $Salida
$img = [IO.File]::ReadAllBytes((Join-Path $s $Imagen)); $pack = [IO.File]::ReadAllBytes("$w\modulos\paquete.bin")
[Array]::Clear($img, 0x1200000, 983040); [Array]::Copy($pack, 0, $img, 0x1200000, $pack.Length)
[IO.File]::WriteAllBytes("$Salida\sistema.img", $img)
Set-Content -Encoding ascii notas.txt 'hola'
& $py -B "$s\disco_datos.py" sistema.img disco.raw 1 notas.txt | Out-Null
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep -Seconds 3
$a = @('-machine','q35','-cpu','max','-smp','4','-m','4G','-display','none','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1,dhcpstart=192.168.1.100','-device','e1000,netdev=n0','-debugcon','file:e9.log','-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot','-no-shutdown','-drive','file=disco.raw,format=raw,if=none,id=d0','-device','ide-hd,drive=d0,bus=ide.0','-device','qemu-xhci,id=x0','-device','usb-kbd,bus=x0.0','-device','usb-mouse,bus=x0.0')
$q = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -WorkingDirectory $Salida -PassThru -WindowStyle Hidden
function Foto($n) { & $mon -Commands @("screendump $n.png -f png") | Out-Null }
function K([string[]]$t, $e = 2) { & $mon -Commands ($t | ForEach-Object { "sendkey $_" }) -DelayMs 250 | Out-Null; Start-Sleep -Seconds $e }
try {
  Start-Sleep -Seconds 25
  # Lamas, then the last lama (Salir) and its option.
  # With the mouse, as the user does: the Salir lama (x 1131..1280 at 1280x800), then its row (from 18% of the
  # height, 5.2% each: Reiniciar is row 1, Apagar row 2). QEMU drops moves sent too fast: slow, last one alone.
  K @('f4') 6
  $to = @(); foreach ($i in 1..8) { $to += 'mouse_move -200 -200' }; & $mon -Commands $to -DelayMs 150 | Out-Null; Start-Sleep -Seconds 1
  $to = @(); foreach ($i in 1..6) { $to += 'mouse_move 200 0' }; & $mon -Commands $to -DelayMs 150 | Out-Null; Start-Sleep -Seconds 1
  & $mon -Commands @("mouse_move 0 $([int](144 + 41.6 * ($Opcion + 0.5)))") | Out-Null; Start-Sleep -Seconds 1
  & $mon -Commands @('mouse_button 1','mouse_button 0') -DelayMs 150 | Out-Null; Start-Sleep -Seconds 4; Foto '0_salir'
  & $mon -Commands @('mouse_button 1','mouse_button 0') -DelayMs 150 | Out-Null
  foreach ($n in 1..10) { Start-Sleep -Milliseconds 250; Foto "1_$n" }
  Start-Sleep -Seconds 3; Foto '2_fin'
  & $mon -Commands @('info status') | Out-String | Set-Content estado.txt
  & $mon -Commands @('quit') -DelayMs 500 | Out-Null; Start-Sleep -Seconds 2
} finally {
  Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
  Remove-Item disco.raw, sistema.img -ErrorAction SilentlyContinue
}
Get-ChildItem *.png | ForEach-Object Name
