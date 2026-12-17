# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Salida, [string]$Modelo, [string]$Base = '..\..\..\SystemAI_WEB12.img')
# Tests the lama IA > Asistente in QEMU with a real model, stored under the default model's name.
# Throwaway disk in $Salida; nothing in the project changes. The AI is slow under QEMU.
$ErrorActionPreference = 'Stop'
$s = $PSScriptRoot; $mon = "$s\mon.ps1"; $w = Split-Path $s
$py = 'C:\Users\User\herramientas_systemai\python\python.exe'
New-Item -ItemType Directory -Force $Salida | Out-Null; Set-Location $Salida
$img = [IO.File]::ReadAllBytes((Join-Path $s $Base)); $pack = [IO.File]::ReadAllBytes("$w\modulos\paquete.bin")
[Array]::Clear($img, 0x1200000, 983040); [Array]::Copy($pack, 0, $img, 0x1200000, $pack.Length)
[IO.File]::WriteAllBytes("$Salida\sistema.img", $img)
& $py -B "$s\disco_datos.py" sistema.img disco.raw 3 "$Modelo=qwen3-8b.gguf" | Out-Null
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep -Seconds 8
$a = @('-machine','q35','-cpu','max','-smp','4','-m','8G','-display','none','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1,dhcpstart=192.168.1.100','-device','e1000,netdev=n0','-debugcon','file:e9.log','-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot','-drive','file=disco.raw,format=raw,if=none,id=d0','-device','ide-hd,drive=d0,bus=ide.0','-device','qemu-xhci,id=x0','-device','usb-kbd,bus=x0.0','-device','usb-mouse,bus=x0.0')
$null = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -WorkingDirectory $Salida -PassThru -WindowStyle Hidden
function Foto($n) { & $mon -Commands @("screendump $n.png -f png") | Out-Null; Start-Sleep -Seconds 1 }
function K([string[]]$t, $e = 2) { & $mon -Commands ($t | ForEach-Object { "sendkey $_" }) -DelayMs 250 | Out-Null; Start-Sleep -Seconds $e }
Start-Sleep -Seconds 25
K @('f4') 3; K @('left','left') 8; Foto '0_lama_ia'
K @('ret') 8; Foto '1_abriendo'
Start-Sleep -Seconds 60; Foto '2_cargado'
K @('apostrophe','a') 2; K @('backspace') 1; Foto '3_acento'
K @('h','o','l','a') 2; Foto '4_escrito'
K @('ret') 150; Foto '5_respondiendo'
Start-Sleep -Seconds 180; Foto '6_respuesta'
Start-Sleep -Seconds 180; Foto '7_respuesta'
K @('esc') 3; K @('esc') 8; Foto '8_vuelta_lamas'
K @('ret') 15; Foto '9_otra_vez'
K @('esc') 8; Foto '10_cerrada'
& $mon -Commands @('quit') -DelayMs 500 | Out-Null; Start-Sleep -Seconds 2
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Remove-Item disco.raw, sistema.img -ErrorAction SilentlyContinue
