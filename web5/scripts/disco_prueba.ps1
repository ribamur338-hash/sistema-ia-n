# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Disco, [string[]]$Lineas, [string]$Foto = 'disco.png', [string]$E9 = 'e9d.log')
# Boots an installed virtual disk (AHCI, xHCI, 8 GB) and types lines into the system console.
$s = $PSScriptRoot; $mon = "$s\mon.ps1"
$Lineas = $Lineas | ForEach-Object { $_ -split '\|' }
Set-Location (Split-Path $Disco)
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep -Milliseconds 500
Remove-Item $E9 -ErrorAction SilentlyContinue
$a = @('-machine','q35','-cpu','Haswell-noTSX','-m','8G','-display','none','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1,dhcpstart=192.168.1.100','-device','e1000,netdev=n0','-debugcon',"file:$E9",'-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot','-drive',"file=$(Split-Path $Disco -Leaf),format=qcow2,if=none,id=d0",'-device','ide-hd,drive=d0,bus=ide.0','-device','qemu-xhci,id=x0','-device','usb-kbd,bus=x0.0','-device','usb-mouse,bus=x0.0')
$null = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -PassThru -WindowStyle Hidden
Start-Sleep -Seconds 18
& $mon -Commands @('sendkey f4') | Out-Null; Start-Sleep -Seconds 3
& $mon -Commands @('sendkey right','sendkey right') -DelayMs 800 | Out-Null; Start-Sleep -Seconds 1
& $mon -Commands @('sendkey ret') | Out-Null; Start-Sleep -Seconds 4
$map = @{ ' '='spc'; '.'='dot'; '-'='slash' }
foreach ($l in $Lineas) {
  $k = foreach ($c in $l.ToCharArray()) { $x = [string]$c; if ($map.ContainsKey($x)) { "sendkey $($map[$x])" } elseif ($x -cmatch '[A-Z]') { "sendkey shift-$($x.ToLower())" } else { "sendkey $x" } }
  & $mon -Commands (@($k) + 'sendkey ret') -DelayMs 90 | Out-Null; Start-Sleep -Seconds 4
}
& $mon -Commands @("screendump $Foto -f png") | Out-Null; Start-Sleep -Seconds 1
& $mon -Commands @('system_powerdown','quit') -DelayMs 500 | Out-Null; Start-Sleep -Seconds 2
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
if (Test-Path $E9) { $t = Get-Content $E9 -Raw; $i = $t.LastIndexOf('Consola nativa'); if ($i -ge 0) { $t.Substring($i) } else { $t.Substring([Math]::Max(0,$t.Length-1500)) } }
