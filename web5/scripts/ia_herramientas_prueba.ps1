# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Salida, [string]$Base = '..\..\..\SystemAI_WEB12.img', [int]$Tope = 1500)
# Tests the AI's system tools in QEMU with the 1.7B model: state, search, devices and opening a program.
# One screenshot after each answer (the console log shows "AI>" again). Throwaway disk in $Salida.
$ErrorActionPreference = 'Stop'
$s = $PSScriptRoot; $mon = "$s\mon.ps1"; $w = Split-Path $s
$py = 'C:\Users\User\herramientas_systemai\python\python.exe'
$modelo = 'C:\Users\User\Documents\Codex\2026-10-07\po\work\ia_mantenimiento\modelos\qwen3-1.7b.gguf'
New-Item -ItemType Directory -Force $Salida | Out-Null; Set-Location $Salida
$img = [IO.File]::ReadAllBytes((Join-Path $s $Base)); $pack = [IO.File]::ReadAllBytes("$w\modulos\paquete.bin")
[Array]::Clear($img, 0x1200000, 983040); [Array]::Copy($pack, 0, $img, 0x1200000, $pack.Length)
[IO.File]::WriteAllBytes("$Salida\sistema.img", $img)
[IO.File]::WriteAllBytes("$Salida\receta.txt", [Text.Encoding]::ASCII.GetBytes("Receta de tortilla: huevos, patatas y cebolla.`n"))
& $py -B "$s\disco_datos.py" sistema.img disco.raw 3 receta.txt=Documentos/receta.txt "$modelo=qwen3-1.7b.gguf" | Out-Null
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep -Seconds 2
Remove-Item e9.log -ErrorAction SilentlyContinue
$a = @('-machine','q35','-cpu','max','-smp','4','-m','6G','-display','none','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1','-device','e1000,netdev=n0','-debugcon','file:e9.log','-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot','-drive','file=disco.raw,format=raw,if=none,id=d0','-device','ide-hd,drive=d0,bus=ide.0','-device','qemu-xhci,id=x0','-device','usb-kbd,bus=x0.0','-device','usb-mouse,bus=x0.0')
$null = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -WorkingDirectory $Salida -PassThru -WindowStyle Hidden
function Foto($n) { & $mon -Commands @("screendump $n.png -f png") | Out-Null; Start-Sleep -Seconds 1 }
function K([string[]]$t, $e = 2) { & $mon -Commands ($t | ForEach-Object { "sendkey $_" }) -DelayMs 300 | Out-Null; Start-Sleep -Seconds $e }
# Spanish layout, as ia_prueba.ps1: the system reads the keys as a Spanish keyboard.
$map = @{ ' '='spc'; '.'='dot'; '-'='slash'; '/'='shift-7'; ':'='shift-dot'; '_'='shift-slash'; '?'='shift-minus'; '='='shift-0'; ','='comma' }
function Teclea([string]$l) { $k = foreach ($c in $l.ToCharArray()) { $x = [string]$c; if ($map.ContainsKey($x)) { "sendkey $($map[$x])" } elseif ($x -cmatch '[A-Z]') { "sendkey shift-$($x.ToLower())" } else { "sendkey $x" } }; & $mon -Commands (@($k) + 'sendkey ret') -DelayMs 90 | Out-Null }
# Types a line and waits until the console log shows the pattern after it.
function Linea([string]$l, [string]$p, [string]$foto) {
  $seen = 0; if (Test-Path e9.log) { $seen = (Get-Content e9.log -Raw).Length }
  Teclea $l; $t0 = Get-Date
  while (((Get-Date) - $t0).TotalSeconds -lt $Tope) {
    Start-Sleep -Seconds 5; if (-not (Test-Path e9.log)) { continue }
    $t = Get-Content e9.log -Raw; if ($t.Length -gt $seen -and $t.Substring($seen) -match $p) { break }
  }
  "{0}: {1:n0} s" -f $foto, ((Get-Date) - $t0).TotalSeconds
  Foto $foto
}
Start-Sleep -Seconds 18
K @('f4') 3; K @('right','right') 1; K @('ret') 6
# The first line after the console opens is lost.
& "$s\keys.ps1" -Text 'disco'; Start-Sleep -Seconds 3
Linea 'ia cargar qwen3-1.7b.gguf' 'IA lista|IA: ' '1_cargada'
Linea 'ia como esta el sistema? dime el estado del sistema' 't/s' '2_estado'
Linea 'ia nuevo' 'conversacion nueva' '2b_nuevo'
Linea 'ia busca el archivo que habla de tortilla' 't/s' '3_buscar'
Linea 'ia nuevo' 'conversacion nueva' '3b_nuevo'
Linea 'ia que dispositivos tiene este ordenador? ver dispositivos' 't/s' '4_dispositivos'
Linea 'ia nuevo' 'conversacion nueva' '4b_nuevo'
Linea 'ia abre la calculadora' 't/s' '5_abrir'
Start-Sleep -Seconds 4; Foto '6_calculadora'
K @('esc') 3
& $mon -Commands @('quit') -DelayMs 500 | Out-Null; Start-Sleep -Seconds 2
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Copy-Item e9.log consola.log -ErrorAction SilentlyContinue
Remove-Item disco.raw, sistema.img -ErrorAction SilentlyContinue
Get-ChildItem *.png | ForEach-Object Name
