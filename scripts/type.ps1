# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string[]]$Lines, [int]$WaitSec = 3, [string]$Shot = '')
# Types console lines into the guest through QEMU sendkey, then reports new E9 output.
$s = $PSScriptRoot
Set-Location $s
$map = @{ ' '='spc'; '.'='dot'; '-'='minus'; '/'='slash'; '='='equal'; ':'='shift-semicolon' }
foreach ($line in $Lines) {
  $before = (Get-Item e9.log).Length
  $keys = foreach ($ch in $line.ToCharArray()) { $k = [string]$ch; if ($map.ContainsKey($k)) { "sendkey $($map[$k])" } else { "sendkey $k" } }
  & "$s\mon.ps1" -Commands (@($keys) + 'sendkey ret') -DelayMs 60 | Out-Null
  Start-Sleep -Seconds $WaitSec
  "=== $line"
  $fs = [IO.File]::Open("$s\e9.log", 'Open', 'Read', 'ReadWrite')
  $null = $fs.Seek($before, 'Begin')
  $r = New-Object IO.StreamReader($fs); $r.ReadToEnd(); $r.Close()
}
if ($Shot) { & "$s\mon.ps1" -Commands @("screendump $Shot -f png") | Out-Null; Start-Sleep -Milliseconds 500 }
