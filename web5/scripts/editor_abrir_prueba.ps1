# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Salida, [string]$Base = '..\..\..\SystemAI_WEB12.img')
# Tests opening files with folders in EDITOR.MOD and from ARCHIVOS.MOD, the right-button menus and
# the refusal of a file that is not text. Throwaway disk in $Salida; nothing in the project changes.
$ErrorActionPreference = 'Stop'
$s = $PSScriptRoot; $mon = "$s\mon.ps1"; $w = Split-Path $s
$py = 'C:\Users\User\herramientas_systemai\python\python.exe'
New-Item -ItemType Directory -Force $Salida | Out-Null; Set-Location $Salida
$img = [IO.File]::ReadAllBytes((Join-Path $s $Base)); $pack = [IO.File]::ReadAllBytes("$w\modulos\paquete.bin")
[Array]::Clear($img, 0x1200000, 983040); [Array]::Copy($pack, 0, $img, 0x1200000, $pack.Length)
[IO.File]::WriteAllBytes("$Salida\sistema.img", $img)
$l1 = [Text.Encoding]::GetEncoding(28591)
[IO.File]::WriteAllBytes("$Salida\carta.txt", $l1.GetBytes("Querida Ana:`nEsto es una carta de prueba.`n"))
[IO.File]::WriteAllBytes("$Salida\leeme.txt", $l1.GetBytes("Carpeta de controladores.`npci.ids y usb.ids van aqui.`n"))
[IO.File]::WriteAllBytes("$Salida\saber.txt", $l1.GetBytes("Biblioteca de la IA: lo que ha aprendido.`n"))
[IO.File]::WriteAllBytes("$Salida\ia.cfg", $l1.GetBytes("qwen3-8b.gguf"))
$foto = New-Object byte[] 300000; (New-Object Random 7).NextBytes($foto); $foto[10] = 0; [IO.File]::WriteAllBytes("$Salida\foto.png", $foto)
& $py -B "$s\disco_datos.py" sistema.img disco.raw 1 carta.txt=Documentos/carta.txt leeme.txt=Controladores/LEEME.txt saber.txt ia.cfg foto.png | Out-Null
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep -Seconds 3
$a = @('-machine','q35','-cpu','Haswell-noTSX','-m','2G','-display','none','-netdev','user,id=n0','-device','e1000,netdev=n0','-debugcon','file:e9.log','-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot','-drive','file=disco.raw,format=raw,if=none,id=d0','-device','ide-hd,drive=d0,bus=ide.0','-device','qemu-xhci,id=x0','-device','usb-kbd,bus=x0.0','-device','usb-mouse,bus=x0.0')
$null = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -WorkingDirectory $Salida -PassThru -WindowStyle Hidden
function Foto($n) { & $mon -Commands @("screendump $n.png -f png") | Out-Null; Start-Sleep -Seconds 1 }
function K([string[]]$t, $e = 2) { & $mon -Commands ($t | ForEach-Object { "sendkey $_" }) -DelayMs 300 | Out-Null; Start-Sleep -Seconds $e }
function Derecho { & $mon -Commands @('mouse_button 2','mouse_button 0') -DelayMs 150 | Out-Null; Start-Sleep -Seconds 2 }
Start-Sleep -Seconds 18
K @('f4') 3; K @('right','right') 1; K @('ret') 5
# The first line typed after the console opens is lost, as in archivos_raton.ps1: typed twice.
& "$s\keys.ps1" -Text 'archivos'; Start-Sleep -Seconds 4
& "$s\keys.ps1" -Text 'archivos'; Start-Sleep -Seconds 4
K @('ret') 2; Foto '01_datos'
# Datos: Controladores, Documentos, then ia.cfg, foto.png, saber.txt (folders first, by name).
K @('down','down') 1; K @('ret') 6; Foto '02_foto_no_es_texto'
K @('esc') 6; Foto '03_vuelta_explorador'
K @('down','down','down','down') 1; Derecho; Foto '04_menu_explorador'
K @('down','ret') 6; Foto '05_editor_saber'
Derecho; Foto '06_menu_editor'
K @('esc') 1; K @('ctrl-o') 2; Foto '07_dialogo_abrir'
K @('home','ret') 2; Foto '08_carpeta_controladores'
K @('down','ret') 3; Foto '09_leeme_abierto'
K @('ctrl-a') 1; Derecho; Foto '10_menu_con_seleccion'
K @('esc') 1; K @('esc') 6; Foto '11_explorador_controladores'
K @('esc') 3
& $mon -Commands @('quit') -DelayMs 500 | Out-Null; Start-Sleep -Seconds 2
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Remove-Item disco.raw, sistema.img -ErrorAction SilentlyContinue
Get-ChildItem *.png | ForEach-Object Name
