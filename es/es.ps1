# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Img)
# Boots an image in QEMU and checks the Spanish keyboard and accented text in console and browser.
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
# Physical keys as a Spanish keyboard: https://es.wikipedia.org/  uses Shift+. for ":" and Shift+7 for "/".
$url = 'h','t','t','p','s','shift-dot','shift-7','shift-7','e','s','dot','w','i','k','i','p','e','d','i','a','dot','o','r','g','shift-7'
& "$s\mon.ps1" -Commands (@($url | ForEach-Object { "sendkey $_" })) -DelayMs 70 | Out-Null
Start-Sleep -Seconds 1
& "$s\mon.ps1" -Commands @('screendump e0.png -f png') | Out-Null; Start-Sleep -Seconds 1
& "$s\mon.ps1" -Commands @('sendkey ret') | Out-Null; Start-Sleep -Seconds 8
& "$s\mon.ps1" -Commands @('screendump e1.png -f png') | Out-Null; Start-Sleep -Seconds 1
# Back to the address bar: typed search with ñ (semicolon key), dead acute (apostrophe key) and AltGr+2 for @.
& "$s\mon.ps1" -Commands @('sendkey f6') | Out-Null; Start-Sleep -Seconds 2
$q = 'a','semicolon','o','spc','apostrophe','a','spc','alt_r-3','spc','shift-semicolon','shift-apostrophe','u'
& "$s\mon.ps1" -Commands (@($q | ForEach-Object { "sendkey $_" })) -DelayMs 90 | Out-Null
Start-Sleep -Seconds 1
& "$s\mon.ps1" -Commands @('screendump e2.png -f png') | Out-Null; Start-Sleep -Seconds 1
# Real search with ñ, then two more pages in a row.
& "$s\mon.ps1" -Commands @('sendkey f6') | Out-Null; Start-Sleep -Seconds 2
& "$s\mon.ps1" -Commands (@('a','semicolon','o','spc','n','u','e','v','o','ret') | ForEach-Object { "sendkey $_" }) -DelayMs 90 | Out-Null
Start-Sleep -Seconds 10
& "$s\mon.ps1" -Commands @('screendump e3.png -f png') | Out-Null; Start-Sleep -Seconds 1
foreach ($p in @('g','i','t','h','u','b','dot','c','o','m'), @('w','w','w','dot','g','o','o','g','l','e','dot','e','s')) {
  & "$s\mon.ps1" -Commands @('sendkey f6') | Out-Null; Start-Sleep -Seconds 2
  & "$s\mon.ps1" -Commands (@($p + 'ret') | ForEach-Object { "sendkey $_" }) -DelayMs 70 | Out-Null
  Start-Sleep -Seconds 8
}
& "$s\mon.ps1" -Commands @('screendump e4.png -f png') | Out-Null; Start-Sleep -Seconds 1
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
