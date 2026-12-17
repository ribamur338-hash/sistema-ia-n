# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Salida, [string]$Imagen = '..\..\..\SystemAI_WEB13.img')
# The network card after a restart without power cut (HP, 2026-11-11: "NIC estado=4 error=9"), reproduced in
# QEMU: the RAM keeps the driver's notes while the new boot has rebuilt its page tables. QEMU cannot keep the
# RAM over a reset, so the debugger does what the restart does: it clears the card's memory maps (the 32
# page-table entries the notes point at) and the "once per boot" mark of MONDAT.BIN. Then "net" must show
# state 4 error 9, and on Inicio MONDAT.BIN must bring the card back alone. Modules: modulos\paquete.bin.
$ErrorActionPreference = 'Stop'
$s = $PSScriptRoot; $mon = "$s\mon.ps1"; $w = Split-Path $s
$py = 'C:\Users\User\herramientas_systemai\python\python.exe'
$lldb = 'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin\lldb.exe'
New-Item -ItemType Directory -Force $Salida | Out-Null; Set-Location $Salida
$img = [IO.File]::ReadAllBytes((Join-Path $s $Imagen)); $pack = [IO.File]::ReadAllBytes("$w\modulos\paquete.bin")
[Array]::Clear($img, 0x1200000, 983040); [Array]::Copy($pack, 0, $img, 0x1200000, $pack.Length)
[IO.File]::WriteAllBytes("$Salida\sistema.img", $img)
Set-Content -Encoding ascii notas.txt 'hola'
& $py -B "$s\disco_datos.py" sistema.img disco.raw 1 notas.txt | Out-Null
Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force; Start-Sleep -Seconds 3
Remove-Item e9.log -ErrorAction SilentlyContinue
$a = @('-machine','q35','-cpu','max','-smp','2','-m','4G','-display','none','-netdev','user,id=n0,net=192.168.1.0/24,host=192.168.1.1','-device','e1000,netdev=n0','-debugcon','file:e9.log','-monitor','tcp:127.0.0.1:55555,server,nowait','-gdb','tcp:127.0.0.1:1234','-no-reboot','-drive','file=disco.raw,format=raw,if=none,id=d0','-device','ide-hd,drive=d0,bus=ide.0','-device','qemu-xhci,id=x0','-device','usb-kbd,bus=x0.0','-device','usb-mouse,bus=x0.0')
$null = Start-Process 'C:\Program Files\qemu\qemu-system-x86_64.exe' -ArgumentList $a -WorkingDirectory $Salida -PassThru -WindowStyle Hidden
function Foto($n) { & $mon -Commands @("screendump $n.png -f png") | Out-Null; Start-Sleep -Seconds 1 }
function K([string[]]$t, $e = 2) { & $mon -Commands ($t | ForEach-Object { "sendkey $_" }) -DelayMs 250 | Out-Null; Start-Sleep -Seconds $e }
function Debug([string[]]$cmds) { $ErrorActionPreference = 'Continue'; $o = @('-b','-o','settings set target.default-arch x86_64','-o','gdb-remote 127.0.0.1:1234'); foreach ($c in $cmds) { $o += @('-o', $c) }; $o += @('-o','process detach'); & $lldb @o 2>&1 | Out-String }
try {
  Start-Sleep -Seconds 25
  K @('f4') 3; K @('right','right') 5; K @('ret') 4
  & "$s\keys.ps1" -Text 'net'; Start-Sleep -Seconds 4
  & "$s\keys.ps1" -Text 'net'; Start-Sleep -Seconds 5; Foto '1_red_bien'
  # The notes: struct Info at 0x88000, pt at +40. Its entries 448..479 map the card.
  $r = Debug @('memory read -s 8 -c 1 -f x 0x88028')
  $r
  if ($r -notmatch '0x0*88028: (0x[0-9a-f]+)') { throw 'no se pudo leer pt' }
  $pt = [Convert]::ToUInt64($Matches[1].Substring(2), 16); "pt = 0x{0:x}" -f $pt
  $cmds = @(); for ($i = 0; $i -lt 32; $i++) { $cmds += ('memory write -s 8 0x{0:x} 0' -f ($pt + (448 + $i) * 8)) }
  # The "once per boot" mark (IA status page + 0xF10) back to zero, as after a boot.
  $cmds += 'memory write -s 4 0x600eff10 0'
  $cmds += ('memory read -s 8 -c 2 -f x 0x{0:x}' -f ($pt + 448 * 8))
  $cmds += 'memory read -s 4 -c 1 -f x 0x600eff10'
  Debug $cmds
  & "$s\keys.ps1" -Text 'net'; Start-Sleep -Seconds 5; Foto '2_red_atascada'
  # Inicio: MONDAT.BIN must drop the notes, run "net init" and come back to Inicio.
  K @('f1') 12; Foto '3_inicio'
  K @('f4') 3; K @('right','right') 5; K @('ret') 4
  & "$s\keys.ps1" -Text 'net'; Start-Sleep -Seconds 5; Foto '4_red_recuperada'
  & "$s\keys.ps1" -Text 'dma'; Start-Sleep -Seconds 4
  & $mon -Commands @('quit') -DelayMs 500 | Out-Null; Start-Sleep -Seconds 2
} finally {
  Get-Process qemu-system-x86_64 -ErrorAction SilentlyContinue | Stop-Process -Force
  Remove-Item disco.raw, sistema.img -ErrorAction SilentlyContinue
}
$t = Get-Content e9.log -Raw; $t.Substring([Math]::Max(0, $t.Length - 3000))
