# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string[]]$Keys, [int]$WaitSec = 5, [switch]$Fresh)
# Runs the installer in QEMU against the virtual disk with the given key presses.
$h = $PSScriptRoot; $s = Split-Path $h; Set-Location $h
$qi = 'C:\Program Files\qemu\qemu-img.exe'
if ($Fresh) { Remove-Item disco250.qcow2 -ErrorAction SilentlyContinue; & $qi create -f qcow2 disco250.qcow2 250059350016 | Out-Null }
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Copy-Item 'C:\Users\User\Desktop\imagen systemai\SystemAI_INSTALADOR.img' inst_test.img -Force
Remove-Item e9i.log -ErrorAction SilentlyContinue
$before = (Get-Item disco250.qcow2).Length
$a = @('-m','256M','-display','none','-drive','file=inst_test.img,format=raw,if=ide,snapshot=on','-device','ahci,id=sata0','-drive','id=vd0,file=disco250.qcow2,format=qcow2,if=none','-device','ide-hd,drive=vd0,bus=sata0.0','-debugcon','file:e9i.log','-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot')
$q = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -PassThru -WindowStyle Hidden
Start-Sleep -Seconds 5
& "$s\mon.ps1" -Commands $Keys -DelayMs 120 | Out-Null
$t0 = Get-Date
do { Start-Sleep -Seconds 2; $txt = Get-Content e9i.log -Raw } until ($txt -match 'Cancelado|terminada|ERROR|Error|No hay|no esta' -or ((Get-Date) - $t0).TotalSeconds -gt $WaitSec)
$txt
"Tiempo: $([int]((Get-Date) - $t0).TotalSeconds) s"
& "$s\mon.ps1" -Commands @('quit') | Out-Null
Start-Sleep -Seconds 2
if (-not $q.HasExited) { Stop-Process -Id $q.Id -Force }
"Disco virtual antes/despues: $before / $((Get-Item disco250.qcow2).Length)"
