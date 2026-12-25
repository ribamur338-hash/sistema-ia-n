# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param($dir,$out,$first)
Add-Type -AssemblyName System.Drawing
$g=Get-ChildItem -LiteralPath $dir -Filter t2_*.jpg | Sort-Object Name | Select-Object -Skip $first -First 9
$b=New-Object Drawing.Bitmap 1530,1230;$q=[Drawing.Graphics]::FromImage($b);$q.InterpolationMode='HighQualityBicubic';$f=New-Object Drawing.Font 'Arial',12
$k=0;foreach($p in $g){$m=[Drawing.Image]::FromFile($p.FullName);$s=[math]::Min(505/$m.Width,388/$m.Height);$x=510*($k%3);$y=410*[int][math]::Floor($k/3);$q.DrawImage($m,[int]$x,[int]($y+20),[int]($m.Width*$s),[int]($m.Height*$s));$m.Dispose();$q.DrawString($p.BaseName,$f,[Drawing.Brushes]::Yellow,$x,$y);$k++}
$b.Save($out);$b.Dispose()
