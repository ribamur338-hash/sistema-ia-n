# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Disco, [string[]]$Lineas, [string[]]$Hasta, [int]$Cpus = 4, [int]$Tope = 900, [string]$E9 = 'e9i.log', [string]$Foto = 'ia.png', [string]$Pcap = '')
# Boots a raw SYSTEM AI disk with -smp N, types each line and waits until the console log shows
# the matching pattern in -Hasta (or -Tope seconds). Spanish keyboard layout, as the system uses.
$s = $PSScriptRoot; $mon = "$s\mon.ps1"
Set-Location (Split-Path $Disco)
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep -Milliseconds 500
Remove-Item $E9 -ErrorAction SilentlyContinue
$a = @('-machine','q35','-cpu','max','-smp',"$Cpus",'-m','8G','-display','none','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1','-device','e1000,netdev=n0','-debugcon',"file:$E9",'-monitor','tcp:127.0.0.1:55555,server,nowait','-drive',"file=$(Split-Path $Disco -Leaf),format=raw,if=none,id=d0",'-device','ide-hd,drive=d0,bus=ide.0','-device','qemu-xhci,id=x0','-device','usb-kbd,bus=x0.0','-device','usb-mouse,bus=x0.0')
if ($Pcap) { $a += @('-object',"filter-dump,id=f1,netdev=n0,file=$Pcap") }
$null = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -PassThru -WindowStyle Hidden
Start-Sleep -Seconds 20
& $mon -Commands @('sendkey f4') | Out-Null; Start-Sleep -Seconds 3
& $mon -Commands @('sendkey right','sendkey right') -DelayMs 800 | Out-Null; Start-Sleep -Seconds 1
& $mon -Commands @('sendkey ret') | Out-Null; Start-Sleep -Seconds 4
$map = @{ ' '='spc'; '.'='dot'; '-'='slash'; '/'='shift-7'; ':'='shift-dot'; '_'='shift-slash'; '?'='shift-minus'; '='='shift-0'; '&'='shift-6'; ','='comma' }
for ($i = 0; $i -lt $Lineas.Count; $i++) {
  $l = $Lineas[$i]
  # REINICIO: warm reset (RAM kept), then the console is opened again.
  if ($l -eq 'REINICIO') { & $mon -Commands @('system_reset') | Out-Null; Start-Sleep -Seconds 22; & $mon -Commands @('sendkey f4') | Out-Null; Start-Sleep -Seconds 3; & $mon -Commands @('sendkey right','sendkey right') -DelayMs 800 | Out-Null; Start-Sleep -Seconds 1; & $mon -Commands @('sendkey ret') | Out-Null; Start-Sleep -Seconds 4; continue }
  $seen = 0; if (Test-Path $E9) { $seen = (Get-Content $E9 -Raw).Length }
  $k = foreach ($c in $l.ToCharArray()) { $x = [string]$c; if ($map.ContainsKey($x)) { "sendkey $($map[$x])" } elseif ($x -cmatch '[A-Z]') { "sendkey shift-$($x.ToLower())" } else { "sendkey $x" } }
  & $mon -Commands (@($k) + 'sendkey ret') -DelayMs 90 | Out-Null
  $p = if ($i -lt $Hasta.Count) { $Hasta[$i] } else { 'AI>' }; $t0 = Get-Date
  while (((Get-Date) - $t0).TotalSeconds -lt $Tope) {
    Start-Sleep -Seconds 2; if (-not (Test-Path $E9)) { continue }
    $t = Get-Content $E9 -Raw; if ($t.Length -gt $seen -and $t.Substring($seen) -match $p) { break }
    if (-not (Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue)) { 'QEMU se ha parado'; break }
  }
}
& $mon -Commands @("screendump $Foto -f png") | Out-Null; Start-Sleep -Seconds 1
& $mon -Commands @('quit') -DelayMs 500 | Out-Null; Start-Sleep -Seconds 1
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
if (Test-Path $E9) { $t = Get-Content $E9 -Raw; $j = $t.LastIndexOf('Consola nativa'); if ($j -ge 0) { $t.Substring($j) } else { $t.Substring([Math]::Max(0,$t.Length-2500)) } }
