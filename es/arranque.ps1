# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Img)
# Boots an image in QEMU without touching the keyboard and screenshots the progress, then opens the browser.
$s = $PSScriptRoot; Set-Location $s
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Milliseconds 500
Copy-Item $Img "$s\medir_test.img" -Force
Remove-Item e9.log -ErrorAction SilentlyContinue
$a = @('-cpu','max','-m','512M','-display','none','-drive','file=medir_test.img,format=raw,if=ide,snapshot=on','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1,dhcpstart=192.168.1.100','-device','e1000,netdev=n0','-debugcon','file:e9.log','-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot')
$null = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -PassThru -WindowStyle Hidden
foreach ($t in 1..3) {
  Start-Sleep -Seconds 8
  & "$s\mon.ps1" -Commands @("screendump a$t.png -f png") | Out-Null
  Start-Sleep -Milliseconds 500
}
& "$s\mon.ps1" -Commands @('sendkey f4') | Out-Null; Start-Sleep -Seconds 3
& "$s\mon.ps1" -Commands @('sendkey down','sendkey ret') -DelayMs 900 | Out-Null; Start-Sleep -Seconds 6
& "$s\mon.ps1" -Commands (@('w','w','w','dot','g','o','o','g','l','e','dot','e','s','ret') | ForEach-Object { "sendkey $_" }) -DelayMs 70 | Out-Null
Start-Sleep -Seconds 8
& "$s\mon.ps1" -Commands @('screendump a4.png -f png') | Out-Null; Start-Sleep -Seconds 1
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
'--- e9'
Get-Content "$s\e9.log" -Tail 12
