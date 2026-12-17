# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string[]]$Commands, [int]$DelayMs = 150)
# Sends QEMU monitor commands over TCP and prints the replies.
$c = New-Object Net.Sockets.TcpClient('127.0.0.1', 55555)
$st = $c.GetStream()
$w = New-Object IO.StreamWriter($st); $w.AutoFlush = $true
$buf = New-Object byte[] 65536
function Drain { Start-Sleep -Milliseconds $DelayMs; $o = ''; while ($st.DataAvailable) { $n = $st.Read($buf, 0, $buf.Length); $o += [Text.Encoding]::ASCII.GetString($buf, 0, $n) }; $o }
$null = Drain
foreach ($cmd in $Commands) { $w.WriteLine($cmd); $r = Drain; if ($cmd -notlike 'sendkey*') { $r -replace '\x1b\[[0-9;]*[A-Za-z]', '' } }
$c.Close()
