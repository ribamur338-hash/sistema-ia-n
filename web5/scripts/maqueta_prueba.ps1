# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Salida, [string]$Imagen, [string[]]$Urls = @('es.wikipedia.org/wiki/Gato'), [int]$Espera = 40)
# Layout with CSS (js/maqueta.c) in QEMU: a full image ($Imagen, with the new pack and JS.BIN) opens each
# address in the browser and takes a picture of it. Throwaway disk; nothing in the project changes.
$ErrorActionPreference = 'Stop'
$s = $PSScriptRoot; $mon = "$s\mon.ps1"
$py = 'C:\Users\User\herramientas_systemai\python\python.exe'
New-Item -ItemType Directory -Force $Salida | Out-Null; Set-Location $Salida
Copy-Item $Imagen "$Salida\sistema.img"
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
  K @('f4') 4; Foto '0_lamas'
  K @('down') 1; Foto '0_navegar'; K @('ret') 10; Foto '0_navegador'
  $i = 0
  foreach ($u in $Urls) {
    $i++; K @('f6') 1; Foto ("{0}_f6" -f $i); Teclea $u; Start-Sleep -Seconds 3; Foto ("{0}_tecleado" -f $i); Start-Sleep -Seconds $Espera; Foto ("{0}_pagina" -f $i)
    & $mon -Commands @('mouse_move 0 300') | Out-Null; Start-Sleep 1
  }
  K @('f1') 4
  & $mon -Commands @('quit') -DelayMs 500 | Out-Null; Start-Sleep -Seconds 2
} finally {
  Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
  Remove-Item disco.raw, sistema.img -ErrorAction SilentlyContinue
}
Get-ChildItem *.png | ForEach-Object Name
