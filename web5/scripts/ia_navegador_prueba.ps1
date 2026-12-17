# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Salida, [string]$Paquete, [string]$Modelo = '', [string]$Base = '..\..\..\SystemAI_WEB12.img')
# Does using the AI stop the browser's HTTPS? In QEMU: start the AI, open a https page in the browser,
# then read "red estado". Throwaway disk in $Salida; $Paquete chooses the module pack to test.
$ErrorActionPreference = 'Stop'
$s = $PSScriptRoot; $mon = "$s\mon.ps1"
$py = 'C:\Users\User\herramientas_systemai\python\python.exe'
New-Item -ItemType Directory -Force $Salida | Out-Null; Set-Location $Salida
$img = [IO.File]::ReadAllBytes((Join-Path $s $Base)); $pack = [IO.File]::ReadAllBytes($Paquete)
[Array]::Clear($img, 0x1200000, 983040); [Array]::Copy($pack, 0, $img, 0x1200000, $pack.Length)
[IO.File]::WriteAllBytes("$Salida\sistema.img", $img)
if ($Modelo) { & $py -B "$s\disco_datos.py" sistema.img disco.raw 3 "$Modelo=qwen3-8b.gguf" | Out-Null } else { Set-Content -Encoding ascii notas.txt 'hola'; & $py -B "$s\disco_datos.py" sistema.img disco.raw 1 notas.txt | Out-Null }
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep -Seconds 8
Remove-Item e9.log -ErrorAction SilentlyContinue
$a = @('-machine','q35','-cpu','max','-smp','4','-m','8G','-display','none','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1,dhcpstart=192.168.1.100','-device','e1000,netdev=n0','-debugcon','file:e9.log','-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot','-drive','file=disco.raw,format=raw,if=none,id=d0','-device','ide-hd,drive=d0,bus=ide.0','-device','qemu-xhci,id=x0','-device','usb-kbd,bus=x0.0','-device','usb-mouse,bus=x0.0')
$null = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -WorkingDirectory $Salida -PassThru -WindowStyle Hidden
function Foto($n) { & $mon -Commands @("screendump $n.png -f png") | Out-Null; Start-Sleep -Seconds 1 }
function K([string[]]$t, $e = 2) { & $mon -Commands ($t | ForEach-Object { "sendkey $_" }) -DelayMs 250 | Out-Null; Start-Sleep -Seconds $e }
Start-Sleep -Seconds 25
K @('f4') 3; K @('right','right') 6; K @('ret') 4
& "$s\keys.ps1" -Text 'ia'; Start-Sleep -Seconds 15
if ($Modelo) { & "$s\keys.ps1" -Text 'ia cargar qwen3-8b.gguf'; Start-Sleep -Seconds 45 }
Foto '1_ia'
K @('f4') 3; K @('left','left') 6; K @('down') 1; K @('ret') 8
& "$s\keys.ps1" -Text 'www.google.com'; Start-Sleep -Seconds 40; Foto '2_navegador'
K @('f1') 4; K @('right','right') 6; K @('ret') 4
& "$s\keys.ps1" -Text 'red estado'; Start-Sleep -Seconds 4; Foto '3_estado'
& $mon -Commands @('quit') -DelayMs 500 | Out-Null; Start-Sleep -Seconds 2
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Remove-Item disco.raw, sistema.img -ErrorAction SilentlyContinue
$t = Get-Content e9.log -Raw; $j = $t.LastIndexOf('HTTPS: magic'); if ($j -ge 0) { $t.Substring($j) }
