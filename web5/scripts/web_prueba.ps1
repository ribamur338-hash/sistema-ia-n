# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Salida, [string[]]$Ordenes = @('web', 'web prueba example.com', 'web'))
# WEB.MOD in QEMU from the console: each order typed, a picture after it. Throwaway disk.
$ErrorActionPreference = 'Stop'
$s = $PSScriptRoot; $mon = "$s\mon.ps1"
$py = 'C:\Users\User\herramientas_systemai\python\python.exe'
New-Item -ItemType Directory -Force $Salida | Out-Null; Set-Location $Salida
& $py -B "$s\imagen_prueba.py" sistema.img | Out-Null
Set-Content -Encoding ascii notas.txt 'hola'
& $py -B "$s\disco_datos.py" sistema.img disco.raw 1 notas.txt | Out-Null
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep -Seconds 3
Remove-Item e9.log -ErrorAction SilentlyContinue
$a = @('-machine','q35','-cpu','max','-smp','4','-m','4G','-display','none','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1,dhcpstart=192.168.1.100','-device','e1000,netdev=n0','-debugcon','file:e9.log','-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot','-drive','file=disco.raw,format=raw,if=none,id=d0','-device','ide-hd,drive=d0,bus=ide.0','-device','qemu-xhci,id=x0','-device','usb-kbd,bus=x0.0','-device','usb-mouse,bus=x0.0')
$null = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -WorkingDirectory $Salida -PassThru -WindowStyle Hidden
function Foto($n) { & $mon -Commands @("screendump $n.png -f png") | Out-Null; Start-Sleep -Seconds 1 }
function K([string[]]$t, $e = 2) { & $mon -Commands ($t | ForEach-Object { "sendkey $_" }) -DelayMs 250 | Out-Null; Start-Sleep -Seconds $e }
$map = @{ ' '='spc'; '.'='dot'; '-'='slash'; '/'='shift-7'; ':'='shift-dot'; '_'='shift-slash'; '?'='shift-minus'; '='='shift-0'; ','='comma' }
function Teclea([string]$l) { $k = foreach ($c in $l.ToCharArray()) { $x = [string]$c; if ($map.ContainsKey($x)) { "sendkey $($map[$x])" } elseif ($x -cmatch '[A-Z]') { "sendkey shift-$($x.ToLower())" } else { "sendkey $x" } }; & $mon -Commands (@($k) + 'sendkey ret') -DelayMs 120 | Out-Null }
try {
  Start-Sleep -Seconds 25
  K @('f4') 3; K @('right','right') 6; K @('ret') 5
  $i = 0
  foreach ($o in $Ordenes) { $i++; Teclea $o; Start-Sleep -Seconds 12; Foto ("{0}_orden" -f $i) }
  & $mon -Commands @('quit') -DelayMs 500 | Out-Null; Start-Sleep -Seconds 2
} finally {
  Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
}
Get-ChildItem *.png | ForEach-Object Name
