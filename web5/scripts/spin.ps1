# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# Debug: boots a spinning browser build and compares each code page in guest memory with the file.
$s = $PSScriptRoot; Set-Location $s
function Mon($c) { (& "$s\mon.ps1" -Commands @($c) -DelayMs 500 | Out-String) -split "`n" | Where-Object { $_ -match '^[0-9a-f]{8,16}:' } }
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep -Milliseconds 400
$a = @('-cpu','max','-m','512M','-display','none','-drive','file=medir_test.img,format=raw,if=ide,snapshot=on','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1,dhcpstart=192.168.1.100','-device','e1000,netdev=n0','-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot')
$null = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -PassThru -WindowStyle Hidden
Start-Sleep -Seconds 14
& "$s\mon.ps1" -Commands @('sendkey f4') | Out-Null; Start-Sleep -Seconds 3
& "$s\mon.ps1" -Commands @('sendkey down','sendkey ret') -DelayMs 900 | Out-Null; Start-Sleep -Seconds 3
$raw = [IO.File]::ReadAllBytes("$s\..\nav\NAV.raw")
foreach ($slot in 2..5) {
  $base = 0x6f000 + $slot*512
  $head = Mon ("x /2gx 0x{0:x}" -f $base)
  "slot $slot : $head"
  if ($head -notmatch '0x37374d454d415953') { continue }
  $lines = Mon ("x /16gx 0x{0:x}" -f ($base+0x30))
  $pages = @(); foreach ($l in $lines) { foreach ($m in [regex]::Matches($l,'0x[0-9a-f]{16}')) { if ($m.Value -ne '0x0000000000000000') { $pages += $m.Value } } }
  $i = 0
  foreach ($p in $pages) {
    $b = Mon "x /8xb $p"
    $exp = if ($i*4096 -lt $raw.Length) { ($raw[($i*4096)..($i*4096+7)] | ForEach-Object { '0x' + $_.ToString('x2') }) -join ' ' } else { '' }
    "pag $i PA $p : $($b -replace '^[0-9a-f]+: ','')  | esperado $exp"
    $i++
  }
}
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
