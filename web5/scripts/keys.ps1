# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Text)
# Sends text followed by Enter to the guest through QEMU sendkey.
$s = $PSScriptRoot
$map = @{ ' '='spc'; '.'='dot'; '-'='minus'; '/'='slash'; ':'='shift-semicolon' }
$keys = foreach ($ch in $Text.ToCharArray()) { $k = [string]$ch; if ($map.ContainsKey($k)) { "sendkey $($map[$k])" } else { "sendkey $k" } }
& "$s\mon.ps1" -Commands (@($keys) + 'sendkey ret') -DelayMs 70 | Out-Null
