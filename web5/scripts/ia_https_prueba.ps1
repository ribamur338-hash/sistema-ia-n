# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param([string]$Salida, [string[]]$Lineas = @('red estado','ia','red estado','http module'), [string]$Modelo = '', [int]$Tope = 60, [string]$Base = '..\..\..\SystemAI_WEB12.img', [string[]]$Hasta = @(), [string]$Pcap = '')
# Reproduces in QEMU what stops the HTTPS module from loading after using the AI: runs console lines
# on a throwaway disk and prints the console log. Each line waits for the prompt.
$ErrorActionPreference = 'Stop'
$s = $PSScriptRoot; $w = Split-Path $s
$py = 'C:\Users\User\herramientas_systemai\python\python.exe'
New-Item -ItemType Directory -Force $Salida | Out-Null; Set-Location $Salida
$img = [IO.File]::ReadAllBytes((Join-Path $s $Base)); $pack = [IO.File]::ReadAllBytes("$w\modulos\paquete.bin")
[Array]::Clear($img, 0x1200000, 983040); [Array]::Copy($pack, 0, $img, 0x1200000, $pack.Length)
[IO.File]::WriteAllBytes("$Salida\sistema.img", $img)
if ($Modelo) { & $py -B "$s\disco_datos.py" sistema.img disco.raw 3 "$Modelo=qwen3-8b.gguf" | Out-Null }
else { Set-Content -Encoding ascii notas.txt 'hola'; & $py -B "$s\disco_datos.py" sistema.img disco.raw 1 notas.txt | Out-Null }
& "$s\ia_prueba.ps1" -Disco "$Salida\disco.raw" -Cpus 4 -Tope $Tope -Lineas $Lineas -Pcap $Pcap -Hasta $(if ($Hasta.Count) { $Hasta } else { @('AI>') * $Lineas.Count })
Remove-Item disco.raw, sistema.img -ErrorAction SilentlyContinue
