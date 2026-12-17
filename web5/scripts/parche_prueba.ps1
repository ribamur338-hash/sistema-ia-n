# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Salida, [string]$Base = '..\..\..\SystemAI_WEB12.img')
# Tests a patch end to end in QEMU, on a throwaway disk in $Salida. The disk starts with the current
# pack but an old AYUDA.MOD; the patch brings the current one. After "disco aplicar SI" the pack on
# the disk must equal modulos\paquete.bin byte for byte. Then a reboot: ayuda, and the lama Archivos.
$ErrorActionPreference = 'Stop'
$s = $PSScriptRoot; $mon = "$s\mon.ps1"; $w = Split-Path $s
$py = 'C:\Users\User\herramientas_systemai\python\python.exe'
New-Item -ItemType Directory -Force $Salida | Out-Null; Set-Location $Salida
@'
import sys
sys.path.insert(0, sys.argv[1])
import parche
from pathlib import Path
w = Path(sys.argv[2])
new = (w / 'modulos/paquete.bin').read_bytes()
key = (w / 'servicio/clave.bin').read_bytes()
old = parche.build([(n, b'\xc3' if n == b'AYUDA.MOD' else d) for n, d in parche.parse(new)])
patch = parche.make_patch(old, new, key)
assert patch and parche.merge(old, parche.diff(old, new)) == new
Path('viejo.bin').write_bytes(old); Path('parche.espera').write_bytes(patch)
img = bytearray((Path(sys.argv[3])).read_bytes())
img[0x1200000:0x1200000 + 983040] = bytes(983040)
img[0x1200000:0x1200000 + len(old)] = old
Path('sistema.img').write_bytes(img)
print('parche', len(patch), 'bytes; paquete', len(new))
'@ | Set-Content -Encoding ascii hacer.py
& $py -B hacer.py "$w\servicio" $w (Join-Path $s $Base)
Set-Content -Encoding ascii notas.txt 'hola'
& $py -B "$s\disco_datos.py" sistema.img disco.raw 1 notas.txt 'parche.espera=modulos.espera' | Out-Null
$a = @('-machine','q35','-cpu','Haswell-noTSX','-m','2G','-display','none','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1,dhcpstart=192.168.1.100','-device','e1000,netdev=n0','-debugcon','file:e9.log','-monitor','tcp:127.0.0.1:55555,server,nowait','-no-reboot','-drive','file=disco.raw,format=raw,if=none,id=d0','-device','ide-hd,drive=d0,bus=ide.0','-device','qemu-xhci,id=x0','-device','usb-kbd,bus=x0.0','-device','usb-mouse,bus=x0.0')
function Arranca { Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep -Seconds 8; $null = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -WorkingDirectory $Salida -PassThru -WindowStyle Hidden; Start-Sleep -Seconds 18 }
function Foto($n) { & $mon -Commands @("screendump $n.png -f png") | Out-Null; Start-Sleep -Seconds 1 }
function K([string[]]$t, $e = 2) { & $mon -Commands ($t | ForEach-Object { "sendkey $_" }) -DelayMs 150 | Out-Null; Start-Sleep -Seconds $e }
function Consola { K @('f4') 3; K @('right','right') 6; K @('ret') 4 }
function Escribe([string]$t) { $k = foreach ($c in $t.ToCharArray()) { $x = [string]$c; if ($x -eq ' ') { 'spc' } elseif ($x -cmatch '[A-Z]') { "shift-$($x.ToLower())" } else { $x } }; K (@($k) + 'ret') 5 }
Arranca; Consola
Escribe 'disco aplicar'; Foto '1_aplicar'
Escribe 'disco aplicar SI'; Start-Sleep -Seconds 3; Foto '2_aplicado'
Escribe 'disco aplicar'; Foto '3_otra_vez'
& $mon -Commands @('quit') -DelayMs 500 | Out-Null; Start-Sleep -Seconds 3
$d = New-Object byte[] 983040; $f = [IO.File]::OpenRead("$Salida\disco.raw"); [void]$f.Seek(0x1200000, 'Begin'); [void]$f.Read($d, 0, 983040); $f.Close()
$n = [IO.File]::ReadAllBytes("$w\modulos\paquete.bin"); $ok = $true; for ($i = 0; $i -lt $n.Length; $i++) { if ($d[$i] -ne $n[$i]) { $ok = $false; "DIFERENCIA en byte $i"; break } }
"Paquete del disco igual a paquete.bin: $ok"
Arranca; Consola
Escribe 'ayuda'; Foto '4_ayuda'
K @('esc') 3; Foto '5_consola'
K @('f4') 3; K @('left','left','left') 8; Foto '6_lama'
K @('ret') 5; Foto '7_explorador'
K @('esc') 4; Foto '8_lamas'
& $mon -Commands @('quit') -DelayMs 500 | Out-Null; Start-Sleep -Seconds 2
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
Remove-Item disco.raw, sistema.img -ErrorAction SilentlyContinue
