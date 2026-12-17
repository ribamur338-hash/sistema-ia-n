# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Img = 'C:\Users\User\Desktop\imagen systemai\SystemAI_INSTALADOR_WEB6.img', [string]$Trabajo)
# Full installer test on a virtual disk with the exact size of the HP's SSD: cancel, install, then boot from that disk alone.
$h = $PSScriptRoot; $s = Join-Path (Split-Path $h) 'scripts'; $mon = "$s\mon.ps1"
New-Item -ItemType Directory -Force $Trabajo | Out-Null; Set-Location $Trabajo
$qi = 'C:\Program Files\qemu\qemu-img.exe'; $qs = 'C:\Program Files\qemu\qemu-system-x86_64.exe'
function Parar { Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep -Milliseconds 600 }
function Teclas($t) { foreach ($c in $t.ToCharArray()) { if ($c -cmatch '[A-Z]') { "sendkey shift-$("$c".ToLower())" } else { "sendkey $c" } } }
function Inst($palabra) {
  Parar; Remove-Item e9i.log -ErrorAction SilentlyContinue; Copy-Item $Img inst_test.img -Force
  $a = @('-m','1G','-display','none','-drive','file=inst_test.img,format=raw,if=ide,snapshot=on','-device','ahci,id=sata0','-drive','id=vd0,file=disco.qcow2,format=qcow2,if=none','-device','ide-hd,drive=vd0,bus=sata0.0','-debugcon','file:e9i.log','-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot')
  $null = Start-Process $qs -ArgumentList $a -PassThru -WindowStyle Hidden
  Start-Sleep -Seconds 6
  & $mon -Commands (@(Teclas $palabra) + 'sendkey ret') -DelayMs 150 | Out-Null
  $t0 = Get-Date
  do { Start-Sleep -Seconds 2; $txt = Get-Content e9i.log -Raw } until ($txt -match 'Cancelado|terminada|ERROR|Error|No hay|no esta' -or ((Get-Date) - $t0).TotalSeconds -gt 180)
  $txt; "Tiempo: $([int]((Get-Date) - $t0).TotalSeconds) s"
  & $mon -Commands @('quit') | Out-Null; Start-Sleep -Seconds 2; Parar
}
Remove-Item disco.qcow2 -ErrorAction SilentlyContinue
& $qi create -f qcow2 disco.qcow2 250059350016 | Out-Null
$vacio = (Get-Item disco.qcow2).Length
'=== 1. Palabra equivocada ==='; Inst 'borrar'; "Disco virtual: $vacio -> $((Get-Item disco.qcow2).Length) bytes"
'=== 2. Instalacion ==='; Inst 'BORRAR'; "Disco virtual: $((Get-Item disco.qcow2).Length) bytes"
'=== 3. Comparacion del disco con el sistema ==='
Parar
Remove-Item leido.raw -ErrorAction SilentlyContinue
& $qi dd -f qcow2 -O raw bs=512 count=65536 if=disco.qcow2 of=leido.raw | Out-Null
$x = [IO.File]::ReadAllBytes("$Trabajo\leido.raw"); $y = [IO.File]::ReadAllBytes((Join-Path (Split-Path $Img) 'SystemAI_WEB6.img')); $dif = 0; $fuera = 0
for ($i = 0; $i -lt $y.Length; $i++) { if ($x[$i] -ne $y[$i]) { $dif++; if ($i -lt 0x1CE -or $i -gt 0x1DD) { $fuera++ } } }
"Bytes distintos: $dif; fuera de la entrada de particion 2: $fuera"
Remove-Item leido.raw -Force
'=== 4. Arranque solo desde el disco, con AHCI, xHCI y 8 GB ==='
Remove-Item e9.log -ErrorAction SilentlyContinue
$a = @('-machine','q35','-cpu','Haswell-noTSX','-m','8G','-display','none','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1,dhcpstart=192.168.1.100','-device','e1000,netdev=n0','-debugcon','file:e9.log','-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot','-drive','file=disco.qcow2,format=qcow2,if=none,id=d0,snapshot=on','-device','ide-hd,drive=d0,bus=ide.0','-device','qemu-xhci,id=x0','-device','usb-kbd,bus=x0.0','-device','usb-mouse,bus=x0.0','-d','trace:usb_xhci_doorbell_write','-D','trace.log')
$null = Start-Process $qs -ArgumentList $a -PassThru -WindowStyle Hidden
Start-Sleep -Seconds 18
& $mon -Commands @("screendump d0.png -f png") | Out-Null; Start-Sleep -Seconds 1
& $mon -Commands @('sendkey f4') | Out-Null; Start-Sleep -Seconds 3
& $mon -Commands @('sendkey down','sendkey ret') -DelayMs 900 | Out-Null; Start-Sleep -Seconds 7
function Timbres { $q = [IO.File]::Open("$Trabajo\trace.log",'Open','Read','ReadWrite'); $r = New-Object IO.StreamReader($q); $n = 0; while ($null -ne ($l = $r.ReadLine())) { if ($l -match 'doorbell') { $n++ } }; $r.Close(); $n }
$c0 = Timbres
& $mon -Commands @('sendkey f6') | Out-Null; Start-Sleep -Seconds 1
$k = foreach ($c in 'news.ycombinator.com'.ToCharArray()) { if ($c -eq '.') { 'sendkey dot' } else { "sendkey $c" } }
& $mon -Commands (@($k) + 'sendkey ret') -DelayMs 150 | Out-Null; Start-Sleep -Seconds 25
"Doorbells USB nuevos con el navegador abierto: $((Timbres) - $c0)"
& $mon -Commands @("screendump d1.png -f png") | Out-Null; Start-Sleep -Seconds 1
Select-String -Path e9.log -Pattern 'USB HID|detenido|TYPE=|RIP=' | ForEach-Object { $_.Line }
Parar
Remove-Item inst_test.img,sistema.img,trace.log -Force -ErrorAction SilentlyContinue
