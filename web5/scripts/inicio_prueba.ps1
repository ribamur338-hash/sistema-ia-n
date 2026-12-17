# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Salida, [string]$Modelo, [string]$Base = '..\..\..\SystemAI_WEB12.img', [switch]$Corta)
# Tests a question typed in the Inicio box in QEMU: the Asistente window opens with it and answers;
# Esc goes back to Inicio. The AI is slow under QEMU. Throwaway disk in $Salida.
$ErrorActionPreference = 'Stop'
$s = $PSScriptRoot; $mon = "$s\mon.ps1"; $w = Split-Path $s
$py = 'C:\Users\User\herramientas_systemai\python\python.exe'
New-Item -ItemType Directory -Force $Salida | Out-Null; Set-Location $Salida
$img = [IO.File]::ReadAllBytes((Join-Path $s $Base)); $pack = [IO.File]::ReadAllBytes("$w\modulos\paquete.bin")
[Array]::Clear($img, 0x1200000, 983040); [Array]::Copy($pack, 0, $img, 0x1200000, $pack.Length)
[IO.File]::WriteAllBytes("$Salida\sistema.img", $img)
& $py -B "$s\disco_datos.py" sistema.img disco.raw 3 "$Modelo=qwen3-8b.gguf" | Out-Null
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep -Seconds 8
Remove-Item e9.log -ErrorAction SilentlyContinue
$a = @('-machine','q35','-cpu','max','-smp','4','-m','8G','-display','none','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1,dhcpstart=192.168.1.100','-device','e1000,netdev=n0','-debugcon','file:e9.log','-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot','-drive','file=disco.raw,format=raw,if=none,id=d0','-device','ide-hd,drive=d0,bus=ide.0','-device','qemu-xhci,id=x0','-device','usb-kbd,bus=x0.0','-device','usb-mouse,bus=x0.0')
$null = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -WorkingDirectory $Salida -PassThru -WindowStyle Hidden
function Foto($n) { & $mon -Commands @("screendump $n.png -f png") | Out-Null; Start-Sleep -Seconds 1 }
function K([string[]]$t, $e = 2) { & $mon -Commands ($t | ForEach-Object { "sendkey $_" }) -DelayMs 200 | Out-Null; Start-Sleep -Seconds $e }
# Long enough for the AI to have loaded at boot.
Start-Sleep -Seconds 70; Foto '0_inicio'
K @('h','o','l','a') 2; Foto '1_escrito'
K @('ret') 0
# Screens on the way: neither the lamas nor the console may show.
foreach ($i in 1..8) { Foto "2_camino_$i" }
Start-Sleep -Seconds 200; Foto '3_respuesta'
if ($Corta) { & $mon -Commands @('quit') -DelayMs 500 | Out-Null; Start-Sleep -Seconds 2; Remove-Item disco.raw, sistema.img -ErrorAction SilentlyContinue; return }
K @('e','x','p','l','i','c','a','spc','q','u','e','spc','e','s','spc','u','n','spc','o','r','d','e','n','a','d','o','r') 1; Foto '3b_escrito'
K @('ret') 280; Foto '3c_larga'
K @('tab') 3; Foto '3d_ampliada'
K @('tab') 3; Foto '3e_normal'
K @('esc') 3; K @('esc') 8; Foto '4_vuelta_inicio'
K @('f7') 0; foreach ($i in 1..4) { Foto "5_ayuda_$i" }
K @('esc') 5; Foto '6_vuelta_inicio'
K @('f4') 3; K @('left') 4; K @('ret') 0; foreach ($i in 1..4) { Foto "7_explorador_$i" }
K @('esc') 5; Foto '8_lamas'
& $mon -Commands @('quit') -DelayMs 500 | Out-Null; Start-Sleep -Seconds 2
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Remove-Item disco.raw, sistema.img -ErrorAction SilentlyContinue
