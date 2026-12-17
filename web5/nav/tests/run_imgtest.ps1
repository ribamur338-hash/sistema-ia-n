# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# Generates reference images with .NET, decodes them with the browser's decoders and reports the mean difference per channel.
param([string[]]$Extra = @())
$ErrorActionPreference = 'Stop'
$h = $PSScriptRoot; $o = "$env:TEMP\navimg"; New-Item -ItemType Directory -Force $o | Out-Null
$B = 'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin'
$env:PATH = "$B;$env:PATH"
& "$B\clang.exe" -O2 -mno-red-zone -Wall -Wno-unused-function -Wno-unused-result "$h\imgtest.c" -o "$o\imgtest.exe"
if ($LASTEXITCODE) { throw 'clang' }
Add-Type -AssemblyName System.Drawing
$bmp = New-Object Drawing.Bitmap 317, 211, ([Drawing.Imaging.PixelFormat]::Format24bppRgb)
$g = [Drawing.Graphics]::FromImage($bmp)
$br = New-Object Drawing.Drawing2D.LinearGradientBrush((New-Object Drawing.Rectangle 0,0,317,211),[Drawing.Color]::Red,[Drawing.Color]::Blue,45.0)
$g.FillRectangle($br,0,0,317,211); $g.FillEllipse([Drawing.Brushes]::Yellow,60,40,120,90); $g.FillRectangle([Drawing.Brushes]::White,200,120,80,60); $g.Dispose()
$bmp.Save("$o\a.jpg",[Drawing.Imaging.ImageFormat]::Jpeg); $bmp.Save("$o\a.png",[Drawing.Imaging.ImageFormat]::Png); $bmp.Save("$o\a.gif",[Drawing.Imaging.ImageFormat]::Gif)
$files = @("$o\a.jpg","$o\a.png","$o\a.gif") + ($Extra | ForEach-Object { $_ -split ',' })
foreach ($f in $files) {
  $ppm = "$o\out.ppm"
  & "$o\imgtest.exe" $f $ppm
  if ($LASTEXITCODE) { "FALLO decodificando $f"; continue }
  $r = New-Object Drawing.Bitmap $f
  $b = [IO.File]::ReadAllBytes($ppm); $i = 0; $nl = 0; while ($nl -lt 3) { if ($b[$i] -eq 10) { $nl++ }; $i++ }
  $sum = 0; $n = 0; $max = 0; $w = $r.Width; $hh = $r.Height; $step = [Math]::Max(1,[int]($w*$hh/40000))
  for ($p = 0; $p -lt $w*$hh; $p += $step) { $x = $p % $w; $y = [int][Math]::Floor($p/$w); $c = $r.GetPixel($x,$y); $at = $i+3*$p; foreach ($pair in @(@($c.R,$b[$at]),@($c.G,$b[$at+1]),@($c.B,$b[$at+2]))) { $d = [Math]::Abs([int]$pair[0]-[int]$pair[1]); $sum += $d; if ($d -gt $max) { $max = $d }; $n++ } }
  "{0}: diferencia media {1:N2}, maxima {2}" -f (Split-Path $f -Leaf),($sum/$n),$max
  $r.Dispose()
}
