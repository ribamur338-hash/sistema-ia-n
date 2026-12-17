# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Viejo, [string]$Actualizador, [string]$Trabajo)
# Updater test: a disk with the old system and a data file, the USB updater with ACTUALIZAR,
# then the disk boots alone: the file must still be there and the new modules must answer.
$s = $PSScriptRoot; $mon = "$s\mon.ps1"; $qs = 'C:\Program Files\qemu\qemu-system-x86_64.exe'
$py = 'C:\Users\User\herramientas_systemai\python\python.exe'
New-Item -ItemType Directory -Force $Trabajo | Out-Null; Set-Location $Trabajo
function Parar { Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep -Seconds 8 }
[IO.File]::WriteAllText("$Trabajo\conservar.txt", "Este archivo ha de sobrevivir a la actualizacion.`n")
& $py -B "$s\disco_datos.py" $Viejo "$Trabajo\hp4.raw" 4 "$Trabajo\conservar.txt=conservar.txt" | Out-Null
# Same size as the HP's SSD (the updater checks it), sparse; the data superblock says so too.
& $py -I -c "import struct;f=open(r'$Trabajo\hp4.raw','r+b');f.seek(65536*512+8);f.write(struct.pack('<Q',488397168));f.seek(0x1DA);f.write(struct.pack('<I',488397168-65536));f.close()"
$qi = 'C:\Program Files\qemu\qemu-img.exe'; Remove-Item hp.qcow2 -ErrorAction SilentlyContinue
& $qi convert -f raw -O qcow2 hp4.raw hp.qcow2 | Out-Null; & $qi resize -f qcow2 hp.qcow2 250059350016 | Out-Null; Remove-Item hp4.raw
'=== 1. Actualizador (palabra ACTUALIZAR) ==='
Parar; Remove-Item e9u.log -ErrorAction SilentlyContinue; Copy-Item $Actualizador usb.img -Force
$a = @('-m','1G','-display','none','-drive','file=usb.img,format=raw,if=ide,snapshot=on','-device','ahci,id=sata0','-drive','id=vd0,file=hp.qcow2,format=qcow2,if=none','-device','ide-hd,drive=vd0,bus=sata0.0','-debugcon','file:e9u.log','-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot')
$null = Start-Process $qs -ArgumentList $a -PassThru -WindowStyle Hidden; Start-Sleep -Seconds 6
& $mon -Commands (@('ACTUALIZAR'.ToCharArray() | ForEach-Object { "sendkey shift-$("$_".ToLower())" }) + 'sendkey ret') -DelayMs 150 | Out-Null
$t0 = Get-Date; do { Start-Sleep -Seconds 2; $txt = Get-Content e9u.log -Raw } until ($txt -match 'terminada|ERROR|Error|No hay|no esta|Cancelado' -or ((Get-Date) - $t0).TotalSeconds -gt 180)
# Orderly quit: QEMU writes out its disk cache (killing it would lose the last writes).
$txt; & $mon -Commands @('quit') -DelayMs 3000 | Out-Null; Start-Sleep -Seconds 3; Parar
'=== 2. Arranque desde el disco actualizado ==='
Remove-Item e9h.log -ErrorAction SilentlyContinue
$a = @('-machine','q35','-cpu','max','-smp','4','-m','8G','-display','none','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1','-device','e1000,netdev=n0','-debugcon','file:e9h.log','-monitor','tcp:127.0.0.1:55555,server,nowait','-drive','file=hp.qcow2,format=qcow2,if=none,id=d0','-device','ide-hd,drive=d0,bus=ide.0','-device','qemu-xhci,id=x0','-device','usb-kbd,bus=x0.0','-device','usb-mouse,bus=x0.0')
$null = Start-Process $qs -ArgumentList $a -PassThru -WindowStyle Hidden; Start-Sleep -Seconds 20
& $mon -Commands @('sendkey f4') | Out-Null; Start-Sleep -Seconds 3
& $mon -Commands @('sendkey right','sendkey right') -DelayMs 900 | Out-Null; Start-Sleep -Seconds 2
& $mon -Commands @('sendkey ret') | Out-Null; Start-Sleep -Seconds 4
$k = foreach ($c in 'disco ls'.ToCharArray()) { if ($c -eq ' ') { 'sendkey spc' } else { "sendkey $c" } }
& $mon -Commands (@($k) + 'sendkey ret') -DelayMs 90 | Out-Null; Start-Sleep -Seconds 4
$k = foreach ($c in 'disco leer conservar.txt'.ToCharArray()) { if ($c -eq ' ') { 'sendkey spc' } elseif ($c -eq '.') { 'sendkey dot' } else { "sendkey $c" } }
& $mon -Commands (@($k) + 'sendkey ret') -DelayMs 90 | Out-Null; Start-Sleep -Seconds 4
& $mon -Commands @('sendkey f4') | Out-Null; Start-Sleep -Seconds 3
& $mon -Commands @('sendkey down') | Out-Null; Start-Sleep -Seconds 2
& $mon -Commands @('sendkey ret') | Out-Null; Start-Sleep -Seconds 6
& $mon -Commands @("screendump $Trabajo\actualizado.png -f png") | Out-Null; Start-Sleep -Seconds 1
Parar
$t = Get-Content e9h.log -Raw; $j = $t.LastIndexOf('Consola nativa'); if ($j -ge 0) { $t.Substring($j) } else { $t.Substring([Math]::Max(0, $t.Length - 1500)) }
