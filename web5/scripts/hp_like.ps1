# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Img, [string]$Prefijo = 'h', [string]$Ram = '8G', [string]$Cpu = 'Haswell-noTSX', [switch]$Usb, [switch]$Ahci, [int]$Espera = 15)
# Boots with hardware closer to the HP than the usual test: large RAM, Haswell, optional AHCI and USB input.
$s = $PSScriptRoot; Set-Location $s
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Milliseconds 500
Copy-Item $Img "$s\medir_test.img" -Force
Remove-Item e9.log -ErrorAction SilentlyContinue
$a = @('-cpu',$Cpu,'-m',$Ram,'-display','none','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1,dhcpstart=192.168.1.100','-device','e1000,netdev=n0','-debugcon','file:e9.log','-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot')
if ($Ahci) { $a = @('-machine','q35') + $a + @('-drive','file=medir_test.img,format=raw,if=none,id=d0,snapshot=on','-device','ide-hd,drive=d0,bus=ide.0') } else { $a += @('-drive','file=medir_test.img,format=raw,if=ide,snapshot=on') }
if ($Usb) { $a += @('-device','qemu-xhci,id=x0','-device','usb-kbd,bus=x0.0','-device','usb-mouse,bus=x0.0') }
$null = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -PassThru -WindowStyle Hidden
Start-Sleep -Seconds 18
& "$s\mon.ps1" -Commands @("screendump $Prefijo-0.png -f png") | Out-Null; Start-Sleep -Seconds 1
& "$s\mon.ps1" -Commands @('sendkey f4') | Out-Null; Start-Sleep -Seconds 3
& "$s\mon.ps1" -Commands @("screendump $Prefijo-1.png -f png") | Out-Null; Start-Sleep -Seconds 1
& "$s\mon.ps1" -Commands @('sendkey down','sendkey ret') -DelayMs 900 | Out-Null; Start-Sleep -Seconds $Espera
& "$s\mon.ps1" -Commands @("screendump $Prefijo-2.png -f png") | Out-Null; Start-Sleep -Seconds 1
"PMM libres/usadas y estado: " + ((& "$s\mon.ps1" -Commands @('x /6gx 0x6118') | Out-String) -split "`n" | Where-Object { $_ -match '^0*61' } | Select-Object -First 3)
"Registros: " + ((& "$s\mon.ps1" -Commands @('info registers') -DelayMs 400 | Out-String) -split "`n" | Where-Object { $_ -match '^(RIP|RSP|CR0|CR4|EFER)|HLT' } | Select-Object -First 4)
foreach ($k in 1..3) { Start-Sleep -Seconds 1; ((& "$s\mon.ps1" -Commands @('info registers') -DelayMs 300 | Out-String) -split "`n" | Where-Object { $_ -match '^RIP' } | Select-Object -First 1) }
if (Test-Path e9.log) { Get-Content e9.log -Tail 12 }
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
