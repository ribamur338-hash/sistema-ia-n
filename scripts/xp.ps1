# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Cmd, [string]$Out, [int]$Port = 55555, [int]$MaxSec = 150)
# Runs one QEMU monitor command and stores its complete reply.
$c = New-Object Net.Sockets.TcpClient('127.0.0.1', $Port)
$st = $c.GetStream(); $w = New-Object IO.StreamWriter($st); $w.AutoFlush = $true
$buf = New-Object byte[] 65536
Start-Sleep -Milliseconds 300
while ($st.DataAvailable) { $null = $st.Read($buf, 0, $buf.Length) }
$w.WriteLine($Cmd)
$sb = New-Object Text.StringBuilder
$idle = 0; $t0 = Get-Date
while ($idle -lt 15 -and ((Get-Date) - $t0).TotalSeconds -lt $MaxSec) {
  if ($st.DataAvailable) { $n = $st.Read($buf, 0, $buf.Length); $null = $sb.Append([Text.Encoding]::ASCII.GetString($buf, 0, $n)); $idle = 0 } else { Start-Sleep -Milliseconds 300; $idle++ }
}
$c.Close()
[IO.File]::WriteAllText($Out, ($sb.ToString() -replace '\x1b\[[0-9;]*[A-Za-z]', ''))
