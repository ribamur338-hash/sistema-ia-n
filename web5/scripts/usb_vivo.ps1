# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Img, [string]$Prefijo = 'u')
# Regression test for the HP freeze: USB keyboard and mouse must keep working after the browser opens.
$s = $PSScriptRoot; Set-Location $s
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Milliseconds 500
Copy-Item $Img "$s\medir_test.img" -Force
Remove-Item e9.log -ErrorAction SilentlyContinue
$a = @('-machine','q35','-cpu','Haswell-noTSX','-m','8G','-display','none','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1,dhcpstart=192.168.1.100','-device','e1000,netdev=n0','-debugcon','file:e9.log','-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot','-drive','file=medir_test.img,format=raw,if=none,id=d0,snapshot=on','-device','ide-hd,drive=d0,bus=ide.0','-device','qemu-xhci,id=x0','-device','usb-kbd,bus=x0.0','-device','usb-mouse,bus=x0.0')
$null = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -PassThru -WindowStyle Hidden
Start-Sleep -Seconds 18
& "$s\mon.ps1" -Commands @('sendkey f4') | Out-Null; Start-Sleep -Seconds 3
& "$s\mon.ps1" -Commands @('sendkey down','sendkey ret') -DelayMs 900 | Out-Null; Start-Sleep -Seconds 8
& "$s\mon.ps1" -Commands @("screendump $Prefijo-1.png -f png") | Out-Null; Start-Sleep -Seconds 1
# USB input after opening: the pointer must move and typing must reach the address box.
$to = @(); foreach ($i in 1..8) { $to += 'mouse_move 40 -40' }
& "$s\mon.ps1" -Commands $to -DelayMs 120 | Out-Null; Start-Sleep -Seconds 2
& "$s\mon.ps1" -Commands @('sendkey f6') | Out-Null; Start-Sleep -Seconds 1
$k = foreach ($c in 'news.ycombinator.com'.ToCharArray()) { if ($c -eq '.') { 'sendkey dot' } else { "sendkey $c" } }
& "$s\mon.ps1" -Commands @($k) -DelayMs 120 | Out-Null; Start-Sleep -Seconds 2
& "$s\mon.ps1" -Commands @("screendump $Prefijo-2.png -f png") | Out-Null; Start-Sleep -Seconds 1
& "$s\mon.ps1" -Commands @('sendkey ret') | Out-Null; Start-Sleep -Seconds 25
& "$s\mon.ps1" -Commands @("screendump $Prefijo-3.png -f png") | Out-Null; Start-Sleep -Seconds 1
"USB entrada: " + ((Select-String -Path e9.log -Pattern 'USB HID' | ForEach-Object { $_.Line }) -join ' | ')
Select-String -Path e9.log -Pattern 'detenido|TYPE=|RIP=|CR2=' | Select-Object -Last 4 | ForEach-Object { $_.Line }
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
