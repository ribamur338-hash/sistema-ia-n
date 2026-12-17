# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# Root certificates for the browser's own TLS (js/red/raices.bin: u16 length + DER, repeated): every root
# Windows trusts (its store plus the full list from Windows Update, read without installing it) that is
# still valid, for server authentication, with RSA of 2048 bits or more or ECC P-256/P-384.
$ErrorActionPreference = 'Stop'
$out = Join-Path (Split-Path $PSScriptRoot) 'js\red\raices.bin'
$store = @(Get-ChildItem Cert:\LocalMachine\Root, Cert:\CurrentUser\Root)
$sst = "$env:TEMP\systemai_raices.sst"
$null = certutil -generateSSTFromWU $sst
if (Test-Path $sst) { $all = New-Object Security.Cryptography.X509Certificates.X509Certificate2Collection; $all.Import($sst); $store += @($all); Remove-Item $sst -Force; "Windows Update: $($all.Count) raices" }
$m = New-Object IO.MemoryStream; $seen = @{}; $n = 0; $skip = 0
foreach ($c in $store) {
  if ($seen[$c.Thumbprint]) { continue }; $seen[$c.Thumbprint] = 1
  if ($c.NotAfter -lt (Get-Date) -or $c.RawData.Length -gt 4096) { $skip++; continue }
  $eku = $c.Extensions | Where-Object { $_ -is [Security.Cryptography.X509Certificates.X509EnhancedKeyUsageExtension] }
  if ($eku -and -not ($eku.EnhancedKeyUsages | Where-Object { $_.Value -eq '1.3.6.1.5.5.7.3.1' })) { $skip++; continue }
  $alg = $c.PublicKey.Oid.Value
  if ($alg -eq '1.2.840.113549.1.1.1') { if ($c.PublicKey.Key.KeySize -lt 2048) { $skip++; continue } }
  elseif ($alg -eq '1.2.840.10045.2.1') {
    # The curve from the raw parameters: .Oid of them may give back the algorithm (2026-11-13: P-384 roots such as
    # SSL.com TLS ECC Root CA 2022, example.com's, were all left out).
    $p = [BitConverter]::ToString($c.PublicKey.EncodedParameters.RawData); if ($p -notin @('06-08-2A-86-48-CE-3D-03-01-07','06-05-2B-81-04-00-22')) { $skip++; continue } }
  else { $skip++; continue }
  $m.Write([BitConverter]::GetBytes([uint16]$c.RawData.Length), 0, 2); $m.Write($c.RawData, 0, $c.RawData.Length); $n++
}
[IO.File]::WriteAllBytes($out, $m.ToArray())
"$n raices ($skip descartadas), $($m.Length) bytes en $out"
