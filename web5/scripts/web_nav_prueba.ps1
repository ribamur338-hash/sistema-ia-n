# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Salida, [string]$Imagen, [string]$Url = 'http://info.cern.ch', [int]$Espera = 30, [string]$Nombre = 'p')
# One address in the browser with WEB.MOD (phase B): picture of the page and WEB's box read from QEMU's
# memory (BIG_PA 0x10000000 + WEB_OFF 0x7000000), to see which path the page took. Throwaway disk.
$ErrorActionPreference = 'Stop'
$s = $PSScriptRoot; $mon = "$s\mon.ps1"
$py = 'C:\Users\User\herramientas_systemai\python\python.exe'
New-Item -ItemType Directory -Force $Salida | Out-Null; Set-Location $Salida
if (-not (Test-Path disco.raw)) { Copy-Item $Imagen sistema.img; Set-Content -Encoding ascii notas.txt 'hola'; & $py -B "$s\disco_datos.py" sistema.img disco.raw 1 notas.txt | Out-Null }
Copy-Item disco.raw uso.raw -Force
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep -Seconds 3
$a = @('-machine','q35','-cpu','max','-smp','4','-m','4G','-display','none','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1,dhcpstart=192.168.1.100','-device','e1000,netdev=n0','-debugcon',"file:e9_$Nombre.log",'-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot','-drive','file=uso.raw,format=raw,if=none,id=d0','-device','ide-hd,drive=d0,bus=ide.0','-device','qemu-xhci,id=x0','-device','usb-kbd,bus=x0.0','-device','usb-mouse,bus=x0.0')
$null = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -WorkingDirectory $Salida -PassThru -WindowStyle Hidden
function Foto($n) { & $mon -Commands @("screendump $n.png -f png") | Out-Null; Start-Sleep -Seconds 1 }
function K([string[]]$t, $e = 2) { & $mon -Commands ($t | ForEach-Object { "sendkey $_" }) -DelayMs 250 | Out-Null; Start-Sleep -Seconds $e }
$map = @{ ' '='spc'; '.'='dot'; '-'='slash'; '/'='shift-7'; ':'='shift-dot'; '_'='shift-slash'; '?'='shift-minus'; '='='shift-0'; ','='comma'; '~'='shift-grave_accent'; '&'='shift-6'; '%'='shift-5' }
function Teclea([string]$l) { $k = foreach ($c in $l.ToCharArray()) { $x = [string]$c; if ($map.ContainsKey($x)) { "sendkey $($map[$x])" } elseif ($x -cmatch '[A-Z]') { "sendkey shift-$($x.ToLower())" } else { "sendkey $x" } }; & $mon -Commands (@($k) + 'sendkey ret') -DelayMs 120 | Out-Null }
try {
  Start-Sleep -Seconds 25
  K @('f4') 6; K @('down') 2; K @('ret') 12
  K @('f6') 1; Teclea $Url; Start-Sleep -Seconds $Espera; Foto "${Nombre}_pagina"
  & $mon -Commands @('xp /16gx 0x17000000','xp /176gx 0x17000080','xp /2gx 0x170025b0') | Out-File -Encoding ascii "${Nombre}_caja.txt"
  & $mon -Commands @('quit') -DelayMs 500 | Out-Null; Start-Sleep -Seconds 2
} finally {
  Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
}
