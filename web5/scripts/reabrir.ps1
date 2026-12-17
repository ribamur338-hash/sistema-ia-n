# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Img, [string]$Prefijo = 'r')
# Opens a page, follows a link with the mouse, goes back, leaves the browser with F1, reopens it and loads again.
$s = $PSScriptRoot; Set-Location $s
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Milliseconds 500
Copy-Item $Img "$s\medir_test.img" -Force
Remove-Item e9.log -ErrorAction SilentlyContinue
$a = @('-cpu','max','-m','512M','-display','none','-drive','file=medir_test.img,format=raw,if=ide,snapshot=on','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1,dhcpstart=192.168.1.100','-device','e1000,netdev=n0','-debugcon','file:e9.log','-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot')
$null = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -PassThru -WindowStyle Hidden
Start-Sleep -Seconds 14
function Abrir($k) { & "$s\mon.ps1" -Commands @('sendkey f4') | Out-Null; Start-Sleep -Seconds 3; & "$s\mon.ps1" -Commands $k -DelayMs 900 | Out-Null; Start-Sleep -Seconds 6 }
function Ir($u) { $k = foreach ($c in $u.ToCharArray()) { if ($c -eq '.') { 'sendkey dot' } else { "sendkey $c" } }; & "$s\mon.ps1" -Commands @('sendkey f6') | Out-Null; Start-Sleep -Seconds 1; & "$s\mon.ps1" -Commands (@($k) + 'sendkey ret') -DelayMs 70 | Out-Null }
function Foto($n) { & "$s\mon.ps1" -Commands @("screendump $Prefijo$n.png -f png") | Out-Null; Start-Sleep -Seconds 1 }
Abrir @('sendkey down','sendkey ret'); Ir 'news.ycombinator.com'; Start-Sleep -Seconds 14; Foto 1
# Pointer to the corner, then onto the first story; the first move also hides the bar.
$to = @(); foreach ($i in 1..12) { $to += 'mouse_move -200 -200' }
& "$s\mon.ps1" -Commands $to -DelayMs 60 | Out-Null
& "$s\mon.ps1" -Commands @('mouse_move 600 205') -DelayMs 300 | Out-Null; Start-Sleep -Seconds 2; Foto 2
& "$s\mon.ps1" -Commands @('mouse_button 1','mouse_button 0') -DelayMs 200 | Out-Null; Start-Sleep -Seconds 14; Foto 3
& "$s\mon.ps1" -Commands @('sendkey left') | Out-Null; Start-Sleep -Seconds 14; Foto 4
foreach ($i in 1..3) { & "$s\mon.ps1" -Commands @('sendkey f1') | Out-Null; Start-Sleep -Seconds 3; & "$s\mon.ps1" -Commands @('sendkey ret') | Out-Null; Start-Sleep -Seconds 5; Ir 'www.nasa.gov'; Start-Sleep -Seconds 12 }
Foto 5
Select-String -Path e9.log -Pattern 'detenido|VECTOR|RIP|CR2|ERROR' | Select-Object -Last 5 | ForEach-Object { $_.Line }
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
