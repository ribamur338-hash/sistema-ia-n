# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# Exports extra root certificates from the Windows store to ext\ROOTS.BIN (u16 length + DER, repeated).
$ErrorActionPreference = 'Stop'
$out = Join-Path (Split-Path $PSScriptRoot) 'ext\ROOTS.BIN'
$names = 'GlobalSign','AC RAIZ FNMT-RCM','AC RAIZ FNMT-RCM SERVIDORES SEGUROS','Amazon Root CA 1','Amazon Root CA 2','Amazon Root CA 3','Amazon Root CA 4','ISRG Root X2','Sectigo Public Server Authentication Root R46','Sectigo Public Server Authentication Root E46','COMODO RSA Certification Authority','COMODO ECC Certification Authority','AAA Certificate Services','DigiCert TLS RSA4096 Root G5','DigiCert TLS ECC P384 Root G5','DigiCert Assured ID Root G2','Entrust Root Certification Authority - G2','GTS Root R1','GTS Root R2','GTS Root R3','GTS Root R4','Microsoft RSA Root Certificate Authority 2017','Microsoft ECC Root Certificate Authority 2017','IdenTrust Commercial Root CA 1','SSL.com Root Certification Authority RSA','SSL.com Root Certification Authority ECC','SSL.com TLS RSA Root CA 2022','SSL.com TLS ECC Root CA 2022','SwissSign Gold CA - G2','Buypass Class 2 Root CA','QuoVadis Root CA 2 G3','T-TeleSec GlobalRoot Class 2','Telia Root CA v2','Certum Trusted Root CA','HARICA TLS RSA Root CA 2021','HARICA TLS ECC Root CA 2021','Izenpe.com','ACCVRAIZ1','Autoridad de Certificacion Firmaprofesional CIF A62634068'
$store = @(Get-ChildItem Cert:\LocalMachine\Root, Cert:\CurrentUser\Root)
# Windows only keeps the roots it has needed; the full trusted list comes from Windows Update, read without installing it.
$sst = "$env:TEMP\systemai_roots.sst"
$null = certutil -generateSSTFromWU $sst
if (Test-Path $sst) { $all = New-Object Security.Cryptography.X509Certificates.X509Certificate2Collection; $all.Import($sst); $store += @($all); Remove-Item $sst -Force; "lista de Windows Update: $($all.Count) raices" }
$m =New-Object IO.MemoryStream; $seen = @{}; $n = 0
foreach ($name in $names) {
  $found = $store | Where-Object { $_.GetNameInfo('SimpleName',$false) -eq $name -and $_.NotAfter -gt (Get-Date) }
  if (-not $found) { "falta: $name"; continue }
  foreach ($c in $found) {
    if ($seen[$c.Thumbprint] -or $c.RawData.Length -gt 2048) { continue }
    $seen[$c.Thumbprint] = 1; $m.Write([BitConverter]::GetBytes([uint16]$c.RawData.Length),0,2); $m.Write($c.RawData,0,$c.RawData.Length); $n++
  }
}
[IO.File]::WriteAllBytes($out,$m.ToArray())
"$n raices, $($m.Length) bytes en $out"
