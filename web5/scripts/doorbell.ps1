# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Img)
# Counts xHCI doorbell writes that really reach the controller after the browser opens: a real Intel xHCI needs them.
$s = $PSScriptRoot; Set-Location $s
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Milliseconds 500
Copy-Item $Img "$s\medir_test.img" -Force
Remove-Item trace.log -ErrorAction SilentlyContinue
$a = @('-machine','q35','-cpu','Haswell-noTSX','-m','8G','-display','none','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1,dhcpstart=192.168.1.100','-device','e1000,netdev=n0','-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot','-drive','file=medir_test.img,format=raw,if=none,id=d0,snapshot=on','-device','ide-hd,drive=d0,bus=ide.0','-device','qemu-xhci,id=x0','-device','usb-kbd,bus=x0.0','-device','usb-mouse,bus=x0.0','-d','trace:usb_xhci_doorbell_write','-D','trace.log')
$null = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -PassThru -WindowStyle Hidden
function Cuenta { $q = [IO.File]::Open("$s\trace.log",'Open','Read','ReadWrite'); $r = New-Object IO.StreamReader($q); $n = 0; while ($null -ne ($l = $r.ReadLine())) { if ($l -match 'doorbell') { $n++ } }; $r.Close(); $n }
Start-Sleep -Seconds 18
"Antes de abrir: $(Cuenta)"
& "$s\mon.ps1" -Commands @('sendkey f4') | Out-Null; Start-Sleep -Seconds 3
& "$s\mon.ps1" -Commands @('sendkey down','sendkey ret') -DelayMs 900 | Out-Null; Start-Sleep -Seconds 6
$c0 = Cuenta; "Navegador abierto: $c0"
$to = @(); foreach ($i in 1..10) { $to += 'mouse_move 12 -8' }
& "$s\mon.ps1" -Commands $to -DelayMs 100 | Out-Null
& "$s\mon.ps1" -Commands @('sendkey f6','sendkey a','sendkey b') -DelayMs 300 | Out-Null; Start-Sleep -Seconds 2
$c1 = Cuenta; "Tras raton y teclado: $c1 (nuevos: $($c1-$c0))"
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Milliseconds 300; Remove-Item trace.log -Force -ErrorAction SilentlyContinue
