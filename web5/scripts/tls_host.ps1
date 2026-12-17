# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# From Windows: TLS version, cipher, certificate key and root CA of each site, to compare with what the system supports.
param([string[]]$Sitios = @('www.bbc.com','www.elpais.com','www.rtve.es','www.marca.com','www.amazon.es','www.microsoft.com','www.apple.com','news.ycombinator.com','www.boe.es','www.aemet.es','stackoverflow.com','www.reddit.com','www.lavanguardia.com','www.nasa.gov','upload.wikimedia.org','www.wikipedia.org','github.com','www.google.es'))
$Sitios = $Sitios | ForEach-Object { $_ -split ',' }
foreach ($h in $Sitios) {
  try {
    $t = New-Object Net.Sockets.TcpClient; $t.Connect($h,443)
    $script:chainRoot = ''
    $cb = [Net.Security.RemoteCertificateValidationCallback]{ param($s,$c,$ch,$e) if ($ch.ChainElements.Count) { $script:chainRoot = $ch.ChainElements[$ch.ChainElements.Count-1].Certificate.GetNameInfo('SimpleName',$false) }; $true }
    $s = New-Object Net.Security.SslStream($t.GetStream(),$false,$cb)
    $s.AuthenticateAsClient($h,$null,[Security.Authentication.SslProtocols]::Tls13,$false)
    $c = New-Object Security.Cryptography.X509Certificates.X509Certificate2($s.RemoteCertificate)
    "{0,-24} TLS1.3 {1,-8} {2}{3} clave={4} raiz={5}" -f $h,$s.CipherAlgorithm,$s.HashAlgorithm,$s.CipherStrength,$c.PublicKey.Oid.FriendlyName,$script:chainRoot
    $s.Dispose(); $t.Dispose()
  } catch { "{0,-24} sin TLS 1.3 o sin conexion: {1}" -f $h,$_.Exception.InnerException.Message }
}
