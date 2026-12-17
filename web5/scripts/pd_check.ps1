# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Img)
# Reads the kernel page directory before and after opening the browser, on hardware with xHCI.
$s = $PSScriptRoot; Set-Location $s
function Mon($c,$d=500) { (& "$s\mon.ps1" -Commands @($c) -DelayMs $d | Out-String) -split "`n" | Where-Object { $_ -match '^[0-9a-f]{8,16}:' } }
function Tabla {
  $pdv = (Mon 'x /1gx 0xd020') -replace '^[0-9a-f]+: ',''
  "PD en $pdv"
  $base = [Convert]::ToInt64($pdv.Trim().Substring(2),16)
  foreach ($r in @(@(128,16),@(160,8),@(176,8),@(192,8),@(224,1),@(225,7),@(256,8),@(312,8),@(320,8))) {
    $l = Mon ("x /{0}gx 0x{1:x}" -f $r[1],($base+$r[0]*8))
    $vals = @(); foreach ($x in $l) { foreach ($m in [regex]::Matches($x,'0x[0-9a-f]{16}')) { $vals += $m.Value } }
    $nz = 0; for ($i=0;$i -lt $vals.Count;$i++) { if ($vals[$i] -ne '0x0000000000000000') { $nz++ } }
    "  PDE $($r[0])..: ocupadas $nz de $($vals.Count); primera $($vals[0])"
  }
}
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Milliseconds 500
Copy-Item $Img "$s\medir_test.img" -Force
$a = @('-machine','q35','-cpu','Haswell-noTSX','-m','8G','-display','none','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1,dhcpstart=192.168.1.100','-device','e1000,netdev=n0','-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot','-drive','file=medir_test.img,format=raw,if=none,id=d0,snapshot=on','-device','ide-hd,drive=d0,bus=ide.0','-device','qemu-xhci,id=x0','-device','usb-kbd,bus=x0.0','-device','usb-mouse,bus=x0.0')
$null = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -PassThru -WindowStyle Hidden
Start-Sleep -Seconds 18
'--- antes de abrir ---'; Tabla
& "$s\mon.ps1" -Commands @('sendkey f4') | Out-Null; Start-Sleep -Seconds 3
& "$s\mon.ps1" -Commands @('sendkey down','sendkey ret') -DelayMs 900 | Out-Null; Start-Sleep -Seconds 8
'--- con el navegador abierto ---'; Tabla
$u = ((Mon 'x /1gx 0x95d8') -replace '^[0-9a-f]+: ','').Trim(); $c = '0x{0:x}' -f ([Convert]::ToInt64($u.Substring(2),16) + 128)
function Cuenta { $l = Mon "x /2gx $c"; $m = [regex]::Matches("$l",'0x[0-9a-f]{16}'); "paquetes=$([Convert]::ToInt64($m[0].Value.Substring(2),16)) sondeos=$([Convert]::ToInt64($m[1].Value.Substring(2),16))" }
"USB con el navegador abierto: $(Cuenta)"
$to = @(); foreach ($i in 1..10) { $to += 'mouse_move 12 -8' }
& "$s\mon.ps1" -Commands $to -DelayMs 100 | Out-Null
& "$s\mon.ps1" -Commands @('sendkey f6','sendkey a','sendkey b') -DelayMs 300 | Out-Null; Start-Sleep -Seconds 2
"USB tras mover raton y teclear: $(Cuenta)"
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
