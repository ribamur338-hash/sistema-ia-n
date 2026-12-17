# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Img, [string[]]$Urls = @('es.wikipedia.org'), [int]$Espera = 25, [string]$Prefijo = 'p', [int]$Bajar = 0)
# Boots an image in QEMU, opens the browser and captures each page after loading (and scrolled, with -Bajar N key presses).
$s = $PSScriptRoot; Set-Location $s
$Urls = $Urls | ForEach-Object { $_ -split ',' }
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Milliseconds 500
Copy-Item $Img "$s\medir_test.img" -Force
Remove-Item e9.log -ErrorAction SilentlyContinue
$a = @('-cpu','max','-m','512M','-display','none','-drive','file=medir_test.img,format=raw,if=ide,snapshot=on','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1,dhcpstart=192.168.1.100','-device','e1000,netdev=n0','-debugcon','file:e9.log','-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot')
$null = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -PassThru -WindowStyle Hidden
Start-Sleep -Seconds 14
& "$s\mon.ps1" -Commands @('sendkey f4') | Out-Null; Start-Sleep -Seconds 3
& "$s\mon.ps1" -Commands @('sendkey down','sendkey ret') -DelayMs 900 | Out-Null; Start-Sleep -Seconds 6
$map = @{ '.'='dot'; '-'='slash'; '_'='shift-slash' }
$n = 0
foreach ($u in $Urls) {
  $n++
  $keys = foreach ($ch in $u.ToCharArray()) { $k = [string]$ch; if ($map.ContainsKey($k)) { "sendkey $($map[$k])" } elseif ($k -eq '/') { 'sendkey shift-7' } elseif ($k -cmatch '[A-Z]') { "sendkey shift-$($k.ToLower())" } else { "sendkey $k" } }
  & "$s\mon.ps1" -Commands @('sendkey f6') | Out-Null; Start-Sleep -Seconds 1
  & "$s\mon.ps1" -Commands (@($keys) + 'sendkey ret') -DelayMs 70 | Out-Null
  Start-Sleep -Seconds $Espera
  # Pointer below the bar so it hides and the page uses the whole screen.
  & "$s\mon.ps1" -Commands @('mouse_move 0 120') | Out-Null; Start-Sleep -Seconds 2
  & "$s\mon.ps1" -Commands @("screendump $Prefijo$n.png -f png") | Out-Null; Start-Sleep -Seconds 1
  if ($Bajar) {
    $d = @(); foreach ($i in 1..$Bajar) { $d += 'sendkey down' }
    & "$s\mon.ps1" -Commands $d -DelayMs 60 | Out-Null; Start-Sleep -Seconds 3
    & "$s\mon.ps1" -Commands @("screendump $Prefijo$n-b.png -f png") | Out-Null; Start-Sleep -Seconds 1
  }
  "$u -> " + ((& "$s\mon.ps1" -Commands @('x /7wx 0x8d010') | Out-String) -split "`n" | Where-Object { $_ -match '^0*8d0' } | Select-Object -First 2)
}
Select-String -Path e9.log -Pattern 'detenido|VECTOR|RIP|CR2' | Select-Object -Last 4 | ForEach-Object { $_.Line }
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
