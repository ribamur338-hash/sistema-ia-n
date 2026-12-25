# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
param($dir,$out,$first,$n)
Add-Type -AssemblyName System.Drawing
$g=Get-ChildItem -LiteralPath $dir -Filter *.jpg | Sort-Object Name | Group-Object {$_.BaseName -replace '_\d$',''} | Select-Object -Skip $first -First $n
$b=New-Object Drawing.Bitmap 1520,([int]([math]::Ceiling($g.Count/2))*170);$q=[Drawing.Graphics]::FromImage($b);$q.Clear([Drawing.Color]::Black);$f=New-Object Drawing.Font 'Arial',11
$k=0;foreach($x in $g){$i=0;$ox=760*($k%2);$oy=170*[int][math]::Floor($k/2);foreach($p in $x.Group){$m=[Drawing.Image]::FromFile($p.FullName);$w=[int][math]::Min(186,150*$m.Width/$m.Height);$h=[int]($w*$m.Height/$m.Width);$q.DrawImage($m,$ox+190*$i,$oy+18,$w,$h);$m.Dispose();$q.DrawString($p.BaseName,$f,[Drawing.Brushes]::Yellow,$ox+190*$i,$oy);$i++};$k++}
$b.Save($out);$b.Dispose()
