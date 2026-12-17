# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([int]$Numero, [long]$Desde, [string]$Marca, [string]$Log)
# Writes zeros on one USB disk from byte $Desde to its end: what is left of older contents after an image.
# Refuses anything that is not the expected USB stick. (2026-11-19: "borra del Philips todo lo que no sea la actualización")
$ErrorActionPreference = 'Stop'
function L($t) { Add-Content -Path $Log -Value $t }
Set-Content -Path $Log -Value "Inicio $(Get-Date)"
try {
  $d = Get-Disk -Number $Numero
  if ($d.BusType -ne 'USB' -or $d.FriendlyName -notmatch $Marca -or $d.IsBoot -or $d.IsSystem -or $d.Size -lt 8GB -or $d.Size -gt 128GB) { throw "El disco $Numero no es el USB $Marca esperado: $($d.FriendlyName)" }
  if ($Desde -lt 1MB -or ($Desde % 4096)) { throw "Inicio no valido: $Desde" }
  $size = [long]$d.Size
  L "Borrando de $Desde a $size bytes en $($d.FriendlyName)"
  $f = [System.IO.File]::Open("\\.\PhysicalDrive$Numero", 'Open', 'ReadWrite', 'ReadWrite')
  $f.Position = $Desde
  $buf = New-Object byte[] (4MB)
  $at = $Desde; $next = $Desde
  while ($at -lt $size) {
    $n = [int][Math]::Min([long]$buf.Length, $size - $at)
    $f.Write($buf, 0, $n); $at += $n
    if ($at -ge $next) { Set-Content -Path "$Log.avance" -Value ([int](100 * $at / $size)); $next += 1GB }
  }
  $f.Flush(); $f.Close()
  L "Hecho: $([math]::Round(($size - $Desde) / 1GB, 1)) GB a cero"
} catch { L "ERROR: $($_.Exception.Message)" }
L "Fin $(Get-Date)"
