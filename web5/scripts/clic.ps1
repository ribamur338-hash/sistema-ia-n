# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Img)
# Boots an image in QEMU, opens a page in the browser and clicks a link with the mouse, never pressing Enter afterwards.
$s = $PSScriptRoot; Set-Location $s
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Milliseconds 500
Copy-Item $Img "$s\medir_test.img" -Force
Remove-Item e9.log -ErrorAction SilentlyContinue
$a = @('-cpu','max','-m','512M','-display','none','-drive','file=medir_test.img,format=raw,if=ide,snapshot=on','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1,dhcpstart=192.168.1.100','-device','e1000,netdev=n0','-debugcon','file:e9.log','-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot')
$null = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -PassThru -WindowStyle Hidden
Start-Sleep -Seconds 6
foreach ($i in 1..5) { & "$s\mon.ps1" -Commands @('sendkey spc') | Out-Null; Start-Sleep -Seconds 3 }
Start-Sleep -Seconds 10
& "$s\mon.ps1" -Commands @('sendkey f4') | Out-Null; Start-Sleep -Seconds 3
& "$s\mon.ps1" -Commands @('sendkey down','sendkey ret') -DelayMs 900 | Out-Null; Start-Sleep -Seconds 6
& "$s\keys.ps1" -Text 'www.wikipedia.org'; Start-Sleep -Seconds 8
& "$s\mon.ps1" -Commands @('screendump c1.png -f png') | Out-Null; Start-Sleep -Seconds 1
# Pointer to the top-left corner, then down onto the page text.
$to = @(); foreach ($i in 1..12) { $to += 'mouse_move -200 -200' }
foreach ($i in 1..5) { $to += 'mouse_move 60 60' }
& "$s\mon.ps1" -Commands $to -DelayMs 80 | Out-Null; Start-Sleep -Seconds 1
& "$s\mon.ps1" -Commands @('screendump c2.png -f png') | Out-Null; Start-Sleep -Seconds 1
& "$s\mon.ps1" -Commands @('mouse_button 1','mouse_button 0') -DelayMs 150 | Out-Null
Start-Sleep -Seconds 8
& "$s\mon.ps1" -Commands @('screendump c3.png -f png') | Out-Null; Start-Sleep -Seconds 1
& "$s\mon.ps1" -Commands @('x /24wx 0x8d000') | Select-Object -First 3
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
