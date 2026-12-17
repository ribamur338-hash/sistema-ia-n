# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Sistema, [string]$Trabajo, [switch]$Nuevo, [string[]]$Lineas = @(), [int]$Arranque = 18, [string]$E9 = 'e9s.log', [string]$Foto = 'servicio.png', [switch]$Sigue)
# Boots a virtual 2 GiB SYSTEM AI disk, opens the console and types lines; QEMU stays up with -Sigue.
$s = $PSScriptRoot; $mon = "$s\mon.ps1"
$q = 'C:\Program Files\qemu'
Set-Location $Trabajo
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep -Milliseconds 500
if ($Nuevo) {
  $b = [IO.File]::ReadAllBytes($Sistema)
  $e = [byte[]](0x00,0xFE,0xFF,0xFF,0xDB,0xFE,0xFF,0xFF) + [BitConverter]::GetBytes([uint32]65536) + [BitConverter]::GetBytes([uint32](4194304-65536))
  for ($i = 0; $i -lt 16; $i++) { $b[0x1CE+$i] = $e[$i] }
  $f = [IO.File]::Create("$Trabajo\s.raw"); $f.Write($b,0,$b.Length); $f.SetLength(2GB); $f.Close()
}
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep -Milliseconds 500
Remove-Item $E9 -ErrorAction SilentlyContinue
$a = @('-machine','q35','-cpu','Haswell-noTSX','-m','8G','-display','none','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1,dhcpstart=192.168.1.100','-device','e1000,netdev=n0','-debugcon',"file:$E9",'-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot','-drive','file=s.raw,format=raw,if=none,id=d0','-device','ide-hd,drive=d0,bus=ide.0','-device','qemu-xhci,id=x0','-device','usb-kbd,bus=x0.0','-device','usb-mouse,bus=x0.0')
$null = Start-Process "$q\qemu-system-x86_64.exe" -ArgumentList $a -PassThru -WindowStyle Hidden
Start-Sleep -Seconds $Arranque
& $mon -Commands @('sendkey f4') | Out-Null; Start-Sleep -Seconds 3
& $mon -Commands @('sendkey right','sendkey right') -DelayMs 800 | Out-Null; Start-Sleep -Seconds 1
& $mon -Commands @('sendkey ret') | Out-Null; Start-Sleep -Seconds 4
$map = @{ ' '='spc'; '.'='dot'; '-'='slash' }
foreach ($l in $Lineas) {
  $k = foreach ($c in $l.ToCharArray()) { $x = [string]$c; if ($map.ContainsKey($x)) { "sendkey $($map[$x])" } elseif ($x -cmatch '[A-Z]') { "sendkey shift-$($x.ToLower())" } else { "sendkey $x" } }
  & $mon -Commands (@($k) + 'sendkey ret') -DelayMs 90 | Out-Null; Start-Sleep -Seconds 4
}
& $mon -Commands @("screendump $Foto -f png") | Out-Null; Start-Sleep -Seconds 1
if (-not $Sigue) {
  & $mon -Commands @('quit') -DelayMs 500 | Out-Null; Start-Sleep -Seconds 1
  Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
}
if (Test-Path $E9) { $t = Get-Content $E9 -Raw; $i = $t.LastIndexOf('Consola nativa'); if ($i -ge 0) { $t.Substring($i) } else { $t.Substring([Math]::Max(0,$t.Length-800)) } }
