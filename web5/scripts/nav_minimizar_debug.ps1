# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Salida, [string]$Imagen = '..\..\..\SystemAI_WEB13.img', [string]$Pagina = 'pagina0.html')
# Browser left alive under the lamas while another program runs ("minimize"); was nav_x_prueba: ("+" and the X drawn at w-66), in QEMU, with modulos\paquete.bin.
# Based on js_navegador_prueba.ps1: the Lenovo serves js/pruebas over http on port 8000 (only to this
# machine); the browser of a full image (new kernel hook + JSCARGA.BIN + JS.BIN) opens the page.
# Screenshots in $Salida; throwaway disk; nothing in the project changes.
$ErrorActionPreference = 'Stop'
$s = $PSScriptRoot; $mon = "$s\mon.ps1"; $w = Split-Path $s
$py = 'C:\Users\User\herramientas_systemai\python\python.exe'
New-Item -ItemType Directory -Force $Salida | Out-Null; Set-Location $Salida
$img = [IO.File]::ReadAllBytes((Join-Path $s $Imagen)); $pack = [IO.File]::ReadAllBytes("$w\modulos\paquete.bin")
[Array]::Clear($img, 0x1200000, 983040); [Array]::Copy($pack, 0, $img, 0x1200000, $pack.Length)
[IO.File]::WriteAllBytes("$Salida\sistema.img", $img)
Set-Content -Encoding ascii notas.txt 'hola'
& $py -B "$s\disco_datos.py" sistema.img disco.raw 1 notas.txt | Out-Null
# The folder goes as the working directory: Start-Process does not quote arguments with spaces.
$web = Start-Process $py -ArgumentList @('-I','-m','http.server','8000','--bind','127.0.0.1') -WorkingDirectory "$w\js\pruebas" -PassThru -WindowStyle Hidden
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep -Seconds 3
Remove-Item e9.log -ErrorAction SilentlyContinue
$a = @('-machine','q35','-cpu','max','-smp','4','-m','4G','-display','none','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1,dhcpstart=192.168.1.100','-device','e1000,netdev=n0','-debugcon','file:e9.log','-monitor','tcp:127.0.0.1:55555,server,nowait','-gdb','tcp:127.0.0.1:1234','-no-reboot','-drive','file=disco.raw,format=raw,if=none,id=d0','-device','ide-hd,drive=d0,bus=ide.0','-device','qemu-xhci,id=x0','-device','usb-kbd,bus=x0.0','-device','usb-mouse,bus=x0.0')
$null = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -WorkingDirectory $Salida -PassThru -WindowStyle Hidden
function Foto($n) { & $mon -Commands @("screendump $n.png -f png") | Out-Null; Start-Sleep -Seconds 1 }
function K([string[]]$t, $e = 2) { & $mon -Commands ($t | ForEach-Object { "sendkey $_" }) -DelayMs 250 | Out-Null; Start-Sleep -Seconds $e }
# Spanish layout, as ia_prueba.ps1.
$map = @{ ' '='spc'; '.'='dot'; '-'='slash'; '/'='shift-7'; ':'='shift-dot'; '_'='shift-slash'; '?'='shift-minus'; '='='shift-0'; ','='comma' }
function Teclea([string]$l) { $k = foreach ($c in $l.ToCharArray()) { $x = [string]$c; if ($map.ContainsKey($x)) { "sendkey $($map[$x])" } elseif ($x -cmatch '[A-Z]') { "sendkey shift-$($x.ToLower())" } else { "sendkey $x" } }; & $mon -Commands (@($k) + 'sendkey ret') -DelayMs 150 | Out-Null }
try {
  Start-Sleep -Seconds 25
  K @('f4') 3; K @('right','right') 6; K @('ret') 4
  Teclea 'net'; Start-Sleep -Seconds 4
  Teclea 'net'; Start-Sleep -Seconds 6; Foto '0_red'
  K @('f4') 3; K @('left','left') 6; K @('down') 1; K @('ret') 8; Foto '1_navegador'
  Teclea "http://192.168.1.1:8000/$Pagina"; Start-Sleep -Seconds 25; Foto '2_pagina'
  function Boton($dx, $dy = 17) { $to = @(); foreach ($i in 1..12) { $to += 'mouse_move 200 -200' }; $to += "mouse_move $dx $dy"; & $mon -Commands $to -DelayMs 60 | Out-Null; Start-Sleep -Seconds 1 }
  function Clic { & $mon -Commands @('mouse_button 1','mouse_button 0') -DelayMs 150 | Out-Null; Start-Sleep -Seconds 3 }
  # The "-" (w-82): minimized, the lamas come up.
  Boton -80; Foto '3_sobre_menos'; & $mon -Commands @('mouse_button 1','mouse_button 0') -DelayMs 150 | Out-Null
  foreach ($n in 1..5) { Start-Sleep -Milliseconds 700; Foto "3_$n" }
  Start-Sleep -Seconds 2; Foto '4_lamas'
  # NavShared (magic, go_lamas, count, next, minimized, parked, owner), BROW pointer, and the Navegar label.
  $lldb = 'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin\lldb.exe'
  $ErrorActionPreference = 'Continue'
  & $lldb -b -o 'settings set target.default-arch x86_64' -o 'gdb-remote 127.0.0.1:1234' -o 'memory read -s 4 -c 8 -f x 0x67501000' -o 'memory read -s 8 -c 1 -f x 0x9598' -o 'memory read -c 24 -f c 0x292248' -o 'process detach' 2>&1 | Out-String | Set-Content "$Salida\lldb.txt"
  $ErrorActionPreference = 'Stop'
  & $mon -Commands @('quit') -DelayMs 500 | Out-Null; Start-Sleep -Seconds 2
} finally {
  Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
  Stop-Process -Id $web.Id -Force -ErrorAction SilentlyContinue
  Remove-Item disco.raw, sistema.img -ErrorAction SilentlyContinue
}
Get-ChildItem *.png | ForEach-Object Name
