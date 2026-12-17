# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Destino = 'D:\copia_systemai_2026-11-04')
# Backup of the project to a USB stick: only adds a new folder, then verifies every file against SHA-256.
$ErrorActionPreference = 'Stop'
$cx = 'C:\Users\User\Documents\Codex'
$items = @(
  @('fuentes_actuales','C:\Users\User\Desktop\imagen systemai\trabajo_fuentes'),
  @('fuentes_base',"$cx\2026-10-29\co\work\tx-full\work\connection-source"),
  @('informes',"$cx\2026-10-29\co\outputs"),
  @('memoria_claude','C:\Users\User\.claude\projects\C--Users-User-Desktop-imagen-systemai\memory'),
  @('herramientas\clang',"$cx\2026-10-07\po\work\offline64_20261008\Pitagorin64\herramientas\clang\llvm-mingw-20261006-ucrt-x86_64"),
  @('herramientas\python',"$cx\2026-10-07\po\work\instalacion limpia 64\.runtime\python")
)
$imgs = 'SystemAI_WEB4.img','SystemAI_WEB6.img','SystemAI_WEB7.img','SystemAI_INSTALADOR_WEB7.img','SystemAI_ACTUALIZADOR_WEB7.img'
New-Item -ItemType Directory -Force $Destino | Out-Null
$log = Join-Path $Destino 'copia.log'
function Log($m) { "$(Get-Date -Format 'HH:mm:ss') $m" | Out-File $log -Append -Encoding utf8; $m }
Log 'Inicio'
foreach ($i in $items) {
  $to = Join-Path $Destino $i[0]
  robocopy $i[1] $to /E /R:1 /W:1 /NFL /NDL /NJH /NJS /NP /FFT /XF medir_test.img *.qcow2 | Out-Null
  if ($LASTEXITCODE -ge 8) { Log "ERROR copiando $($i[1]): codigo $LASTEXITCODE" } else { Log "Copiado $($i[0])" }
}
New-Item -ItemType Directory -Force "$Destino\imagenes" | Out-Null
foreach ($n in $imgs) { Copy-Item "C:\Users\User\Desktop\imagen systemai\$n" "$Destino\imagenes\$n" -Force; Log "Imagen $n" }
# FAT32 holds at most 4 GiB per file: the model goes in parts.
$modelo = "$cx\2026-10-07\po\work\instalacion limpia 64\.runtime\modelos_ia\blobs\sha256-a3de86cd1c132c822487ededd47a324c50491393e6565cd14bafa40d0b8e686f"
$md = "$Destino\modelo_qwen3_8b"; New-Item -ItemType Directory -Force $md | Out-Null
$in = [IO.File]::OpenRead($modelo); $buf = New-Object byte[] (16MB); $part = 0; $parte = 3900MB
while ($in.Position -lt $in.Length) {
  $o = [IO.File]::Create(('{0}\qwen3-8b.gguf.parte{1:d2}' -f $md,$part)); $left = [long]$parte
  while ($left -gt 0) { $n = $in.Read($buf,0,[int][Math]::Min([long]$buf.Length,[long]$left)); if ($n -le 0) { break }; $o.Write($buf,0,$n); $left -= $n }
  $o.Close(); $part++
}
$in.Close()
$sha = (Get-FileHash $modelo -Algorithm SHA256).Hash
@("Para unirlo en Windows:","copy /b qwen3-8b.gguf.parte00+qwen3-8b.gguf.parte01 qwen3-8b.gguf","SHA-256 esperado del archivo unido: $sha") | Out-File "$md\LEEME.txt" -Encoding utf8
Log "Modelo en $part partes"
# Verification: compare sizes and hashes of everything against the originals.
$malos = 0; $n = 0
foreach ($i in $items) {
  $base = $i[1]; $to = Join-Path $Destino $i[0]
  Get-ChildItem $base -Recurse -File -Force | Where-Object { $_.Name -ne 'medir_test.img' -and $_.Extension -ne '.qcow2' } | ForEach-Object {
    $rel = $_.FullName.Substring($base.Length).TrimStart('\'); $o = Join-Path $to $rel; $n++
    if (-not (Test-Path -LiteralPath $o)) { $malos++; Log "FALTA $rel" }
    elseif ((Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash -ne (Get-FileHash -LiteralPath $o -Algorithm SHA256).Hash) { $malos++; Log "DISTINTO $rel" }
  }
}
foreach ($x in $imgs) { $n++; if ((Get-FileHash "C:\Users\User\Desktop\imagen systemai\$x" -Algorithm SHA256).Hash -ne (Get-FileHash "$Destino\imagenes\$x" -Algorithm SHA256).Hash) { $malos++; Log "DISTINTO $x" } }
$s = [Security.Cryptography.SHA256]::Create(); foreach ($f in (Get-ChildItem "$md\qwen3-8b.gguf.parte*" | Sort-Object Name)) { $q = [IO.File]::OpenRead($f.FullName); while (($r = $q.Read($buf,0,$buf.Length)) -gt 0) { $null = $s.TransformBlock($buf,0,$r,$null,0) }; $q.Close() }; $null = $s.TransformFinalBlock($buf,0,0)
$h2 = ([BitConverter]::ToString($s.Hash)) -replace '-',''; if ($h2 -ne $sha) { $malos++; Log 'MODELO DISTINTO' } else { Log 'Modelo verificado' }
Log "RESULTADO: $n archivos comprobados, $malos con problemas"
"Libre en el USB: $([math]::Round((Get-Volume -DriveLetter D).SizeRemaining/1GB,1)) GB"
